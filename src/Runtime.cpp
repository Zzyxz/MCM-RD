#include "Runtime.h"

namespace
{
	using RawType = RE::BSScript::TypeInfo::RawType;
	using Variable = Runtime::Variable;

	bool FillArguments(RE::BSScrapArray<Variable>& a_dest, const std::vector<Variable>& a_source)
	{
		for (const auto& value : a_source) {
			a_dest.push_back(value);
		}
		return true;
	}

	struct GFxValueLayout
	{
		GFxValue::ObjectInterface* objectInterface;
		std::int32_t type;
		std::int32_t pad0C;
		GFxValue::ValueUnion value;
		std::size_t dataAux;
	};
	static_assert(sizeof(GFxValueLayout) == sizeof(GFxValue));
}

RE::BSScript::IVirtualMachine* Runtime::GetVM()
{
	auto* gameVM = RE::GameVM::GetSingleton();
	return gameVM ? gameVM->GetVM().get() : nullptr;
}

RE::BSTSmartPointer<Runtime::ScriptObject> Runtime::GetFormObject(TESForm* a_form)
{
	Variable value;
	RE::BSScript::PackVariable(value, a_form);
	return RE::BSScript::get<ScriptObject>(value);
}

UInt32 Runtime::GetArraySize(const GFxValue& a_value)
{
	using func_t = UInt32 (*)(GFxValue::ObjectInterface*, void*);
	REL::Relocation<func_t> func{ REL::ID(254218, 2285791) };
	const auto& layout = reinterpret_cast<const GFxValueLayout&>(a_value);
	if (!layout.objectInterface || !layout.value.data) return 0;
	return func(layout.objectInterface, layout.value.data);
}

bool Runtime::GetElement(const GFxValue& a_value, UInt32 a_index, GFxValue* a_result)
{
	using func_t = bool (*)(GFxValue::ObjectInterface*, void*, UInt32, GFxValue*);
	REL::Relocation<func_t> func{ REL::ID(827659, 2285881) };
	const auto& layout = reinterpret_cast<const GFxValueLayout&>(a_value);
	if (!a_result || !layout.objectInterface || !layout.value.data) return false;
	return func(layout.objectInterface, layout.value.data, a_index, a_result);
}

RE::BSTSmartPointer<Runtime::ScriptObject> Runtime::GetScriptObject(TESForm* a_form, const char* a_scriptName)
{
	RE::BSTSmartPointer<ScriptObject> object;
	auto* vm = GetVM();
	if (!vm || !a_form) {
		return object;
	}
	if (!a_scriptName || a_scriptName[0] == '\0') {
		a_scriptName = "ScriptObject";
	}
	auto& policy = vm->GetObjectHandlePolicy();
	const auto handle = policy.GetHandleForObject(static_cast<UInt32>(a_form->GetFormType()), a_form);
	vm->FindBoundObject(handle, a_scriptName, true, object, false);
	return object;
}

bool Runtime::ConvertPapyrusValue(GFxValue* a_dest, const Variable& a_src, GFxMovieRoot* a_root)
{
	if (!a_dest || !a_root) return false;
	const auto type = a_src.GetType();
	if (type.IsArray()) {
		auto array = RE::BSScript::get<RE::BSScript::Array>(a_src);
		if (array) {
			a_root->CreateArray(a_dest);
			for (const auto& element : *array) {
				GFxValue value;
				ConvertPapyrusValue(std::addressof(value), element, a_root);
				a_dest->PushBack(value);
			}
		}
		return static_cast<bool>(array);
	}

	switch (type.GetRawType()) {
	case RawType::kString:
		a_root->CreateString(a_dest, RE::BSScript::get<BSFixedString>(a_src).c_str());
		return true;
	case RawType::kInt:
		*a_dest = RE::BSScript::get<SInt32>(a_src);
		return true;
	case RawType::kFloat:
		*a_dest = static_cast<double>(RE::BSScript::get<float>(a_src));
		return true;
	case RawType::kBool:
		*a_dest = RE::BSScript::get<bool>(a_src);
		return true;
	case RawType::kObject: {
		auto object = RE::BSScript::get<RE::BSScript::Object>(a_src);
		if (!object || !object->GetTypeInfo()) {
			return false;
		}
		const auto handle = object->GetHandle();
		a_root->CreateObject(a_dest);
		a_dest->SetMember("__handleHigh__", GFxValue(static_cast<UInt32>(handle >> 32)));
		a_dest->SetMember("__handleLow__", GFxValue(static_cast<UInt32>(handle & 0xFFFFFFFF)));
		GFxValue name;
		a_root->CreateString(std::addressof(name), object->GetTypeInfo()->name.c_str());
		a_dest->SetMember("__type__", name);
		return true;
	}
	case RawType::kStruct: {
		auto structure = RE::BSScript::get<RE::BSScript::Struct>(a_src);
		if (!structure || !structure->type) {
			return false;
		}
		a_root->CreateObject(a_dest);
		GFxValue structObject;
		a_root->CreateObject(std::addressof(structObject));
		a_dest->SetMember("__struct__", structObject);
		GFxValue typeName;
		a_root->CreateString(std::addressof(typeName), structure->type->name.c_str());
		structObject.SetMember("__type__", typeName);
		GFxValue data;
		a_root->CreateObject(std::addressof(data));
		structObject.SetMember("__data__", data);
		for (const auto& [name, index] : structure->type->varNameIndexMap) {
			GFxValue value;
			ConvertPapyrusValue(std::addressof(value), structure->variables[index], a_root);
			data.SetMember(name.c_str(), value);
		}
		return true;
	}
	case RawType::kVar: {
		auto* source = RE::BSScript::get<Variable>(a_src);
		if (!source) {
			return false;
		}
		a_root->CreateObject(a_dest);
		GFxValue value;
		ConvertPapyrusValue(std::addressof(value), *source, a_root);
		a_dest->SetMember("__var__", value);
		return true;
	}
	default:
		return false;
	}
}

bool Runtime::ConvertScaleformValue(Variable& a_dest, const GFxValue& a_src, RE::BSScript::IVirtualMachine* a_vm)
{
	switch (a_src.GetType()) {
	case GFxValue::ValueType::kNull:
	case GFxValue::ValueType::kUndefined:
		a_dest = new Variable;
		return true;
	case GFxValue::ValueType::kInt:
		a_dest = a_src.GetInt();
		return true;
	case GFxValue::ValueType::kUInt:
		a_dest = static_cast<SInt32>(a_src.GetUInt());
		return true;
	case GFxValue::ValueType::kNumber:
		a_dest = static_cast<float>(a_src.GetNumber());
		return true;
	case GFxValue::ValueType::kString:
		a_dest = BSFixedString(a_src.GetString());
		return true;
	case GFxValue::ValueType::kBoolean:
		a_dest = a_src.GetBoolean();
		return true;
	case GFxValue::ValueType::kObject:
		if (a_src.HasMember("__var__")) {
			auto* value = new Variable;
			GFxValue gfxValue;
			if (!a_src.GetMember("__var__", std::addressof(gfxValue)) ||
				!ConvertScaleformValue(*value, gfxValue, a_vm)) {
				delete value;
				return false;
			}
			a_dest = value;
			return true;
		}
		if (a_src.HasMember("__type__")) {
			if (!a_vm) return false;
			GFxValue typeValue;
			GFxValue handleHigh;
			GFxValue handleLow;
			if (!a_src.GetMember("__type__", std::addressof(typeValue)) || typeValue.GetType() != GFxValue::ValueType::kString ||
				!a_src.GetMember("__handleHigh__", std::addressof(handleHigh)) || handleHigh.GetType() != GFxValue::ValueType::kUInt ||
				!a_src.GetMember("__handleLow__", std::addressof(handleLow)) || handleLow.GetType() != GFxValue::ValueType::kUInt) {
				return false;
			}
			UInt64 handle = 0;
			handle |= static_cast<UInt64>(handleHigh.GetUInt()) << 32;
			handle |= handleLow.GetUInt();
			RE::BSTSmartPointer<ScriptObject> object;
			if (a_vm->FindBoundObject(handle, typeValue.GetString(), true, object, false) && object) {
				a_dest = object;
				return true;
			}
		}
		else if (a_src.HasMember("__struct__")) {
			if (!a_vm) return false;
			GFxValue structObject;
			GFxValue typeName;
			GFxValue structData;
			if (!a_src.GetMember("__struct__", std::addressof(structObject)) || structObject.GetType() != GFxValue::ValueType::kObject ||
				!structObject.GetMember("__type__", std::addressof(typeName)) || typeName.GetType() != GFxValue::ValueType::kString ||
				!structObject.GetMember("__data__", std::addressof(structData)) || structData.GetType() != GFxValue::ValueType::kObject) {
				return false;
			}
			RE::BSTSmartPointer<RE::BSScript::Struct> structure;
			if (a_vm->CreateStruct(typeName.GetString(), structure) && structure && structure->type) {
				for (const auto& [name, index] : structure->type->varNameIndexMap) {
					GFxValue value;
					if (structData.GetMember(name.c_str(), std::addressof(value))) {
						Variable converted;
						const auto convertedOK = ConvertScaleformValue(converted, value, a_vm);
						const auto& convertedType = converted.GetType();
						const auto& memberType = structure->variables[index].GetType();
						const auto sameType = convertedType.GetRawType() == memberType.GetRawType() &&
							convertedType.IsArray() == memberType.IsArray() &&
							(!convertedType.IsComplex() || convertedType.GetComplexType() == memberType.GetComplexType());
						if (convertedOK && sameType) {
							structure->variables[index] = converted;
						}
					}
				}
				a_dest = structure;
			} else {
				a_dest = nullptr;
			}
			return true;
		}
		else if (!a_src.HasMember("__type__")) {
			a_dest = new Variable;
			return false;
		}
		return false;
	case GFxValue::ValueType::kArray: {
		if (!a_vm) return false;
		const auto length = GetArraySize(a_src);
		RE::BSTSmartPointer<RE::BSScript::Array> array;
		if (!a_vm->CreateArray(RawType::kVar, "", length, array) || !array) {
			return false;
		}
		for (UInt32 i = 0; i < length; ++i) {
			GFxValue value;
			if (!GetElement(a_src, i, std::addressof(value))) return false;
			auto* converted = new Variable;
			if (!ConvertScaleformValue(*converted, value, a_vm)) {
				delete converted;
				return false;
			}
			(*array)[i] = converted;
		}
		a_dest = array;
		return true;
	}
	default:
		return false;
	}
}

bool Runtime::CallMethod(const RE::BSTSmartPointer<ScriptObject>& a_object, const BSFixedString& a_function, const std::vector<Variable>& a_args)
{
	auto* vm = GetVM();
	if (!vm || !a_object) return false;
	RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> callback;
	if (REL::Module::get().version() >= REL::Version{ 1, 10, 980, 0 }) {
		auto arguments = RE::msvc::function_ngae<bool(RE::BSScrapArray<Variable>&)>::make(
			[&a_args](RE::BSScrapArray<Variable>& a_dest) { return FillArguments(a_dest, a_args); });
		using func_t = bool (*)(RE::BSScript::IVirtualMachine*, const RE::BSTSmartPointer<ScriptObject>&, const BSFixedString&, const decltype(arguments)&, const RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>&);
		return REL::RelocateVirtual<func_t>(0x2D, 0x2D, vm, a_object, a_function, arguments, callback);
	}
	auto arguments = RE::msvc::function<bool(RE::BSScrapArray<Variable>&)>::make(
		[&a_args](RE::BSScrapArray<Variable>& a_dest) { return FillArguments(a_dest, a_args); });
	using func_t = bool (*)(RE::BSScript::IVirtualMachine*, const RE::BSTSmartPointer<ScriptObject>&, const BSFixedString&, const decltype(arguments)&, const RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>&);
	return REL::RelocateVirtual<func_t>(0x2D, 0x2D, vm, a_object, a_function, arguments, callback);
}

bool Runtime::CallGlobal(const BSFixedString& a_script, const BSFixedString& a_function, const std::vector<Variable>& a_args)
{
	auto* vm = GetVM();
	if (!vm) return false;
	RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> callback;
	if (REL::Module::get().version() >= REL::Version{ 1, 10, 980, 0 }) {
		auto arguments = RE::msvc::function_ngae<bool(RE::BSScrapArray<Variable>&)>::make(
			[&a_args](RE::BSScrapArray<Variable>& a_dest) { return FillArguments(a_dest, a_args); });
		using func_t = bool (*)(RE::BSScript::IVirtualMachine*, const BSFixedString&, const BSFixedString&, const decltype(arguments)&, const RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>&);
		return REL::RelocateVirtual<func_t>(0x2C, 0x2C, vm, a_script, a_function, arguments, callback);
	}
	auto arguments = RE::msvc::function<bool(RE::BSScrapArray<Variable>&)>::make(
		[&a_args](RE::BSScrapArray<Variable>& a_dest) { return FillArguments(a_dest, a_args); });
	using func_t = bool (*)(RE::BSScript::IVirtualMachine*, const BSFixedString&, const BSFixedString&, const decltype(arguments)&, const RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>&);
	return REL::RelocateVirtual<func_t>(0x2C, 0x2C, vm, a_script, a_function, arguments, callback);
}

void Runtime::SendEvent(UInt64 a_handle, const BSFixedString& a_event, const std::vector<Variable>& a_args)
{
	auto* vm = GetVM();
	if (!vm) {
		return;
	}

	RE::BSTSmartPointer<ScriptObject> object;
	if (vm->FindBoundObject(a_handle, "ScriptObject", true, object, false) && object) {
		CallMethod(object, a_event, a_args);
	}
}
