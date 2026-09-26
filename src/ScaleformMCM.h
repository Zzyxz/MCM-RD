#pragma once

struct KeybindInfo;

namespace ScaleformMCM
{
	bool F4SEAPI RegisterScaleform(GFxMovieView* a_view, GFxValue* a_f4seRoot);
	void RegisterFuncs(GFxValue* a_codeObj, GFxMovieRoot* a_movieRoot);
	void RegisterForInput(bool a_register);
	void ProcessKeyEvent(UInt32 a_keyCode, bool a_isDown);
	void ProcessUserEvent(const char* a_controlName, bool a_isDown, int a_deviceType);
	void SetKeybindInfo(KeybindInfo a_info, GFxMovieRoot* a_movieRoot, GFxValue* a_value);
	void RefreshMenu();
}
