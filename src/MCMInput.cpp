#include "MCMInput.h"
#include "Globals.h"
#include "InputMap.h"
#include "MCMKeybinds.h"
#include "Runtime.h"
#include "Utils.h"

namespace
{
	std::vector<Runtime::Variable> PackArgs(const KeybindParameters& a_parameters)
	{
		std::vector<Runtime::Variable> arguments;
		arguments.reserve(a_parameters.actionParams.size());
		for (const auto& parameter : a_parameters.actionParams) {
			Runtime::Variable value;
			switch (parameter.paramType) {
			case ActionParameters::kType_Int:
				value = static_cast<SInt32>(parameter.iValue);
				break;
			case ActionParameters::kType_Bool:
				value = parameter.bValue;
				break;
			case ActionParameters::kType_Float:
				value = parameter.fValue;
				break;
			case ActionParameters::kType_String:
				value = parameter.sValue;
				break;
			default:
				break;
			}
			arguments.push_back(std::move(value));
		}
		return arguments;
	}
}

void MCMInput::RegisterForInput(bool a_register)
{
	if (!a_register) {
		pendingShiftKeyCode = 0;
		pendingAltKeyCode = 0;
		shiftUsedAsModifier = false;
		altUsedAsModifier = false;
	}

	auto* menuControls = G::MenuControls();
	if (!menuControls) {
		_WARNING("Warning: Menu controls are unavailable; input registration was skipped.");
		return;
	}
	auto& handlers = menuControls->handlers;
	auto* inputHandler = static_cast<RE::BSInputEventUser*>(this);
	auto found = std::find(handlers.begin(), handlers.end(), inputHandler);
	if (found != handlers.end()) {
		if (!a_register) {
			handlers.erase(found, found + 1);
		}
	} else if (a_register) {
		handlers.push_back(inputHandler);
		_MESSAGE("Registered for input events.");
	}
}

void MCMInput::HandleKeybindDown(UInt32 a_keyCode, UInt32 a_modifiers)
{
	Keybind keybind{};
	keybind.keycode = a_keyCode;
	keybind.modifiers = a_modifiers;

	g_keybindManager.Lock();
	if (g_keybindManager.m_data.count(keybind) > 0) {
		const KeybindParameters parameters = g_keybindManager.m_data[keybind];
		g_keybindManager.Release();
		const auto arguments = PackArgs(parameters);
		switch (parameters.type) {
		case KeybindParameters::kType_CallFunction: {
			auto* form = RE::TESForm::GetFormByID(parameters.targetFormID);
			if (form) {
				Runtime::CallMethod(Runtime::GetFormObject(form), parameters.callbackName, arguments);
			} else {
				_WARNING("Warning: Cannot call a function on a None form.");
			}
			break;
		}
		case KeybindParameters::kType_CallGlobalFunction:
			if (std::strlen(parameters.callbackName.c_str()) > 0) {
				Runtime::CallGlobal(parameters.scriptName, parameters.callbackName, arguments);
			}
			break;
		case KeybindParameters::kType_RunConsoleCommand:
			if (std::strlen(parameters.callbackName.c_str()) > 0) {
				MCMUtils::ExecuteCommand(parameters.callbackName.c_str());
			}
			break;
		case KeybindParameters::kType_SendEvent: {
			auto* form = RE::TESForm::GetFormByID(parameters.targetFormID);
			if (form) {
				auto* vm = Runtime::GetVM();
				if (!vm) {
					_WARNING("Warning: Cannot send a keybind event because the Papyrus VM is unavailable.");
					break;
				}
				auto& policy = vm->GetObjectHandlePolicy();
				const auto handle = policy.GetHandleForObject(RE::BSScript::GetVMTypeID<TESForm>(), form);
				Runtime::Variable value;
				value = parameters.keybindID;
				Runtime::SendEvent(handle, "OnControlDown", { value });
			} else {
				_WARNING("Warning: Cannot send an event to a None form.");
			}
			break;
		}
		default:
			_WARNING("Warning: Cannot execute a keybind with unknown action type.");
			break;
		}
	} else {
		g_keybindManager.Release();
	}
}

void MCMInput::HandleKeybindUp(UInt32 a_keyCode, float a_heldDownSecs)
{
	Keybind keybind{};
	keybind.keycode = a_keyCode;
	keybind.modifiers = 0;
	g_keybindManager.Lock();
	if (g_keybindManager.m_data.count(keybind) > 0) {
		const KeybindParameters parameters = g_keybindManager.m_data[keybind];
		g_keybindManager.Release();
		if (parameters.type == KeybindParameters::kType_SendEvent) {
			auto* form = RE::TESForm::GetFormByID(parameters.targetFormID);
			if (form) {
				auto* vm = Runtime::GetVM();
				if (!vm) {
					_WARNING("Warning: Cannot send a keybind event because the Papyrus VM is unavailable.");
					return;
				}
				auto& policy = vm->GetObjectHandlePolicy();
				const auto handle = policy.GetHandleForObject(RE::BSScript::GetVMTypeID<TESForm>(), form);
				Runtime::Variable id;
				Runtime::Variable held;
				id = parameters.keybindID;
				held = a_heldDownSecs;
				Runtime::SendEvent(handle, "OnControlUp", { id, held });
			} else {
				_WARNING("Warning: Cannot send an event to a None form.");
			}
		}
	} else {
		g_keybindManager.Release();
	}
}

void MCMInput::HandleEvent(const RE::ButtonEvent* a_inputEvent)
{
	UInt32 keyCode;
	const UInt32 deviceType = static_cast<UInt32>(a_inputEvent->device.get());
	const UInt32 keyMask = static_cast<UInt32>(a_inputEvent->idCode);

	if (deviceType == InputEvent::kDeviceType_Mouse) {
		if (keyMask < 2 || keyMask > 7) return;
		keyCode = InputMap::kMacro_MouseButtonOffset + keyMask;
	} else if (deviceType == InputEvent::kDeviceType_Gamepad) {
		keyCode = InputMap::GamepadMaskToKeycode(keyMask);
	} else {
		keyCode = keyMask;
	}

	const float timer = a_inputEvent->heldDownSecs;
	const bool isDown = a_inputEvent->value == 1.0f && timer == 0.0f;
	const bool isUp = a_inputEvent->value == 0.0f && timer != 0.0f;

	if (isDown) {
		switch (keyCode) {
		case 160:
		case 161: {
			const bool anotherShiftPending = pendingShiftKeyCode != 0;
			if (pendingAltKeyCode != 0) {
				altUsedAsModifier = true;
			}
			if (auto* ui = G::UI(); ui && ui->GetMenuModeCount() == 0) {
				pendingShiftKeyCode = keyCode;
				shiftUsedAsModifier = anotherShiftPending || pendingAltKeyCode != 0 ||
					(GetAsyncKeyState(VK_CONTROL) & 0x8000) || (GetAsyncKeyState(VK_MENU) & 0x8000);
			} else {
				pendingShiftKeyCode = 0;
				shiftUsedAsModifier = false;
			}
			break;
		}
		case 162:
		case 163:
			if (pendingShiftKeyCode != 0) {
				shiftUsedAsModifier = true;
			}
			if (pendingAltKeyCode != 0) {
				altUsedAsModifier = true;
			}
			break;
		case 164:
		case 165: {
			const bool anotherAltPending = pendingAltKeyCode != 0;
			if (pendingShiftKeyCode != 0) {
				shiftUsedAsModifier = true;
			}
			if (auto* ui = G::UI(); ui && ui->GetMenuModeCount() == 0) {
				pendingAltKeyCode = keyCode;
				altUsedAsModifier = anotherAltPending || pendingShiftKeyCode != 0 ||
					(GetAsyncKeyState(VK_SHIFT) & 0x8000) || (GetAsyncKeyState(VK_CONTROL) & 0x8000);
			} else {
				pendingAltKeyCode = 0;
				altUsedAsModifier = false;
			}
			break;
		}
		default:
			if (pendingShiftKeyCode != 0) {
				shiftUsedAsModifier = true;
			}
			if (pendingAltKeyCode != 0) {
				altUsedAsModifier = true;
			}
			if (auto* ui = G::UI(); ui && ui->GetMenuModeCount() == 0) {
				UInt32 modifiers = 0;
				if (GetAsyncKeyState(VK_SHIFT) & 0x8000) modifiers |= Keybind::kModifier_Shift;
				if (GetAsyncKeyState(VK_CONTROL) & 0x8000) modifiers |= Keybind::kModifier_Control;
				if (GetAsyncKeyState(VK_MENU) & 0x8000) modifiers |= Keybind::kModifier_Alt;
				HandleKeybindDown(keyCode, modifiers);
			}
			break;
		}
	} else if (isUp) {
		switch (keyCode) {
		case 160:
		case 161: {
			const bool triggerStandaloneShift = pendingShiftKeyCode == keyCode && !shiftUsedAsModifier;
			pendingShiftKeyCode = 0;
			shiftUsedAsModifier = false;
			if (triggerStandaloneShift) {
				if (auto* ui = G::UI(); ui && ui->GetMenuModeCount() == 0) {
					HandleKeybindDown(keyCode, 0);
					HandleKeybindUp(keyCode, timer);
				}
			}
			break;
		}
		case 162:
		case 163:
			break;
		case 164:
		case 165: {
			const bool triggerStandaloneAlt = pendingAltKeyCode == keyCode && !altUsedAsModifier;
			pendingAltKeyCode = 0;
			altUsedAsModifier = false;
			if (triggerStandaloneAlt) {
				if (auto* ui = G::UI(); ui && ui->GetMenuModeCount() == 0) {
					HandleKeybindDown(keyCode, 0);
					HandleKeybindUp(keyCode, timer);
				}
			}
			break;
		}
		default:
			if (auto* ui = G::UI(); ui && ui->GetMenuModeCount() == 0) {
				HandleKeybindUp(keyCode, timer);
			}
			break;
		}
	}
}
