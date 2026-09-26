#include "Globals.h"

namespace
{
	InputManager inputManager;
	GameVM gameVM{};
}

void G::Init()
{
	auto* vm = RE::GameVM::GetSingleton();
	gameVM.m_virtualMachine = vm ? vm->GetVM().get() : nullptr;
}

RE::BSScaleformManager* G::ScaleformManager() { return RE::BSScaleformManager::GetSingleton(); }
RE::MenuControls* G::MenuControls() { return RE::MenuControls::GetSingleton(); }
RE::UI* G::UI() { return RE::UI::GetSingleton(); }
InputManager* G::InputManagerInstance() { return std::addressof(inputManager); }
GameVM* G::GameVMInstance() { return std::addressof(gameVM); }
RE::TESDataHandler* G::DataHandler() { return RE::TESDataHandler::GetSingleton(); }

BSFixedString InputManager::GetMappedControl(UInt32 a_key, UInt32 a_device, UInt32 a_context) const
{
	auto* controlMap = RE::ControlMap::GetSingleton();
	if (!controlMap || a_context >= static_cast<UInt32>(RE::UserEvents::INPUT_CONTEXT_ID::kTotal) ||
		a_device >= static_cast<UInt32>(RE::INPUT_DEVICE::kSupported)) {
		return "";
	}

	auto* context = controlMap->controlMaps[a_context];
	if (!context) {
		return "";
	}

	for (const auto& mapping : context->deviceMappings[a_device]) {
		if (static_cast<UInt32>(mapping.inputKey) == a_key) {
			return mapping.eventID;
		}
	}
	return "";
}
