#include "Config.h"
#include "Globals.h"
#include "MCMInput.h"
#include "MCMSerialization.h"
#include "MCMTranslator.h"
#include "PapyrusMCM.h"
#include "ScaleformMCM.h"
#include "SettingStore.h"

namespace
{
	[[nodiscard]] constexpr UInt32 PackVersion(UInt32 a_major, UInt32 a_minor, UInt32 a_patch) noexcept
	{
		return ((a_major & 0xFF) << 24) | ((a_minor & 0xFF) << 16) | ((a_patch & 0xFFF) << 4);
	}

	[[nodiscard]] constexpr F4SE::PluginVersionData MakePluginVersionData() noexcept
	{
		F4SE::PluginVersionData data{};
		data.pluginVersion = PackVersion(1, 3, 0);
		constexpr std::string_view name = PLUGIN_NAME_SHORT;
		constexpr std::string_view author = "The F4MCM Authors";
		for (std::size_t i = 0; i < name.size(); ++i) data.name[i] = name[i];
		for (std::size_t i = 0; i < author.size(); ++i) data.author[i] = author[i];
		data.addressIndependence = F4SE::PluginVersionData::kAddressIndependence_Signatures;
		data.structureIndependence =
			F4SE::PluginVersionData::kStructureIndependence_1_10_980Layout |
			F4SE::PluginVersionData::kStructureIndependence_1_11_137Layout;
		return data;
	}

	bool InitializeLogger()
	{
		try {
			auto path = F4SE::log::log_directory();
			if (!path) {
				return false;
			}
			*path /= "MCM.log";
			auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
			auto log = std::make_shared<spdlog::logger>("global log", std::move(sink));
			log->set_level(spdlog::level::info);
			log->flush_on(spdlog::level::info);
			spdlog::set_default_logger(std::move(log));
			spdlog::set_pattern("[%H:%M:%S.%e] [%^%l%$] %v");
			return true;
		} catch (const spdlog::spdlog_ex&) {
			return false;
		}
	}

	void F4SEAPI OnF4SEMessage(F4SE::MessagingInterface::Message* a_message)
	{
		if (!a_message || a_message->type != F4SE::MessagingInterface::kGameLoaded) {
			return;
		}

		MCMInput::GetInstance().RegisterForInput(true);

		auto* manager = G::ScaleformManager();
		auto* translator = manager && manager->loader ?
			static_cast<RE::BSScaleformTranslator*>(
				manager->loader->GetStateAddRef(RE::Scaleform::GFx::State::StateType::kTranslator)) :
			nullptr;
		if (translator) {
			MCMTranslator::LoadTranslations(translator);
			translator->Release();
		}
	}
}

extern "C" DLLEXPORT constinit F4SE::PluginVersionData F4SEPlugin_Version = MakePluginVersionData();

extern "C" DLLEXPORT bool F4SEAPI F4SEPlugin_Load(const F4SE::LoadInterface* a_f4se)
{
	if (!InitializeLogger()) {
		return false;
	}

	_MESSAGE("MCM v%s", PLUGIN_VERSION_STRING);
	_MESSAGE("MCM load");

	if (a_f4se->IsEditor()) {
		return false;
	}

	F4SE::Init(a_f4se);
	G::Init();

	auto* scaleform = F4SE::GetScaleformInterface();
	auto* papyrus = F4SE::GetPapyrusInterface();
	auto* messaging = F4SE::GetMessagingInterface();
	auto* serialization = const_cast<F4SE::SerializationInterface*>(F4SE::GetSerializationInterface());
	if (!scaleform || !papyrus || !messaging || !serialization) {
		_MESSAGE("couldn't get required F4SE interface");
		return false;
	}

	scaleform->Register("f4mcm", ScaleformMCM::RegisterScaleform);
	papyrus->Register(PapyrusMCM::RegisterFuncs);
	messaging->RegisterListener(OnF4SEMessage);

	serialization->SetUniqueID('MCM');
	serialization->SetRevertCallback(MCMSerialization::RevertCallback);
	serialization->SetLoadCallback(MCMSerialization::LoadCallback);
	serialization->SetSaveCallback(MCMSerialization::SaveCallback);

	if (GetFileAttributes("Data\\MCM") == INVALID_FILE_ATTRIBUTES) {
		CreateDirectory("Data\\MCM", nullptr);
	}

	SettingStore::GetInstance().ReadSettings();
	return true;
}
