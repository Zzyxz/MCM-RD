#include "PapyrusMCM.h"
#include "Config.h"
#include "ScaleformMCM.h"
#include "SettingStore.h"

#include <functional>

namespace
{
	template <class R, class S, class... Args>
	class CompatibleNativeFunction final : public RE::BSScript::NF_util::NativeFunctionBase
	{
	private:
		using super = RE::BSScript::NF_util::NativeFunctionBase;
		using callback_type = R (*)(S, Args...);
		static_assert(sizeof(super) == 0x50);

	public:
		CompatibleNativeFunction(
			std::string_view a_object,
			std::string_view a_function,
			callback_type a_callback,
			std::uintptr_t a_legacyCallback,
			bool a_isLatent = false) :
			super(a_object, a_function, sizeof...(Args), RE::BSScript::detail::static_tag<S>, a_isLatent),
			_legacyCallback(a_legacyCallback),
			_callback(a_callback)
		{
			std::size_t index = 0;
			((descTable.entries[index++].second = RE::BSScript::GetTypeInfo<RE::BSScript::detail::decay_t<Args>>().value_or(nullptr)), ...);
			retType = RE::BSScript::GetTypeInfo<RE::BSScript::detail::decay_t<R>>().value_or(nullptr);
		}

		bool HasStub() const override { return _callback != nullptr; }

		bool MarshallAndDispatch(
			RE::BSScript::Variable& a_self,
			RE::BSScript::Internal::VirtualMachine& a_vm,
			std::uint32_t a_stackID,
			RE::BSScript::Variable& a_retVal,
			const RE::BSScript::StackFrame& a_stackFrame) const override
		{
			a_retVal = nullptr;
			const auto stack = a_stackFrame.parent;
			if (!stack || !_callback) {
				return false;
			}

			const std::function<R(S, Args...)> callback{ _callback };
			const auto invoke = [&]() {
				return RE::BSScript::detail::DispatchHelper<false, S, Args...>(
					a_self,
					a_vm,
					a_stackID,
					a_stackFrame,
					*stack,
					callback,
					std::index_sequence_for<Args...>{});
			};

			if constexpr (!std::same_as<R, void>) {
				RE::BSScript::PackVariable(a_retVal, invoke());
			} else {
				invoke();
			}
			return true;
		}

	private:
		// Legacy F4SE NativeFunction stored its raw callback at +0x50. A few older
		// plugins call that implementation detail directly instead of using Papyrus.
		// Keep the legacy ABI callback in that slot and the CommonLib callback separate.
		std::uintptr_t _legacyCallback;
		callback_type _callback;
	};

	template <class R, class S, class... Args, class LegacyCallback>
	bool BindCompatibleNativeMethod(
		RE::BSScript::IVirtualMachine* a_vm,
		std::string_view a_object,
		std::string_view a_function,
		R (*a_callback)(S, Args...),
		LegacyCallback a_legacyCallback,
		std::optional<bool> a_taskletCallable = std::nullopt)
	{
		using native_type = CompatibleNativeFunction<R, S, Args...>;
		static_assert(sizeof(native_type) == 0x60);

		const auto legacyCallback = reinterpret_cast<std::uintptr_t>(a_legacyCallback);
		const auto success = a_vm->BindNativeMethod(new native_type(a_object, a_function, a_callback, legacyCallback));
		if (!success) {
			_WARNING("Failed to register Papyrus function %.*s::%.*s.",
				static_cast<int>(a_object.size()), a_object.data(),
				static_cast<int>(a_function.size()), a_function.data());
			return false;
		}
		if (a_taskletCallable) {
			a_vm->SetCallableFromTasklets(a_object.data(), a_function.data(), *a_taskletCallable);
		}
		return true;
	}

	using LegacyStringEntry = RE::BSStringPool::Entry;

	class LegacyStringArgument
	{
	public:
		explicit LegacyStringArgument(LegacyStringEntry* a_entry) noexcept :
			_entry(a_entry)
		{}

		LegacyStringArgument(const LegacyStringArgument&) = delete;
		LegacyStringArgument& operator=(const LegacyStringArgument&) = delete;

		~LegacyStringArgument()
		{
			if (_entry) {
				LegacyStringEntry::release(_entry);
			}
		}

		[[nodiscard]] const char* c_str() const noexcept
		{
			const auto* value = _entry ? _entry->data<char>() : nullptr;
			return value ? value : "";
		}

	private:
		LegacyStringEntry* _entry;
	};

	bool LegacyIsInstalled(void*) { return true; }
	UInt32 LegacyGetVersionCode(void*) { return PLUGIN_VERSION; }
	void LegacyRefreshMenu(void*) { ScaleformMCM::RefreshMenu(); }

	SInt32 LegacyGetModSettingInt(void*, LegacyStringEntry* a_modName, LegacyStringEntry* a_setting)
	{
		LegacyStringArgument modName{ a_modName };
		LegacyStringArgument setting{ a_setting };
		return SettingStore::GetInstance().GetModSettingInt(modName.c_str(), setting.c_str());
	}

	bool LegacyGetModSettingBool(void*, LegacyStringEntry* a_modName, LegacyStringEntry* a_setting)
	{
		LegacyStringArgument modName{ a_modName };
		LegacyStringArgument setting{ a_setting };
		return SettingStore::GetInstance().GetModSettingBool(modName.c_str(), setting.c_str());
	}

	float LegacyGetModSettingFloat(void*, LegacyStringEntry* a_modName, LegacyStringEntry* a_setting)
	{
		LegacyStringArgument modName{ a_modName };
		LegacyStringArgument setting{ a_setting };
		return SettingStore::GetInstance().GetModSettingFloat(modName.c_str(), setting.c_str());
	}

	LegacyStringEntry** LegacyGetModSettingString(
		LegacyStringEntry** a_result,
		void*,
		LegacyStringEntry* a_modName,
		LegacyStringEntry* a_setting)
	{
		LegacyStringArgument modName{ a_modName };
		LegacyStringArgument setting{ a_setting };
		if (a_result) {
			const auto* value = SettingStore::GetInstance().GetModSettingString(modName.c_str(), setting.c_str());
			RE::GetEntry<char>(*a_result, value ? value : "", false);
		}
		return a_result;
	}

	void LegacySetModSettingInt(void*, LegacyStringEntry* a_modName, LegacyStringEntry* a_setting, SInt32 a_value)
	{
		LegacyStringArgument modName{ a_modName };
		LegacyStringArgument setting{ a_setting };
		SettingStore::GetInstance().SetModSettingInt(modName.c_str(), setting.c_str(), a_value);
	}

	void LegacySetModSettingBool(void*, LegacyStringEntry* a_modName, LegacyStringEntry* a_setting, bool a_value)
	{
		LegacyStringArgument modName{ a_modName };
		LegacyStringArgument setting{ a_setting };
		SettingStore::GetInstance().SetModSettingBool(modName.c_str(), setting.c_str(), a_value);
	}

	void LegacySetModSettingFloat(void*, LegacyStringEntry* a_modName, LegacyStringEntry* a_setting, float a_value)
	{
		LegacyStringArgument modName{ a_modName };
		LegacyStringArgument setting{ a_setting };
		SettingStore::GetInstance().SetModSettingFloat(modName.c_str(), setting.c_str(), a_value);
	}

	void LegacySetModSettingString(
		void*,
		LegacyStringEntry* a_modName,
		LegacyStringEntry* a_setting,
		LegacyStringEntry* a_value)
	{
		LegacyStringArgument modName{ a_modName };
		LegacyStringArgument setting{ a_setting };
		LegacyStringArgument value{ a_value };
		SettingStore::GetInstance().SetModSettingString(modName.c_str(), setting.c_str(), value.c_str());
	}
}

namespace PapyrusMCM
{
	bool IsInstalled(std::monostate) { return true; }
	UInt32 GetVersionCode(std::monostate) { return PLUGIN_VERSION; }
	void RefreshMenu(std::monostate) { ScaleformMCM::RefreshMenu(); }

	SInt32 GetModSettingInt(std::monostate, BSFixedString a_modName, BSFixedString a_setting)
	{
		return SettingStore::GetInstance().GetModSettingInt(a_modName.c_str(), a_setting.c_str());
	}

	bool GetModSettingBool(std::monostate, BSFixedString a_modName, BSFixedString a_setting)
	{
		return SettingStore::GetInstance().GetModSettingBool(a_modName.c_str(), a_setting.c_str());
	}

	float GetModSettingFloat(std::monostate, BSFixedString a_modName, BSFixedString a_setting)
	{
		return SettingStore::GetInstance().GetModSettingFloat(a_modName.c_str(), a_setting.c_str());
	}

	BSFixedString GetModSettingString(std::monostate, BSFixedString a_modName, BSFixedString a_setting)
	{
		const auto* value = SettingStore::GetInstance().GetModSettingString(a_modName.c_str(), a_setting.c_str());
		return BSFixedString(value ? value : "");
	}

	void SetModSettingInt(std::monostate, BSFixedString a_modName, BSFixedString a_setting, SInt32 a_value)
	{
		SettingStore::GetInstance().SetModSettingInt(a_modName.c_str(), a_setting.c_str(), a_value);
	}

	void SetModSettingBool(std::monostate, BSFixedString a_modName, BSFixedString a_setting, bool a_value)
	{
		SettingStore::GetInstance().SetModSettingBool(a_modName.c_str(), a_setting.c_str(), a_value);
	}

	void SetModSettingFloat(std::monostate, BSFixedString a_modName, BSFixedString a_setting, float a_value)
	{
		SettingStore::GetInstance().SetModSettingFloat(a_modName.c_str(), a_setting.c_str(), a_value);
	}

	void SetModSettingString(std::monostate, BSFixedString a_modName, BSFixedString a_setting, BSFixedString a_value)
	{
		SettingStore::GetInstance().SetModSettingString(a_modName.c_str(), a_setting.c_str(), a_value.c_str());
	}

	bool F4SEAPI RegisterFuncs(RE::BSScript::IVirtualMachine* a_vm)
	{
		bool success = true;
		success &= BindCompatibleNativeMethod(a_vm, "MCM", "IsInstalled", IsInstalled, LegacyIsInstalled, true);
		success &= BindCompatibleNativeMethod(a_vm, "MCM", "GetVersionCode", GetVersionCode, LegacyGetVersionCode, true);
		success &= BindCompatibleNativeMethod(a_vm, "MCM", "RefreshMenu", RefreshMenu, LegacyRefreshMenu);
		success &= BindCompatibleNativeMethod(a_vm, "MCM", "GetModSettingInt", GetModSettingInt, LegacyGetModSettingInt);
		success &= BindCompatibleNativeMethod(a_vm, "MCM", "GetModSettingBool", GetModSettingBool, LegacyGetModSettingBool);
		success &= BindCompatibleNativeMethod(a_vm, "MCM", "GetModSettingFloat", GetModSettingFloat, LegacyGetModSettingFloat);
		success &= BindCompatibleNativeMethod(a_vm, "MCM", "GetModSettingString", GetModSettingString, LegacyGetModSettingString);
		success &= BindCompatibleNativeMethod(a_vm, "MCM", "SetModSettingInt", SetModSettingInt, LegacySetModSettingInt);
		success &= BindCompatibleNativeMethod(a_vm, "MCM", "SetModSettingBool", SetModSettingBool, LegacySetModSettingBool);
		success &= BindCompatibleNativeMethod(a_vm, "MCM", "SetModSettingFloat", SetModSettingFloat, LegacySetModSettingFloat);
		success &= BindCompatibleNativeMethod(a_vm, "MCM", "SetModSettingString", SetModSettingString, LegacySetModSettingString);
		_MESSAGE("Registered Papyrus native functions.");
		return success;
	}
}
