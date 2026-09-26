#pragma once

#include <unordered_map>

class Setting
{
public:
	virtual ~Setting();

	enum
	{
		kType_Unknown = 0,
		kType_Integer,
		kType_Float,
		kType_String,
		kType_Bool,
		kType_ID6,
		kType_ID
	};

	union Data
	{
		UInt32 u32;
		SInt32 s32;
		float f32;
		UInt8 u8;
		char* s;
	};

	Data data{};
	char* name{ nullptr };

	UInt32 GetType() const
	{
		if (!name || !name[0]) return kType_Unknown;
		switch (name[0]) {
		case 'b': return kType_Bool;
		case 'i': return kType_Integer;
		case 'f': return kType_Float;
		case 'S':
		case 's': return kType_String;
		case 'r': return kType_ID6;
		case 'a': return kType_ID;
		default: return kType_Unknown;
		}
	}
};

//struct ModSetting {
//	char* settingName;
//	union {
//		float floatValue;
//		bool boolValue;
//		SInt32 intValue;
//		char* strValue;
//	};
//};

// Singleton
class SettingStore
{
public:
	static SettingStore& GetInstance() {
		static SettingStore instance;
		return instance;
	}
	void ReadSettings();

	SInt32 GetModSettingInt(std::string modName, std::string settingName);
	void SetModSettingInt(std::string modName, std::string settingName, SInt32 newValue);
	
	bool GetModSettingBool(std::string modName, std::string settingName);
	void SetModSettingBool(std::string modName, std::string settingName, bool newValue);

	float GetModSettingFloat(std::string modName, std::string settingName);
	void SetModSettingFloat(std::string modName, std::string settingName, float newValue);

	char* GetModSettingString(std::string modName, std::string settingName);
	void SetModSettingString(std::string modName, std::string settingName, const char* newValue);

private:
	SettingStore();
	std::unordered_map<std::string, Setting*> m_settingStore;

	bool ReadINI(std::string modName, std::string iniLocation);
	void LoadDefaults();
	void LoadUserSettings();

	Setting* GetModSetting(std::string modName, std::string settingName);
	void RegisterModSetting(std::string modName, std::string settingName, std::string settingValue);
	void CommitModSetting(std::string modName, Setting* modSetting);

public:
	// Get rid of unwanted constructors
	SettingStore(SettingStore const&)	= delete;
	void operator=(SettingStore const&) = delete;
};
