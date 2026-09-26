#pragma once

namespace MCMTranslator
{
	void LoadTranslations(RE::BSScaleformTranslator* a_translator);
	bool ParseTranslation(RE::BSScaleformTranslator* a_translator, std::string a_modName, std::string a_langCode);
}
