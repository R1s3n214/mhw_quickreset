# QuickReset

English | [简体中文](README.zh-CN.md)

A plugin for Monster Hunter: World (Iceborne), loaded with [Stracker's Loader](https://www.nexusmods.com/monsterhunterworld/mods/1982).
Press `Left Ctrl + F5` during a quest to return to the hub, accept the same quest again and depart, all automatically. Press it again along the way to cancel.

> Status: quests have been restarted successfully in game (with no other plugins installed). Back up your save first, and only use this in single-player, offline.

## Building

Requires Visual Studio 2022 (MSVC x64). `loader.lib` is an MSVC C++ library, so MinGW will not work.

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

## Installation

Put `build/Release/QuickReset.dll` in `nativePC/plugins/` inside the game folder.
Do not use it together with SharpPluginLoader, which overwrites the beginning of the same functions and prevents their patterns from being found.

## Configuration

`QuickReset.ini` is created next to the DLL on first run. Changes take effect the next time you press the hotkey, except for the two hotkey settings, which require restarting the game.

| Key | Default | Description |
| --- | --- | --- |
| `Hotkey` | `LCtrl+F5` | The last key is the trigger. Supports `Ctrl`, `Shift` and `Alt` (prefix with `L`/`R` for a specific side), `F1`–`F24`, letters, digits and more |
| `ControllerHotkey` | empty | Controller button combination, e.g. `L3+R3` |
| `RestartMode` | `0` | `0` goes through the hub; `1`–`3` restart directly, see below |
| `UseAbandon` | `0` | Mode 0 only. `0` returns from the quest, `1` abandons it. After setting it to `1`, you need to abandon a quest manually once first |
| `QuestSettleSeconds` | `3` | How long you must have been in the quest before the hotkey works |
| `HubSettleSeconds` | `3` | How long to wait in the hub before accepting the quest |
| `DepartDelaySeconds` | `2` | How long to wait after accepting the quest before departing |
| `StepTimeoutSeconds` | `120` | Timeout for each step |
| `DirectDelaySeconds` | `0.5` | Delay between calls when restarting directly |

`AbandonArgument` is recorded by the plugin automatically; you do not need to set it.

### Direct restart (experimental)

Accepts the quest again and departs from inside the current quest, skipping the results screen and the hub. It may do nothing, get stuck or crash, so be sure to back up your save before trying it.
The three modes differ in how the current quest is cleaned up before accepting it again:

- `1`: no cleanup
- `2`: calls `CancelQuest` first
- `3`: calls `LeaveQuest` first

## Limitations

- Mode 0 goes through the hub, so there are two loading screens.
- The quest must have been accepted and departed on since the game was last launched.
- Investigations, the Guiding Lands, expeditions, multiplayer and SOS quests have no special handling.
- You cannot restart during the countdown at the end of a quest.

## Code

- `src/dllmain.cc`: DLL entry point; loads the config, finds the game functions, then installs the hooks
- `src/hooks.cc`: hook installation and detours
- `src/mhw_game.cc`: interface to the game; reads its state and calls its functions
- `src/game_functions.cc`: types, patterns and addresses of the game functions
- `src/singletons.cc`: finds the game's singletons in the background
- `src/game_image.cc`: code and data sections of the game executable
- `src/config.cc`: ini configuration
- `src/input.cc`: detects hotkey presses
- `src/common.h`: shared Windows headers, logging and memory reads
- `src/restarter.h`: restart flow
- `src/memory_scan.h`: pattern scanning and singleton lookup by type name
- `src/hotkey.h`: hotkey parsing
