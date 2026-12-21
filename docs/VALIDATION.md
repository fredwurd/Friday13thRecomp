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
- The achievements list is not live yet. It is in the RecompLauncher List
  Builder with the status "With the Team": the team is checking it before it
  goes live. List Builder testing loads the draft list in place of the live
  list.

## Cheat menu (2026-12-20, version 1.2.0)

Version 1.2.0 is the release version for the cheat menu. The cheat menu code
was committed as `64a89b0` while the version was still 1.1.1. The bump to
1.2.0 changes only the CMake version, the README package names and this
record. The gameplay QA below ran on the committed 1.1.1 tree before the
bump. After the bump, the packaged release executable was checked at version
1.2.0 with the fake named-pipe launcher and Test Mode, and the `build_qa`
target was rebuilt at 1.2.0 for one cheat menu toggle.

The in-game runtime menu now has a game-defined **Cheats** section between
Controls and Mods. `f13_cheats.c` holds the session state and the rows;
`f13_host.c` wires `power_on`, `frame_begin`, `frame_end`, `state_loaded` and
the `menu_items` / `menu_callbacks` host extras. `f13_ram.h` holds the RAM
addresses and counter limits shared with the achievement watcher. No separate
hotkey or overlay was added. Rows:

- **Infinite health** (bool): applied before each frame and again in
  `frame_end`. Refills active health `$0505` and the stored health
  `$0738-$073D` of counselors whose alive flag `$0748-$074D` bit 7 is clear,
  and sets the health-bar redraw byte `$0578` when `$0505` changed. A
  zero-health counselor is not revived. Active play is mode `$0038` = 1
  (outdoors) or 2 (building/message), health 1-32, 1-15 children left, at most
  5 other counselors, weapon and counselor 0-5, day 0-2. It stops on the
  title/setup map (mode 0), game over (`$0504` = `$FF`), ending (`$0522` = 3)
  and other states outside that window.
- **Weapon** (choice): Normal (0) turns the override off; Torch, Knife, Axe,
  Rock, Machete and Pitchfork (1-6) force `$0506` to 0-5 and set the weapon
  icon redraw byte `$057B` when the value changes.
- **Give all items** (action): the row's `is_enabled` callback disables it
  outside active play. During active play it sets lighter `$0517` = 1,
  flashlight `$0518` = 1, vitamins `$0519` = 9, key `$051A` = 1, sweater
  `$051B` = 1, sets the key/flashlight progress bits (`$051F` bit `$80`,
  `$0520` bit `$01`) without changing other bits, and sets the item HUD
  refresh byte `$05BA`. It does not call the game's item-icon routine
  (`$89C2`); the ROM calls that routine on building entry (`$E911`), a
  pickup (`$EAB5`), CURE (`$EB18`) and CHANGE (`$EB8C`), not when SELECT
  enters the action panel. Pressing it again when everything is already full
  writes nothing.
- **Reset cheats** (action): turns off infinite health and the weapon
  override. Items already given stay.

Cheats are not persisted to `config.ini` or save states, and `power_on` clears
them. Enabling a cheat or changing items calls `f13_ach_cheat_used()`, which
calls `rl_ach_casual("cheats")` once per power-on session (through the real
SDK in the live check below). The engine's netplay guard disables game rows
when a net match is active; this single-player title was not tested online.

Focused test (`tests/test_cheats.c` compiled with the MSYS2 UCRT64 C compiler,
`-DCYC_WITH_RECOMP_UI`, stubbed RAM/SDK, and including the real
`f13_achievements.c`): `PASS: all 82 cheat checks passed`. It covers title,
setup-map (mode 0), building-mode (mode 2), game-over and ending handling;
health refill before the frame and at frame end, stored-slot refill, dead-slot
skip, no revival at health 0, and turn-off; weapon mapping, reapplication,
Normal off and invalid values; item grants, progress-bit preservation,
quiet repeats and game-over rejection; reset and power-on; one Casual mark per
session and a new mark after power-on; and all four menu rows, contiguous
0-6 choice range, keys, callbacks, disabled Give all items outside play,
action results and Casual marking. The existing `tests/test_achievements.c`
still reports `PASS: all achievement transitions passed`.

All four build directories (`build_headless`, `build_windowed`, `build_qa`,
`build_release`) were rebuilt from this tree and linked with exit 0.

Live QA check (`build_qa`, TCP, `local/explore/base.state` at frame 1,168, QA
frames stepped, `RL_ACH_TEST=achievements/friday13threcomp.json`):

- Opening the runtime menu showed the section list with Cheats between
  Controls and Mods. Entering it showed the four rows with readable labels,
  descriptions and values. UI screenshots were reviewed; none are kept in
  the repository.
- Infinite health: active health 12 went to 32 and `$0578` became 1 when the
  row was toggled. On the next check with a different state, health 8 and
  stored counselor-1 health 5 went back to 32 after 3 real frames.
- Weapon: right/left changed Normal -> Torch -> Knife -> Torch with `$0506`
  0/1 and `$057B` = 1. A separate run selected Machete (weapon 4) with five
  right presses, and `$0506` returned to 4 after the game/host had been set to
  2 and 3 real frames ran.
- Give all items: returned `[1, 1, 9, 1, 1]` for `$0517-$051B`, set progress
  bits `$051F` = `$80` and `$0520` = `$01`, set `$05BA` = 1, and the menu
  status showed `Done`.
- Reset cheats: both rows returned to Off/Normal. After closing the menu and
  poking health 13 and weapon 4, both stayed unchanged through 20 frames; in
  the frame run, health 9 and weapon 3 stayed unchanged through 3 frames.
- Test Mode logged exactly one `From now on unlocks count as Casual (cheats)`
  line per QA session even though several cheat changes were made.
- Both QA scripts were rerun after the audit fixes (mode guard, frame-end
  callback, shared RAM header, disabled Give all items row) and passed with
  the results above.
- Version 1.2.0 QA build (`build_qa` rebuilt at 1.2.0 after the version
  bump): `local/explore/base.state` loaded at QA frame 1168 (mode 1, health
  32). Poking health to 12 and stepping 2 frames kept health 12. Opening the
  menu and entering Cheats showed the four rows with Infinite health Off.
  Accept set it to On; after closing the menu and stepping 3 frames, health
  was 32 at QA frame 1175. The before/after UI screenshots showed Off, then
  On with `Saved` below the section.

### Real-gameplay QA pass (2026-12-20, `build_qa`, TCP, stepped frames)

These checks drove the real game from saved states in `local/explore/` with
memory reads and game screenshots. Temporary scripts and screenshots were
deleted; none are kept in the repository.

- **Real hit with Infinite health on**: `day1_fight_bar16.state` (QA frame
  109481, building 7 room 24, day 1, counselor 4, HP 28, Jason HP bar 16,
  `$05B1` 80) with no input. A control run in a fresh QA process took the
  first Jason hit at QA frame 109572: health 28 -> 20 (8 damage), hit stun
  `$0488` 0 -> 64, and hit-flash flag `$0470` bit 0 alternated 0/1 on the
  following frames while stun counted down 63, 62, .... In a second fresh
  process, toggling Infinite health raised health 28 -> 32 (`$0578` = 1)
  before the run. The same hit landed at frame 109572: `$0488` 0 -> 64 and
  `$0470` bit 0 alternated 0/1 as in the control, while active health stayed
  32 at every frame boundary and stored health stayed 32. During the stepped
  run `$0578` became 1 only at the hit frame, showing the frame-end refill.
- **Forced weapon**: `day1_fight_bar16.state` (default weapon `$0506` = 3,
  Rock). The menu's Weapon row was set to Pitchfork (six right presses):
  `$0506` became 5 and `$057B` = 1. Closing the menu and stepping one frame
  kept `$0506` = 5. A fight loop dodged Jason's attack state and pressed B
  when he was vulnerable. The first new throw (QA frame 109739) and the
  second made slot 1 state 1 with type `$0479` = 13 and sprite byte
  `$0309` = `$36`, the Pitchfork projectile. On the third throw (B press at
  frame 110132; slot 1 state 1 at frame 110134) the projectile hit at frame
  110145: `$05B1` 80 -> 81, Jason HP bar `$051C` 16 -> 15, player health
  unchanged at 28, and `$0506` remained 5.
- **Granted item use**: `tmp_b15rm_14.state` (building 15 big cabin,
  location 14/fireplace, day 1, counselor 4, no items, `$0521` = 0). Give all
  items set `$0517-$051B` = [1, 1, 9, 1, 1]; after closing the menu and
  stepping, frame 16 (QA frame 92530) incremented the fireplace count `$0521`
  0 -> 1 and set building-15 claim byte `$0696` to `$10`, the counselor-4
  mask from `$EF5F`. The lighter stayed in the inventory. No gameplay input
  was sent; the room-14 fireplace routine (`$E982`) lit it once.
- **HUD item icons on the Change screen**: `cabin6_changed.state` (cabin 6
  room 20, QA frame 2312, active counselor 5, other counselor 0 with stored
  health 30, no items). Give all items set `$0517-$051B` = [1, 1, 9, 1, 1],
  `$051F` = `$80`, `$0520` = `$01` and `$05BA` = 1. OAM slots 11-22 stayed
  hidden (Y = `$F8`) while the runtime menu was open, after closing it and
  stepping 2 frames, and after pressing SELECT to enter the action menu
  (`$0420` 10 -> 11, cursor 0). The vitamin count became 9 on the HUD when
  `$05BA` was consumed, but the four item icon sprites were still hidden.
  Two DOWN taps moved the cursor to CURE (`$05A5` = 2); A ran CURE: vitamins
  `$0519` 9 -> 8, the other counselor's stored health `$0738` 30 -> 32, and
  `$0420` returned to 10. The CURE handler's `$89C2` call then filled OAM
  slots 11-22: tiles `$D3-$D6` at X `$B8/$C0`, Y `$A7/$AF` (lighter, slots
  11-14); `$E7-$EA` at X `$D8/$E0`, Y `$A7/$AF` (vitamins, slots 15-18);
  `$DF-$E0` at X `$B8/$C0`, Y `$CB` (key, slots 19-20); `$E5-$E6` at X
  `$D8/$E0`, Y `$CB` (flashlight, slots 21-22). The before/after screenshots
  showed empty icon boxes and count 9 before CURE, then all four icons with
  count 8 after CURE. SELECT alone does not redraw the icons; the CURE
  action on that screen does.
- **HUD item icons after a pickup (TAKE)**: `scan_dest_0_4_8_to_0_4.state`
  (building 19 room 0, `$05A2` = 1, QA frame 91252, hint 2, health 18,
  counselor 4, no items, `$051F` = 0, `$0520` = 0). No saved state had a
  floor item, so the run poked `$051F` = `$05` and `$0520` = `$06` before
  the menu action, to make the building-19 `$05A2` = 6 Torch drop eligible
  on entry. Give all items then set `$0517-$051B` = [1, 1, 9, 1, 1] and
  progress bytes `$051F` = `$85`, `$0520` = `$07`; OAM slots 11-22 stayed
  hidden (Y = `$F8`). Holding UP moved `$05A2` 1 -> 5; after a 60-frame
  wait, an 8-frame DOWN tap moved `$05A2` 5 -> 6, where the room spawn put
  the Torch in item slot 0 (`$06F4` = 1, `$06F6` = 4, `$06F8` = `$80`,
  `$06FA` = 0, `$06FC` = `$A0`, `$05A8` = 8; read at QA frame 91434). OAM
  slots 11-22 were still hidden. SELECT entered the action menu (`$0420`
  10 -> 11, cursor `$05A5` = 0) without redrawing the icons; three DOWN
  taps moved the cursor to 1, 2, 3 (TAKE), and A ran TAKE: the snapshot at
  QA frame 91491 showed `$0420` back at 10, item state `$06F4` 1 -> 0,
  weapon `$0506` 3 -> 0 (Torch), claim byte `$068C` 0 -> `$10`
  (counselor-4 mask), and `$89C2` filling OAM slots 11-22 with the four
  icon tiles and positions listed in the CURE check above. The screenshots
  showed empty icon boxes with the Torch on the floor, then all four icons
  after TAKE.
- **HUD item icons after CHANGE**: `cabin6_changed.state` (same state as the
  CURE check: building 6 room 0, `$05A2` = 20, QA frame 2312, hint 0,
  active counselor 5, other counselor 0, health 32, no items). Give all
  items set `$0517-$051B` = [1, 1, 9, 1, 1] and `$051F` = `$80`, `$0520` =
  `$01`; OAM slots 11-22 stayed hidden. SELECT entered the action menu
  (`$0420` 10 -> 11, cursor 0); A ran CHANGE: active `$0507` 5 -> 0, other
  `$05A6` 0 -> 5, health `$0505` 32 -> 30 (stored health of counselor 0),
  live items `$0517-$051B` became [0, 0, 0, 0, 0], `$05BA` became 1, and
  `$0420` returned to 10 within 26 stepped frames after the A tap. OAM
  slots 11-22 stayed hidden. Give all items again (now active counselor 0)
  set `$0517-$051B` = [1, 1, 9, 1, 1] and `$051F` = `$80`, `$0520` = `$01`,
  with OAM slots 11-22 still hidden. SELECT then A ran a second CHANGE:
  active `$0507` 0 -> 5, other `$05A6` 5 -> 0, health `$0505` 30 -> 32,
  live items `$0517-$051B` were [1, 1, 9, 1, 1], `$05BA` became 1, and
  `$0420` returned to 10 within 26 stepped frames; `$89C2` then filled OAM
  slots 11-22 with the same four icon tiles and positions as the CURE check
  above. The screenshots showed empty icon boxes before CHANGE and after
  the first CHANGE, then all four icons after the second CHANGE.
- **HUD item icons on building entry**: `a6_b15door.state` (outdoors, area 6
  screen 4, QA frame 92195, x = 111, y = 207, health 18, counselor 4).
  Outdoors OAM slots 11-18 held the cabin-front sprite tiles `$43-$44`,
  `$4D-$4E`, `$4F-$50`, `$51-$52` at Y `$B0-$C7`, and slots 19-22 were
  hidden (Y = `$F8`, tiles `$84-$87`). Give all items set
  `$0517-$051B` = [1, 1, 9, 1, 1] and `$051F` = `$80`, `$0520` = `$01`;
  after closing the menu and stepping 2 frames, slots 11-18 still held the
  cabin-front tiles and slots 19-22 held non-icon sprites `$84-$87` at
  X `$D4/$CC`, Y `$AF/$B7`; no item icons appeared. Holding UP entered
  building 15 room 0, `$05A2` = 1, hint 2, `$0420` = 10 (read at QA frame
  92278); items stayed [1, 1, 9, 1, 1], and OAM slots 11-22 then held the
  four icon tiles and positions listed in the CURE check above. The
  screenshots showed the cabin door outdoors with no item icons, then the
  room with all four icons.

Not verified for cheats:

- A full playthrough with a cheat enabled was not run. The real-hit check
  covered one Jason cabin contact hit (8 damage) with frame-end restoration;
  zombies, wolves, traps, alarm damage, Jason's thrown axe and other damage
  paths were checked by RAM values and ROM inspection only.
- Item-icon redraw was checked on all four paths: CURE and CHANGE on the
  Change screen (cabin 6 action menu), TAKE pickup, and building entry
  (bullets above). The pickup used the setup poke of `$051F`/`$0520`; a
  natural floor-item pickup without that poke was not run.
- Save-state load with a cheat active and netplay blocking were not run.
- The cheat menu gameplay QA above ran on the committed 1.1.1 tree
  (`64a89b0`), not on the 1.2.0 package; the gameplay code is the same.

## Casual marker on the Cheats page (2026-12-21)

The Cheats page has a new first row, **Unlocks** (`f13.cheats.casual`), a
read-only marker that says when cheats, save states or rewind made Recomp
Achievements unlocks Casual for this session. `f13_achievements.c` records
the reasons in a power-on session mask (`F13AchCasual`): cheats (1), save
state (2) and rewind (4). `f13_ach_casual_reasons()` returns the mask and
`f13_ach_power_on()` clears it. `f13_ach_state_loaded()` sends reason
`save_state` and `f13_ach_rewind_loaded()` sends reason `rewind`; both call
`rl_ach_save_loaded()`, send `rl_ach_casual()` and refresh the tracker
baseline. `f13_ach_cheat_used()` adds the cheats bit. Reset cheats does not
clear the marker.

The marker is a disabled `RECOMP_RUNTIME_UI_CHOICE` row with eight values
indexed by the mask: `Ranked`, `Casual: cheats`, `Casual: save state`,
`Casual: cheats, save state`, `Casual: rewind`, `Casual: cheats, rewind`,
`Casual: save state, rewind` and `Casual: cheats, save state, rewind`. Its
`is_enabled` and `set_value` callbacks return 0, so Accept and Left/Right do
not change it.

Rewind restores a snapshot through the same engine `state_loaded` hook as a
save-state load. `f13_host.c` tells them apart by reading the state panel
mode with `cyc_state_ui_status()` while the restore runs: the rewind browser
reports `"state_panel":"rewind"`. Without recomp-ui (headless), every state
load takes the save-state path.

Focused tests (MSYS2 UCRT64 GCC, `-Wall -Wextra`):

- `tests/test_cheats.c` with the real `f13_achievements.c`, `f13_host.c` and
  `-DCYC_WITH_RECOMP_UI` (stub for `cyc_state_ui_status()`):
  `PASS: all 101 cheat checks passed` (up from 82).
  New checks cover the marker row, its key, type and eight choices, the
  read-only callbacks, the marker value after menu cheat changes, the
  save-state and rewind reasons, the combined reasons, reset cheats keeping
  the marker, power-on clearing it, the reasons sent for save-state and
  rewind, and the host routing of the `rewind` panel mode to reason `rewind`
  and the `states` and `closed` modes to reason `save_state`.
- `tests/test_achievements.c`: `PASS: all achievement transitions passed`,
  with added checks for the `save_state`, `rewind` and `cheats` reasons, a
  rewind baseline that emits no old events, live events after rewind, and
  power-on clearing the reasons.

`build_qa` and `build_headless` were rebuilt from this tree and linked with
exit 0.

Live QA (`build_qa`, TCP, paused, stepped frames, `RL_ACH_TEST`): a fresh
process stepped 30 frames from power-on with no state load. Opening the menu
and entering Cheats showed the `Unlocks` row as `Ranked` with the marker
description, and Infinite health `Off`. Accept on the marker and Right did
nothing: the UI screenshots before and after were pixel-identical. Toggling
Infinite health On showed `Casual: cheats` and `Saved`; Off kept
`Casual: cheats`. After closing the menu, loading `local/explore/base.state`
through TCP `load_state` and stepping 16 frames, Cheats showed
`Casual: cheats, save state`. F8 opened the rewind panel (`rewind_count` 6);
Left chose an earlier moment and Return resumed it at QA frame 1185. The
panel closed and Cheats showed
`Casual: cheats, save state, rewind`. The Test Mode log recorded, in order,
`From now on unlocks count as Casual (cheats)`, then `Save loaded` and
`... (save_state)`, then `Save loaded` and `... (rewind)`. UI screenshots
were reviewed outside the repository and were deleted.

F7 save-state slot browser check (same day, `build_qa`, TCP, paused, stepped
frames, `RL_ACH_TEST`): a fresh process stepped 30 frames from power-on with
no input, state load or cheat. F7 opened the save-state browser (state
panel `states`) at frame 30, and S saved slot 01
(`build_qa/saves/Friday the 13th (USA).slot01.cycstate` and its `.thumb`
file). Escape closed the browser without loading a state; the Test Mode log
had no Casual line at this point. After stepping 60 frames to frame 90, F7
reopened the browser and Return loaded slot 01: the log recorded
`Save loaded` and one `From now on unlocks count as Casual (save_state)`, with
no cheats or rewind line, and the game returned to frame 30 (`State loaded`).
Opening the runtime menu and entering Cheats showed the `Unlocks` row as
`Casual: save state` with Infinite health `Off`. The state panel was in
`states` mode when the load ran (not `rewind`), so the host took the
save-state path. The slot files and screenshot were deleted.

Not verified for the Casual marker:

- The marker was not checked inside RecompLauncher; Test Mode was used. The
  reasons sent on the pipe are the same calls.
- The headless host has no rewind panel; only the save-state reason path
  exists there.

## Release package

`tools/package.ps1 -Rom "../Friday the 13th (USA).nes" -Version 1.2.0`
built `release/Friday13thRecomp-v1.2.0-Windows-x64.zip` from the committed
tree that carries this record: the 1.2.0 version bump with the cheat menu
(`64a89b0`, `03b6b64`) plus the Casual marker (`58b1958`). It replaces the
1.1.1 package. `BUILD.json` records the commit of this record with
`dirty: false`, because the package was built from a clean tree. The zip
contains no `.nes` file, generated C, saves, state files, logs, `config.ini`
or PDB. Its `README.md`, `LICENSE`, `recomplauncher.json`,
`docs/VALIDATION.md` and the RecompAchievements, rcheevos and cJSON license
files match the repository files. The package is built from this 2026-12-21
validation record. The release executable reports version 1.2.0 when it
connects to a fake launcher, its binary contains the Casual marker choice
strings, and Test Mode with `local/route_b.txt` unlocks `arrive_at_camp` with
no `PROBLEM` line. The built-in launcher window was not rechecked in this
pass; the 1.0.1 launcher check is above.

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
