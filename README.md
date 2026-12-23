# Friday the 13th Recomp

A native Windows port of Friday the 13th (USA) for the NES, made by static
recompilation with [NESRecomp](https://github.com/mstan/nesrecomp). The
cartridge's 6502 code is translated to C and compiled to native code; the PPU,
APU and CNROM mapper come from the NESRecomp engine.

**No game files are included.** You need your own cartridge dump. Piracy is
not supported. The original game is single-player only. SDL2 controllers
(Xbox, DualSense, Switch Pro), save states, rewind and fast-forward are
supported.

## What you need

- Windows 10 or 11, x64.
- Your own `Friday the 13th (USA).nes` with its 16-byte iNES/NES 2.0 header:
  - 65,552 bytes
  - file CRC32 `DF4D7414`
  - payload (after the header) CRC32 `BEB15855`, SHA-256 `7e94b4fe8c33439779bb653d007ba4678dd589636ffbc87d1535629578a64d5e`
  - mapper 3 (CNROM), 32 KiB PRG, 32 KiB CHR ROM, vertical mirroring, no battery
- A controller is optional: Xbox, DualSense and Switch Pro pads work through
  SDL2's built-in mappings. The game is single-player: Player 1 uses the
  keyboard and the first pad that is connected; extra pads are ignored.

## Install

- **RecompLauncher:** find *Friday the 13th Recomp*, install it, and point it
  to your `.nes` file at setup. Press Play. The game's own launcher window
  opens with your ROM already selected; press Play there too.
- **By hand:** download `Friday13thRecomp-v1.2.0-Windows-x64.zip` from
  Releases, unzip it anywhere, and run `Friday13thRecomp.exe`. Pick your ROM
  in the launcher window; the path is remembered in `config.ini`.

## What it does

- **Recompiled game code:** 100% native execution on the tested routes (see
  `docs/VALIDATION.md`). Code that was not reached by the test routes runs in
  the engine's interpreter and gives the same result.
- **Up to 4K at 60 fps:** the NES runs at 60.0988 frames per second. Borderless
  fullscreen uses the desktop resolution, for example 3840x2160 on a 4K
  display, with VSync on. The 4:3 picture stays centered with black side bars.
- **NVIDIA and AMD:** output uses SDL2's hardware renderer (Direct3D on
  Windows). There are no vendor-specific features and no DLSS/FSR needed.
- **Controllers:** SDL2 GameController handles Xbox (XInput), DualSense and
  Switch Pro pads. Defaults: A = A, X = B, Back = Select, Start = Start,
  D-pad and left stick move. The game is single-player: Player 1 uses the
  keyboard and the first pad that is connected; a second pad is ignored. The
  ROM has no two-player mode. Keyboard defaults: Z = A, X = B,
  Backslash = Select, Enter = Start, arrow keys move. Remap every button on
  the Controls page. Pads can be plugged in and removed while the game runs.
- **Settings:** Display mode (Windowed / Borderless / Exclusive), Window size
  2x-8x, Integer scaling, Picture filter (Sharp bilinear / Nearest / Linear),
  VSync. Change them on the RecompLauncher game page, in the game's launcher
  window, or in the in-game menu (Escape or RB).
- **Engine extras:** in-game menu, save states (F7 browser, F8 rewind, F9 load),
  F11 fullscreen, F12 screenshot, hold Tab to fast-forward.
- **Cheat menu:** open the in-game menu (Escape or RB) and choose **Cheats**:
  Unlocks, Infinite health, Weapon (Normal, Torch, Knife, Axe, Rock, Machete
  or Pitchfork), Give all items and Reset cheats. **Unlocks** is a read-only
  session marker: **Ranked** means unlocks can count on leaderboards; after
  cheats, a save state or rewind it shows **Casual** with the reasons (for
  example `Casual: cheats, save state`) and stays Casual until the game
  restarts. Reset cheats does not clear it. Give all items fills the active
  counselor's lighter, flashlight, nine vitamins, key and sweater; the HUD
  item icons redraw after the next pickup, CURE/CHANGE action, or building
  entry (SELECT alone does not redraw them). Cheats last for the current
  session only and are not stored in save states. Using any cheat marks
  Recomp Achievements unlocks as Casual until the game restarts.
- **Recomp Achievements:** 20 achievements worth 400 points when started by
  RecompLauncher. See [Achievements](#achievements).

## Achievements

Recomp Achievements work when RecompLauncher starts the game. The host watches
the game's RAM and reports named events; RecompLauncher shows popups, stores
unlocks and syncs them. Outside RecompLauncher every call does nothing.

The set has 20 achievements (400 points): finish each night, collect items and
weapons, light fireplaces, explore the woods and caves, and optional challenges.
The list is `achievements/friday13threcomp.json` with game id
`friday13threcomp` and version `>=1.1.0`. RecompLauncher serves the live copy
for this game. Send list changes through the RecompLauncher List Builder; the
team checks them before they go live.

Loading a save state, using rewind or using a cheat marks later unlocks as
Casual. They are kept, but do not count on leaderboards. The **Unlocks**
row on the in-game Cheats page shows whether unlocks are Ranked or Casual
for the session and which of these made them Casual.

To check events without RecompLauncher, use Test Mode. From the repository
root with a built game:

```powershell
$env:RL_ACH_TEST = "achievements\friday13threcomp.json"
& "path\to\Friday13thRecomp.exe" "C:\path\Friday the 13th (USA).nes" --frames 600
```

Test Mode writes the events and unlocks to the console and to
`rl_achievements_test.log`. A wrong event name is marked `PROBLEM`.

## Where it writes

- Settings: `recompdata/config.ini` when started from RecompLauncher
  (`--config {data}/config.ini`), otherwise `config.ini` next to the program.
- Save states: `saves/` next to the program.
- Logs and replay files: `diagnostics/` next to the program.
- Achievement unlocks: stored by RecompLauncher, not by the game.

## Build from source

You need CMake 3.20+, Python 3.11+, MSYS2 UCRT64 (gcc, g++, ninja and
SDL2) or Visual Studio 2022, and your own ROM. `tools\package.ps1` does not
need Git when the project folder has no `.git`; it skips the Git commit
check there. You need Git and network access once to fetch the engine
repositories:

```powershell
python tools\setup_engines.py
```

The script checks out the exact commits in [Engine versions](#engine-versions),
including the nested NESRecomp repositories.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\package.ps1 -Rom "C:\path\Friday the 13th (USA).nes" -Version 1.2.0
```

`tools\package.ps1` checks the ROM, builds the optimized release profile and
writes `release\Friday13thRecomp-v1.2.0-Windows-x64.zip` with no ROM inside.
Add `-DF13_HEADLESS=ON` to the CMake arguments for the headless test host.
Generated code stays in the build folder and is never committed.

GitHub Actions runs the same two commands in the **Build release ZIP**
workflow (`.github/workflows/build-release.yml`). Start it by hand on `main`.
It needs two repository secrets, `F13_ROM_BASE64_1` and `F13_ROM_BASE64_2`:
the base64 of your own ROM split in half (GitHub limits one secret to 48 KB).
The ROM is not stored in the repository; the extracted file stays in the
runner's temporary folder. The finished zip is a workflow artifact.

To make the two secret values in PowerShell:

```powershell
$text = [Convert]::ToBase64String([IO.File]::ReadAllBytes("C:\path\Friday the 13th (USA).nes"))
$half = [int]($text.Length / 2)
$text.Substring(0, $half)   # F13_ROM_BASE64_1
$text.Substring($half)      # F13_ROM_BASE64_2
```

## Engine versions

`tools/setup_engines.py` checks out these engine commits:

- `nesrecomp/` - [NESRecomp](https://github.com/mstan/nesrecomp) at
  `f05a10a2064801fc685d746ca267b7dea5db6591`
- `recomp-ui/` - [recomp-ui](https://github.com/RetroPortingToolKit/recomp-ui)
  at `6b3e908b713008bcc28b50940aa6af585eab6fdf`
- `rl-achievements/` - [Recomp Achievements](https://github.com/elripalda/RecompAchievements)
  at `3b95f14d195a56e24cc12608d52b408398bd561a`

NESRecomp uses these nested commits:

- `lib/recomp-net` - RetroPortingToolKit/recomp-net at
  `1982ad0a085c9373d738f7e5d756e1ff2197f00c`
- `lib/retcomm-rbengine` - RetroPortingToolKit/rbengine at
  `2a03e73693acee0fb78076ea058642c931bef12e`
- `external/shared-cores/recomp-audio-core` - mstan/recomp-audio-core at
  `71ad70dcb2f142cc9f387c445d5fcfe67cc6826f`
- `external/shared-cores/recomp-diagnostics-core` -
  mstan/recomp-diagnostics-core at
  `d725451ed713ed3005b2c7b7682855a0f0820748`
- `external/shared-cores/recomp-input-core` - mstan/recomp-input-core at
  `9eb46f920365d14f544c28b653cfe07e21687670`
- `external/shared-cores/recomp-mod-core` - mstan/recomp-mod-core at
  `7bf874d692243bba04edba9c277bb6b28153a5d8`
- `external/shared-cores/recomp-persistence-core` -
  mstan/recomp-persistence-core at
  `860aee5313b36cba444de04007c09200ed79274a`
- `external/shared-cores/recomp-presentation-core` -
  mstan/recomp-presentation-core at
  `3a2126baead8d294d42894127c295e5ba15e7895`

## Files

- `game.toml` - recompiler configuration (CNROM, cycle-accurate).
- `cyc_seeds.txt` - code addresses found on test routes, compiled natively.
- `f13_host.c` - host additions: per-monitor DPI awareness so fullscreen
  renders at the display's real pixel size (3840x2160 on a 4K display), hooks
  for the achievement watcher and the cheat menu.
- `f13_achievements.c`, `f13_achievements.h` - watches game RAM and sends
  Recomp Achievements events. It records what made unlocks Casual this
  session (cheats, save state or rewind).
- `f13_cheats.c`, `f13_cheats.h` - session-only cheat state and the in-game
  menu rows under **Cheats**, including the read-only **Unlocks** Casual
  marker. Gameplay changes only when a cheat is used.
- `f13_ram.h` - RAM addresses and run-window limits shared by the achievement
  and cheat modules.
- `achievements/friday13threcomp.json` - the Recomp Achievements events list
  for RecompLauncher.
- `tests/test_achievements.c` - focused test for the achievement transitions.
- `tests/test_cheats.c` - focused test for the cheat pokes, menu rows and
  Casual marker.
- `recomplauncher.json` - how RecompLauncher installs, sets up and starts the
  game, and the display settings it shows.
- `tools/setup_engines.py`, `tools/verify_rom.py`, `tools/package.ps1` -
  engine checkout, ROM check and release packaging.
- `.github/workflows/build-release.yml` - manual GitHub Actions workflow that
  builds the release zip.
- `docs/VALIDATION.md` - what was tested and what was not.
- `.recomp.json` - project metadata for recomp.fyi.
- `nesrecomp/`, `recomp-ui/`, `rl-achievements/` - engine, launcher UI and
  Recomp Achievements SDK at the commits in
  [Engine versions](#engine-versions).

## Credits

- [NESRecomp](https://github.com/mstan/nesrecomp) by mstan and contributors.
- [recomp-ui](https://github.com/RetroPortingToolKit/recomp-ui) by
  RetroPortingToolKit.
- [Recomp Achievements](https://github.com/elripalda/RecompAchievements) by
  elripalda and contributors, with rcheevos and cJSON.
- [MLCJR/friday13-nes](https://github.com/MLCJR/friday13-nes) technical
  reference (RAM map, CHR map, game flow) was used as reference only. No
  content from it or from the game is included.
- SDL2, Dear ImGui and the bundled fonts keep their own licenses (in
  `licenses/` in the zip).

## Legal notice

- This repository and its releases contain no ROMs and no game code, graphics,
  sound or other copyrighted data from Friday the 13th. The program only runs
  with a cartridge dump supplied by the player.
- Piracy is not supported. Use only a dump you made from a cartridge you own,
  or one you obtained legally. Do not ask for ROMs or links to ROMs.
- Friday the 13th is a trademark of its rights holders (Atlus / LJN). NES and
  Nintendo Entertainment System are trademarks of Nintendo. This is an
  unofficial fan project, not affiliated with, endorsed or sponsored by any
  rights holder.
- This is a noncommercial project, provided "as is", without warranty of any
  kind; see `LICENSE`.
