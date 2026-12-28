#pragma once

#include "ValueProvider.h"

namespace ValueProviders
{
	const MCMValueProvider* Find(const std::string& a_modName);
	bool IsChanged(const std::string& a_modName, const std::string& a_settingName);
	std::string GetText(const MCMValueProvider& a_provider, const std::string& a_settingName);
	bool GetList(const std::string& a_identifier, std::vector<std::string>& a_items);
	bool Reset(const std::string& a_modName, const std::string& a_settingName);
}
