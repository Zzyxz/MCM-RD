#include "ValueProviders.h"

#include <array>
#include <shared_mutex>

namespace
{
	struct Provider
	{
		std::string modName;
		MCMValueProvider callbacks;
	};

	std::shared_mutex g_lock;
	std::unordered_map<std::string, std::unique_ptr<Provider>> g_providers;
}

extern "C" DLLEXPORT bool MCM_RegisterValueProvider(const MCMValueProvider* a_provider)
{
	if (!a_provider || a_provider->version != kMCMValueProviderVersion || !a_provider->modName || !a_provider->modName[0] ||
		!a_provider->getValue || !a_provider->setValue || !a_provider->isChanged || !a_provider->resetValue) {
		return false;
	}

	std::string modName(a_provider->modName);
	std::unique_lock lock(g_lock);
	if (g_providers.contains(modName)) {
		return false;
	}
	auto provider = std::make_unique<Provider>(Provider{ modName, *a_provider });
	provider->callbacks.modName = provider->modName.c_str();
	g_providers.emplace(modName, std::move(provider));
	_MESSAGE("%s provides its own setting values.", modName.c_str());
	return true;
}

const MCMValueProvider* ValueProviders::Find(const std::string& a_modName)
{
	std::shared_lock lock(g_lock);
	const auto it = g_providers.find(a_modName);
	return it != g_providers.end() ? &it->second->callbacks : nullptr;
}

bool ValueProviders::IsChanged(const std::string& a_modName, const std::string& a_settingName)
{
	const auto* provider = Find(a_modName);
	return provider && provider->isChanged(a_settingName.c_str());
}

std::string ValueProviders::GetText(const MCMValueProvider& a_provider, const std::string& a_settingName)
{
	std::array<char, 512> buffer{};
	if (!a_provider.getText || !a_provider.getText(a_settingName.c_str(), buffer.data(), static_cast<std::uint32_t>(buffer.size()))) {
		return {};
	}
	buffer.back() = '\0';
	return buffer.data();
}

bool ValueProviders::GetList(const std::string& a_identifier, std::vector<std::string>& a_items)
{
	constexpr std::uint32_t maxItems = 256;
	const auto separator = a_identifier.find('|');
	if (separator == std::string::npos) {
		return false;
	}
	const auto* provider = Find(a_identifier.substr(0, separator));
	if (!provider) {
		return false;
	}
	const auto settingName = a_identifier.substr(separator + 1);
	std::array<char, 512> buffer{};
	for (std::uint32_t i = 0; provider->getListItem && i < maxItems; ++i) {
		if (!provider->getListItem(settingName.c_str(), i, buffer.data(), static_cast<std::uint32_t>(buffer.size()))) {
			break;
		}
		buffer.back() = '\0';
		a_items.emplace_back(buffer.data());
	}
	if (a_items.empty()) {
		a_items.emplace_back(" ");
	}
	return true;
}

bool ValueProviders::Reset(const std::string& a_modName, const std::string& a_settingName)
{
	const auto* provider = Find(a_modName);
	return provider && provider->resetValue(a_settingName.c_str());
}
