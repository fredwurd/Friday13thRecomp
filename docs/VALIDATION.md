# Validation record

Date: 2026-12-17. Machine: Windows 10.0 build 26300, AMD Ryzen (24 logical
processors), AMD Radeon RX 7900 XTX, primary display 3840x2160 at 150% Windows
scaling, one DualSense Edge controller connected. Toolchain: MSYS2 UCRT64 GCC
16.2, CMake 4.4.4, Ninja, Python 3.15.2, SDL2 2.32.10.

No game screenshots are kept in this repository. Test output (screenshots,
logs, hash files, routes) stayed in a local ignored folder.

## ROM

`Friday the 13th (USA).nes`: 65,552 bytes, NES 2.0 header, mapper 3 (CNROM),
submapper 2, 32 KiB PRG, 32 KiB CHR ROM, vertical mirroring, no battery, NTSC.
File CRC32 `df4d7414`; payload CRC32 `beb15855`; payload SHA-256
`7e94b4fe8c33439779bb653d007ba4678dd589636ffbc87d1535629578a64d5e`.
`tools/verify_rom.py` accepts this file and rejects a non-ROM file.

## Headless recompile and coverage

Build: `build_headless` (quick profile, MinGW, `F13_HEADLESS=ON`).

| Route | Frames | What it covers | Native cycles |
|---|---:|---|---:|
| boot | 600 | boot, title screen | 100.0% |
| route_a | 1,200 | title, copyright, map, counselor select, cabin text | 100.0% |
| route_b | 3,000 | title, map, field, path, cabin interior, action menu, banter | 100.0% |
| route_c | 4,000 | title, map, Mark, field, cabin, action menu, forest path, fireplace | 100.0% |
| route_d | 24,000 | long loop: field, cabins, action menu, map | 100.0% |
| route_e | 2,909 from checkpoint | cabin 6 counselor CHANGE, lake/boat, lake cabin menu, area 0 screen 10, P2 inputs | 100.0% |
| route_f | 3,797 from checkpoint | area 5, building 20, room path 1->5->6, Jason fight to 7 hits, P2 inputs | 100.0% |
| route_p2 | 1,500 | P2-only START at frames 300 and 400; stays in attract mode | 100.0% |

The checkpoint is `base.state` at frame 1168 (area 0, screen 2, camera 1,1,
x=128, y=207, HP 32, counselor 0). route_e ends at headless frame 4,076 (QA
frame 4,077) and route_f ends at headless frame 4,964 (QA frame 4,965).
route_e and route_f run after the checkpoint; their frame counts are the
checkpoint-relative frames.

The routes were recorded against the QA host (`build_qa`) and verified in
`build_headless`. After the longer routes, `cyc_seeds.txt` holds 4,989 lines:
two header comments and 4,987 seed addresses (up from 4,471 lines / 4,469
addresses). `--miss-log` found 518 new addresses on route_e (200) and
route_f (318). After rebuilding with the new seeds, boot, routes a-f and
route_p2 were re-run with `--miss-log` and `--capture-log`. All report
100.0% native completed picture frames, 0 interpreted ROM cycles, 0
interpreted RAM cycles, 0 captured RAM code and 0 missed addresses. The
release executable (`build_release`) also ran route_e, route_f and route_p2
with the same end states and 100.0% native cycles. The recompiler log reports
838 instructions from static discovery before seeds; the seeded build
compiles the rest of the code reached by the routes.

### Frame alignment with saved-state runs

With `--load-state base.state`, headless memory frame 1168 equals the QA
state after one step (QA frame 1169). Input on line `1168` changes headless
memory frame 1168, so a route recorded against the QA frame counter must have
every input line shifted down by one frame for headless. The route files use
the shifted (headless) frames. With the unshifted route_f, the headless
replay diverged early (HP 30 vs 32 at frame 1467, target room 2 vs 6) and the
fight did not happen. With the shifted route, the headless replay matches
QA: route_e ends with HP 26, counselor 5, other 255, area 0 screen 10;
route_f ends in building 20, room 6, with 7 hits, `$05B1`=7, Jason HP bar
`$051C`=31 and HP 28.

### route_e: cabin 6 CHANGE, lake/boat, lake cabin

Starts at `base.state`. LEFT 740 reaches the cabin 6 door (frame 1913, area
0 screen 2, x=111, y=207, HP 30), and UP enters building 6 room 20. SELECT
and A operate the CHANGE menu; by frame 2053 counselor `$0507`=5,
other-counselor byte `$05A6`=0 and HP is 32. DOWN 60 and UP 60 leave the
cabin (frame 2190, area 0 screen 5, x=96, y=176, building 6 room 19); DOWN
12 reaches x=128, y=207 (frame 2203). RIGHT 160 and UP enter the lake path
(area 4 screen 5; by frame 2462 x=128, y=207 and `$0420`=9). LEFT 513
reaches the dock (frame 3101, camera 2,1, x=111, y=207, `$0420`=9), and UP
enters the lake cabin (building 11, room 20 at frame 3113). SELECT, DOWN, A,
UP, A, B tests the lake cabin menu; frame 3297 has `$05A6`=255, x=96, y=176
and no counselor change. DOWN 60 and repeated UP moves leave the lake cabin
(building 11, room 19 at frame 3367; area 4 screen 10 at frame 3472), then
RIGHT 540 and UP reach area 0 screen 10 (frame 4076): HP 26, counselor 5,
other 255. P2 inputs on this route: SELECT (frame 1986), START (2982), A
(3011), B (3193).

### route_f: area 5, building 20, Jason fight

Starts at `base.state`. LEFT 240 and DOWN 12 enter area 5 screen 2 (frame
1466: x=128, y=207). A second LEFT 240 and a wait at the building 20 door
reach timer `$0511`=20 at frame 2282 (HP 28). UP enters building 20 (frame
2335, room 1, target `$05AB`=6), and the route navigates rooms 1 -> 5 -> 6
(frame 2454, room 6). The fight loop waits for the player's state and Jason's
state, then
holds DOWN+LEFT for 8 frames or presses B for 1 frame. It lands 7 hits at
frames 2750, 2960, 3336, 3728, 4120 (5th hit, `$051C` drops 32 -> 31), 4512
and 4904, with HP unchanged at 28. P2 inputs: START (frame 1713) and A
(2306). End (frame 4964): building 20, room 6, `$05B1`=7, `$051C`=31, HP 28.

### 2-player test

The ROM is single-player only. The second pad is read into RAM `$2E` (raw
bits: A=0x01, B=0x02, Select=0x04, Start=0x08, Up=0x10, Down=0x20, Left=0x40,
Right=0x80), and its value changes with P2 input, but the game logic ignores
it. In route_e and route_f above the P2 presses wrote `$2E`=0x04, 0x08, 0x01
and 0x02 and changed no game state. In a separate boot test (`route_p2`),
P2 START at frames 300 and 400 set `$2E`=0x08 at frame 305, but at frame
1499 the game was still in attract mode (`$0505`=0, `$050A`=0, x=160,
y=128). With P1 START (route_b) at frame 1499 the game is in gameplay
(`$0505`=0x20, `$050A`=7). The README and the CMake metadata now say
single-player (`PLAYERS 1`).

## Wrong ROM and audio checks

Wrong ROM: a 10-byte fake file exits with code 2 ("cannot load selected ROM").
A copy of the ROM with one PRG byte changed exits with code 2 ("PRG ROM does
not match the ROM 'game' was recompiled from"). The correct ROM exits 0.

Audio: a 1,200-frame run wrote a 48 kHz WAV with peak 6691, RMS 996 and 70% of
samples non-zero (music and effects are present).

## Reference comparison

The engine's TriCNES oracle (`build_oracle/cyc_oracle.exe`) and the recompiled
build ran the same ROM and input routes. `trace`, `mem`, registers and cycle
counts were compared per frame (the `hw` field is implementation-internal and
excluded).

- route_b, 2,000 frames: native == interpreter-only == oracle on every frame.
- route_c, 3,000 frames: native == interpreter-only on every frame. Oracle
  matches on all frames except frame 1338, where only the `mem` hash differs;
  `trace`, registers and cycle counts are identical, and frames 1339 onward
  match again. This is a one-frame picture/memory difference between the two
  hardware models, not a recompilation difference (native and interpreter
  agree).

## Windowed build (4K, 60 fps, input)

Build: `build_qa` (quick profile with the engine's debug TCP server, used only
for testing; release packages refuse it).

- Borderless fullscreen on the 3840x2160 display: presented drawable
  3840x2160, texture 256x240, renderer `direct3d`, driver `windows`, VSync
  active. Screenshots of the window layer are 3840x2160.
- Frame rate measured over 4 seconds: 60.1 fps (route_b-style idle on title).
- Audio: WASAPI 48,000 Hz, 0 underruns, 0 overflow drops over the run.
- Input: virtual controller actions (Start, A, B) drove title -> copyright ->
  map -> gameplay; the in-game menu opened and closed. The physical DualSense
  Edge was detected as an SDL GameController (GUID
  `0300e0274c050000f20d000000016800`) and assigned to player 1. SDL's mapping
  for it maps a:b0, b:b1, x:b2, y:b3, back:b4, start:b6, dpad:b11-b14.
- Built-in launcher window (recomp-ui): captured with the engine's scripted
  launcher mode (`LNG_SCRIPT`, hidden window). It shows "Friday the 13th",
  "ROM verified", the file name, one PLAYER 1 panel (no Player 2 panel),
  Keyboard connected, the Skip launcher on boot box and the Play button.
- DPI: before `f13_host.c` was added, the game window rendered at 2560x1440
  (Windows 150% scaling) and Windows stretched it. With the per-monitor DPI
  hints in `f13_host.c` the drawable is 3840x2160.
- Physical controllers (user test, 2026-12-18): a physical Xbox controller
  (Xbox Elite Series 2, then on RAWINPUT) and a physical Switch Pro
  controller work with the game.
- Xbox One S Controller report (player log, 2026-12-18): an Xbox One S
  Controller over Bluetooth (PID 02E0, GUID
  `030044f05e040000e002000000007200`) was detected by SDL's Windows RAWINPUT
  joystick driver (auto-mapping `a:b0`, `start:b7`) in the launcher and in
  the game, but no button started the game. SDL 2.32.10's Windows HIDAPI
  skips XInput device paths (`&ig_`), so XInput-capable Xbox One and Series
  pads use RAWINPUT by default. RAWINPUT is known to give no button input for
  some of these pads on Windows (libsdl-org/SDL#7896,
  MrCrayfish/Controllable#628), while XInput works for the same pad.
  `f13_host.c` now sets `SDL_JOYSTICK_RAWINPUT=0` in the hint table and in the
  environment (the environment copy survives `SDL_Quit()`), so SDL uses
  XInput for them. DualSense and Switch Pro pads use HIDAPI and do not change.
  The fix builds, and a hidden launcher-to-game Play handoff run exits 0.
- Physical retest of the fix (2026-12-18, uncommitted 1.1.0 tree and the
  rebuilt 1.1.0 zip): the same Xbox Elite Series 2 controller, now on XInput
  (Bluetooth, "Xbox One Elite 2 Controller", GUID
  `0300fa675e040000220b000023057801`, mapping `start:b7`, `lefttrigger:a2`,
  `righttrigger:a5`), is detected in the launcher and in the game. On the
  title screen, Start moved the game to the copyright screen, and RB opened
  and closed the in-game menu (`[cyc ui] f=2765 menu open`, `menu closed`).
  The Xbox One S Controller itself is not yet tested.

## Recomp Achievements (2026-12-19, version 1.1.1)

SDK: `rl-achievements/` submodule pinned to
`3b95f14d195a56e24cc12608d52b408398bd561a`, added to CMake and linked into
`Friday13thRecomp`. Catalog id: `friday13threcomp`. Game version: `1.1.1`.
Version 1.1.1 ships the achievement watcher timing fixes recorded below. The
headless and QA three-day runs below were captured on the `c3e307f` watcher
before the version bump to 1.1.1. After the bump, the windowed target and the
packaged release executable were checked at version 1.1.1 with the fake
launcher and Test Mode.

List: `achievements/friday13threcomp.json` parses as JSON with 20 unique
achievements (ids 1-20), 400 points total, `source: "events"`, game
`friday13threcomp`, `versions: ">=1.1.0"`. Points are only 5, 10, 25 or 50.
Types are only `progression`, `win` or omitted, and the four bonus challenges
set `"bonus": true` (the list format's boolean bonus flag). No leaderboards
or rich presence are present. All 20 event names appear as string literals in
`f13_achievements.c`.

Review on 2026-12-19 checked all 20 events against the ROM routines and RAM
map and fixed three watcher defects:

- `arrive_at_camp` fired when a new game put health on the setup map, before
the player had control. `$0038` is 0 on the title/setup map, 2 during the
intro message and 1 when outdoor play starts. The event now waits for
`$0038` = 1 after the setup map and intro.
- `clear_day_1`, `clear_day_2`, `beat_game`, `win_lone_survivor` and
`win_all_counselors_alive` fired when `$0522` advanced after Start on the
ending text. Jason's health `$051C` reaches 0 only when he is defeated
(`$D4C0-$D4CD` returns 2 and starts the ending); a flee leaves it above 0.
The events now fire on the frame `$051C` changes from above 0 to 0. The day
advance only clears the per-night guard; loaded ending states and the day-3
transition emit nothing old.
- Item, fireplace, woods/cave, kill and weapon checks now require the active
counselor `$0507` to stay the same between frames, because `$0500-$0522`
holds per-counselor counters that are swapped on a switch. A switch cannot
fire events from stored counters. Run-level flags still suppress repeats
when switching away and back.

Focused tracker test (`tests/test_achievements.c`, compiled with the MSYS2
UCRT64 C compiler and stubbed RAM/SDK): `PASS: all achievement transitions
passed`. It feeds synthetic RAM sequences for every event: arrival held
until `$0038` = 1 after the setup map and intro; all items and core
collection; fireplace thresholds; woods/caves and combined path; 60 kills;
torch/axe/all six weapons; each night clear and win on `$051C` 1 -> 0 with
the day increment alone quiet; win with all counselors; win alone; duplicate
suppression; game-over retry (no other counselors and all children gone);
health returning to 0 during pending arrival; a new game after the win;
counselor switching away and back without repeats; a switched-in counselor
with higher counters without events; a mid-death state-load baseline; an
ending-screen state-load baseline that emits nothing old; and a mid-game
state-load baseline that emits nothing old and marks the session Casual.

Headless Test Mode (`build_headless`, `RL_ACH_TEST=achievements/friday13threcomp.json`):

- boot, 600 frames: list loaded (20 achievements, 0 memory rules, 0
  leaderboards), no unlock, no `PROBLEM` lines, exit 0.
- `local/route_b.txt` (1,800 frames): unlocks `arrive_at_camp`, no `PROBLEM`,
  exit 0. Frame log: setup map and intro have `$0038` 0/2; `$0038` first
  becomes 1 at frame 1,728, so that is the frame the event fires.
- `local/route_c.txt` (4,000) and `local/route_d.txt` (24,000): unlock
  `arrive_at_camp`, no `PROBLEM`, exit 0. `local/route_a.txt` (1,200) now
  reports no unlock; at its last frame 1,199 it is still in mode 2 (screen
  14), so it never reaches outdoor play. The old watcher unlocked it on the
  setup map.
- Real-ROM segment checks from saved pre-fight checkpoints (headless
  `--load-state` marks the session Casual; Test Mode still logs the events):
  - `full_day0_ready.state` (frame 25,717) + `local/route_3day.txt`, to frame
    88,200: frame log `$051C` 1 -> 0 at 88,127; log unlocks `clear_day_1`.
  - `full_day1_ready.state` (frame 92,222) + `local/route_3day_p-1.txt`
    (inputs after the load shifted one frame earlier to match the headless
    controller phase), to frame 194,820: frame log `$051C` 1 -> 0 at
    194,728; log unlocks `clear_day_2`.
  - `full_day2_ready.state` (frame 198,909) + `local/route_3day.txt`, to
    frame 218,480: frame log `$051C` 1 -> 0 at 218,451; log unlocks
    `beat_game` only (`$0504`=1, so no bonus win event).
  - Loaded `full_jason_dead_day0/day1/day2.state` emit no old clear or win
    unlock. Loading `full_jason_dead_day2.state` and running `route_3day.txt`
    through Start to frame 220,600 emits no unlock; frame log shows day 3
    with health 32 at 219,452, then the day-0/health-0 reset at 219,465.
- Fresh-boot three-day replay: `local/route_3day_h-1.txt` (the recorded
  `local/route_3day.txt` frames shifted down by one for the headless host's
  frame numbering), 220,500 frames from power-on: unlocks `arrive_at_camp`,
  `clear_day_1`, `clear_day_2` and `beat_game`, with no bonus win event and
  no `PROBLEM` line; exit 0. A frame log at 219,250-219,650 shows `$0504`=1
  and `$051C`=0 after the last fight, `$0522`=3 at frame 219,451, then the
  day-0 reset at frame 219,464.

Fresh-boot QA route (`local/playthrough_3day.py`, `build_qa` rebuilt with
the new watcher, `RL_ACH_TEST` set): reached the Day 3 win screen at QA
frame 219,461 with `$0504`=1. The Test Mode log has the same four unlocks
(`arrive_at_camp`, `clear_day_1`, `clear_day_2`, `beat_game`) and no bonus
win event or `PROBLEM` line.

Windowed target (`build_windowed`, linked with the SDK):

- Test Mode with `local/route_b.txt`, 1,800 frames: unlocks
  `arrive_at_camp`, no `PROBLEM`, exit 0.
- Fake named-pipe launcher with `local/route_b.txt`, 1,800 frames: received
  `hello` (`game: friday13threcomp`, `version: 1.1.1`, `memory: false`),
  `list_ok` (0 rules, 0 boards, no presence) and `event` `arrive_at_camp` at
  frame 1730 (windowed host counter; the headless frame log shows the first
  play-mode frame at 1728). Exit 0. An events list sends `event`; the
  launcher owns the unlock, so the game sends no `unlock` message for it.
  Test Mode above confirms the matching list entry unlocks.

Not verified for achievements:

- No route collects all pickups, lights all seven fireplaces, kills 60
  zombies or holds all six weapons. Those transitions, the two bonus win
  events for `$0504`=0 and `$0504`=5, and a new game after the win are
  covered by the synthetic tracker test and ROM code inspection, not by a
  real fresh-boot playthrough.
- Save-state load and rewind callbacks were checked in `cyc_sdl.c` and by the
  synthetic state-load test. Headless `--load-state` was run with real ROM
  states in this pass; engine rewind was not run.
- The live list is not published. The list is in the RecompLauncher List
  Builder with the status "With the Team": the team is checking it before it
  goes live. Testing loads this draft list instead of the live list (7 of 20
  unlocked so far), so players do not see live achievements yet.

## Release package

`tools/package.ps1 -Rom "../Friday the 13th (USA).nes" -Version 1.1.1`
built `release/Friday13thRecomp-v1.1.1-Windows-x64.zip` with 54 entries.
The zip contains no `.nes` file, generated C, saves, state files, logs,
`config.ini` or PDB. Its `README.md`, `LICENSE`, `recomplauncher.json` and
the RecompAchievements, rcheevos and cJSON license files match the repository
files. The package is built from this 2026-12-19 validation record. The
release executable reports version 1.1.1 when it connects to a fake launcher.
The built-in launcher window was not rechecked in this pass; the 1.0.1
launcher check is above.

## Not verified

- NVIDIA GPU: this PC has an AMD Radeon RX 7900 XTX only. The renderer is
  SDL2's Direct3D path with no vendor-specific code, but it was not run on
  NVIDIA hardware.
- RecompLauncher Developer tab: `recomplauncher.json` was validated against
  the official schema at recomplauncher.com (0 errors). The installed
  RecompLauncher is 0.95 Beta 2, whose Settings page has no Developers section
  (the developer guide describes a newer version), so the local build was not
  added and the Developer tab check was not run.
- Full playthrough: the fixed fresh-boot route in
  `local/playthrough_3day.py` reaches the win screen after clearing all three
  days. Later scenes for the other counselors, all cabins and rooms, and the
  other achievement routes were not reached. Code not in `cyc_seeds.txt` runs
  in the engine's interpreter and gives the same result; add addresses from
  `--miss-log` to `cyc_seeds.txt` to compile them natively.
- 2-player mode: the USA ROM has no 2-player mode; Player 2 input is ignored.
  No cooperative or versus mode exists to test.
- Linux and macOS builds were not made.
