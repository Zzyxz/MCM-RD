#include "MCMTranslator.h"

#include <ShlObj.h>

namespace
{
	RE::Setting* GetINISetting(const char* a_name)
	{
		auto* collection = RE::INISettingCollection::GetSingleton();
		auto* setting = collection ? collection->GetSetting(a_name) : nullptr;
		if (!setting) {
			auto* preferences = RE::INIPrefSettingCollection::GetSingleton();
			setting = preferences ? preferences->GetSetting(a_name) : nullptr;
		}
		return setting;
	}

	std::string GetLanguageFromFile(const RE::INISettingCollection* a_collection)
	{
		if (!a_collection || a_collection->settingFile[0] == '\0') {
			return {};
		}

		char language[32]{};
		const auto length = GetPrivateProfileStringA(
			"General", "sLanguage", "", language, static_cast<DWORD>(std::size(language)), a_collection->settingFile);
		return length != 0 ? std::string(language, length) : std::string{};
	}

	std::string GetLanguage()
	{
		if (auto* setting = GetINISetting("sLanguage:General");
			setting && setting->GetType() == RE::Setting::SETTING_TYPE::kString) {
			if (const auto language = setting->GetString(); !language.empty()) {
				return std::string(language);
			}
		}

		if (auto language = GetLanguageFromFile(RE::INISettingCollection::GetSingleton()); !language.empty()) {
			return language;
		}
		if (auto language = GetLanguageFromFile(RE::INIPrefSettingCollection::GetSingleton()); !language.empty()) {
			return language;
		}

		wchar_t documents[MAX_PATH]{};
		if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_MYDOCUMENTS, nullptr, SHGFP_TYPE_CURRENT, documents))) {
			const auto path = std::filesystem::path(documents) / L"My Games" / L"Fallout4" / L"Fallout4.ini";
			wchar_t language[32]{};
			const auto length = GetPrivateProfileStringW(
				L"General", L"sLanguage", L"", language, static_cast<DWORD>(std::size(language)), path.c_str());
			if (length != 0) {
				const auto utf8Length = WideCharToMultiByte(
					CP_UTF8, 0, language, static_cast<int>(length), nullptr, 0, nullptr, nullptr);
				if (utf8Length > 0) {
					std::string result(static_cast<std::size_t>(utf8Length), '\0');
					WideCharToMultiByte(
						CP_UTF8, 0, language, static_cast<int>(length), result.data(), utf8Length, nullptr, nullptr);
					return result;
				}
			}
		}

		return "en";
	}
}

void MCMTranslator::LoadTranslations(RE::BSScaleformTranslator* a_translator)
{
	const auto language = GetLanguage();
	ParseTranslation(a_translator, "mcm", "en");
	if (language != "en") {
		ParseTranslation(a_translator, "mcm", language);
	}
}

bool MCMTranslator::ParseTranslation(RE::BSScaleformTranslator* a_translator, std::string a_modName, std::string a_langCode)
{
	std::string filePath = "Interface\\Translations\\" + a_modName + "_" + a_langCode + ".txt";
	RE::BSResourceNiBinaryStream fileStream(filePath);
	if (!fileStream.good()) {
		_WARNING("Warning: No translation file available. Locale: %s", a_langCode.c_str());
		return false;
	}

	UInt16 bom = 0;
	if (fileStream.binary_read(std::addressof(bom), sizeof(bom)) == 0) {
		_MESSAGE("Empty translation file.");
		return false;
	}
	if (bom != 0xFEFF) {
		_MESSAGE("BOM Error, file must be encoded in UCS-2 LE.");
		return false;
	}

	std::wstring line;
	while (std::getline(fileStream, line, L'\n')) {
		if (line.size() < 4 || line[0] != L'$') {
			continue;
		}
		if (line.back() == L'\r') {
			line.pop_back();
		}
		const auto delimiter = line.rfind(L'\t');
		if (delimiter == std::wstring::npos || delimiter < 2) {
			continue;
		}

		BSFixedStringW key(line.substr(0, delimiter).c_str());
		BSFixedStringW translation(line.substr(delimiter + 1).c_str());
		auto& translations = a_translator->translator.translationMap;
		auto existing = translations.find(key);
		if (existing != translations.end()) {
			existing->second = translation;
		} else {
			translations.insert({ key, translation });
		}
	}
	return true;
}
