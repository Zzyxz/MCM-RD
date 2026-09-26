#pragma once

#include "Globals.h"
#include "Runtime.h"

namespace MCMUtils
{
	TESForm* GetFormFromIdentifier(const std::string& a_identifier);
	std::string GetIdentifierFromForm(const TESForm& a_form);
	std::string GetIdentifierFromFormID(UInt32 a_formID);
	void ExecuteCommand(const char* a_command);
	void DisableProcessUserEvent(bool a_disable);
	bool GetPropertyValue(const char* a_formIdentifier, const char* a_scriptName, const char* a_propertyName, Runtime::Variable* a_valueOut);
	bool SetPropertyValue(const char* a_formIdentifier, const char* a_scriptName, const char* a_propertyName, Runtime::Variable* a_valueIn);
	BSFixedString GetDescription(TESForm* a_form);

	class VMScript
	{
	public:
		VMScript(TESForm* a_form, const char* a_scriptName = "ScriptObject") :
			m_identifier(Runtime::GetScriptObject(a_form, a_scriptName))
		{}

		RE::BSTSmartPointer<Runtime::ScriptObject> m_identifier;
	};
}
