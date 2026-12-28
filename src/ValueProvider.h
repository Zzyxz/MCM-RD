#pragma once

#include <cstdint>

inline constexpr std::uint32_t kMCMValueProviderVersion = 1;

struct MCMValueProvider
{
	std::uint32_t version;
	const char* modName;
	bool (*getValue)(const char* a_id, double* a_value);
	bool (*setValue)(const char* a_id, double a_value);
	bool (*isChanged)(const char* a_id);
	bool (*resetValue)(const char* a_id);
	bool (*getText)(const char* a_id, char* a_buffer, std::uint32_t a_size);
	bool (*setText)(const char* a_id, const char* a_text);
	bool (*getListItem)(const char* a_id, std::uint32_t a_index, char* a_buffer, std::uint32_t a_size);
};

using MCMRegisterValueProvider = bool (*)(const MCMValueProvider* a_provider);
