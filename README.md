# Blackjack Fast Forward

A Red Dead Redemption 2 Story Mode mod that cuts the waiting at blackjack tables. It speeds up the dealer's animations and NPC players' betting countdowns while you wait, then returns to normal speed when it's your turn.

It's built mainly for grinding **Gambler Challenge 8** (win three hands of blackjack after hitting three or more times). That challenge takes a lot of hands, and most of each hand is spent watching the dealer.

- **Version:** 0.4.0
- **Game:** Red Dead Redemption 2 for PC, Story Mode, game version **1.0.1491.50**
- **Requires:** [ScriptHookRDR2 V2](https://www.nexusmods.com/reddeadredemption2/mods/1472) and an ASI loader
- **Tested on:** Steam, game version 1.0.1491.50, with ScriptHookRDR2 V2 and an ASI loader

## What it does

- Speeds up the dealer's animations (dealing, revealing cards, paying out) while you wait.
- After you place your bet, shortens the countdown NPC players use before they bet or decide on insurance.
- Cuts the dealer's lines short while you're skipping.
- Switches back to normal speed whenever you have to make a choice: placing a bet, insurance, or hit or stand.

## What it doesn't do

- It doesn't change your cards, your bets, the odds, or payouts. It only changes how long you wait.
- It never speeds up your own decisions.
- It doesn't run in Red Dead Online. If it detects an online session, it turns itself off until you restart the game.

## Requirements

1. **Red Dead Redemption 2 on PC, version 1.0.1491.50.** To check, right-click `RDR2.exe` in your game folder, choose **Properties** > **Details**, and look at **File version**. On any other version, the mod turns itself off and writes a note in its log.
2. **[ScriptHookRDR2 V2](https://www.nexusmods.com/reddeadredemption2/mods/1472).** The original ScriptHookRDR2 (V1) won't work, because the mod needs a feature only V2 has.
3. **An ASI loader** (`dinput8.dll`). Use the **Mod loader** file from the ScriptHookRDR2 V2 page, or the 64-bit [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).

## Install

1. Open your game folder, the one that contains `RDR2.exe`. On Steam, right-click the game in your library and choose **Manage** > **Browse local files**.
2. If you don't have them yet, copy `ScriptHookRDR2.dll` (V2) and `dinput8.dll` (the ASI loader) into the game folder.
3. Download `BlackjackFastForward-v0.4.0-install.zip` from the [Releases page](https://github.com/mikematt33/rdr2-blackjack-fast-forward/releases).
4. Copy `BlackjackFastForward.asi` and `BlackjackFastForward.ini` from the ZIP into the game folder. Keep the `.ini` in the same folder as the `.asi`.
5. Start Story Mode and sit down at a blackjack table. A small **F10 Blackjack** hint appears in the top-left corner of the screen.

The `.ini` file is optional. Without it, the mod uses the default settings listed under [Settings](#settings).

## How to use it

### Quick start for Gambler 8

1. Sit down at a blackjack table.
2. Press **F9** to turn on Auto-skip. You'll see **Auto-skip enabled**.
3. Play as usual. Place your bet and make your hit or stand choices yourself. Everything between your choices plays at skip speed.

Auto-skip stays on until you turn it off or quit the game, even if you leave the table and sit down again.

### Controls

These keys only work while you're seated at a blackjack table in Story Mode, the pause menu is closed, and the game window is in focus.

| Key (default) | What it does |
| --- | --- |
| **F9** | Turn **Auto-skip** on or off. Auto-skip fast-forwards every wait automatically. |
| **Tab** | **Skip** once: fast-forward until your next choice. Press it again to cancel. Works only while you're waiting and Auto-skip is off. |
| **F8** | Turn **Speed boost** on or off. Speed boost is a gentler speed-up that doesn't cut the dealer's lines. |
| **F10** | Open or close the **Blackjack** menu. |

Holding **Alt** or **Ctrl** stops **Tab** from triggering a skip, so Alt+Tab won't start one.

You can change all four keys in the [settings file](#settings).

### Skip, Auto-skip, and Speed boost

| Option | Speed | When it runs | Cuts dealer's lines |
| --- | --- | --- | --- |
| Skip (Tab) | `SkipSpeed`, 8x by default | From when you press Tab until your next choice, up to 30 seconds | Yes |
| Auto-skip (F9) | `SkipSpeed`, 8x by default | Every time you're waiting | Yes |
| Speed boost (F8) | Playback speed, 2x by default | Every time you're waiting, unless Skip or Auto-skip is running | No |

All three only speed up waiting. When a prompt opens for you, the game runs at normal speed.

### The Blackjack menu

Press **F10** to open the menu in the top-left corner.

| Row | Values |
| --- | --- |
| Auto-skip | On or Off |
| Speed boost | On or Off |
| Playback speed | 1.0x to 4.0x, in steps of 0.5 |

| Key | What it does |
| --- | --- |
| **Up** / **Down** | Choose a row. |
| **Left** / **Right** | Change the value. Left turns an option off or lowers the speed. Right turns it on or raises it. |
| **[** / **]** | Lower or raise the Playback speed from any row. |

While the menu is open during betting, the arrow keys don't change your bet. The menu closes by itself when you leave the table.

### On-screen messages

| Message | Meaning |
| --- | --- |
| **F10 Blackjack** | You're at a table and the mod is active. |
| **Tab Skip** / **Tab Cancel** | You can skip now, or cancel the skip that's running. |
| **Auto-skip on** | Auto-skip is running, so the Tab hint is hidden. |
| **Fast-forward 8.0x** | A skip is running. The number is the speed the game accepted. |
| **Your turn** | The skip ended because it's your turn to choose. |
| **Next bet** | The skip ended at the next betting round. |
| **Fast-forward stopped** | The skip ended before your turn: you cancelled it, turned off Auto-skip, or it hit the 30-second limit. |
| **Auto-skip enabled** / **Auto-skip disabled** | Confirms the change you just made. |

### Good to know

- Speed boost and Auto-skip start off every time you launch the game. Menu changes last until you quit and aren't saved to the `.ini` file.
- To change the Playback speed the game starts with, set `Speed` in the `.ini` file.
- Opening the pause menu or switching to another window (Alt+Tab) returns the game to normal speed until you come back.
- Shortened NPC countdowns never drop below 0.2 seconds. If you turn the speed-up off while a countdown is running, the mod puts the original countdown back.

## Settings

Settings live in `BlackjackFastForward.ini`, next to the `.asi` file. The mod reads them when the game starts, so restart the game after you change them.

```ini
[General]
Enabled=1
Speed=2.0
SkipSpeed=8.0
SpeedKey=119
AutoSkipKey=120
MenuKey=121
SkipKey=9
```

| Setting | Default | Allowed values | What it does |
| --- | --- | --- | --- |
| `Enabled` | `1` | `0` or `1` | `0` turns the mod off. |
| `Speed` | `2.0` | `1.0` to `4.0` | Starting Playback speed for Speed boost, rounded to the nearest 0.5. |
| `SkipSpeed` | `8.0` | `4.0` to `10.0` | Speed for Skip and Auto-skip. |
| `SpeedKey` | `119` (F8) | `1` to `254` | Key that turns Speed boost on or off. |
| `AutoSkipKey` | `120` (F9) | `1` to `254` | Key that turns Auto-skip on or off. |
| `MenuKey` | `121` (F10) | `1` to `254` | Key that opens and closes the menu. |
| `SkipKey` | `9` (Tab) | `1` to `254` | Key that starts or cancels a single skip. |

- Speeds outside the allowed range are clamped to the nearest limit. For example, `SkipSpeed=20` becomes `10`.
- Values the mod can't read fall back to the default. So do key numbers outside 1 to 254.
- Keys are Windows [virtual-key codes](https://learn.microsoft.com/windows/win32/inputdev/virtual-key-codes) written as **decimal** numbers. Microsoft's list uses hexadecimal, so convert it first. For example, F7 is `0x76`, so write `118`.
- Put comments on their own line, starting with `;`. A comment after a value on the same line, such as `Speed=3.0 ; faster`, makes the mod ignore that value and use the default.
- The arrow keys and `[` / `]` in the menu can't be changed.

## Uninstall

Delete `BlackjackFastForward.asi`, `BlackjackFastForward.ini`, and `BlackjackFastForward.log` from your game folder. Leave ScriptHookRDR2 and the ASI loader in place if other mods use them.

## Troubleshooting

The mod writes `BlackjackFastForward.log` in the same folder as the `.asi` file. The log appears once Story Mode has loaded, and it's replaced every time you start the game.

| What you see | What it means | What to do |
| --- | --- | --- |
| No log file after Story Mode loads | The mod never started. | Check that `dinput8.dll`, `ScriptHookRDR2.dll`, and `BlackjackFastForward.asi` are all in the folder with `RDR2.exe`. |
| `Stopped: this build supports RDR2 1.0.1491.50.` | Your game version isn't 1.0.1491.50. | The mod only works on 1.0.1491.50. Check for an updated version of the mod. |
| `Stopped: ScriptHookRDR2 V2 is required (getStaticPtr missing).` | You have the original ScriptHookRDR2 (V1). | Replace `ScriptHookRDR2.dll` with the V2 version. |
| `Disabled in the INI.` | `Enabled=0` is set. | Set `Enabled=1` and restart the game. |
| `Online session detected. Fast-forward stopped for this session.` | Red Dead Online was loaded. | Restart the game and go straight to Story Mode. |
| The log has `v0.4.0 ready.` but never `Blackjack table detected.` when you sit down | The mod couldn't read that table. | [Open an issue](https://github.com/mikematt33/rdr2-blackjack-fast-forward/issues) and attach your log. |
| A key doesn't respond | Another program or mod may be using it. | Pick a different key in the `.ini` file. |

When you report a problem, include `BlackjackFastForward.log`, your game version, and which launcher you use.

## Compatibility

- Tested on Steam with game version 1.0.1491.50 in Story Mode, using ScriptHookRDR2 V2 and an ASI loader.
- Other PC launchers should work if `RDR2.exe` reports version 1.0.1491.50, but only Steam has been tested.
- The mod reads the blackjack table's data from locations specific to game version 1.0.1491.50. If Rockstar updates the game, the mod turns itself off instead of guessing.

## How it works

The game runs each blackjack table as a script called `bjack_sp`. The mod uses ScriptHookRDR2 V2's `getStaticPtr` to read that script's state every frame: your seat, the dealer, the current stage of the hand, and whether a betting or action prompt is open for you.

When no prompt is open for you and a speed option is on, the mod does three things:

- Raises the playback rate of the animation scene the dealer is playing. It first confirms the dealer is part of that scene.
- Shortens the countdowns NPC players use before they bet or decide on insurance. It does this only after your own bet or insurance choice is done, and never for your seat or for NPCs who have already acted.
- During Skip or Auto-skip, stops the dealer's current line of speech.

When your prompt opens, when you pause, or when you leave the table, the mod puts the scene back to its original speed. It does this only if the scene still exists and the game hasn't changed the speed itself.

## Build from source

This section is for developers. Players only need the release ZIP.

### Requirements

- Visual Studio with the **Desktop development with C++** workload: an x64 MSVC toolset with C++20 support and a Windows SDK. Builds have been verified with MSVC 14.29 (the Visual Studio 2019 16.11 toolset).
- You don't need the ScriptHookRDR2 SDK. `build.cmd` creates the import library from `source\ScriptHookRDR2.def`.

### Build the mod

Open an x64 Visual Studio developer command prompt (for example, **x64 Native Tools Command Prompt for VS 2022**) in the repository folder and run:

```bat
source\build.cmd
```

The build compiles with `/W4 /WX` and writes `source\build\BlackjackFastForward.asi`. The mod links the C runtime statically, so it depends only on `ScriptHookRDR2.dll` and standard Windows DLLs. Players don't need a Visual C++ redistributable.

### Run the mock tests

The `tests` folder has an offline test harness that runs the real mod code without the game:

- `MockHook.cpp` builds a stand-in `ScriptHookRDR2.dll`. It plays a scripted series of table states and checks what the mod does at each step.
- `MockInput.cpp` compiles `source\BlackjackFastForward.cpp` with test versions of keyboard input, window focus, and the clock.
- `MockGame.cpp` and `MockGame.rc` build a stand-in game executable that reports version 1.0.1491.50 and loads the mod.

From the same developer command prompt, in the repository folder:

```bat
mkdir tests\out
cd tests\out
cl /nologo /std:c++20 /EHsc /MT /O2 /W4 /WX /LD ..\MockHook.cpp /Fe:ScriptHookRDR2.dll /link user32.lib
cl /nologo /std:c++20 /EHsc /MT /O2 /W4 /WX /LD ..\MockInput.cpp /Fe:BlackjackFastForward.asi /link ScriptHookRDR2.lib version.lib user32.lib
rc /nologo /fo MockGame.res ..\MockGame.rc
cl /nologo /std:c++20 /EHsc /MT /O2 /W4 /WX ..\MockGame.cpp MockGame.res /Fe:MockGame.exe
MockGame.exe
```

A passing run prints this line and exits with code 0:

```text
PASS: native-style left HUD, F9 and menu inputs, NPC bet and insurance waits, player prompt guards, and restoration
```

A failing run prints `Frame N:` followed by the failed check and exits with code 1. The harness expects the default settings, so don't put a `BlackjackFastForward.ini` in `tests\out`. The run also writes `BlackjackFastForward.log` there.

The harness covers the following:

- Table detection.
- Manual skip, Auto-skip, Speed boost, and the menu.
- Stopping at betting, insurance, and action prompts.
- Restoring scene rates and NPC countdowns.
- Ignoring scenes the dealer isn't in.
- Leaving the table, multiple `bjack_sp` scripts, and online sessions.

It doesn't cover the pause menu, window focus, or the real game's data locations, which need an in-game check.

`source\build` and `tests\out` contain build output and shouldn't be committed.

### Publish the install ZIP

After a pull request merges into `main`, the [release workflow](.github/workflows/publish-release.yml) builds the merged commit and attaches the install ZIP to the matching GitHub Release. It reads the version from the first line of `INSTALL.txt`: for `Blackjack Fast Forward v0.4.0`, it uploads `BlackjackFastForward-v0.4.0-install.zip` to release `v0.4.0`.

If the release doesn't exist, the workflow creates it. A later merge with the same version replaces only the install ZIP; the tag, release notes, and other assets stay in place. This requires mutable releases and uses GitHub's built-in token. Direct pushes and PRs closed without merging don't publish.

### Project layout

| Path | Contents |
| --- | --- |
| `source\BlackjackFastForward.cpp` | Mod entry point, table reading, speed changes, HUD, and settings |
| `source\Playback.h` | On/off state for Skip, Auto-skip, Speed boost, and the menu |
| `source\ScriptHookRDR2.def` | ScriptHookRDR2 functions the mod imports, used to build the import library |
| `source\build.cmd` | Build script |
| `tests\` | Offline mock harness |
| `BlackjackFastForward.ini` | Default settings shipped to players |
| `INSTALL.txt` | Plain-text install notes included in the release ZIP |

## AI disclosure

**AI-generated code:** The mod's source code was generated with OpenAI Codex. This documentation was written with AI assistance (GitHub Copilot) from a review of that code and its tests. The mod was tested in-game on Steam.

## License

Released under the [MIT License](LICENSE).

Blackjack Fast Forward is a fan-made mod. It isn't affiliated with or endorsed by Rockstar Games or Take-Two Interactive.