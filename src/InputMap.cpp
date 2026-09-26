#include "InputMap.h"

namespace
{
	constexpr UInt32 kDPadUp = 0x0001;
	constexpr UInt32 kDPadDown = 0x0002;
	constexpr UInt32 kDPadLeft = 0x0004;
	constexpr UInt32 kDPadRight = 0x0008;
	constexpr UInt32 kStart = 0x0010;
	constexpr UInt32 kBack = 0x0020;
	constexpr UInt32 kLeftThumb = 0x0040;
	constexpr UInt32 kRightThumb = 0x0080;
	constexpr UInt32 kLeftShoulder = 0x0100;
	constexpr UInt32 kRightShoulder = 0x0200;
	constexpr UInt32 kA = 0x1000;
	constexpr UInt32 kB = 0x2000;
	constexpr UInt32 kX = 0x4000;
	constexpr UInt32 kY = 0x8000;
}

UInt32 InputMap::GamepadMaskToKeycode(UInt32 a_keyMask)
{
	switch (a_keyMask) {
	case kDPadUp: return kGamepadButtonOffset_DPAD_UP;
	case kDPadDown: return kGamepadButtonOffset_DPAD_DOWN;
	case kDPadLeft: return kGamepadButtonOffset_DPAD_LEFT;
	case kDPadRight: return kGamepadButtonOffset_DPAD_RIGHT;
	case kStart: return kGamepadButtonOffset_START;
	case kBack: return kGamepadButtonOffset_BACK;
	case kLeftThumb: return kGamepadButtonOffset_LEFT_THUMB;
	case kRightThumb: return kGamepadButtonOffset_RIGHT_THUMB;
	case kLeftShoulder: return kGamepadButtonOffset_LEFT_SHOULDER;
	case kRightShoulder: return kGamepadButtonOffset_RIGHT_SHOULDER;
	case kA: return kGamepadButtonOffset_A;
	case kB: return kGamepadButtonOffset_B;
	case kX: return kGamepadButtonOffset_X;
	case kY: return kGamepadButtonOffset_Y;
	case 0x9: return kGamepadButtonOffset_LT;
	case 0xA: return kGamepadButtonOffset_RT;
	default: return kMaxMacros;
	}
}

UInt32 InputMap::GamepadKeycodeToMask(UInt32 a_keyCode)
{
	switch (a_keyCode) {
	case kGamepadButtonOffset_DPAD_UP: return kDPadUp;
	case kGamepadButtonOffset_DPAD_DOWN: return kDPadDown;
	case kGamepadButtonOffset_DPAD_LEFT: return kDPadLeft;
	case kGamepadButtonOffset_DPAD_RIGHT: return kDPadRight;
	case kGamepadButtonOffset_START: return kStart;
	case kGamepadButtonOffset_BACK: return kBack;
	case kGamepadButtonOffset_LEFT_THUMB: return kLeftThumb;
	case kGamepadButtonOffset_RIGHT_THUMB: return kRightThumb;
	case kGamepadButtonOffset_LEFT_SHOULDER: return kLeftShoulder;
	case kGamepadButtonOffset_RIGHT_SHOULDER: return kRightShoulder;
	case kGamepadButtonOffset_A: return kA;
	case kGamepadButtonOffset_B: return kB;
	case kGamepadButtonOffset_X: return kX;
	case kGamepadButtonOffset_Y: return kY;
	case kGamepadButtonOffset_LT: return 0x9;
	case kGamepadButtonOffset_RT: return 0xA;
	default: return 0xFF;
	}
}
