#pragma once

class MCMInput : public RE::BSInputEventUser
{
public:
	static MCMInput& GetInstance()
	{
		static MCMInput instance;
		return instance;
	}

	MCMInput(MCMInput const&) = delete;
	void operator=(MCMInput const&) = delete;

	void RegisterForInput(bool a_register);
	bool ShouldHandleEvent(const RE::InputEvent*) override { return inputEventHandlingEnabled; }
	void HandleEvent(const RE::ButtonEvent* a_inputEvent) override;

private:
	MCMInput() { inputEventHandlingEnabled = true; }

	void HandleKeybindDown(UInt32 a_keyCode, UInt32 a_modifiers);
	void HandleKeybindUp(UInt32 a_keyCode, float a_heldDownSecs);

	UInt32 pendingShiftKeyCode{ 0 };
	UInt32 pendingAltKeyCode{ 0 };
	bool shiftUsedAsModifier{ false };
	bool altUsedAsModifier{ false };
};
