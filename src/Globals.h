#pragma once

class InputManager
{
public:
	enum
	{
		kContext_Gameplay = 0
	};

	BSFixedString GetMappedControl(UInt32 a_key, UInt32 a_device, UInt32 a_context) const;
};

struct InputEvent
{
	enum
	{
		kDeviceType_Keyboard = 0,
		kDeviceType_Mouse = 1,
		kDeviceType_Gamepad = 2
	};
};

struct GameVM
{
	RE::BSScript::IVirtualMachine* m_virtualMachine;
};

namespace G
{
	void Init();
	RE::BSScaleformManager* ScaleformManager();
	RE::MenuControls* MenuControls();
	RE::UI* UI();
	InputManager* InputManagerInstance();
	GameVM* GameVMInstance();
	RE::TESDataHandler* DataHandler();
}
