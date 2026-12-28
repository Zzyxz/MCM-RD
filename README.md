# MCM RD

The F4SE plugin of the Fallout 4 [Mod Configuration Menu](https://www.nexusmods.com/fallout4/mods/21497), ported to
[CommonLibF4RD](https://github.com/Zzyxz/CommonLibF4RD). One DLL runs on OG (1.10.163), NG (1.10.984) and AE (1.11.x).

The [original source](https://github.com/reg2k/f4mcm) was written by registrator2000. The port is released with
permission from Neanka.

## Requirements

- [Mod Configuration Menu](https://www.nexusmods.com/fallout4/mods/21497)
- F4SE
- Runtime Database

## Value providers

Since 1.4.0 an F4SE plugin can supply the values of its own MCM page. MCM asks the plugin when it needs a value and
hands over whatever the player changes. The plugin decides where the value is stored. MCM neither reads nor writes an
INI file for that mod. Mods that do not register a provider work the same as before.

### Registering

Copy [`src/ValueProvider.h`](src/ValueProvider.h) into your plugin and register once in the `kPostLoad` message. All
F4SE plugins are loaded by then.

```cpp
#include "ValueProvider.h"

bool GetValue(const char* a_id, double* a_value);
bool SetValue(const char* a_id, double a_value);
bool IsChanged(const char* a_id);
bool ResetValue(const char* a_id);

void RegisterProvider()
{
	static constexpr MCMValueProvider provider{
		.version = kMCMValueProviderVersion,
		.modName = "MyMod",
		.getValue = GetValue,
		.setValue = SetValue,
		.isChanged = IsChanged,
		.resetValue = ResetValue
	};

	const auto module = GetModuleHandleW(L"mcm.dll");
	const auto registerProvider = module ?
		reinterpret_cast<MCMRegisterValueProvider>(GetProcAddress(module, "MCM_RegisterValueProvider")) :
		nullptr;
	if (!registerProvider || !registerProvider(&provider)) {
		logger::error("MCM RD 1.4.0 or newer was not found.");
	}
}
```

`modName` is the `modName` from your `config.json`. The call returns `false` when the version does not match, one of the
first four callbacks is missing or the mod name is already registered.

### Callbacks

`a_id` is the `id` from `config.json`, for example `fTimeScale:Globals`.

| Callback | Called when | Return value |
|---|---|---|
| `getValue` | MCM needs a number or a switch state | `false` if the id is unknown |
| `setValue` | the player changed the setting | not used yet, return `true` if it was accepted |
| `isChanged` | a row is drawn | `true` puts a `*` in front of the setting |
| `resetValue` | the player presses the reset key (T) on a changed setting | not used yet, return `true` if it was reset |
| `getText` | MCM needs the text of a `ModSettingString` | `false` if there is none |
| `setText` | the player entered a text | not used yet, return `true` if it was accepted |
| `getListItem` | a dropdown is filled, starting at index 0 | `false` after the last entry |

The last three are optional and can stay `nullptr`. Switches arrive as `0.0` and `1.0`, dropdowns as the index of the
entry. Texts are UTF-8 and have to fit into the given buffer with the terminating zero.

MCM shows what the player entered even when your plugin stores something else. Use `refreshPage` if your plugin changes or
rejects values. MCM then asks for them again.

A list can have up to 256 entries. An empty list is shown as one blank entry.

The Papyrus functions `MCM.GetModSetting...` and `MCM.SetModSetting...` go through the same callbacks. They can run on
another thread, so lock your data.

### config.json

Set `"minMcmVersion": 12` at the top level. Older versions then tell the player to update.

Controls use the normal `ModSettingInt`, `ModSettingBool`, `ModSettingFloat` and `ModSettingString` source types.

```json
{
  "text": "Timescale",
  "type": "slider",
  "id": "fTimeScale:Globals",
  "valueOptions": { "min": 0, "max": 100, "step": 1, "sourceType": "ModSettingFloat" }
}
```

A dropdown gets its entries from `getListItem` with `"listFromForm": "<modName>|<id>"` in `valueOptions`.

```json
{
  "text": "Preset",
  "type": "dropdown",
  "id": "iPreset:Presets",
  "refreshPage": true,
  "valueOptions": { "listFromForm": "MyMod|iPreset:Presets", "sourceType": "ModSettingInt" }
}
```

`"refreshPage": true` reads all values of the open page again after the setting was changed. Buttons need
`"refreshMenu": true` instead.

An entry with `"type": "text"` and `ModSettingString` shows its `text` first. The value from `getText` appears after the
first refresh of the page.

The `*`, the reset key and `refreshPage` need the `MCM.swf` that comes with the mod.

## Building

Visual Studio 2022, CMake 3.21 or newer and vcpkg are required.

```
git clone --recursive https://github.com/Zzyxz/CommonLibF4RD.git
git clone https://github.com/Zzyxz/MCM-RD.git
cd MCM-RD
cmake -B build -G "Visual Studio 17 2022" -A x64 -DCOMMONLIBF4RD_ROOT=../CommonLibF4RD/CommonLibF4 -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows-static-md
cmake --build build --config Release
```

The result is `build/Release/mcm.dll`.

## License

All rights to the Mod Configuration Menu belong to
[registrator2000](http://www.nexusmods.com/fallout4/users/17152929/) and
[Neanka](http://www.nexusmods.com/fallout4/users/6719842/).
