#pragma once

namespace Runtime
{
	using Variable = RE::BSScript::Variable;
	using ScriptObject = RE::BSScript::Object;

	RE::BSScript::IVirtualMachine* GetVM();
	RE::BSTSmartPointer<ScriptObject> GetFormObject(TESForm* a_form);
	RE::BSTSmartPointer<ScriptObject> GetScriptObject(TESForm* a_form, const char* a_scriptName = "ScriptObject");

	bool ConvertPapyrusValue(GFxValue* a_dest, const Variable& a_src, GFxMovieRoot* a_root);
	bool ConvertScaleformValue(Variable& a_dest, const GFxValue& a_src, RE::BSScript::IVirtualMachine* a_vm);
	UInt32 GetArraySize(const GFxValue& a_value);
	bool GetElement(const GFxValue& a_value, UInt32 a_index, GFxValue* a_result);

	bool CallMethod(const RE::BSTSmartPointer<ScriptObject>& a_object, const BSFixedString& a_function, const std::vector<Variable>& a_args);
	bool CallGlobal(const BSFixedString& a_script, const BSFixedString& a_function, const std::vector<Variable>& a_args);
	void SendEvent(UInt64 a_handle, const BSFixedString& a_event, const std::vector<Variable>& a_args);
}
