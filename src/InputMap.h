#pragma once

namespace InputMap
{
	enum
	{
		kMacro_KeyboardOffset = 0,
		kMacro_NumKeyboardKeys = 256,
		kMacro_MouseButtonOffset = kMacro_NumKeyboardKeys,
		kMacro_NumMouseButtons = 8,
		kMacro_MouseWheelOffset = kMacro_MouseButtonOffset + kMacro_NumMouseButtons,
		kMacro_MouseWheelDirections = 2,
		kMacro_GamepadOffset = kMacro_MouseWheelOffset + kMacro_MouseWheelDirections,
		kMacro_NumGamepadButtons = 16,
		kMaxMacros = kMacro_GamepadOffset + kMacro_NumGamepadButtons
	};

	enum
	{
		kGamepadButtonOffset_DPAD_UP = kMacro_GamepadOffset,
		kGamepadButtonOffset_DPAD_DOWN,
		kGamepadButtonOffset_DPAD_LEFT,
		kGamepadButtonOffset_DPAD_RIGHT,
		kGamepadButtonOffset_START,
		kGamepadButtonOffset_BACK,
		kGamepadButtonOffset_LEFT_THUMB,
		kGamepadButtonOffset_RIGHT_THUMB,
		kGamepadButtonOffset_LEFT_SHOULDER,
		kGamepadButtonOffset_RIGHT_SHOULDER,
		kGamepadButtonOffset_A,
		kGamepadButtonOffset_B,
		kGamepadButtonOffset_X,
		kGamepadButtonOffset_Y,
		kGamepadButtonOffset_LT,
		kGamepadButtonOffset_RT
	};

	UInt32 GamepadMaskToKeycode(UInt32 a_keyMask);
	UInt32 GamepadKeycodeToMask(UInt32 a_keyCode);
}
