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
| boot | 600 | boot, title screen | 97.7% (before seeds) |
| route_a | 1,200 | title, copyright, map, counselor select, cabin text | 100.0% |
| route_b | 3,000 | title, map, field, path, cabin interior, action menu, banter | 100.0% |
| route_c | 4,000 | title, map, Mark, field, cabin, action menu, forest path, fireplace | 100.0% |
| route_d | 24,000 | long loop: field, cabins, action menu, map | 100.0% |

After the first seed pass, `cyc_seeds.txt` holds 4,471 lines (addresses only).
All routes above then report 0 interpreted ROM cycles, 0 interpreted RAM
cycles and 0 captured RAM code. The recompiler log reports 838 instructions
from static discovery before seeds; the seeded build compiles the rest of the
code reached by the routes.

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
  "ROM verified", the file name, Player 1 / Player 2 tabs, Keyboard
  connected, the Skip launcher on boot box and the Play button.
- DPI: before `f13_host.c` was added, the game window rendered at 2560x1440
  (Windows 150% scaling) and Windows stretched it. With the per-monitor DPI
  hints in `f13_host.c` the drawable is 3840x2160.

## Not verified

- NVIDIA GPU: this PC has an AMD Radeon RX 7900 XTX only. The renderer is
  SDL2's Direct3D path with no vendor-specific code, but it was not run on
  NVIDIA hardware.
- Switch Pro and Xbox controllers: only a DualSense Edge was connected. SDL2
  2.32.10 has built-in mappings for all three families; the other two were not
  tested with physical pads.
- RecompLauncher Developer tab: `recomplauncher.json` was validated against
  the official schema at recomplauncher.com (0 errors). The installed
  RecompLauncher is 0.95 Beta 2, whose Settings page has no Developers section
  (the developer guide describes a newer version), so the local build was not
  added and the Developer tab check was not run.
- Full playthrough: lake/boat, Jason fights, other counselors' late-game
  scenes and 2-player mode were not reached by the automated routes. Code not
  in `cyc_seeds.txt` runs in the engine's interpreter; add addresses from
  `--miss-log` to `cyc_seeds.txt` to compile them natively.
- Linux and macOS builds were not made.
