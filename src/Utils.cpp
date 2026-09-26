#include "Utils.h"

#include <array>
#include <set>

namespace
{
	constexpr REL::ID kMenuHandleEvent{ 1414130, 2287393 };

	// Logs the handle state once per form when no script object could be resolved.
	void LogMissingScriptObject(TESForm* a_form, const char* a_scriptName)
	{
		static std::set<UInt32> logged;
		if (!a_form || !logged.insert(a_form->formID).second) {
			return;
		}

		auto* vm = Runtime::GetVM();
		if (!vm) {
			_WARNING("  Script lookup: form %08X, Papyrus VM unavailable.", a_form->formID);
			return;
		}

		const auto& policy = vm->GetObjectHandlePolicy();
		const auto formType = static_cast<UInt32>(a_form->GetFormType());
		const auto handle = policy.GetHandleForObject(formType, a_form);
		_WARNING("  Script lookup: form %08X, type %u, script %s, handle %016llX (empty %d, loaded %d, available %d).",
			a_form->formID,
			formType,
			a_scriptName && a_scriptName[0] ? a_scriptName : "ScriptObject",
			static_cast<unsigned long long>(handle),
			handle == policy.EmptyHandle(),
			policy.IsHandleLoaded(handle),
			policy.IsHandleObjectAvailable(handle));
	}
}

TESForm* MCMUtils::GetFormFromIdentifier(const std::string& a_identifier)
{
	const auto delimiter = a_identifier.find('|');
	if (delimiter != std::string::npos) {
		const auto modName = a_identifier.substr(0, delimiter);
		const auto modForm = a_identifier.substr(delimiter + 1);
		auto* dataHandler = G::DataHandler();
		if (!dataHandler) {
			return nullptr;
		}
		const auto* mod = dataHandler->LookupModByName(modName);
		if (mod && mod->compileIndex != 0xFF) {
			UInt32 formID = 0;
			try {
				formID = std::stoul(modForm, nullptr, 16) & 0xFFFFFF;
			} catch (const std::exception&) {
				_WARNING("Warning: Invalid form identifier %s.", a_identifier.c_str());
				return nullptr;
			}
			if (mod->IsLight()) {
				formID &= 0xFFF;
				formID |= 0xFE << 24;
				formID |= static_cast<UInt32>(mod->smallFileCompileIndex) << 12;
			} else {
				formID |= static_cast<UInt32>(mod->compileIndex) << 24;
			}
			return RE::TESForm::GetFormByID(formID);
		}
	}
	return nullptr;
}

std::string MCMUtils::GetIdentifierFromForm(const TESForm& a_form)
{
	return GetIdentifierFromFormID(a_form.formID);
}

std::string MCMUtils::GetIdentifierFromFormID(UInt32 a_formID)
{
	const UInt8 modIndex = a_formID >> 24;
	if (modIndex >= 0xFE) return "";

	auto* dataHandler = G::DataHandler();
	if (!dataHandler) return "";
	const auto* mod = dataHandler->LookupLoadedModByIndex(modIndex);
	char formIDStr[9];
	if (mod) {
		std::string output = mod->filename;
		output += "|";
		snprintf(formIDStr, sizeof(formIDStr), "%X", a_formID & 0xFFFFFF);
		output += formIDStr;
		return output;
	}
	return "";
}

void MCMUtils::ExecuteCommand(const char* a_command)
{
	RE::Console::ExecuteCommand(a_command);
}

void MCMUtils::DisableProcessUserEvent(bool a_disable)
{
	REL::Relocation<std::uintptr_t> check{
		kMenuHandleEvent,
		REL::VariantOffset{ 0x8C }
	};
	constexpr std::array<std::uint8_t, 2> enabled{ 0x0F, 0x84 };
	constexpr std::array<std::uint8_t, 2> disabled{ 0x90, 0xE9 };
	const auto* current = reinterpret_cast<const std::uint8_t*>(check.address());
	const auto& expected = a_disable ? enabled : disabled;
	const auto& replacement = a_disable ? disabled : enabled;
	if (std::equal(expected.begin(), expected.end(), current)) {
		REL::safe_write(check.address(), replacement.data(), replacement.size());
	} else if (!std::equal(replacement.begin(), replacement.end(), current)) {
		_WARNING("Warning: Menu input patch was not applied because the target bytes are unexpected.");
	}
}

bool MCMUtils::GetPropertyValue(
	const char* a_formIdentifier,
	const char* a_scriptName,
	const char* a_propertyName,
	Runtime::Variable* a_valueOut)
{
	auto* targetForm = GetFormFromIdentifier(a_formIdentifier);
	if (!targetForm) {
		_WARNING("Warning: Cannot retrieve property value %s from a None form. (%s)", a_propertyName, a_formIdentifier);
		return false;
	}

	VMScript script(targetForm, a_scriptName);
	if (!script.m_identifier) {
		_WARNING("Warning: Cannot retrieve a property value %s from a form with no scripts attached. (%s)", a_propertyName, a_formIdentifier);
		LogMissingScriptObject(targetForm, a_scriptName);
		return false;
	}

	if (const auto* value = script.m_identifier->GetProperty(BSFixedString(a_propertyName))) {
		*a_valueOut = *value;
		return true;
	}

	const auto* typeInfo = script.m_identifier->GetTypeInfo();
	_WARNING("Warning: Property %s does not exist on script %s", a_propertyName, typeInfo ? typeInfo->name.c_str() : "<unknown>");
	return false;
}

bool MCMUtils::SetPropertyValue(
	const char* a_formIdentifier,
	const char* a_scriptName,
	const char* a_propertyName,
	Runtime::Variable* a_valueIn)
{
	auto* targetForm = GetFormFromIdentifier(a_formIdentifier);
	if (!targetForm) {
		_WARNING("Warning: Cannot set property %s on a None form. (%s)", a_propertyName, a_formIdentifier);
		return false;
	}

	VMScript script(targetForm, a_scriptName);
	if (!script.m_identifier) {
		_WARNING("Warning: Cannot set a property value %s on a form with no scripts attached. (%s)", a_propertyName, a_formIdentifier);
		LogMissingScriptObject(targetForm, a_scriptName);
		return false;
	}

	auto* vm = Runtime::GetVM();
	if (!vm) {
		_WARNING("Warning: Cannot set property %s because the Papyrus VM is unavailable.", a_propertyName);
		return false;
	}
	vm->SetPropertyValue(script.m_identifier, a_propertyName, *a_valueIn, {});
	return true;
}

BSFixedString MCMUtils::GetDescription(TESForm* a_form)
{
	if (!a_form) return BSFixedString();
	if (auto* description = RE::fallout_cast<TESDescription*>(a_form)) {
		RE::BSStringT<char> string;
		description->GetDescription(string, nullptr);
		return string.c_str();
	}
	return BSFixedString();
}
