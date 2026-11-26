# Daytona USA 2: technical notes

The working log of the Daytona USA 2 port (Power Edition, and the original,
Battle on the Edge): how it is built,
what was found, how to test it, and what is next. **Read it in every new
session**, and add each finding here as it is made.
Until 2026-11-19 the work was the `daytona2pe` branch of SegaRally2Native;
this repository was split from it with its history. How to build it, its keys and its settings for a player are in
[DAYTONA2.md](DAYTONA2.md).

## Status

A whole game cycle works: boot, the protection, the attract, a coin,
START, the course, car and AT/MT selects, the rolling start, a race with its
HUD and pit stops, the time running out, GAME OVER, the name entry, the
results, and back to the attract. The TEST menu works, all its screens
included. A launch menu (placeholder art) with the picture, sound and
controls settings and the arcade's operator settings. The colours match Supermodel 0.4 within about 3%. No race has been
finished yet: every race so far ended with the time running out.

**One program since 2026-11-23: `Daytona2PE`.** Battle on the Edge
(`daytona2`, the original) was built as a program of its own, `Daytona2BOTE`,
from 2026-11-19 (its attract and a race on Astro Waterfall Speedway, no
missing functions), with a GAME choice between the two programs on the main
menu and the GAME tab, each its own logo and menu colour. With its dome in
Power Edition (below) it was dropped at the user's wish: its ROM is read
for the dome and its code translated for `tools/transplant.py`, nothing
else. The notes below about BOTE's own runs are kept as found. A container
build (`tools/build_ubuntu24.sh`) packages the game for a machine with an
older glibc.

The flickering joints in races (the frame interpolation's unpaired
vertices) are fixed (2026-11-19), and confirmed cured by eye on the Bazzite
PC (2026-11-20). The waterfalls' flicker
(the game cross-fades the rock behind them over the Real3D's two
translucent layers; the renderer blended it over the water and had one
layer) is fixed (2026-11-20), and confirmed cured by eye on the laptop (2026-11-20). A first start (a blank
EEPROM) now goes straight to the attract as a single cabinet, with no
NETWORK BOARD NOT PRESENT (2026-11-20). In a wide window the sliding
banners (ROLLING START!!, RESULTS' "40th") cross the whole window instead of
appearing at the 4:3 edges with their edge columns smeared outwards, and a
pad's or wheel's START is the game's START outside a race (held: the pause
menu) and the pause menu in a race (2026-11-20; the banners checked in
captures, START not yet with a real pad). In a race the HUD spreads to the
sides of a wide window (2026-11-20; checked in captures of both games).

Under way on the branch `bote-course-in-pe` (2026-11-23): Battle on the
Edge's dome (its BEGINNER course, the only course PE lacks) inside Power
Edition ([DOME_PLAN.md](DOME_PLAN.md)). A proof of concept (`LW_DOME=1`)
draws the dome in PE's race with PE's car and HUD: its scenery, roof,
billboards, waterfalls and course map (BOTE's object code moved into PE's
program, tools/transplant.py); the rock behind the waterfalls and some
roof pieces are still missing (The courses of the two games, the proof of
concept). Offered
(2026-11-23, no longer hidden): VIEW held as BEGINNER is chosen on the
course select gives the dome; the GAME tab setting makes it the default.
`LW_DOME=0` leaves it out.

Linked cabinets work (2026-11-22, `--link`; The network board): two copies
of either game on one PC linked, the attract and the selects together and
a race of two. Between two PCs (the laptop and the Bazzite PC): linked both
ways at once, through the attract and the selects, but each raced alone;
the joining PC now takes the master's settings (one suspect; not yet
retried between the PCs).

## Build

- One program (`src/runtime/game_set.h`): `dayto2pe` (Power Edition),
  `Daytona2PE`. `D2_SET` (game_set.h) names its ROM folder `data/dayto2pe/`,
  its EEPROM `save/eeprom_dayto2pe.bin` and its missing-functions log;
  `GEN_DIR` is `build/gen_dayto2pe`. Until 2026-11-23 CMake's `D2_SET` also
  built `Daytona2BOTE` from `daytona2`.
- `./build.sh [pe] [zips]`: the zips given are extracted (either set);
  Power Edition is built:
  1. `tools/romtool.py` extracts the ROM to `data/<set>/` (the first time),
     recognising the set by its chips' CRCs and writing `data/<set>/game.txt`
     (`romtool.py --which zip` names a zip's set, so the zips given can be in
     any order).
  2. `tools/recomp.py data/<set>/crom.bin build/gen_<set>` translates the
     PowerPC code to C++ (the set's settings in `tools/games.py`; functions
     only reached through pointers in `tools/extra_entries_<set>.txt`).
  3. CMake configures `build/dayto2pe/` with `GEN_DIR`.
  4. The program is copied to the project's folder; then (once per run) the
     unit tests are built and run (`ctest`).
  It also moves the earlier layouts' files once: a flat `data/` to
  `data/<set>/`, `save/eeprom.bin` to `save/eeprom_dayto2pe.bin`, and the
  former `daytona2/` run folder's ROM and EEPROM; and it removes a
  `Daytona2BOTE` left from before. With `data/daytona2/` (Battle on the
  Edge's ROM) it then translates BOTE (`build/gen_daytona2`, not built)
  for `tools/transplant.py`, and builds Power Edition again when the
  dome's objects changed.
- For a change to the runtime only (`src/`):
  `cmake --build build/dayto2pe --target Daytona2 && cp build/dayto2pe/Daytona2PE .`
  or `./build.sh`.
  Re-run the script after a change to `tools/` (the analysis or the
  translation).
- The menu's GAME row (`Frontend::GAME`, shown when `other_game_program()`
  finds the other set's program next to this one) picks the game; PLAY with
  the other one chosen ends this program in order and starts the other with
  `--play` (`start_other_game`: `execv`, `CreateProcess` on Windows), which
  chooses PLAY at once. PLAY saves the game in `save/settings.ini`
  (`game = <set>`); at launch, with the menu and without `--play`, a program
  whose set is not that one starts the other's program in its place (before
  its window opens). Each game's logo: `<set>_logo.png`, else `logo.png`,
  fitted in `LOGO_MAX_W` by `LOGO_MAX_H` (`Frontend::logo_rect`), the
  entries below `logo_bottom()`.
- The project's folder is the run folder of both. Ignored by git: the
  extracted ROMs (`data/`), the programs, the settings and EEPROMs
  (`save/`), the captures and dumps (`out/`), `roms/`, `build/`. Every path
  a program uses is relative to it; started from another folder, a program
  changes to its own folder when its `data/<set>/crom.bin` is there
  (`enter_game_folder`, `app_files.cpp`; not with `--data` or `--rom`).
- **Portable Linux package** (until 2026-11-26 `tools/build_bazzite.sh`),
  `tools/build_ubuntu24.sh [zips]`, kept apart from `build.sh` and run only
  for a package to copy to another machine. A program asks for the glibc it was built against: built on this
  Arch machine (glibc 2.44) it needs `GLIBC_2.43` (`acosf`, `sqrtf`... moved
  to a new version), more than Bazzite's Fedora base (and most other distributions) has, and
  it would not start there. So `build.sh` runs in an Ubuntu 24.04 container (Docker or
  Podman; glibc 2.39, GCC 13, CMake 3.28) with `D2_BUILD_DIR=build/ubuntu24`
  and `D2_INSTALL=0` (its own build and generated-code folders; this
  machine's programs are not replaced). The programs link only `libc`,
  `libm` and `ld-linux` (libstdc++ and SDL3 are inside; Vulkan, X11/Wayland,
  PipeWire/Pulse are opened at run time), so glibc 2.39 is all a machine
  needs, with a Vulkan 1.3 driver. The package, `dist/Daytona2Native/`
  and `dist/Daytona2Native.tar.gz`: the programs (stripped), `data/<set>/` (the ROMs:
  for your own use, not for sharing), `res/`, `textures/`,
  `third_party/fonts/` and `third_party/menu/` (the art), and
  `daytona-usa-2.sh`, which starts the game last played from its own folder
  (Steam: Add a Non-Steam Game). Adapted from Sega Rally 2 Native's
  `tools/build_portable_linux.sh`.
- Sega Rally 2 is gone from this repository: the game detection
  (`g_game`, `is_srally2()`), its ROM set, build scripts, HD HUD and livery
  textures and their tools were removed on 2026-11-19; on 2026-11-26 the
  code Daytona never ran: the achievements and statistics (`stats.cpp`,
  the toast and its attract credit), the news and update check, the splash
  video, the menu's RECORDS, DEBUG and PLAY pages, the DUST particles
  (`r3d_dust.cpp` and its shader code), the scene fixes behind
  `set_sr2_tweaks` (the player's car found, set down and smoothed, the blob
  shadows hidden, the scenery and actors settled), Sega Rally 2's game hooks
  in runtime.cpp (its sequence, selects, DEBUG race and time, the unseen run
  to SELECT GAME: never called), the HD HUD / HD LIVERIES / difficulty
  settings and their flags. Kept: the replacement packs (`TexturePack`,
  `Pack2D`, `SkyPack`, `TextHD`), loaded when `textures/` has files of your
  own; the renderer's car paint shading (`R3D_CAR`, `R3D_ACTOR` in the
  shaders) is still there but nothing marks those polygons any more.

## What differs from Sega Rally 2

| | Sega Rally 2 | Daytona USA 2 PE | Where |
|---|---|---|---|
| ROM set | `srally2` | `dayto2pe` and `daytona2`, recognised by CRC | `tools/romtool.py` (writes `data/<set>/game.txt`, which `build.sh` checks) |
| Board | Model 3 Step 2.0 | Step 2.1 | |
| Boot | copies 2 MB of the CROM to RAM | Sega's generic boot ROM: 1 MB from `0xFFE00000` | `tools/games.py` |
| Program | runs as is | a small kernel: MMU (identity mapped), system calls, `rfi` into the program at `0x1540` | `rt_rfi`, `rt_sc`, `exception()` |
| Indirect jumps | | `blr` used as a jump (a constant or a table in LR) | `analyze.py`: `constant_lr`, `computed_lr` |
| Banked CROM | 8 MB banks one after the other | 32 MB per group of four chips, half filled; a second window at `0xC3000000` (MAME's map agrees) | `bank_offset()` in `runtime.cpp` |
| Security board | not used | 315-5881 decrypts a block of the program at power on and checks itself every frame | `crypt5881.*`, `tools/crypt5881.py` |
| Sound samples | 8 MB | 16 MB, bank switched | `SoundBoard::sample_offset` |
| Operator settings | | defaults to a linked twin cabinet: LINK ID kept at SINGLE | `dayto2pe_single_cabinet()` in `app.cpp`, `d2_single_cabinet()` in `runtime.cpp` |
| Return addresses | | a function keeps an address inside its own loop in a register and goes back with `mtlr rX ; bgelr` | `analyze.py`: `saved_constant_lr` |
| FPSCR | never read | its square root and atan2 read the result class (FPRF) with `mcrfs` | `recomp.py`: `fprf_before`; `set_fprf` |
| Controls | VIEW, hand brake, shifter as an index | four VIEW buttons, a bit per gear (MAME) | `Inputs::player_port` |

**The VIEW button** (2026-11-23): one key (V) and one pad button (north)
for the cabinet's four. The view in use is `0x1052C3` in both programs (0-3
for VIEW 1-4; VIEW 1 the bonnet, the race starts on VIEW 3; found by
pressing each VIEW bit in a race and comparing RAM dumps). A press of VIEW
holds the next one's bit for 6 frames (`view_frame`, runtime.cpp, the game
thread; `Inputs::view_bits`); checked in a race, five presses: 2, 3, 0, 1,
2, 3.
| Function pointers | after a blr, `stwu` prologue | objects keep callbacks that start with `addi r1,r1,-N` or right after a stack pop, and "go on from here" pointers | `analyze.py`: `looks_like_function` |
| 2D layers | copied at the start of VBlank | copied at its end: the VBlank interrupt rewrites them | `rt_event`, `video_snapshot` |
| Picture | its own looks and scene fixes | as the hardware: none of them (the fixes removed), sun clamp off | `app.cpp`: `set_sun_clamp` |
| Widescreen HUD | the 2D layer split towards the screen's corners (the rev counter's needle says when) | split to the sides during a player's race (`d2_in_race`), its own bands' rows | `compose_2d` in `app.cpp`, compose.frag, `record_world` |

## Findings

### The protection

At power on, `fn_0007BA18` builds code at `0x55D000` (XOR `0x98`); it hands
a block to the 315-5881 (key `0x29222CC4`, from MAME) and runs what comes
back at `0x55D800` from the main loop (`0x0009A39C`) every frame. That code
has the chip decrypt a text again and stops the game if it is wrong. The
static analysis decrypts both (`games.py`), so they are translated like the
rest; the runtime's chip decrypts for real. The decryption is MAME's
(BSD-3, credited), ported to Python and C++.

### The network board

The EEPROM's defaults make it the master of a linked pair of cabinets. With
no network board it shows CANCELLED / NETWORK BOARD NOT PRESENT and
restarts itself, for ever. The runtime keeps LINK ID at SINGLE, as an
operator would set it in the TEST menu, in two places:

- At start-up, in an EEPROM the game has already written
  (`dayto2pe_single_cabinet()`, `app.cpp`).
- Every frame (`d2_single_cabinet()`, `runtime.cpp`), for a blank EEPROM: a
  first run, as on a fresh install (reported 2026-11-20 on the Bazzite PC,
  where it needed F2 and LINK ID SINGLE by hand). From a blank EEPROM the
  game writes its defaults at about frame 117 (BOTE) or 119 (PE), shows them
  (LINK ID MASTER, CAR NUMBER 1), and at about frame 600 finds no network
  board. Its own restart reads the EEPROM again but the program does not
  start again, so the start-up check never saw them. The watch sets LINK ID
  in the EEPROM and in the game's two RAM copies (`0x10018C + 0x12` and
  `0x1001C6 + 0x12`, when they hold the old value) the frame the defaults
  appear. The power-on screen then already shows LINK ID SINGLE, and the
  game goes on to the attract with no error. Checked on both games from a
  deleted `save/eeprom_<set>.bin` (`LW_SHOTS=100,0,1600`); the EEPROM left
  behind has a valid CRC, both copies at SINGLE, and the next start needs
  no change (the game writes the whole EEPROM within one frame).
- LINK ID MASTER or SLAVE chosen in the TEST menu is put back to SINGLE the
  same way. With `--link` the same two places set it to MASTER (`--link
  host`) or SLAVE (`--link ADDRESS`) instead (`net_board_link_id()`).

**Linked cabinets (`--link`, 2026-11-22).** `net_board.cpp` gives the game
a network board, and two copies of the game race each other through the
game's own link code: checked on this PC with two copies (the second in a
folder of its own, Testing), in both games, through the attract (UP TO 2
PLAYERS MAY RACE AT ONCE, THIS SEAT IS AVAILABLE FOR PLAY), the selects
together, and a race of two with each car on the other's screen and map.
Written from the game's code and Supermodel's description of the board's
behaviour (`Src/Model3/SimNetBoard.cpp`, a simulation of the board's
68000; GPL, so not copied: this port is MIT); the link between the PCs is
this port's own.

The board on the bus (`0xC0000000`-`0xC003FFFF`; the game's accesses are
32-bit, mostly `lwbrx`/`stwbrx`):

| Address | What |
|---|---|
| `0xC0000000`-`0xC000FFFF` | shared memory, two 64 KB banks: the game sees one while the board fills the other, swapped every frame. The game's byte A is the board's byte A ^ 2 (the 68000's halves) |
| `0xC0010000` | register 0x00: the interrupt acknowledge (bit 0 set by the board for each command; the game clears it) |
| `0xC0010110`, `0xC0010114` | registers 0x88 and 0x8A: status words (below) |
| `0xC0010180` | register 0xC0: the 68000 running (0 stops and resets it) |
| `0xC0020000`.. | the board's program memory, one 16-bit word in each 32-bit word (the value in its first two bytes, low byte first): the game uploads the program from `0xFFFF8000` at boot (`0x4820`), and its link settings at `0xC0020800`/`804`/`808`: 0 master or 1 slave (from LINK ID's table at `0xE3680`: SINGLE 0, MASTER 0, SLAVE 1, LIVE 1), the shared area's size and a cabinet's block size (`0x12DA4`; for the link, up to 0x12 + 1 cabinets of 0x350 bytes) |

The game's side, in Power Edition (BOTE's is the same board):

- Board present (`0x479C`, at boot): a word of shared memory written and
  read back (`0x55555555`, `0xAAAAAAAA`). Open bus fails it, and with LINK
  ID SINGLE the game never looks again (`0x737B90` the LINK ID in RAM).
- The self test (`0x18714`): commands through register 0x88 (`0x186D0`:
  the command `<< 12 | 0x8000`, wait for the acknowledge, then for 0x8000
  to clear; the low 12 bits left are the result, 0 good) and a 64 KB test
  of the shared memory (`0x12EE4`); then command 7 (`0xF000`) starts the
  link.
- The wait (`0x93EC4`, a loop a frame): status 0x88's low byte must change
  every frame (still for 0x1C frames: a dead board), until 0x8A says
  linked (bits 13-15 = 1). Then 0x8A's low 5 bits are this cabinet's
  number + 1 (`0x10062B`), the next 5 the number of cabinets
  (`0x10062A`); more than 0x12: OVER 18 NODES ERROR; bit 11: NO CARRIER!
  CHECK NETWORK CABLE. It then waits 0x11D frames more (the screen says
  THIS IS MASTER CONTROLLER / SLAVE MACHINE).
- Racing: each cabinet writes its block at `0xC0000100` and finds the
  others' after it, the k-th block being the cabinet k places before it on
  the ring (the last, its own coming back).
- Each linked cabinet needs a CAR NUMBER of its own (the block's 0x13, 0 =
  car 1; ERROR: MULTIPLE CAR_NUMBER (1) otherwise, seen the first time).
  The runtime sets it to the link's numbering (the master 1) in the two RAM
  copies only, so the EEPROM keeps the player's own.
- Settings that differ between the cabinets: between the laptop and the
  Bazzite PC (2026-11-22) each player raced alone, behind the CPU cars, the
  other not seen. Not confirmed why: the two EEPROMs' settings may differ
  (not checked), or the second START came after the join window (below).
  Real operators set linked cabinets alike; here a joining PC therefore runs the master's COUNTRY, DIFFICULTY,
  GAME MODE, RANKING MODE and laps (`0x0C 0x15 0x17 0x1C 0x1F-0x21`): the
  master's `d2_single_cabinet()` gives them to the board every frame, the
  board sends them (SETS) after WELC and whenever they change, before
  that frame's RING, and the joining PC writes them into both RAM copies
  (not its EEPROM). Checked with the master poked to COUNTRY USA and the
  other at JAPAN: the other's log reads `[link] the master's settings:
  COUNTRY 2 ...` at the frame it linked, and its entry screen is in
  English.
- The join window: when one linked player starts, the others' screens show
  WAITING FOR YOUR ENTRY! Closing entry in N seconds (from about 15). A
  START after it gives a race of one's own (the late start in the run
  above, 150-250 frames after the first, joined).
- `--link` writes LINK ID MASTER or SLAVE into the EEPROM at start-up (the
  game reads it at boot); the next start without `--link` puts SINGLE back.

The board (`net_board.cpp`), once the game has started it: command 7
acknowledged, every command answering 0; while waiting, 0x88 counts up
every frame; with all the cabinets in, 0x8A = `0x2021 + (n - 1) * 0x20 +
index` and the header words at the start of the shared memory as
Supermodel's simulation writes them. Then every frame: its counter at 6,
its block sent, the others' received into the blocks after it, the banks
swapped. A link that fails sets 0x8A to 0x40 (the game's link broken); the
game then races on alone (seen: the other copy stopped mid-race).

The link between the PCs (TCP, port 7700, `--link-port`): a star, not the
cabinets' ring. The master (`--link host[:N]`, N cabinets in all, 2 by
default, up to 8 here) listens; the others (`--link ADDRESS`) connect, and
once their game has started the link send HELO (a version, the game set,
so PE and BOTE never meet, nor builds of another link version: 2 since
SETS). With all N in, the master numbers them in the order they came
(WELC) and sends its shared settings (SETS, again whenever they change,
before that frame's RING). Every frame each sends its block (DATA) and
waits for the master's RING: for each cabinet the blocks in its ring
order. A joining PC turned away is told why (FULL: the master has all its
cabinets; DIFF: another game or version). So the game frames go in step: a
copy waits for the others (one round trip a frame), which on a LAN is well
under a millisecond but over the internet would slow the whole game down
(Next).

Between two PCs (2026-11-22, the laptop hosting the Bazzite PC, then the
other way round, over the home network): each joined in under a second,
with no firewall change on either (Bazzite hosting too: its firewall let
port 7700 in). The joining PC got CAR NUMBER 2, both went through the linked
attract and the selects, and the race started (`[race] on`). Findings:

- **The slowest PC sets everyone's speed.** The race stuttered on both
  screens: the laptop (Intel HD 620, 4 threads) ran at 28-35 game frames a
  second linked, and the Bazzite PC with it. Alone, the same race on the
  laptop ran at 23-31 (pictures 13-21 a second), so the link cost nothing:
  the laptop was **on battery**, its CPU held back by the power profile (on
  mains it reads `balance_performance` and the user saw it run better at
  once). The game is mostly CPU work (the game thread and the scene's
  preparation, 30-60 ms a frame on battery), so lower graphics settings do
  not help. Linked play wants every PC able to run the game at full speed
  alone.
- **Each raced alone**, both at the back behind the CPU cars, the other's
  car never seen, on both screens. Not reproduced with two copies on one
  PC, even with the second START 150-250 frames after the first: there
  the second sees WAITING FOR YOUR ENTRY! Closing entry in N seconds (from
  about 15), joins, and the race is of two (the other's car beside it,
  positions 1 and 2). Two suspects, neither confirmed: the PCs' settings
  differing (taken care of since by SETS, above), or the second START
  after the entry closed.
- Pausing the host (Esc) stops the game on both, as expected.

### The black screen after the boot

Three translation gaps:

1. `fn_00026298` jumped back into its loop with `mtlr r31 ; bgelr`, which was
   translated as a return: its stack frame was never popped and the callers
   restored the wrong registers (found with `LW_SP_CHECK=1`).
2. The square root (`fn_0000D358`) and atan2 (`fn_0000C6F0`) classify their
   arguments from FPSCR (`frsp` then `mcrfs`). With FPRF never set, a loop
   that searches the course with the square root never ended, and the
   attract stayed on its black fade.
3. With atan2's signs wrong, the camera's left/right and top/bottom angles
   came out equal and its projection infinite (found with `LW_WATCH_STORES`).

The shifter was also read wrong (Sega Rally 2's format reads as first and
third gear at once); the controls now follow MAME's layout for Daytona.

### Untranslated code reached through pointers

The pit stop froze: its step is only reached through a stored function
pointer, in a form Daytona's compiler uses that the analysis did not
recognise (`looks_like_function`). Fixing that pattern found six missed
functions. A replay of a 12,000-frame session then hit no untranslated code.
Those the analysis still cannot see (a race's `0x3F7DC`, the pit stop's
`0x89DC0`, ...) are listed in `tools/extra_entries_dayto2pe.txt`. If a new
screen freezes, suspect this first: the runtime appends each call to an
untranslated address to `out/missing_<set>.txt`; add it to that list and rebuild
with the script.

### The select titles cut apart

Sega Rally 2's widescreen HUD split looks for lit pixels where its TOTAL
TIME and POSITION labels are; Daytona's select titles light the same spots,
so "CAR SELECT" was cut in two. The split is now Sega Rally 2 only.

### The colours

- Sega Rally 2's looks (warmer sun, HDR, bloom, haze, ambient occlusion,
  global illumination, traced shadows and reflections) are off for Daytona;
  each can be turned on from the command line (`--sun`, `--hdr`,
  `--shadows`, ...).
- In the menu (2026-11-26): SUN and RT REFLECTIONS are not offered (SUN is
  `--sun` only; the reflections are always off, `app.cpp`). SUN raises the sun's contrast and, with
  the sun clamp off, leaves the faces turned from it almost black (the
  dome's walls and rocks); the reflections are drawn only on `R3D_CAR` /
  `R3D_ACTOR` polygons, which only Sega Rally 2's scene fixes (removed) marked. SUN SHADOWS stays:
  the shadow map, and the traced shadows (`shadow_frame_`: ray tracing
  replaces the map's lookup only when SUN SHADOWS is on). Measured on a
  replayed frame of each BEGINNER (pixels changed by more than 2%):
  SUN 3-4%, BLOOM 2%, HAZE 0.8%, AO 0.4%, HDR 0.2%, SUN SHADOWS under 0.1%
  (the casters are the world viewport's, up to 35 above the ground: little
  on an oval). With software ray tracing (lavapipe, below): traced AO 0.4-1%
  over the depth AO, GI LOW 0.8-2% (a faint bounced tint), traced shadows
  under 0.02% (no shadow to trace in either frame: still to check on a
  frame with one, and whether the game's own shadow under the cars then
  doubles with the traced one: Sega Rally 2's `set_hide_blob_shadows` is
  gone).
- Its scene fixes (`set_sr2_tweaks`, removed 2026-11-26) were off too: the
  paint's shine layer they left out is what Daytona's fire and explosions
  look like, and the fill light, clear coat, cars set on the road, blob
  shadows and contrast curve were tuned for Sega Rally 2's scenes.
- The Real3D's sun clamp is off on Daytona: surfaces turned away from the sun
  get less than the ambient light (the roll cage is black).
  `R3D_UNCLAMPED_SUN`, set per game; the hardware takes it from a JTAG mode
  word (Supermodel: the Mars ASIC's, bit 0x40000), not decoded yet.
- The pastel, checkered backgrounds of the selects are genuine (Supermodel
  shows them the same).
- The window's swapchain asks for sRGB explicitly. On Wayland the driver
  offers HDR10 among others, and taking the last format offered gave an
  over-saturated picture (Sega Rally 2 too). The log line
  `[video] swapchain: format 44, colour space 0` means sRGB.

### The flickering joints and waterfalls (frame interpolation)

Reported 2026-11-19: in a race, joints between polygons flickered and some
scenery (Astro Waterfall Speedway's waterfalls) flickered, in the window, on
this laptop and on the Bazzite PC. Cause: the frame interpolation, not the
3D drawing itself.

- The board makes about 57.5 frames a second; with MOTION SMOOTH (the
  default) the window shows images between two game frames: each vertex is
  drawn between where it was in the previous frame (`R3DVertex::prev`) and
  where it is now (`r3d.vert`, `mix(in_prev, in_pos, ...)`). A vertex finds
  its partner in the previous frame by its key (scene path, model instance,
  polygon, corner) in `R3DSceneBuilder::link_previous` (`r3d_scene.cpp`).
- A vertex without a partner was left where this frame has it
  (`prev = pos`), while its neighbours were drawn part of the way back. Two
  kinds of them, seen with `LW_UNPAIRED=1` (below) in a race on both
  games: the **waterfalls** have no partner at all (new polygon keys every
  frame: the game draws them anew each frame) and jumped against the rock;
  **the road, wall and grass near the camera** had their partners rejected
  by the check that a vertex moved less than `0.25 * max(1, |z|)` since the
  last frame, which at 250 km/h (about 1.2 units a frame) fails within a few
  units of the camera. The near road was drawn un-interpolated and the road
  beyond it interpolated, so the joint between them opened and closed:
  "where polygons meet they flicker". Power Edition's stands and long
  stretches of its road were unpaired the same way.
- Never in a capture: `--shot` and `LW_SHOTS` turn the interpolation off,
  so they only ever saved whole game frames. `LW_INTERP=T` draws every image
  at a fixed point between the frames, captures included, which shows it.
- Fix (`link_previous`): each model instance keeps its model-to-view matrix
  (`R3DInstance::mat`); a model drawn in both frames has its own motion
  (`frame_motion`: before x now^-1), and each viewport has a camera motion,
  the one most of its models agree on (16 candidates tried against up to
  256 models' origins). Every vertex gets a guess of its previous place from
  its model's motion (or its viewport's camera motion); its own partner is
  taken when it is within the old limit of that guess, else the guess is
  used. A camera cut (the camera turned over 30 degrees or moved more than a
  quarter of its models' median distance in one frame) gives no camera
  motion: not interpolated, as before. A model's own motion is ignored when
  it is more than a frame's travel from what the camera motion explains (a
  reused key). The cars' viewport has no common motion (each car its own),
  which is right. Wheels that turn more than 30 degrees a frame keep their
  earlier handling (`spinning_`).
- Checked: the unpaired vertices (`LW_UNPAIRED=2`) in races of both games
  are only sparks and tyre smoke (new every frame, drawn where the game puts
  them); a recorded film replayed at `LW_INTERP=0.5` through the old and the
  new build (the same game frames): the old one tears the wall beside the
  car into offset blocks and shifts the waterfalls against the cliffs, the
  new one does not; the attract's crash replays (a fast-panning trackside
  camera) are interpolated and their cuts are not. Cost: the pairing stage
  went from 5.5 to 6.2 ms a game frame on this laptop (`LW_FRAMELOG`, the
  `pair` column); the whole build 16.5 to 16.7 ms (noise).
- The attract's burning car (Power Edition, reported 2026-11-21: "when
  the car crashes and they get the fire extinguishers out the car model
  jitters around a lot", about frames 3040-3150 of a `--no-menu` run): with
  `LW_INTERP=0.5` the car was drawn lower and misshapen on every image,
  without it steady (RMSE against the unsmoothed frames 8000-10000, after
  the fix about 3500, the flames). Not a key reused or a model swapped
  under its key (both logged: none). The camera's motion is a vote of the
  models' own motions, and in that shot the flames and smoke, many models
  rising together, won it against the still camera; the car's own motion
  (none) was then more than a frame's travel from the "camera's" and
  thrown out, and the car took the flames' motion. Fix: a model's own
  motion is also kept when it moves the model no more than a frame's
  travel at all (a reused key flings it much further). Races of both games
  at `LW_INTERP=0.5` checked after it: walls and waterfalls as before.
- Also ruled out on the way: Real3D layered polygons (h6 bit 3, decals
  drawn with a stencil) and high-priority polygons (h6 bit 4), which the
  scene builder ignores: Daytona sets neither (counted over a whole race of
  Battle on the Edge: 0 of 5,000-19,000 polygons a frame).

### The waterfalls (Astro Waterfall Speedway): rock drawn over the water

Reported 2026-11-19 with the joints, and still there on the Bazzite PC after
the interpolation fix, with MOTION SMOOTH and ORIGINAL alike. The user's
screen recordings (2026-11-20, `out/screencaputre/`, this laptop) showed it:
for about half a second as the car comes round to face them (07"16 to
07"49 of the first lap with the race recipe), the two middle waterfalls
turn to rock with the water faint behind it, in bands, with blue patches.

- **Cause: the game fades scenery in, and the renderer blended it over the
  water in front.** As the rock behind the waterfalls comes into view the
  game draws it see-through for about 30 frames (polygon alpha 0x5B and
  0xA4; textures `06980200`, `06980280`, `049c0380`, some 540 polygons in
  viewport 10 at 270-345 units, flags `TEXTURED | SMOOTH_U | SMOOTH_V`: no
  texture alpha). The waterfalls (about 230 units) are texture-alpha
  polygons: their see-through texels are drawn in the translucent pass,
  which blended in list order with no depth written, and only see-through
  surfaces that are not effects (no texture alpha, alpha test or self-lit)
  had the Real3D's "nearest one only" rule (spec 7.2) through a depth
  pre-pass. The fading rock comes later in the list than the water, passed
  the depth test (its own depth, from the pre-pass) and was blended over
  the nearer water.
- **Fix** (`R3DRenderer::record_world`, `draw_translucent`): in each
  viewport the see-through surfaces that are not effects are drawn first,
  then the effects (and the car shadows' blobs) in list order. An effect in
  front of a see-through surface now blends over it; one behind it stays
  hidden, as before.
- Why it was missed: every earlier capture stopped at 06"98, half a second
  before the fade; nothing about it depends on the interpolation (a film
  replayed with `--no-interp` shows it). Found by filming 07"00-07"40
  (`LW_SLOW=6,4290 LW_FILM=7510,40`, `--shot 4345`), and the scene dumps of
  a good and a bad frame (`--replay <one snapshot> --shot 1`, then the
  polygons of viewport 10 by texture).
- Checked: the film replayed through the fix: the water whole in every
  frame; the earlier film (06"46-07"10, the car scraping the wall:
  sparks) the same as before to within a pixel; a Power Edition race
  (sparks, smoke, the cars' shadows) looks as before; live images
  (`LW_SHOTS` without `--shot`, so interpolated) past the waterfalls.
- **Then the blue: the fade is a cross-fade over the two translucent
  layers** (reported again 2026-11-20 with two more recordings: blue
  patches, and at a slower speed the rock behind the big waterfall coming
  and going from image to image). The incoming rock is on layer B (h6 bit
  17 set) at 0x5B (36%), the outgoing on layer A at 0xA4 (64%): the
  alphas add up to 1. The Real3D keeps the nearest surface of each layer
  and, where both lie, mixes them into a solid colour, `mix(A, B, (B.a + 1
  - A.a) / 2)` (spec 7.2), which for a cross-fade is A solid with B
  blended over it. The renderer had one layer: only the nearer of the two
  showed at each pixel, at its own alpha, and the sky behind showed
  through it (the blue).
- **Fix** (`record_world`): the scene builder keeps h6 bit 17 as
  `R3D_LAYER_B`. A viewport with see-through scenery on layer B draws it
  in steps: layer B's pixels marked in stencil bit 7 (`layer_b_set_`, in
  front of the opaque world), layer A's nearest surface drawn solid where
  marked (`trans_if_b_`, `r3d.frag` alpha 1 at `quality.x` -500) and
  blended elsewhere (`trans_if_not_b_`), then layer B's nearest surface
  blended over it, the marks cleared (`layer_b_clear_`, no depth test), and
  the effects in list order. The cars' patch (`blob_`) uses stencil bits
  0-6 only. Viewports without layer B take the plain way as before.
  Checked: the fade filmed at 07"00-07"40 replayed with and without
  interpolation, 4x MSAA too: the rock solid, no blue; the earlier film
  the same to within a pixel; a Power Edition race as before. Confirmed by
  eye in the window on the laptop (2026-11-20, BOTE, AA off). Not compared
  with Supermodel; where only one layer lies, or a layer B surface is
  behind layer A's, it is drawn as before (an approximation of the mix).
- On the way (2026-11-20, all ruled out): the water's own animation (the
  game moves 64x32 slices of one water strip, `704N0300`/`704N0340`, one row
  down each frame, with a spray layer `724e0400` over it); textures changing
  (`LW_TEXLOG`: none in a race); polygons missing; soft particles; MSAA.
  The camera shaking from side to side in the scripted race is the game's
  (the car scrapes the wall).
- Also seen in the recordings: the window drew about 15 images a second on
  this laptop (title: `15 Hz display`, `GPU 55.4` ms, `prep 24.5` ms) with
  the default 4x MSAA at 1368x770; `--msaa 1` (OPTIONS, ANTI-ALIASING) is
  the setting to try on this GPU.
- Also found on the way: changing any OPTIONS setting switched on Sega
  Rally 2's dust, HD HUD and liveries in Daytona (`SettingsChanged` in
  `app.cpp` copied them from `settings.ini`, which the start-up turns
  off). Fixed: they stay off.

### The GPU hang at start-up

The hardware tests leave about 336,000 polygons of test patterns in the 3D
memory for two or three frames. Drawn at 4x MSAA on the Intel iGPU, one took
long enough for the driver to reset the GPU and kill the program. Frames of
more than 150,000 polygons (`kMaxPolygons`, `r3d_scene.cpp`; a race frame
is about 20,000) are not drawn: `[video] frame N: ... polygons, not drawn`.

### The 2D layers and GAME ASSIGNMENTS

Daytona draws its 2D layers from a queue of calls (`fn_0000C154` runs it;
entries of function, r3, r4 at `0x735EEC`, the end pointer at `0x7306A0`,
pushed by `fn_0000C46C` through the kernel's system call) run in the VBlank
interrupt, raised a line before VBlank. GAME ASSIGNMENTS
(`fn_0009CD14`, its menu table at `0xE5520`) clears all four layers each
frame (`fn_0000BF08` queues `fn_0000ADBC`) before it writes its text again,
and the runtime copied the layers at the start of VBlank, in the middle of
the clearing: always blank. Daytona's copy is now taken at the end of
VBlank, as the screen shows them.

### The operator settings (GAME and COIN ASSIGNMENTS)

The EEPROM (93C46, 128 bytes; `Eeprom93C46::byte(n)` gives the game's view)
holds "M3SEGA" at 0, a CRC-16 (XMODEM, `0x1021`, from 0) of the settings
block at 6-7, `A2 10 01 44` at 8, and the settings block (0x3A bytes) twice,
at 0x0C and 0x46, identical (the one CRC covers both). At boot the game
copies it to RAM at **`0x10018C`**; the TEST menu edits that copy and writes
the EEPROM only on leaving the TEST menu, after which the board restarts.

The GAME ASSIGNMENTS table (from `0xE5538`; COIN ASSIGNMENTS' around
`0xE6400`) has a row of 0x18 bytes per setting: flags, handler, `0x13 type
min max`, label, the RAM variable, the value names. Types: `0x23` a list,
`0x25` laps, `0x27` a number. From it (offsets in the block, RAM =
`0x10018C` + offset):

| Offset | Setting | Values (default) |
|---|---|---|
| 0x01 | (counts the saves) | |
| 0x03 | CREDIT TO START | 1.. (1) |
| 0x04 | ADDITION (credits to continue) | 1..8 |
| 0x0B | COIN (coins / credits) | 1 = 1 COIN 1 CREDIT, ...; the last, FREE PLAY (strings at `0xFB0BC`) |
| 0x0C | COUNTRY | 0 INTERNATIONAL, 1 JAPAN, 2 USA, 3 EXPORT, 4 AUSTRALIA, 5 KOREA (1); the language: USA gives English selects. Not changeable in GAME ASSIGNMENTS (a COUNTRY ASSIGNMENTS screen exists) |
| 0x12 | LINK ID | 0 SINGLE, 1 MASTER, 2 SLAVE, 3 LIVE (1; the runtime sets 0) |
| 0x13 | CAR NUMBER (linked) | 0..15 |
| 0x14 | CABINET TYPE | 0 DELUXE, 1 TWIN, 2 SPECIAL (1) |
| 0x15 | DIFFICULTY | 0 EASY, 1 NORMAL, 2 HARD, 3 HARDEST (1) |
| 0x16 | ADVERTISE SOUND | 0 OFF, 1 ON (1) |
| 0x17 | GAME MODE | 0 NORMAL (SPRINT), 1 GRAND PRIX, 2-6 100-500 MILES (0); not SPRINT hides the laps |
| 0x1A | MOTOR POWER | 0-5: 50-100% (3: 80%) |
| 0x1B | VOCAL | 0 DENNIS, 1 MITSUYOSHI (1) |
| 0x1C | RANKING MODE | 0 NORMAL, 1 CAMPAIGN, 2 INTERNET (0; the TEST menu does not change it here) |
| 0x1F, 0x20, 0x21 | laps: BEGINNER 8-16, ADVANCED 4-12, EXPERT 2-8 | 8, 4, 2 |
| 0x27, 0x28, 0x29 | COIN ASSIGNMENTS' per-course credits: BEGINNER 1-16, ADVANCED 1-8, EXPERT 1-4 | |

COIN is a preset of the Sega coin table: COIN/CREDIT SETTING #1-#27, each a
pair for the two chutes (#1: 1 coin 1 credit on both), **#27 FREE PLAY**
(START alone starts a game). Writing the RAM copy while the game runs takes
effect as it next reads it: COUNTRY USA changes the selects to English at
once.

Mapped by changing each in the TEST menu by script and diffing the EEPROM
(GAME ASSIGNMENTS rows from EXIT: 1 LINK ID ... 6 GAME MODE, 7-9 the laps,
10 MOTOR POWER, 11 RANKING MODE, 12 EXIT; then 5 SERVICE and TEST leave the
TEST menu), and COUNTRY by writing the EEPROM.

**Battle on the Edge** (checked 2026-11-20): the same EEPROM block and RAM
copies (`0x10018C`, and a second at `0x1001C6`: the EEPROM's block matched
there byte for byte at frame 1500), and its settings tables mean the same.
Both programs' tables decoded from the ROM (rows of 0x18 bytes: flags,
handler, `0x13 type min max`, label, RAM variable, value names; found by
scanning the program for that shape): GAME ASSIGNMENTS at `0xD4D5C` in BOTE
(`0xE5538` in PE), COIN ASSIGNMENTS around `0xD5078` (`0xE58C4`). Every
setting the GAME tab writes has the same offset, range and value names:
COUNTRY 0x0C (1-5), DIFFICULTY 0x15, ADVERTISE SOUND 0x16, GAME MODE 0x17
(the same seven, 100-500 MILES included), the laps 0x1F-0x21 (8-16, 4-12,
2-8), MOTOR POWER 0x1A (50-100%), VOCAL 0x1B (DENNIS, MITSUYOSHI; a row in
both tables, shown in neither TEST menu), COIN 0x0B (1-27), CREDIT TO START
0x03, ADDITION 0x04, the per-course credits 0x27-0x29. BOTE differs only in
settings the tab leaves alone: CABINET TYPE has no SPECIAL (DELUXE, TWIN)
and RANKING MODE no INTERNET (NORMAL, CAMPAIGN). Run: BOTE's GAME
ASSIGNMENTS screen shows its EEPROM's values (EXPORT, SINGLE, TWIN, NORMAL,
ON, NORMAL(SPRINT), 8/4/2 laps, 80%, NORMAL), and COIN 27 shows FREE PLAY
in its attract, COIN 1 CREDIT 0 (set in the EEPROM file, both copies and
the CRC, then put back). Poking COIN in the RAM copy during the attract
(`SR2_POKE=100194=...`) did not change that line: perhaps read only at
power-on, or the poke's byte order was wrong (not looked into).

### The regions (COUNTRY)

What COUNTRY (block offset 0x0C, RAM `0x100198`) changes, in both games
(2026-11-21). From the code: every place that reads it was listed from the
translation's comments (`lis rX, 0x10` + `lbz rY, 0x198(rX)`: 70 in PE, 68
in BOTE) with the instructions after it; and from captures: the boot and
attract (frames 0-3600, every 20) and the race recipe (to frame 5200, every
50) with the EEPROM set to each country in turn (both copies and the CRC;
the player's EEPROM and backup RAM put back after).

- **Nothing is region-only in the game itself**: the same courses, cars,
  modes and attract scenes in every region, in both games. The code
  compares COUNTRY against 1 (JAPAN) almost everywhere, a few times against
  2 (USA), once against 4 (AUSTRALIA), never against 3 (EXPORT) or 5 (KOREA):
  EXPORT and KOREA are the same game.
- **JAPAN**: Japanese text in the selects (instructions, the course names'
  labels, the messages), picked per site as JAPAN or not (sprite / text
  numbers, string tables at `0xD385E`... in PE); a per-country table of
  text positions (`0xC307C`, 6 floats per country: only JAPAN's differ).
  Different names: the hidden time trial at the AT/MT select (START held
  with the gas) is TIME ATTACK in Japan, TIME LAP elsewhere; the race map's
  box is CONDITION, TRAFFIC elsewhere. Some sounds are picked JAPAN or not
  (`bl 0x4FD4C` with 5 / 6 at `0x6F364`, PE): not listened to.
  Battle on the Edge's attract starts with "W A R N I N G  THIS GAME IS TO
  BE USED ONLY IN JAPAN..." (seen in captures); PE has the text
  (`0xF9398`, used at `0x45560`) but did not show it in the same run.
- **USA**: English, speeds in **mph**: the values are divided by 1.6
  (`0xCFC84`..., PE `0x68554`-`0x69088`; BOTE `0x6B7A0`-`0x6BFD4`): 158 mph
  where the others show 255 km/h. Its attract starts with "Parental
  Advisory Warning / This game is classified SUITABLE FOR ALL AGES" for
  0xAB frames (PE `0x197D4`), so the rest of the attract runs about 3 s
  later. A few other USA-only choices (`0x10B2C`, `0xB09E0`: a sound 0x44 /
  0x43, `0xB1C9C` a function returning COUNTRY == USA) not looked into.
- **AUSTRALIA**: as EXPORT, plus an "AUSTRALIAN Version" line
  (`0xF9E72`, PE `0x91504` / BOTE `0x96F98`); where it shows was not found
  (not in the boot, the attract or the race start).
- The TEST menu shows different rows by COUNTRY (with LINK ID, GAME MODE
  and RANKING MODE: PE `0x9E2C4`-`0x9E560`).
- A copy of COUNTRY is kept at `0x107FFC` (PE `0x9CAA4`); when it no longer
  matches, `0x9CB8C` is called (perhaps clearing the records): not looked into.

### The sliding banners in widescreen (ROLLING START!!)

Seen: in a 16:9 window the ROLLING START!! banner appeared and vanished at
the edges of the 4:3 middle, and while it crossed an edge the rest of the
window's width showed its outermost column stretched (stripes to the window's
side). The shader repeated the 2D foreground's edge column beyond the 4:3
area (compose.frag), as it still does for everything else.

How the game draws it (found with 2D dumps over the pass, `LW_SNAP_AT`
below): the banner is a picture about 456 pixels wide at the left of layer
A' (layer 1; plane columns 0-457, the rest of the 512 empty), on rows 224-279
of the screen. It moves by the layer's **line scroll** (X 0x02D, 0x069 ...
0x1D1, then from about 0x02B again; 5 pixels a frame), one value on all its
rows. As the plane wraps every 512 pixels, its copy would show on the far
side; the game hides that with the **A/A' selection mask** (`0xF7000`,
32-pixel columns): coming in, A' from `floor(x / 32) * 32` (x: the banner's
left edge on screen) to the right edge, A to its left; going out, A' from the
left edge to just before the copy. RESULTS' "40th" comes in the same way on
A', from both sides at once (even rows from the left, odd rows from the
right, each with its own scroll). The attract's THE HEAT IS BACK slides
"BACK" in the same way but on the primary layer A, whose plane holds grey
filler beside it that the game never lets show.

The fix (`find_slides`, `TileGen::compose`, `tilegen.cpp`): the foreground is
now composed beyond both sides of the screen too (`Output::front_sides`,
`2 * BACK_MARGIN` x 384) and the GPU's foreground image is `BACK_W` wide like
the back one (`R3DRenderer::set_layers`; `front_layer` in compose.frag
samples it, the HD text cells only inside the 4:3 area). Rows that are not a
banner's get the edge column repeated on the CPU, as the shader did. A banner
is: on the rows where a pair's mask splits into one run each side, the rows
showing the **alternate** layer of a pair (above the 3D image) with the same
scroll on the same side of the split; the picture is the plane's used
columns over those rows minus the widest empty stretch; it crosses the
screen's edge on its side, the mask stops short of its wrapped copy, and its
scroll has gone at least 12 pixels one way (kept per row and layer from one
composition to the next; the race HUD's top rows on layer A otherwise look
like a banner at x = -86, but only shake a few pixels to and fro). It is
then drawn moved: while it comes in (or goes out) its left edge maps from
[screen width - its width, 496] onto [..., 496 + margin] (and the same on
the left), so it enters at the window's edge and leaves at the other in the
time the game gives it; where it is all on screen it stays where the game
puts it. The margin is the view's (`front_margin`, from `g_wide_view`, app.cpp);
at 4:3 nothing changes. A whole run logs only ROLLING START!! and RESULTS
(`LW_SLIDE_LOG`). Not moved, so as before: THE HEAT IS BACK (primary layer).

### GENTLEMEN, START YOUR ENGINES in widescreen (the flames)

Seen: in a 16:9 window the screen's blue flames, in bands at the top and
bottom, stopped at the 4:3 middle, the sides showing their edge columns
stretched. How the game draws it (2D dumps, `LW_SNAP_AT=5050,80,3`, and
`tools/tilegen_view.py` on its `capture_N_vram.bin`): one picture, about
496 pixels wide, on one layer above the 3D image, the letters included;
nothing of it lies beyond the screen in the 512-pixel plane, so the plane's
wrap has nothing to show there. The flames are rows 0-71 and 312-383. The
screen comes in scene `0x0F` (the course's load, game frames about
3040-3200 of the race recipe), as does the rolling start after it.

The fix (`compose_2d`, app.cpp, after `TileGen::compose`): in scene `0x0F`
(`d2_scene()`, runtime.cpp) with the foreground opaque over the whole
screen (sampled every 4 pixels; the rolling start's HUD never covers it),
the flame rows' sides are the picture mirrored at the screen's edges
(`front_sides`; no seam). The checks behind the letters (rows 96-292, the
user's ask the same day) are 24 x 24 cells from x = 20 (+ 24 k), each one
colour across, shaded down its height: the sides carry them on cell by
cell, each pixel from column 8 (clear of the letters' outlines: copying
the outermost 20 columns as they are brought the outlines out as dark
lines) of its row, or a cell lower (higher at the bottom) for the other
colour's cells. Mirroring them would bring the letters at the screen's
edges out at the sides. The white rows between keep their edge columns.
Checked at 1365x768 through the screen's fade-in and the rolling start
after it (unchanged).

**The title** (2026-11-23, the user's ask): the attract's DAYTONA USA 2
logo screen (scene `0x07`, game frames about 4560-4860 of a `--no-menu`
run; `0x06` lasts a frame before it) is the same picture, flames, white
rows and checks at the same rows and columns, but on the layers **below**
the 3D image (the logo is 3D; the copyright and SEGA on the layers above),
whose sides were black (nothing of the plane beyond the screen). The same
fill (`flames_and_checks_wide`, compose_2d) writes the back layer's sides
(`out.back`, `BACK_W` wide), the white rows between with their edge
columns. Scene `0x07` also follows a finished game, so the picture is
checked too: white at (8, 80), flame blue at (8, 30), a light check at (8,
150). Checked at 1365x768 through the logo's fade-in. The flame test is
blue at least as strong as red (2026-11-24): it was blue 40 over red, but
the picture fades in from white, its flames nearly white for its first
frames (game frames about 4584-4600 of a `--no-menu` run, filmed with
`LW_SHOTS=6,4560,4640`), so the sides were black for those frames and
filled after (the user's report: "to begin with it isn't extended, then it
is"). Now filled from the first white frame on.

### Layered polygons: the decals on the road and walls (fixed 2026-11-23)

Reported on the Bazzite PC as "blue triangles" / parts of the road early in
the dome race (the recordings in `out/screencaputre/`, 2026-11-23 19:09 and
19:11). Compared with Supermodel at the same race frames (scripted, Testing;
the start is the same place in every run): at the start line Supermodel
draws a yellow band behind the red GOAL letters and big white checks on the
road, and white SEGA banners on the right wall a few frames on; the port
drew only the letters, and no banners. The same in our Battle on the Edge
program, and the outdoor course's banners: the renderer, not the dome.
These are **layered polygons** (polygon header word 6, bit 3: decals lying
on the surface under them, in its plane or about 1/128 unit off it, the
vertices being 17.7 fixed point). The port ignored the bit, so the depth
test let the surface beneath win (or each, by turns: the flicker on the
road). Supermodel's New3D draws them after the viewport's other polygons
with their depth scaled by 1 + 1/512 towards the viewer (reverse Z) and a
stencil so one decal is drawn a pixel. The port now sets `R3D_LAYERED`
(r3d_scene.h, bit 21) from the bit and `r3d.vert` scales their clip z by
1 + 1/512 (the depth pre-pass and the colour passes alike, the same
shader). Not done: the stencil (decals over decals). Checked: the start
line (band, letters, checks) and the SEGA banners as in Supermodel; the
outdoor course's start and first stretch and the attract unchanged
otherwise.

### The dome's open outer side by FOREST DOME (not a fault)

Reported 2026-11-23 with two screen recordings (`out/screencaputre/
Screencast From 2026-11-23 19-*.mp4`; the "blue triangles" earlier were the
same place): just before and just after the FOREST DOME lettering on the
outer wall, with the car on the outer side, there is no wall beside the car
and the road runs on to the window's edge; the lettering seen close is
drawn huge by perspective. **Supermodel shows the same** at the same places
(scripted, Testing: `aim112@r42,aim128@r142,aim134@r360`, race frames
380-560): it is Battle on the Edge's own course (its visibility data and
models), not the port. Checked on the way: our Battle on the Edge program
showed it too; not LOD (`LW_NOLOD=1`), the widescreen culling (`--aspect
4:3`) or the motion smoothing (`--no-interp`). How the scenery is chosen:
the visibility stream (`fn_00053804` / BOTE `fn_000526C0`), one entry by
the camera's track point (`[0x540F00 + 6]`, the nearest track point to the
camera, `fn_0002F974` / BOTE `fn_0002ADC4`) through the course's table
`[0x105FA8]` (384 points, an entry every 4), each entry 6 groups of node
numbers (`[0x105F88]`); each group goes into a Real3D list slot
(`fn_0000F330`; slot starts `0x10029C`, ends `0x1002DC`; the scenery's slot
1 holds 2816 entries in PE, 768 in BOTE). A stream keeping the nodes of
earlier entries was tried and dropped (it changed nothing there).

### The cars at the window's sides (the game's own culling)

Reported 2026-11-21: in the attract, "some cars on the edge of the screen
pop in and out". The scene builder culls nothing (`R3DViewport::frustum`
is kept for debugging only): the game itself leaves out the opponents it
finds outside its 4:3 view, so in a wide window's sides they came and
went from frame to frame.

How it was found (2026-11-21):
- The floats of the world viewport's node (projection and frustum planes)
  are in RAM from `0x6602B8`, one block every `0xE8`: the display list
  being built, not the game's own data. A store-watching build (Debugging
  aids) showed them copied by `0xE694` from the node template at
  `0x1004AC`, filled in by `0xEA5C-0xEC4C` from four 16-bit angles at
  `0x1003C4-0x1003D0` (or one at `0x1003C0`), set from the camera object
  (`+0xA0..0xAC` its rectangle, `+0xB0` its field of view) by
  `0x405A4-0x40858`. Nothing reads the template or the angles for culling.
- The opponents' loop (Power Edition, from `0x42740`): the camera at
  `[0x7379D4]` (Battle on the Edge `[0x10590C]`) has its field of view as a
  16-bit angle at `+0x4A`; `f19 = tan(fov / 2)` (`0xC5EC`). For each car of
  the list at `0x106890` (8 bytes each, count at `0x106882`; `0x380480` in
  another mode) its position goes into view space (x `f29`, y `f30`, z
  `f31`) and it gets detail level 0, not drawn, when `|x| > -z * tan +
  margin` (`0x428D0`, or `0x42918` on the other path; the margins in ROM at
  `0xC50E8`, `0xC50F4`), the same for y with a factor; otherwise a level
  1-4 by its distance (the distances scaled by tan before `f19` is set),
  stored at car `+0x108`.
- Then a polygon budget: the levels' costs (a table per car model) are
  added up, and while the total is over the budget (5000 in the attract's
  race, `0x42A54`; else a table at `0xC5100` by the byte at `0x105FC4`,
  Battle on the Edge `0xB37A0`) the farthest car drawn loses a level
  (`0x42ABC-0x42B24`; the total is kept at `0x1062D4`).

The fix (`tools/games.py`, `insn_hooks`, a new recompiler feature: C++
emitted after a given instruction): after `fmr f19, f1` (Power Edition
`0x427D0`, Battle on the Edge `0x41E9C`) `f19` is multiplied by
`rt_cull_wide()` (runtime.cpp: the 3D view's width over 4:3,
`g_wide_view`, at least 1), widening both tests (the vertical one too:
cars above or below the screen only cost a little); the budget is
multiplied by the same after it is set (Power Edition `0x42A54` and
`0x42A70`, Battle on the Edge `0x42014`), or the extra cars took detail
from the others (seen: the three farthest dropped from 3 to 2). The nodes
stay 4:3 (`g_wide_applied` stays 1). Checked in RAM dumps of the attract's
pack (frames 2140-2170, 683 x 384): 14-16 cars drawn, changing from frame
to frame, with the game's culling; 17 on every frame with the fix, none
lower in detail (a few nearer ones at level 4, which the game also gives).
Races of both games seen in a wide window. `LW_CULL_43=1`: the game's own
culling, to compare. Not widened: anything else the game culls by its own
test (scenery models; none reported).

### The pads' START button

Before, START on a pad or the wheel started the game only within 30 s of a
coin put in from a pad or the wheel, and otherwise opened the pause menu:
on free play, or with a credit from the keyboard, it never reached the game.
Now (`poll_gamepads`, app_input.cpp; `start_held` in `PadState` and
`WheelState`): outside a player's race a press goes to the game when let go
(`press_start`), and held 0.6 s it opens the pause menu instead; in a race a
press opens the pause menu at once (or is the game's START once within 30 s
of a pad's coin, as before). The keyboard is unchanged (1 START, Esc menu).

"A player's race" is `d2_in_race()` (runtime.cpp): a RAM byte found by
diffing `SR2_RAM_DUMPS` of the attract (every 200 frames to 15000: its race
demo should be among them, not seen to be), the
selects and a race, then reading the code that writes it. Power Edition:
**`0x737C60`**, incremented by the code at `0x514F0` (when a car's `+0x112`
equals half of `[0x105FB4]`) during the course's load, 5 during the race,
cleared to 0 by the race reset at `0x4FF80` (store at `0x4FFCC`) at RESULTS.
Battle on the Edge: the same code at `0x50B78`, byte **`0x1054C9`** (counts
on to 9), cleared at `0x4F7B0`. The log prints `[race] on/off at frame N`:
PE on at 3337 (before the rolling start) and off at 8789 (RESULTS) with the
race recipe, BOTE 3391 and 8907; never in 15000 frames of attract (that
the demo race was among them is likely but not checked by eye). Another
byte, `0x663968` (0x16 in a race, 0x06 otherwise), dropped back to 0x06 in
one race dump: not used.

### The race HUD to the sides of a wide window

What Daytona's race HUD is made of (2D dump and scene of a race frame,
`LW_SNAP_AT`): in the 2D foreground, LAP and the lap times (top left, x
20-115, rows 10 to about 100 as the times list grows), the rev counter's
numbers and the speed (x 175-300), POSITION's frame and "/40" (x 395-485,
rows 10-105) and TRAFFIC's frame (x 400-485, rows 115-205). In 3D, priority
3 viewports over the world's (priority 0): the POSITION digits (a viewport
at 371, 17, 110 x 57), the TRAFFIC dots (398, 118, 80 x 80), and two
full-screen ones: the rev counter's dial and needle (x 168-246) and the
course map (x about 340-456, rows 210-367; its left end moves as it turns).

Sega Rally 2's corners code was reused (`hud_x`, the splits, compose.frag's
shifted bands; small viewports moved with their side in `record_world`),
with Daytona's own layout:
- When: `d2_in_race()` (from the course's load to RESULTS), or the race
  HUD already on screen: the TRAFFIC dots' own small viewport (398, 118,
  80 x 80) in the scene (`R3DRenderer::sr2_hud_on`); and not with
  `--hud-centre`. `R3DRenderer::set_hud_rows(rows, by_game)`: the game
  says when (`hud_band`), not Sega Rally 2's needle test. The race flag
  alone came on too late (reported 2026-11-21: the course map "moves to
  the 4:3 location and back to the outside when the rolling start banner
  comes across"): the race's first pictures, the side view of the car
  with ROLLING START!! crossing it, already show the whole HUD, and it
  stayed in the 4:3 places until the flag at frame 3337 (Power Edition,
  the race recipe; seen frame by frame with `LW_SLOW=4,3300`), then
  jumped out mid-banner. The splits are now looked for on every frame
  (they only matter while the HUD is on).
- Where: `compose_2d` (app.cpp) looks for an empty column of the foreground
  for each band, nearest 150 in 120-176 (rows 0-119, LAP) and nearest 340
  in 300-392 (rows 0-207, POSITION and TRAFFIC); a band with none found
  stays in the middle, so nothing drawn across it is torn. The left band
  then follows the lap times down (each lap 16 rows from row 40: laps 6-8
  of an 8-lap race, BEGINNER and the dome, are rows 120-167; reported
  2026-11-25 as staying in the 4:3 place): row by row from 120 while the
  split column stays empty, to the last row with something left of it plus
  4, stopping at a 16-row gap or row 200 (`Layers2D::hud_rows`). In races so far
  both are always found (150 and 340). The rows go to the shader in the
  push block's `motion.y` and `motion.z` (0: Sega Rally 2's 200 and 128).
- The 3D: small viewports go with their band as for Sega Rally 2; a
  full-screen viewport drawn over the world whose polygons all lie beyond a
  split, give or take 48 pixels (`r3d_viewport_bbox`, r3d_screen.cpp), moves
  with that side through its projection (`proj[8] -= side * 2 * hud_x /
  view_w`): the course map. The scene's own full-screen viewports (the
  cars, priority 0) are left out by priority.
- The shader's shifted path now also samples the foreground beyond the
  screen (`q_wide`), so the sliding banners still cross the window in a
  race.
The bands move by `hud_x`: to the window's sides, but no further than a
16:9 view's (93 pixels of 2D each side). Checked in captures at 1365x768 of
Power Edition and Battle on the Edge from the rolling start to lap 2.

### The backup RAM

The board's battery-backed RAM, 128 KB at `0xF00C0000-0xF00DFFFF` (MAME's
`nvram` there), was two device pages filled with zeros at every start, so
the power-on screen reported BACKUP RAM: BROKEN DATA HAS DETECTED. CLEAR..
each time. It is now kept in `save/backup_<set>.bin` (runtime.cpp,
`backup_ram_load` / `backup_ram_save`): read into the pages before the boot
(app.cpp, after the EEPROM), written with a temporary file and a rename when
it has changed (looked at once a second on the game thread, at the frame
log's 60-frame tick) and at both exits (`exit_from_game_thread`; the window's
orderly exit once the game thread is parked). Scripted runs (`--auto`,
`SR2_AUTO`) and replays read it but never write it, as the records and
achievements do. Checked 2026-11-20 with two plain boots of each game
(`--boot`): the first reports BROKEN DATA and makes the file, the second
BACKUP RAM : OK; a scripted run leaves the file unchanged. After an attract
the game has written at 0x0000, 0x0370-0x0800 (records of 0x90 bytes or
so), 0x2000-0x2F80, 0x4000-0x4320 and 0x1E000: what each holds (the
bookkeeping, the best times) is not mapped yet.

### The music board's streams (for the menu music)

Power Edition and Battle on the Edge have the same music board program and
the same 16 MB MPEG ROM, byte for byte: the same music. Its program's table
at `0x8008` points to 18 entries (from `0x8050`): flags (`0x0180` loops, its
loop point at the entry's end; `0x0100` once), start, end, a volume pair,
[loop point]. Stream 13's end reads `0x0EF458C4`: a stray digit for
`0x00F458C4`, where 17 starts. All are MPEG-1 layer II, 128 kbit/s, 32 kHz,
stereo (one tune: left and right correlate 0.6-0.94; Sega Rally 2's carried
two tunes, one a side). Nothing outside the table is music: the ROM's first
66 KB are tables, and the one large gap (`0xBCBB80-0xC4213E`, 473 KB) is
blank but for 8 KB of leftover frames.

The game asks for a stream with `AE 10 NN` (NN = stream + 1) through the
board's command port (`SR2_DSB_LOG` logs commands and streams). Heard
(2026-11-20, both games the same): 0 the attract (title), 8 the attract's
race demo, 9 the selects, 1 / 2 / 3 the BEGINNER / ADVANCED / EXPERT race
(CHALLENGE starts with 2), 10 RESULTS and the name entry. VOCAL
(DENNIS / MITSUYOSHI) does not change the streams: it is the announcer.
Not heard in any of those runs: 4-7 and 11-17. Measured (lengths in
seconds; the energy envelopes compared at 50 a second):

| Stream | Length | Played | What it seems to be |
|---|---|---|---|
| 0 | 69.8 | attract | title song |
| 1 / 2 / 3 | 105.2 / 69.5 / 83.7, loop | races | the three course songs |
| 4 | 68.9 | not heard | the title song's arrangement, another mix (envelope 0.78 with 0, 3 dB quieter) |
| 5 / 6 / 7 | 105.2 / 69.5 / 84.4, loop | not heard | 1 / 2 / 3's arrangements, other mixes (0.61 / 0.60 / 0.69) |
| 8 | 59.4 | attract demo | |
| 9 | 47.0 | selects | select music |
| 11, 13, 17 | 47.0 each | not heard | three other select-length tunes (not copies of 9 or of each other: 0.04-0.31) |
| 12 | 48.5 | not heard | another one of about that length |
| 10 | 34.6 | RESULTS, name entry | |
| 14, 15, 16 | 7.2, 7.1, 9.0 | not heard | short jingles (14 and 15 alike) |

Some of the unheard ones may still be played where no run went yet (the
CHALLENGE's later legs, GRAND PRIX and the MILES modes, winning a race).
The course select's wheel, for scripts: the selection follows where the
wheel is held and the accelerator accepts it (`aim160/128` ADVANCED,
`aim190/128` EXPERT, `aim230/128` to `aim255/128` CHALLENGE, then `gas@F`).

**The menu music** (2026-11-20, the user's choice): stream 12, which the game
never plays; since 2026-11-26 stream 17 by default and MENU MUSIC (the AUDIO
tab) TRACK 17, TRACK 12 or OFF (settings.ini `menu_music`, `menu_track`).
Both are decoded at launch from the ROM in stereo into
`data/menu_music_<stream>_<loop start>_<loop end>.wav` (the name carries
the loop: a change decodes anew) by `Dsb2::extract_track(..., loop_end,
loop_start)`; `MenuMusic` (one for each, `app.cpp`; a change fades one out
and the other in) plays the file once, then loops from the start written in
its `smpl` chunk. The jump: the last 0.25 s before the loop's end
cross-fade (equal power) into the 0.25 s before its start, so the music
goes on from there (the step across the seam is then the music's own).
Your own `third_party/menu/music.mp3` (or `.wav`) still plays instead, with
the row ON / OFF.

How the loops were chosen (2026-11-26; ffmpeg's decode of the streams in
`out/music/` lines up with the game's to the sample; numpy, 48 log bands
of 2048-point spectra every 8 ms): the pairs of moments the music matches
across several seconds on both sides, the longest apart, ending before the
fade, then the seam put on a downbeat and moved to the sample where the
waveforms over +-0.25 s match best. Neither tune is a sample-exact repeat
(played, not copied: waveform correlation at most 0.7), hence the cross-fade.
- Stream 12 (48.5 s, fading from about 44 s; 68 bpm, bars of 3.53 s): the
  whole tune is one 11-bar cycle (38.83 s; spectral match about 0.85 for
  3.5 s each side). Looped 3.970 s -> 42.794 s (frames 127039 ->
  1369394): 38.8 s a round, against 28.2 s before (the old loop went back
  to 0 from 28.235 s and left 14 s out).
- Stream 17 (47.0 s, fading from about 45.6 s; 120 bpm, bars of 2 s): less
  repetitive. Its bars 8-9 come back as 19-20 (11 bars, 22 s, match 0.80 at
  the seam, waveform 0.70); the longer spans (34-40 s) only match at about
  0.5, which would be heard as a jump. Looped 18.645 s -> 40.644 s (frames
  596640 -> 1300595): the first 40.6 s once, then 22 s rounds.
- To listen: `out/music/menu_loop_seam_17.wav` and `_12.wav`, 8 s before
  the jump and 8 s after (made by the analysis, not by the game). Not
  checked by ear here.
`out/music/stream_NN.wav` (and `.mp2`): all 18 decoded for listening
(ffmpeg on the raw stream; not in git, made from the ROM).

### The launch menu

Sega Rally 2's front end (`src/ui/frontend.*`), now Daytona's alone:
- Main: PLAY (straight into the game: `Action::StartArcade`), OPTIONS, QUIT.
  Pause: RESUME, SETTINGS, MAIN MENU (the game stays held behind it;
  `QuitToMenu` does not end the game).
- Art from `third_party/menu/dayto2pe/`, then `data/dayto2pe/` (the logo
  the build draws), then `res/menu/dayto2pe/` (`background.png`/`.jpg`,
  `logo.png`); without them
  `placeholder_backdrop()` and the title in letters (`shade_backdrop()`).
  The port's credit (`snicolast.png`) stays.
- The two games' menus (2026-11-21 to 2026-11-23, removed with
  `Daytona2BOTE`): a GAME row on the main menu and the GAME tab switched
  between the programs with a colour wipe (Power Edition blue, Battle on
  the Edge red), the settings page tagged BOTH GAMES / the game's name, and
  the other game's operator settings were written straight into its
  EEPROM file. Now one game: the accent is Power Edition's blue
  (`Frontend::accent()`...), one logo, `Frontend::arcade` the game's
  operator settings.
- OPTIONS: Sega Rally 2's dust, HD HUD, liveries, difficulty and update
  check are gone (2026-11-26); the GAME tab is
  `Dayto2Arcade` (frontend.h), read from the EEPROM at launch
  (`dayto2pe_read_arcade`, app.cpp). A change (`Action::ArcadeChanged`)
  queues the bytes (`dayto2pe_queue_setting`); the game thread writes them to
  the RAM copy and the EEPROM (`dayto2pe_eeprom_set`: both copies, the CRC)
  at a frame start, from frame 900 on (`kD2BootDone`, runtime.cpp: the boot
  has read the EEPROM by then).
- Launch: the power-on screens run unseen (`g_boot_skip`) until frame 900,
  then the game is held while the menu is up. PLAY earlier sets
  `g_boot_reveal`: the rest of the boot is shown. The unseen boot is only a
  little faster than real time (12 s for 900 frames).
- The look's defaults for Daytona (no Sega Rally 2 extras) are set on both
  `g_opt` and the settings' defaults before `save/settings.ini` is read, so
  the menu's choices are kept.
- Sega Rally 2's PLAY preparation (`arcade_join`, `g_arcade_entry`, the
  unseen run to SELECT GAME) was removed on 2026-11-26: Daytona's PLAY
  carries on from where the game stands.

Testing the menu: `LW_MENU_FILM=N,EVERY LW_MENU_FILM_NOW=1
LW_MENU_FILM_KEYS="2:40,3:13,..."` (picture:virtual key; 13 Enter, 27 Esc,
37-40 arrows, 81 Q the previous tab) films the window to `out/menu_film/`;
`SR2_AUTO=start@F` presses game buttons with the menu on (`--auto` turns the
menu off).

### The title logo, for the menu and sharper in the game (2026-11-25)

The attract's title screen (scene `0x07`) draws the logo in 3D. DAYTONA,
USA are black polygons (models 3D5CB7, 3D88B1, 3DC570...: about 2950
triangles, slabs 0.01 deep at z 10); the flags, the red 2 and POWER EDITION
are three screen-facing textured quads at z 1 (texture words 04C00300
256x128, 06C00400 256x256, 02C60300 256x64, format 0: 15-bit colour, one bit
of alpha), drawn about 1:1 on the 496x384 screen. The ® and © SEGA lines
are on the 2D layers. The quads fly in from the camera's depth (z 0) and
POWER EDITION fades in: the logo is settled only when the three are at z
-1 with alpha 255 (in a headless run with the boot, game frame about 8280;
`--no-menu` in a window about 4720). Their UVs carry a whole number (16 to
17 across), wrapped by the GPU.

- `flat_upscale.cpp`: the textures' upscale. A Mitchell filter at twice
  the target size, each pixel snapped to the nearest colour of the 4x4
  texels around it, halved for antialiased edges; the clear pixels take
  their neighbours' colour (else the GPU's filtering drew a dark line round
  the art).
- In the game: `TexturePack::add_upscaled` (by hash: `TITLE_TEXTURES`,
  menu_logo.cpp), 4x. Daytona now always has the pack on, with
  `set_dirt(false)` (Sega Rally 2's mud matching would take another texture
  of the same size for a logo's), and only textures of those sizes hashed.
- For the menu: `--make-logo FILE` (no window) runs the game to the settled
  title, builds that frame's scene on the CPU and draws it (menu_logo.cpp:
  3x the arcade's pixels with 2x2 samples, the textures 8x), cropped, on a
  transparent background: 1343x1061. build.sh and tools/windows/build.py
  run it once into `data/dayto2pe/logo.png` (its output in
  out/make_logo.log); the portable package copies it (drawn in the container too:
  the logo is drawn on the CPU, no GPU needed).
- The black lettering (DAYTONA, USA, the R mark: the untextured polygons)
  gets a thin white outline (2026-11-26, the user's wish: it stood out
  poorly on the dark backdrop): the lettering's coverage grown by 6 pixels
  (2 of the arcade's; the edge antialiased), drawn under the logo so it
  only shows where the logo is clear (1349x1061 now). `LOGO_VERSION` in
  build.sh and build.py (2), written to `data/dayto2pe/logo.version`, has
  an older logo made again.

### The courses of the two games (for the dome in Power Edition)

Found 2026-11-23 on the branch `bote-course-in-pe`, for putting Battle on
the Edge's BEGINNER course (the dome) into Power Edition; the plan built on
it is [DOME_PLAN.md](DOME_PLAN.md). How: scripted races on each course of
both games (Testing, the courses) with the ROM page map (`LW_ROMMAP`,
`tools/rommap.py`), the disassembly in the generated code's comments
(`tools/disasm_refs.py`), and the ROMs compared with `tools/romdiff.cpp`.

- **What differs.** Seen side by side at frame 5000 of a race on each
  course: ADVANCED (the night course) and EXPERT (the city) have the same
  scenery in both games; BEGINNER is outdoors in PE and the dome in BOTE.
  The tracks, by their segment count (the first word of directory block e0,
  `[0x105FB4]` in RAM): BEGINNER 191 in both (block e0's 0x900 bytes 97.9%
  identical word for word), ADVANCED 533 in PE and 536 in BOTE, EXPERT 1148
  and 1149, PE's CHALLENGE (MIX) 1986. So the dome is the same track as PE's
  BEGINNER with other scenery, and PE retouched ADVANCED and EXPERT a little.
- **The course number** is the byte `0x105FC4` in both programs, and not in
  the select's order: 0 PE's CHALLENGE (in BOTE a stub of 31 segments),
  1 BEGINNER, 2 ADVANCED, 3 EXPERT, and in BOTE a stub 4 (59 segments).
  (The races read directory entries 1, 2 and 3 for BEGINNER, ADVANCED and
  EXPERT.) PE writes it in 10 places, BOTE in 20 (some listed twice by the
  translation); PE reads it in 288 places: 163 as a table index, and
  compares it with 0 (62), 1 (29), 2 (18), 3 (6); BOTE with 0 (5), 1 (16),
  2 (18), 3 (2).
- **The course's load**, `fn_0001ACC4` (BOTE `fn_00019680`, the same code
  and RAM variables): clamps the course to 0-3 (BOTE 0-4) and takes its
  descriptor, 0x80 bytes per course, from `0xDA11C` (BOTE `0xCDD64`). Words
  0-4 point into the program's data: [0] a byte, 40 in both (the cars,
  `0x105018`); [1] halfwords by `0x1001A3` (8, 40, 100 ... 600: the laps
  by GAME MODE, `0x105016`); [2] 8-byte rows by `0x1001A1` (DIFFICULTY:
  time limits, slightly different in BOTE; `0x105FBC`); [3] `0x105FB8`;
  [4] a structure (`0x105FC0`) that differs. Words 5-20 point at the
  course's entry in a **directory in the fixed CROM**, 16 words per course
  (PE at `0xFF800000`, CROM offset 0; BOTE at `0xFF900000`, offset
  0x100000), each a pointer to a block of course data in the fixed CROM
  (e0 the segments, `0x105FB4` its count and `0x105FB0` the list after it;
  e1 `0x105FAC`; e2 `0x105F88`; the rest into `0x105F80`, `0x105F8C`,
  `0x105FE0`-`0x105FE8` and others not yet named). The function then calls
  `0x4DE88`, `0x4DD04`, `0x4DF28`, `0x8F5E4`, `0x3D47C`, `0x7BECC`,
  `0x1AF34` (course setup, not looked at yet).
- **Where the data lies.** PE's fixed CROM below the program (0-0x5FFFFF)
  is all course data (the directory, then the blocks; free only at
  0x410000-0x41FFFF and 0x5B0000-0x5FFFFF); BOTE's first 1 MB is `DEADDEAD`
  filler and its course data starts at 0x100000. PE's BEGINNER entry:
  `1E2B50 4CA550 000B10 000104 000190 1E3450 1E5450 1E5450 1EEEB0 208170
  21AF80 21BC30 58DA70 551490`; BOTE's: `11FD20 372FF0 100BD4 100144 1001D4
  120620 122620 122620 12BED0 145490 1584E0 1591B0 4201F0 3F08B0` (CROM
  offsets). Block for block the two BEGINNERs have about the same sizes;
  words identical: e0 98%, e3 89%, e5 88%, e9 68%, e4 56%, e8 48%, the rest
  5-35%.
- **What a race reads** (`LW_ROMMAP_FROM=2000`: the selects, the load and
  the race to frame 5000, about 25 s of lap 1). Pages read on BEGINNER and
  on neither other course: PE 220 KB of fixed CROM, 124 KB of banked CROM,
  4864 KB of VROM; BOTE 264 KB, 676 KB and 3276 KB. The banked CROM is
  mostly common to all courses (the load's bulk read, PE 0x201000-0x468000,
  BOTE 0x2169000-0x23F3000, 2.5 MB, is read for every course). So a
  course's own data is mostly in the VROM (models and textures), then its
  fixed CROM blocks.
- **The two VROMs.** 80% of BOTE's VROM is somewhere in PE's (64-byte
  windows at any 4-byte alignment; BOTE 0x1800000-0x1FFFFFF the least, 15-56%),
  73% of PE's in BOTE's: PE moved its models and textures rather than
  rebuilding them. (The earlier note, "53 pieces out of 13,000", compared
  aligned 4 KB pieces only.) The banked CROMs share 52%. PE's VROM fills
  the whole 64 MB a 24-bit model address reaches (only its first 4 MB,
  which addresses below 0x100000 cannot reach, is blank).
- **The overlap**: none of the 5204 KB of VROM the dome race reads is the
  same in PE at the same address, but none falls on a page PE reads on more
  than one course (its cars, HUD, effects); in the fixed CROM 24 KB do, in
  the banked CROM 100 KB. So BOTE's dome pages can be served at their own
  addresses while the dome is raced, with no relocation of the VROM data:
  the plan's page overlay.
- The two games' sound programs and samples are different chips (romtool
  lists them); the music board is the same (The music board's streams).

**The proof of concept (2026-11-23, `src/runtime/dome.cpp`, `LW_DOME=1`).**
What it takes to draw BOTE's dome in PE's BEGINNER, found step by step
(each picture compared with BOTE's own at frame 5000 of the race recipe):

1. *The course's directory* (descriptor words 5-19 pointed at BOTE's
   entry, `0xFF900040`, by a hook at the start of `fn_0001ACC4`;
   `tools/games.py`, `_DOME`): the track's blocks come from BOTE (e0's
   pointer read back as `0xFF91FD28`), but the scenery stays PE's, so the
   scenery is not chosen there.
2. *The scenery's stream*: the scenery is streamed from the banked CROM
   as the car goes round, through a directory of one pointer per course at
   the start of a bank, **bank 0 in BOTE, bank 5 in PE** (BOTE `FFFFFFFF
   FF050FB2 FF090466 FF0DBBDA`, PE `FFFFFFFF FF050FA2 FF07A562 FF0ED364`;
   `fn_00052C40` / BOTE `fn_0005266C` read it, entry by course, the pointer
   into `0x105F88`). PE's bank 5 holds nothing else (the PE races read only
   its stream there), so the runtime shows all of BOTE's bank 0 in PE's
   bank 5 while the dome is on (`dome::banked`). The stream's pointers are
   offsets in the window, so they hold. (A first try, forcing PE's entry to
   0xFFFFFFFF so the directory's e2 stays, was wrong: PE then draws almost
   nothing.)
3. *The stream's format* is the same in both (`fn_00053804` / BOTE
   `fn_000526C0`): per track section, G groups of [count][count signed
   16-bit numbers], each number plus the course's base `[0x105038]` an
   entry of the node list below, each group drawn as one Real3D list
   (`fn_0000F330` / BOTE `fn_0000C668`). G by course from `0xCBFF8` (PE: 2,
   2, 6, 6) / `0xBA6C4` (BOTE: 2, 6, 6, 6, 2): BEGINNER has 2 groups in PE,
   6 in BOTE. A per-group set-up value from `0xCBFD4` (PE: 1, then all -1)
   / `0xBA6A0` (BOTE: 1, -1, -1, -1, -1, 3, ...). PE's loop also calls
   `fn_00053C00` and `fn_00053DC8` per group (CHALLENGE's changes of course).
4. *The node list*: `fn_0000F330` turns a node number n into `list[n]`, a
   culling RAM address, from the list at **`0x711278` in PE, `0x7203F0` in
   BOTE** (big-endian words in RAM; other readers: PE `fn_0000F2FC`,
   `fn_0000F3F4`, `fn_0000F574`, `fn_00013B40`, `fn_00013E38`; BOTE
   `fn_0000C61C`, `C744`, `C8DC`, `10D64`, `11070`, `11138`). The base by
   course is PE's RAM table `0x72E068` (5328, 5514, 5916, 7833: CHALLENGE,
   BEGINNER, ADVANCED, EXPERT); BOTE's BEGINNER base is 5080. PE's list
   holds every course (12535 entries, loaded at boot: 0-5327 its resident
   part, then each course's); BOTE's only the loaded course (5897).
5. *The node trees*: the Real3D draws the scenery from node trees in its
   culling RAM. PE copies all of them at boot (frames 146-153: culling words
   `0x30000`-`0x7ACD8` from banked `FF40AB28`, `0x80000`-`0xF2316` from
   `FF580338`..., bank 5). BOTE copies its resident part at boot and the
   course's at the course's load, each a list part followed by its block,
   all in banked bank 0 (the list's words little-endian, each part's last
   flagged `0x02000000`; the blocks byte for byte, found with `LW_DMA_LOG`
   and checked against BOTE's culling RAM, 4096 of 4096 words):

   | list entries | from | culling words | from | when |
   |---|---|---|---|---|
   | 0-4596 | `0x400230` | `0x80000`-`0xB7D5E` | `0x409468` | boot (frame 144) |
   | 4597-5079 | `0x4E8C00` | `0xB7D5E`-`0xC2352` | `0x4E9DA8` | course load (3089) |
   | 5080-5896 | `0x607D40` | `0xC8000`-`0xD09A8` | `0x608A0C` | course load |

   Both boots also copy into culling hi from the same bank's header:
   `0x8E000400` (0x140 bytes), `0x8E001400` (the resident part of the
   list again: BOTE 0x47D4 bytes, PE 0x5340), `0x8E008000` (0x30). BOTE's
   boot copies its fixed CROM's first 0xFC840 bytes to polygon RAM
   (`0x98000000`, each word's bytes reversed: the DMA's swap).
   In PE's BEGINNER race no model is drawn from nodes beyond culling word
   0x9FFFF (nodes `0x30000`-`0x9579E`), and BOTE's dome nodes
   (`0xC81FE`-`0xD099E`) link only to nodes in their own block.
6. *Where the PoC stands*: with BOTE's three blocks in culling
   `0x80000`-`0xD09A8`, BOTE's list in PE's list from entry 5328 (PE's
   resident part kept), course 1's base 5328 + 5080, 6 groups, group 5's
   set-up 3, and no course objects, the stream's output (RAM `0x110000`)
   is BOTE's dome nodes only and they are drawn (2670 models), but **PE's
   own BEGINNER scenery is still drawn too**, with BOTE's textures over it
   (garbled): models from PE list entries 4300-4599 (its resident part),
   reached through object tasks (`fn_000A6438` -> `fn_0000F574` with node
   numbers 4404, 4408..., `fn_000A6400` -> `fn_0000F2FC` with 4530; the
   object's `+0x14`) and culling-hi nodes the CPU builds each frame
   (`0x801130`...). So some of the course data hands out **absolute** node
   numbers: BOTE's would mean BOTE's resident part (entries 0-4596, which
   holds dome scenery as well as what every course shares), PE's mean
   PE's. The next step is to see where those objects come from (they stay
   with the course objects off) and to settle the node numbers: BOTE's list
   at its own numbers with PE's entries kept where PE's shared objects (its
   cars, the HUD's 3D parts) need them, if the two sets do not overlap (a
   first count was spoiled by a scripted run that raced the wrong course).
   Tried and left as experiments: BOTE's culling-hi words (`LW_DOME_HI=1`)
   and polygon RAM (`LW_DOME_POLY=1`), and BOTE's list over PE's entries
   0-5896 (PE's HUD dial, map and car then vanish: its shared objects are
   in that part).
6b. *Step 1 done (2026-11-23, later):* the PE models still drawn were not
   from objects (the dome's object list is empty and those objects are
   never created in a dome run: the trace that showed `fn_000A6438` drawing
   entries 4404... was of a normal PE run, `--headless` runs not loading the
   dome). Two things were missing: **the course's textures** and **the
   stream's group mask**. Textures reach the Real3D through the texture FIFO:
   BOTE's course load sends 25 entries of 0x2AAB0 bytes ([size][header]
   [texels], words byte-reversed by the DMA: the first word read big-endian
   is 0x0005555C) by DMA from its banked file at `0x1055560` (frames
   3090-3114; the boot sends others from `0x800000` and `0x1000000`); PE
   builds its own DMA lists (`fn_0004E448`: chunks staged in RAM at
   `0x400000`/`0x440000`). dome.cpp sends BOTE's once `d2_in_race()` comes on
   (sent at the load, PE's load overwrites them). The group mask: the
   stream skips group g where bit g (from the top) of a mask by track
   position is set (`fn_00054134`, lists by course at `0xCC008`; BOTE
   `fn_000527D0`, `0xBA700`): BOTE's BEGINNER has `0x80000000` throughout
   (group 0 never drawn), PE's 0; PE's group 0 was its 3D clouds. dome.cpp
   sets it (word `0xCC01C`). With both, the dome's track, walls, stands,
   greenery, the PALM ROCK VALLEY gate and the cliffs are drawn with PE's
   car and HUD, over a plain blue backdrop as in BOTE (BOTE's 2D back layer
   is plain blue: the roof is 3D). Section remap tables (`0xCC080` / BOTE
   `0xBA77C`) are empty for course 1 in both.
7. *The course's animated objects* (descriptor word 4, `0x105FC0`,
   `fn_000546B0`: records of 0x20 bytes, -1 the end, -2 "include the list
   at `0xEEC58`" then -3 back): PE's BEGINNER has one (function `0x56EDC`,
   data `0xF0AD8`) and the shared list; BOTE's dome has 14 or more
   (functions `0x55CB0`, `0x52DA0`, `0x54AC8` x5, `0x56068` x7...; data in
   BOTE's program, `0xBFAE2`...). They run BOTE's code, which PE does not
   have at those addresses: PE's functions for the same kinds of object
   would have to be found (the programs are near-identical, moved).
   In full the dome's list is 119 records (`0xBA8DC`-`0xBB7BC`) of 18 kinds;
   `tools/match_functions.py` finds PE's copy of 11 (e.g. BOTE `0x54C4C` ->
   PE `0x56EDC` 0.98, `0x59574` -> `0x581A4` 0.96, `0x597F8` -> `0x58330`
   0.95, `0x5F504` -> `0x5AC54`, `0x5F58C` -> `0x5ACEC`, `0x57868` ->
   `0xA5C88` 0.93) and none for `0x56EC4` (51 records), `0x56AB8`, `0x5735C`,
   `0x57D14`, `0x5BFEC`, `0x5F4A8` (and only weak ones for `0x54AC8`,
   `0x55CB0`). Switching kinds off in BOTE (`LW_OBJ_KILL`): with the whole
   list off BOTE draws no world at all (its stream task is one of the
   course's objects; PE starts its own elsewhere) and its course map turns
   to a PE-like triangle (the map is an object too); `0x55CB0` (step
   `0x55CD4`) is **the dome's roof**, drawn around the camera from a table
   of 0x17 entries at `0xBFBF8`; `0x52DA0` another roof piece (node 0x4176
   at the object's position). BOTE's `fn_0000C8DC` takes node numbers
   flagged 0x4000 as relative to `[0x735048]`; PE's `fn_0000F574` has no
   such flag (absolute numbers only). PE's own BEGINNER list is "include
   `0xEEC58`" (25 records: `0x57F20` x20, `0x58330` x4, `0x581A4`).
7b. *The objects moved over (2026-11-23, `tools/transplant.py`).* BOTE's
   object code is moved into PE's program: the functions BOTE's 13
   dome-only kinds reach that PE lacks (99, 21 KB, at RAM `0x240000`; the
   five kinds PE has, the pit area's and the like, come from PE's own
   shared list, included first), relocated with an address map learnt from
   the functions both programs share (868 exact under a normalization
   that ignores addresses and lis values, more aligned in near matches:
   about 3900 addresses); code PE has elsewhere found by 8 normalized
   instructions; BOTE's program data (`0xA0000` on) mirrored whole after
   the code, with the pointers in what the moved code reaches made PE's
   (tables are not cut apart: an early version split a 9-entry table and an
   object looped for ever); code named only in data (tables of steps) moved
   too, the build repeating until nothing new is needed; BOTE's ROM data
   past the program copied (a 2D picture table at `0xFFF20010`); BOTE
   variables PE dropped get a word of their own (`[0x735048]`, the base of
   node numbers flagged 0x4000: 4597; the learnt map had sent it to an
   unrelated PE variable, and the roof stayed invisible until it was
   fixed). PE's `-2` in an object list ("include `0xEEC58`") is one word:
   its `-3` comes back 4 bytes on (a list with a 0x20-byte -2 record had
   the next records read a word off, and a data word called as a step).
   The output, `data/dayto2pe/dome_transplant.bin` (from the user's ROMs),
   goes into the RAM image before the translation (games.py, its entry
   points with the extra entries) and into RAM at the dome's load
   (dome.cpp); the dome's object list replaces descriptor word 4.
   `build/transplant_map.txt`: every function, data block and address
   mapped. Result: the dome's roof, the HORNET billboard and advertising
   boards, the waterfalls with their pool, and BOTE's course map.
7c. *The course's texture animation.* The animated textures (the water's
   frames: 128x128 into texture page 1 at 0,0 through the texture port)
   come from a table copied at boot from the banked file into RAM (PE
   `0x55F000` from `0x17FF000`; BOTE `0x63F000` from `0x1FFF000`, by the
   code at `0x4ACC`): ten lists of [VROM source, header, size], then the
   animated frames; a task (PE `fn_0004E768`, steps `0x4E854`/`0x4E8AC`;
   BOTE `fn_0004E2B0`, steps `0x4E358`/`0x4E3B0`) queues them by course
   (`fn_0004E3E0`, uploads `fn_0004EC24` / PE `0x4F6A0`, the kernel's
   `fn_0001150C`). The dome: PE's task start **redirected** to BOTE's moved
   one (`tools/recomp.py` entry_hooks: games.py makes `if (rt_dome_on())
   { fn_<moved>(c); return; }` at the start of PE's function) and PE's
   table in RAM swapped for BOTE's while the dome is on (PE's uploader is
   the same code and reads it). The port then gets BOTE's frames
   (`0x4E7FC0`, `0x4E5516`...). Tried and wrong: redirecting PE's group
   set-up `fn_0003DCA4` to BOTE's `fn_0003D764` (PE's HUD dial and map
   vanish: it sets up their viewports too).
7e. *The attract* (fixed 2026-11-23): the dome came on at the attract's own
   load of BEGINNER (frame 582), where its textures are never sent and the
   later demo scenes ran with the overlay on: the attract was black and
   garbled with the setting on. dome.cpp now turns it on only at a player's
   course load: `0x737B9C` is 1 while a game is in progress (from the entry
   to the name entry; 0 in the attract), and at the game's end PE's node
   trees, directory and textures go back (a first version tested
   `0x73797A`, which is a frame counter: 7f); the attract shows PE's own
   course.
7f. *The textures' timing and the name entry* (2026-11-23, later). PE keeps
   its course textures in texture page 0 from the entry screens on (sent at
   about frame 1130) and sends nothing to page 0 at its course load (only two
   page-1 pieces, x 512-1023 y 256); BOTE's 25 entries are page 0 whole and
   page 1 at 0,0. So dome.cpp now writes BOTE's straight into texture RAM at
   the dome's load (before, at `d2_in_race()`, the rolling start's first
   frames, the camera on the car's front, showed PE's stickers on the road).
   The name entry (scene `0x19`) loads PE's own scene from the ROM: with the
   overlay still on, three of its five page-0 textures came out garbage
   (headers `112E0D0E`...) and its trophy and letters BOTE's. The overlay now
   serves BOTE's ROM only while the scene byte is not the name entry (checked
   at each read), and at the name entry or the game over dome.cpp puts back
   PE's node trees, directory and page 0 (kept at the dome's load). PE
   sending page 0 while the dome is on also brings PE's page 0 back first
   (`rt_dome_texture_fifo`). `LW_TEXLOG` now logs the FIFO's entries too.
   **The hang after the name entry** (fixed 2026-11-23): the course's load
   (`fn_0001ACC4`) keeps the course's data pointers at `0x105F80-0x105FE8`
   and `0x10657C`, read through the descriptor's directory entries; the
   dome's load leaves them on BOTE's data (`0xFF92xxxx`...), which only the
   overlay serves. After the name entry the CONGRATULATIONS screen (scene
   06) still reads the course's grid through `0x105F90`/`0x105F98`
   (`fn_00034BDC`); with PE's bytes there `fn_00034FF4` cleared a stack
   buffer of a garbage size past the end of RAM (`write outside RAM
   00800000`, the game stuck at `0x35080`). When the dome goes off mid-game
   dome.cpp now sets them as PE's own BEGINNER load does
   (`course_pointers_back`; checked against an outdoor race's RAM, all but
   `0x105F88`, a stream position the race moves on). Checked: a scripted
   dome race (`gas+@2300`, no steering) runs out of time after lap 3, the
   name entry, CONGRATULATIONS and back to the attract (scene 07, 02-05).
   **Blue patches in the race** (reported 2026-11-23 on Bazzite: "blue
   triangles on the road near the car" just after the start, gone after):
   not found yet. Seen twice in about ten runs, scraping the wall near the
   FOREST DOME lettering: the scrape's smoke trail (viewport 2, models
   `0x38E3D0-0x38E415`, PE's VROM pages, not served) was there; its
   texture, all its mip levels and its colours are the same as in an
   outdoor race. The yellow glow when scraping is the game's spotlight
   (colour 110 on all viewports), the same outdoors.
   **The scene byte `0x105005`** (by comparing RAM dumps around the name
   entry): 00 boot, 01-05 the attract, 0C-0D the entry and selects (one
   value for all of them), 0E-0F the course's load, 10-11 the race, 16-17
   RESULTS, 18-19 the name entry; the log's `[dome] scene` lines.
   **`0x73797A` is not a screen step** (7e and the course select below were
   wrong): it goes up by one every 256 frames (the top byte of a counter);
   it read 3 on the course select only because the scripted runs reach the
   select at frames 1413-1669. The VIEW toggle tested it, so it worked only
   then (fixed: the selects' step `0x500338`, below).
7d. *Missing until 2026-11-23:* the rock behind and between the
   waterfalls (blue there) and the fence away from the car, both fixed (the
   section visibility, below); some roof pieces still to check. Found while looking:
   - **The viewport layout differs.** BOTE sets up 16 world viewports for
     its BEGINNER, PE 13 (scene dumps at the same stretch, `out/scene.txt`):
     the dome's scenery lands one viewport earlier in PE (most of it under
     culling-hi node `0x800396` against BOTE's `0x8003D0`; nodes 0x3A words
     apart), and the viewports' settings are PE's: the world viewport's far
     distance 431.4 against 514.5, fog density 0.0001 against 0.0005 from
     0.039, the sun (0.20, 0.91, -0.37) against (-0.56, 0.78, 0.28); BOTE's
     viewport 4 holds 430 see-through polygons (the waterfalls and the
     fading rock, likely), PE's viewport 4 none. The renderer layers
     see-through surfaces per viewport, so rock and water split over
     viewports cannot come out right. **The next lead**: where each game
     sets up its world viewports per course (the per-frame display list is
     `fn_0000B89C` / PE `fn_0000E57C`, which copies the viewport template at
     `0x1004AC`; the per-group set-up `fn_0003D764` / PE `fn_0003DCA4`), and
     giving the dome BOTE's.
   - **The viewports are records** (2026-11-23, later): an array per course
     (BOTE `[0x105924]`, PE `[0x737A04]`; the record's size at `+8`), one
     record per viewport, picked by number (`fn_0003D7AC` / PE
     `fn_0003DCEC`: base + n * size) and set up by its handler
     (`fn_0003D764` / PE `fn_0003DCA4` call the record's handler, at `+0x34`
     in BOTE and `+0x10` in PE: the records' layout differs). The handlers
     (BOTE `0x3D8BC`-`0x3DFA8`, PE `0x3DED8`-`0x3EB24`) are reached only
     through the records; PE's are reworked (many only near matches). Each
     viewport's settings go into the template at `0x1004AC` (the fog's
     density at `0x100538`, written by `fn_0000B818`'s inner entry
     `0xB834`), which `fn_0000B89C` / PE `fn_0000E57C` copies into each
     viewport node of the frame's display list (RAM `0x660010` on,
     culling-hi from `0x8E000000`). BOTE's scene code for the selects
     (`fn_00038FE8`, `fn_00039EEC`, `fn_0003A0A8`) is a hand-written series of
     viewports. In the race the settings are not rewritten per frame. Moved
     BOTE code that picks a viewport (the roof: `fn_0003D764(3)`) reads PE's
     records with BOTE's offsets: with `+0x34` zero nothing is called (no
     stray calls seen over two laps), but it does not select what BOTE
     meant. Giving the dome BOTE's viewports means BOTE's record array and
     handlers (moved) for the dome's own drawing: not done.
   - The rock is drawn: the dome run's scene has the rock's textures
     (`06980200`, `06980280`, `049c0380`) as opaque triangles in viewports 9
     and 10 (BOTE: 10 and 11); the blue between the waterfalls stays, its
     cause not found. Tried: PE's own -1 for the sixth group's set-up in
     place of BOTE's 3 (no change). The attract demos differ between the
     games, so they cannot line two pictures up either.
   - Ruled out: the LOD tables (the per-frame block at culling-hi `0x1D00`,
     from RAM `0x661D10`: 976 of 1024 words the same; PE's extra entries
     95, 96, 100-103 are used by no dome node), the per-course LOD
     distances (`0xE31A4` / BOTE `0xD33D8`: the same), the stream (BOTE's
     sections only name the course's own nodes, groups 0, 1 and 5), the
     roof routine `fn_00055F0C` (it passes the same flagged numbers in both:
     an earlier note that BOTE's passes `0x16EE`... was a misread of the
     trace, the stream's call on the line before).
   - Tried and wrong: redirecting PE's stream step `fn_00053804` to BOTE's
     `fn_000526C0` (the moved step calls addresses 1 and 0x8C1A: it needs
     what BOTE's own stream start sets up); redirecting `fn_0003DCA4` (PE's
     HUD loses its dial and map).
   - **2026-11-23, later: where the rock and the fence go missing.** Scene
     dumps at the waterfalls (frame 4400 of the race recipe, both games):
     scene viewport i is culling node 5 + i, and both games give the same
     nodes the same LOD base (`0x800740`), so the LOD tables are not it;
     `LW_NOLOD=1` changes nothing for either. BOTE draws the near rock in
     node 15 (scene viewport 10: about 670 opaque and 900 fading triangles
     of `06980200`/`06980280`/`049c0380`); PE's matching viewport has 95,
     none fading. The far rock (node 16 in BOTE, 15 in PE, `far` set) is
     the same in both. Node 15's rock in BOTE comes from lists of one dome
     node each (L804E4C-E4F: nodes 5052-5055, `0x0C0CF2`...), not from the
     stream (PE puts the whole stream in one list): PE draws only some of
     them (5055, 5079). **The fence** above the outer wall: per track
     section pieces in a list an object builds each frame (BOTE culling-hi
     node `0x801018` -> lists `0x8058DD`..., PE `0x80102C` -> `0x8050DE`...),
     each piece a node of the course's resident block: four-child groups
     (wall top `00520200`, posts `02100200`, the mesh `72820680` with
     transparency, `008D0180`) or single wall-top pieces. PE's list has as
     many entries (103 against 83) and much the same sections, but far
     fewer four-child groups (the mesh 3 against 11): the builder picks the
     piece, and in PE picks the fenceless one beyond a short distance. The
     pieces' table, (node | 0x4000, section) pairs: BOTE `0xC1F00`-`0xC2358`.
     (Kind `0x56EC4` is the small flying creatures, 16 animation frames, not
     the fence; its variables map correctly.)
   - **Fixed (2026-11-23): the section visibility.** A store-watching BOTE
     (writes to the piece list, RAM `0x676384` = `0x660010` + 4 x (culling
     word - `0x800000`), little-endian) named the builder: `fn_00055F0C`,
     the roof object's routine, walks (node, section) pairs at `0xC1FFC`
     and keeps a piece when `fn_00052D38` / `fn_00052D60` say its section
     is seen from the camera's: `[0xFFFD0000 + course x 4]` -> by section a
     bitset of camera sections (indexed through `[0x105FA8] + 4` by the
     camera's section `[[0x1058E4] + 6]`); `[0x1052C4]` != 0 keeps all. The
     table is in the CROM's program image part (0x7D0000), which the page
     list leaves to PE, so the moved code read PE's outdoor BEGINNER's
     bitsets (0x24 bytes each, 239 sections) for the dome's sections
     (BOTE's: 0x34 bytes, 280). dome.cpp now serves BOTE's CROM 0x7D0000-
     0x7DCFFF while the dome is on (only that table in both; PE reads
     nothing else there, `LW_ROMMAP`). The fence's list then matches BOTE's
     (87 entries, 21 fenced groups, against BOTE's 83 and 21; PE had 103
     and 7), and **the rock behind the waterfalls is back** too (kind
     `0x5F4A8`'s table holds its nodes 5052-5060 by section: the same test):
     no blue left at the waterfalls over three laps.
   - Aids added: `LW_MODEL_LOG_FROM=N` (models from frame N on, to compare
     two games at the same stretch); pointer lists in the model path (`L`
     before the entry's culling address); `LW_WATCH_FROM=N` and
     `LW_WATCH_VALUE=lo,hi` in store-watching builds (stores from frame N,
     only those leaving a word in that range in either byte order).
8. Also per course and visual: `fn_0008F5E4` loads 8 floats by course from
   `0xE31A4` (PE; the light or fog) into `fn_0000E34C`.

The setting and VIEW held (`dome::g_default`, `dome::g_wanted`; offered
whenever BOTE's ROM is there, `LW_DOME=0` not): the GAME tab's BEGINNER
COURSE (OUTDOOR / THE DOME, `settings.ini` `beginner_course`) is the
default; BEGINNER chosen with VIEW held is the other one, for that game
(`dome::frame`: decided as the select's step leaves `0xADDD4`, with the
course still highlighted; VIEW no longer changes the setting). Shown by
the brackets below turning blue; until 2026-11-26 by notices (checked
2026-11-23 with `--auto coin@1000,start@1100,view+@1600,start@1400,
start@1700,...`: the log's `[dome] course select: course 1 chosen, VIEW
held: DOME`, both notices on screen, the race in the dome; without VIEW,
OUTDOOR). The course select (2026-11-23, by comparing RAM dumps of two
runs whose selects came at different times, one left to its countdown): the
selects' task keeps its step at `0x500338`: `0xADDD4` the course select
(then `0xADED0`, `0xADF98` as it closes), `0xAF218` the car select,
`0xAF310` AT/MT, `0xB079C`... (an index at `0x500334`: 0, 3, 4 ... 9 in the
race); the highlighted course is `0x500340` (1 BEGINNER, 2 ADVANCED, 3
EXPERT; it stays after the choice). The toggle tests the scene byte 0x0D
and the step `0xADDD4`. Wrong first tries: `0x73797A` (a frame
counter, 7f) and `0x731271` (0x34 for only part of the select).

The course select's corner brackets (2026-11-26): the red corners round
the highlighted course are the 3D engine's, not the 2D layers': one model
in VROM at `0x72E40B` (the scene dump names it by its end, `72E4A3`), 16
flat triangles (colour FF/00/01) in a viewport of their own at priority 3
over the 2D cards, flashing. `dome::frame` sets `g_marker_blue` while
BEGINNER is highlighted with VIEW held, and keeps it through the select's
close (`0xADED0`, `0xADF98`) when BEGINNER was chosen so; the frame carries
it (`R3DFrameState::course_marker_blue`) and the scene builder draws that
model's polygons blue (`R3DSceneBuilder::model`). Checked with `--auto
coin@1000,start@1100,view+@1400 --shot 1512`: the 16 triangles blue;
without VIEW red; chosen with VIEW the log's `DOME`, red again at the car
select (`0xAF218`).

## Memory and code map

What is known of the program, for finding things again:

| Address | What |
|---|---|
| `0x1540` | the program's entry (the boot code's `rfi`) |
| `0x2FD0`.. | the system call handler: the table at `[0x70A008]`, indexed by r3 |
| `0x624C` | the program's system call wrapper |
| `0x9A39C` | the main loop |
| `0x7306A0` | end of the 2D call queue (entries from `0x735EEC`, 12 bytes each) |
| `0x730668` | the text cursor: an address in the name tables (`fn_0000C0B0` sets it) |
| `fn_0000A5C4`, `fn_0000A390` | print a string at the cursor (`lwbrx`/`stwbrx` into the name tables) |
| `fn_0000ADBC` -> `fn_00012D28` | clear the four layers' name tables (a byte-reversed fill) |
| `fn_0009CD14` | GAME ASSIGNMENTS, once a frame |
| `0x10018C` | the operator settings (the EEPROM's block, above) |
| `0xE5538`.. | GAME ASSIGNMENTS' rows; value names from `0xE536C` |
| `fn_0007BA18` | builds the protection's code at `0x55D000` |
| `fn_0000D358`, `fn_0000C6F0` | square root, atan2 (read FPRF) |
| `0xF00C0000`-`0xF00DFFFF` | the backup RAM, 128 KB (`save/backup_<set>.bin`) |
| `0x737C60` | not 0 during a player's race (5 in PE), not in the attract demo (`d2_in_race`); BOTE `0x1054C9` |
| `0x514F0`.. | counts `0x737C60` up at the race's load (BOTE `0x50B78`) |
| `0x4FF80` | a race's reset: clears `0x737C60` and its neighbours at RESULTS (BOTE store at `0x4F7B0`) |
| `0x12DA4`-`0x12F60` | the network board's routines: settings, start/stop (`0x12E60`/`0x12E68`), status (`0x12E7C`/`0x12E88`), command acknowledge (`0x12EC8`), shared memory test (`0x12EE4`) |
| `0x18714`, `0x93DB8` | the board's self test; the link's start and wait (LINK ID not SINGLE) |
| `0x737B90` | LINK ID in RAM; `0x10062A`/`0x10062B` the cabinets linked and this one's number (each + 1) |
| 2D layer A' (1), rows 224-279 | ROLLING START!!: picture in plane columns 0-457, moved by line scroll, its copy hidden by the mask |
| `0x105FC4` | the course (both games): 0 CHALLENGE / BOTE stub, 1 BEGINNER, 2 ADVANCED, 3 EXPERT, BOTE 4 a stub |
| `fn_0001ACC4` | the course's load (BOTE `fn_00019680`): descriptor table `0xDA11C` (BOTE `0xCDD64`), 0x80 bytes per course |
| `0xFF800000` | the fixed CROM's course directory, 16 pointers per course (BOTE `0xFF900000`) |
| `0x105FB4`, `0x105FB0` | the course's segment count and segment list; a car's segment is its `+0x112` |
| `0x105FAC`, `0x105F88`, `0x105FC0`, `0x105FBC`, `0x105FB8` | other blocks and tables of the course (The courses of the two games) |
| `0x105F88` | the scenery stream's sections (from banked bank 5's course directory, `fn_00052C40`) |
| `0x711278` | the node list: node number -> culling address (`fn_0000F330`); BOTE `0x7203F0` |
| `0x72E068` | the node list's base by course (5328, 5514, 5916, 7833); `[0x105038]` the course's |
| `0xCBFF8`, `0xCBFD4` | the stream's groups a section by course, a set-up value by group (BOTE `0xBA6C4`, `0xBA6A0`) |
| `fn_00053804` | the stream's step: a section's groups to Real3D lists (BOTE `fn_000526C0`) |
| `0x500338` | the selects' task's step: `0xADDD4` the course select, `0xAF218` the car select, `0xAF310` AT/MT |
| `0x500340` | the course select's highlighted course (1 BEGINNER, 2 ADVANCED, 3 EXPERT) |
| `0x73797A` | not a screen step: the top byte of a frame counter (+1 every 256 frames) |
| `0x105005` | the game's scene: 01-05 attract, 0C-0D entry and selects, 0E-0F course load, 10-11 race, 16-17 RESULTS, 18-19 name entry (same address in BOTE) |
| `0x737B9C` | 1 while a game is in progress (entry to name entry), 0 in the attract (BOTE `0x735114`) |
| `0x110000` | the stream's output buffer (node addresses after `fn_0000F330`) |


## Debugging aids

`tools/games.py`, `insn_hooks`: C++ the recompiler emits right after a
given instruction (not a branch), per set: small changes to what the game
does (the widened culling).

When generating the code (`tools/recomp.py`, then rebuild):
- `LW_SP_CHECK=1`: every call reports a stack pointer that comes back changed (`[sp]`).
- `LW_WATCH_STORES=1`: then `LW_WATCH=lo,hi` at run time prints the stores
  into that range with the instruction that made them (`[store]`).

At run time:
- `--trace A,B` (hex addresses) counts the calls, and prints the registers of
  the first 3 of each and the callers (the LRs saved in the stack's back
  chain: this ABI saves LR at 4 in the function's own frame).
  `LW_TRACE_FROM=N`: the first 3 from video frame N on; `LW_TRACE_MAX=N`:
  N of them instead of 3.
- A call made through a system call (`sc`, `fn_0000624C`) shows the kernel's
  stack (callers `00800000`): the program's return address is in r31 (SRR0)
  and its LR in r27.
- The log prints `frame N (pc ~X)` every 60 frames: X is where the game was
  at that frame's start, a quick pointer to a loop it is stuck in.
- F12 or `--shot N`: `out/capture.bmp` (the picture), `out/scene.txt` (the 3D
  scene; since 2026-11-23 each viewport's spotlight too: colour as R G B
  bits, centre, radius, start, extent), and in `out/2d/` the 2D layers as PNGs and their memory as the
  screen showed it (`capture_N_vram.bin`: patterns, name tables at
  `0xF8000`, palette at `0x100000`, registers at `0x180000`; tilegen.h).
- `SR2_RAM_DUMPS=F1,F2`: the RAM to `out/ram_F.bin` on those frames.
  `SR2_POKE=ADDR=VALUE@FROM-TO`: a RAM word written every frame.
- **Frame interpolation** (the images between two game frames; see
  "The flickering joints"): `LW_INTERP=T` draws every image at the fixed
  point T between the previous game frame (0) and this one (1), captures
  included (otherwise `--shot` and `LW_SHOTS` never interpolate);
  `LW_UNPAIRED=1` paints, self-lit, the vertices that found no partner in
  the previous frame (magenta: no polygon, yellow: another vertex, cyan:
  moved too far); `LW_UNPAIRED=2` only those that no model or camera motion
  could place either (in a race: sparks and smoke only).
- `LW_FILM=FIRST,COUNT[,EVERY]` records snapshots of the 3D frames from
  FIRST (the 3D frame count, not the shown frames of `--shot`: a race's
  first lap is around 7600 with the race recipe) to `out/film/` (12 MB each:
  the recording skips game frames); `--replay out/film` (a folder) plays
  them back in order through the scene builder, each image saved to
  `out/film_out/`: the same frames through two builds, to compare.
- `LW_SLOW=N[,FROM]` runs the game N times slower from game frame FROM,
  so that `LW_FILM` keeps every frame (at full speed it saves one in 2-4).
  `LW_SLOW=N,race`: from the race's start (the countdown), menus at full speed.
  `LW_PICS=1`, `LW_RING=N`, `LW_NEARLOG=path`, `LW_WORLD_VP=N`: see the
  dome's road crack (Next).
  `out/film` can be a link to a folder in memory (`/tmp`): 12 MB a frame.
  The 3D frame count is about twice the game frame's (the game closes each
  3D frame twice); `LW_FRAMELOG`'s `F` lines give both.
- `LW_TEXLOG=1` prints each texture upload through the texture port and
  (since 2026-11-23) each entry of the texture FIFO (`[tex] port` / `[tex]
  fifo`: source, header, place, page and size, the game and 3D frames).
- `LW_FRAMELOG=file`: a line per prepared game frame (`R`) with the
  builder's stages in ms (`nodes track screen pack pair smooth sync`), only
  while interpolating (not with `--shot`).
- `LW_SNAP_AT=FIRST,EVERY,COUNT`: a snapshot (as F9) at those 3D frames
  (`out/snap/`), and since 2026-11-20 the next 2D layers to `out/2d/` with
  their memory (`capture_N_vram.bin`): the way to dump the 2D layers through
  an effect (`--shot`'s own 2D capture is lost when the run ends at once).
  The 3D frame count runs about 1100-1600 ahead of the shown frame by the
  rolling start and varies between runs: take a wide range.
- **Ray tracing without an RT GPU**: Mesa's software Vulkan driver
  (lavapipe, `vulkan-swrast` on Arch) offers ray queries:
  `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json ./Daytona2PE
  --replay out/snap/shot.bin --shot 1 --shadows --rt ao --gi low` renders a
  snapshot with it (the log: `GPU: llvmpipe`, `ray tracing available`).
  About 1 image a second at 683x384: replays only, not a running game. A
  wrong file name there gives "Could not start Vulkan" in a dialog.
- `LW_CULL_43=1`: the game's own 4:3 culling of the opponents (not
  widened to the window), to compare.
- A store-watching build without disturbing `build/`:
  `LW_WATCH_STORES=1 python3 tools/recomp.py data/dayto2pe/crom.bin
  $PWD/build_watch/gen`, then `cmake -S . -B build_watch/pe -G Ninja
  -DCMAKE_BUILD_TYPE=Release -DD2_SET=dayto2pe -DGEN_DIR=$PWD/build_watch/gen`
  and build; run it with `--data data/dayto2pe` and `LW_WATCH=lo,hi`. It
  prints the first 200 stores. (Delete `build_watch/` after: git does not
  ignore it.)
- `LW_SLIDE_LOG=1`: each sliding banner found (rows, layer, picture, where
  the game puts it and where it is drawn); `LW_NO_SLIDE=1`: none moved, the
  game's own picture with the edge columns repeated (to compare).
- `[race] on/off at frame N` in the log: `d2_in_race()` changing.
- `tools/diff_unicorn.py` with `--diff FN@FRAME` compares a function with
  Unicorn's PowerPC; it works on Daytona too.
- `LW_ROMMAP=file` (2026-11-23, `src/common/rom_map.h`): at the exit, a
  line `<rom> <offset> <frame>` for every 4 KB page of the fixed CROM
  (`crom`), the banked CROM (`banked`, offsets in `g_banked`) and the VROM
  (`vrom`) that was read, with the first game frame that read it: the CPU's
  reads of the CROM windows (`rom_ptr`), the texture port's uploads and the
  scene builder's model reads. `LW_ROMMAP_FROM=N`: only reads from frame N
  on (the boot's tests read most of the VROM). Costs nothing when unset.
- `LW_MODEL_LOG_FROM=N`: with `LW_MODEL_LOG`, only from game frame N on
  (to compare two runs at the same stretch). Pointer lists appear in the
  path as `L` and the entry's culling address.
- Store-watching builds: `LW_WATCH_FROM=N` (stores from frame N on) and
  `LW_WATCH_VALUE=lo,hi` (only stores leaving a word in that range, either
  byte order).
- `LW_MODEL_LOG=lo,hi` (hex model addresses, 24-bit; since 2026-11-23 once
  per viewport, with the first polygon's texture as the scene dump writes
  it): each model in that
  range drawn once, with the culling node that led to it and the path of
  nodes from the viewport down (`[model] ... path ...`; the scene builder;
  nodes reached through a pointer list are not in the path).
- `LW_DMA_LOG=1`: every block copy (Real3D DMA, the SCSI's memory move)
  with its destination, source, length, swap and frame (`[dma]`): how the
  culling and polygon RAMs are filled.
- `SR2_RAM_DUMPS_R3D=1` with `SR2_RAM_DUMPS`: also the Real3D memories
  (`out/real3d/culling_lo.bin`, `culling_hi.bin`, `polygon.bin`, the last
  closed 3D frame; culling words little-endian) on those frames; needs a
  window.
- The dome (`src/runtime/dome.cpp`): `LW_DOME=1` the dome the default for
  BEGINNER, `LW_DOME=0` the dome not offered; `LW_DOME_HI=1`,
  `LW_DOME_POLY=1` experiments (BOTE's culling-hi words, its polygon RAM).
  Not in `--headless` runs (loaded with the window's set-up).
- `LW_OBJ_KILL=LIST,END,F1,...` (hex): at frame 60, the records of the
  course object list at LIST whose first step is one of F1... get the step
  END (BOTE: `LW_OBJ_KILL=BA8DC,52D04,55CB0` takes away the dome's roof):
  what each kind of object draws.
- `tools/recomp.py` entry_hooks (games.py `entry_hooks`, a dict or a
  function giving one): C++ at a function's start, before its first
  instruction (the dome's redirects).
- `build/transplant_map.txt` (tools/transplant.py build): each moved
  function's new address, each data block copied and each address mapped.
- `tools/match_functions.py SET_A SET_B ADDR...`: a function of one program
  matched in the other (instructions compared with addresses left out).
- `tools/dome_pages.py`: `res/dome/pages.txt`, the pages of BOTE's ROMs
  served while the dome is on, from `LW_ROMMAP` runs (its docstring).
- `tools/rommap.py ranges MAP [rom]` and `only A B [C...]`: an `LW_ROMMAP`
  file as merged ranges, and the pages one run read that others did not.
- `tools/disasm_refs.py SET ADDR...`: the instructions of the translated
  program (the generated code's comments) that form one of the addresses
  with a `lis` pair; `--cmp ADDR`: for each byte load of it, the immediate
  it is compared with next, or "table" (how the course number is used).
- `tools/romdiff.cpp` (`g++ -O2`): how much of one ROM is anywhere in
  another (64-byte windows at any alignment), per region.

## Testing

- **Two linked copies on one PC** (`--link`): the second copy needs its
  own `save/` (both write the EEPROM and the backup RAM). Make a folder with
  links to the project's `data`, `res`, `textures` and `third_party`, a
  `save/` copied from the project's and an `out/`; start the master in the
  project's folder and the other in that folder, both with `--data
  data/dayto2pe` (with `--data` the program stays in the current folder):
  `--link host` and `--link 127.0.0.1`. The same `--auto` race recipe on
  both from frame 1500 (`coin@1500,start@1600,start@1900,start@2200,
  start@2500,gas+@2800`) gives a race of two at about frame 3850.

- **Captures need a window**: `--headless` never renders. Use
  `./Daytona2PE --no-menu --rt off --no-gi --msaa 1 --auto ... --shot N`
  (ray tracing on this Intel iGPU stalls the run). A run is at real speed:
  frame 3800 takes about a minute.
- **Scripted input**, `--auto name@frame,...` (`AutoInput`, `inputs.cpp`):
  `coin`, `start`, `gas`, `brake`, `view`, `up`/`down` (shifter), `test`,
  `service`, `aimX/Y` (the wheel from then on, 128 centred); a trailing `+`
  holds the button.
  - A race: `coin@1000,start@1100,start@1400,start@1700,start@2000,gas+@2300`
    (add `aim118/128@2600` for a gentle left). Frame 2600 is the AT/MT
    select, 3200 the load, 3800 the rolling start.
  - GAME ASSIGNMENTS: `test@300`, then `service` 8 times every 20 frames
    from 360, then `test@540` (the arrow starts on EXIT).
  - Each course (2026-11-23, both games): `coin@1000,start@1100,
    aimA/128@1300,start@1400,start@1700,aim128/128@1850,start@2000,gas+@2300`
    with A 128 BEGINNER, 160 ADVANCED, 190 EXPERT; at frame 5000 the race
    is about 25 s into lap 1. Run each from its own folder (Two runs side by
    side) to run two at once.
- **Supermodel 0.4** is in `supermodel-0.4-*/` (ignored by git), its NVRAM patched
  to LINK ID SINGLE (or it loops on "network board not present"). It is the
  reference for the picture. Its source (a later commit, 596f154) is in
  `Supermodel/` (ignored by git): the renderer is `Src/Graphics/New3D/`.
  To capture it (2026-11-20, checked):
  `cd supermodel-0.4-*; WAYLAND_DISPLAY= SDL_VIDEODRIVER=x11 SDL_VIDEO_DRIVER=x11
  ./supermodel ../roms/dayto2pe.zip -window -res=496,384 &` with
  `python3 tools/xgrab.py Supermodel START END PERIOD DIR` started at the
  same moment (PPMs of its window from START to END seconds; about 2-3
  grabs a second). Arch's SDL2 is SDL3's compatibility layer, which wants
  `SDL_VIDEO_DRIVER` and opens a Wayland window unless `WAYLAND_DISPLAY` is
  empty. Its `ROMs/dayto2pe.zip` link (`../../../roms`) broke with the
  split: give the zip's path as above. Its boot is faster than the port's:
  the attract's pit scene is at about 6-14 s, the engine-bay shot at about
  14 s. Something (a pad or wheel mapped to its START) took it to COURSE
  SELECT at about 11 s in one run. To press its keys: a uinput keyboard
  that only presses while its window has the focus. Match the window by its
  exact title: other windows' titles contain the project's name.
- **Supermodel scripted** (2026-11-23): `tools/supermodel_auto.patch` (to
  `Supermodel/`'s `Src/OSD/SDL/Main.cpp`; `git apply -p1` there, then
  `make -f Makefiles/Makefile.UNIX`, best in a copy) adds, all off unless set:
  `SM_AUTO="coin@1000,start@1100,start@1400,start@1700,start@2000,gas+@2300,aim112@r42,aim128@r142"`
  (inputs by frame, or `rN`: N frames after the race's start, the scene byte
  `0x105005` reaching `0x10`; `aimX` the steering's value from then on),
  `SM_SHOTS="EVERY,FROM,TO"` (`r` too) into `SM_SHOTDIR` (BMPs written
  bottom-up: `tools/bmp2png.py`, then `magick ... -flip`), `SM_QUIT=N`. Run
  from `supermodel-0.4-*/` with `-no-throttle -no-vsync` (about 35 frames a
  second here) and the X11 variables above. Battle on the Edge needs
  `NVRAM/daytona2.nv`: made from `dayto2pe.nv` with the game name at 0x53,
  the EEPROM's 128 bytes at 0x83 (`save/eeprom_daytona2.bin`, the same byte
  order: LINK ID SINGLE) and the backup RAM after the "Backup RAM" block's
  header (`save/backup_daytona2.bin`). Its boot is faster, so the same
  select presses pick another car (Chums, not Scorpio): compare places on
  the track, not frames.
- **MAME** (0.289 installed, 2026-11-20) as a second reference: it needs
  `segabill`'s `epr-18022.ic2` (the billboard board's program, not the
  picture); a blank 64 KB stand-in in a folder of its own on the rompath
  gives a checksum warning and it runs. Without LINK ID SINGLE it stops on
  the boot screen: copy `save/eeprom_dayto2pe.bin` (the same byte order)
  to `<nvram_directory>/dayto2pe/eeprom`. Run:
  `WAYLAND_DISPLAY= SDL_VIDEODRIVER=x11 SDL_VIDEO_DRIVER=x11 mame dayto2pe
  -rompath "roms;<stand-in folder>" -window -nomaximize -resolution 496x384
  -skip_gameinfo -nvram_directory <dir> -cfg_directory <dir> -sound none
  -noplugins` and grab with `tools/xgrab.py "Daytona USA 2: Power"` (its
  window's title). The attract's engine-bay shot is at about 28 s.
- **Interpolation A/B**: record a film once (`LW_FILM=7600,8` with the race
  recipe and `--shot 4500`), copy `out/film` aside, then for each build
  `LW_INTERP=0.5 ./Daytona2BOTE --rt off --no-gi --msaa 1 --replay <film>`
  and compare `out/film_out/*.bmp` (`magick compare -metric RMSE`).
- **Two runs side by side** (an A/B of a setting): run each from its own
  folder with `--data data/dayto2pe` (a folder holding links to the
  project's `data/`), so its `out/` is its own: without `--data` a program
  changes to the project's folder and both write the same `out/shots`.
- What a capture inside the renderer shows is not what Wayland shows (the
  swapchain's colour space): for the final colours, ask for a screenshot of
  the desktop.

## Open issues

- The menu art is the user's own, in `third_party/menu/dayto2pe/` (not in
  git): without it the menu draws its placeholder.
- The Bazzite package runs on the user's Bazzite PC (Beelink SER8, 2026-11-20:
  a race played). 2026-11-21, the user: it works "perfectly" in Steam's
  Game Mode (gamescope), the menu colours are right, and START on the pad
  "works nicely". A wheel there and the GAME switch are not reported on yet.

- START on a real pad: tried by the user on the Bazzite PC (2026-11-21),
  works. On a wheel not tried yet (the scripted input bypasses
  `poll_gamepads`). The race
  test is checked by the `[race]` log only.
- The attract's THE HEAT IS BACK: "BACK" slides on the primary layer and is
  left as the game draws it (appears at the 4:3 edge, its edge column
  repeated outwards). Moving it showed the grey filler beside it.
- A banner is found once its scroll has gone 12 pixels one way: its first
  two or three frames (a few pixels of it at the 4:3 edge) are drawn as the
  game puts them.
- The attract's engine-bay shot (Power Edition, about frame 935-960 with
  `--no-menu`): as the hood closes, a dark box rises in front of the
  camera, over the technician (user's screenshot,
  `out/screencaputre/engine_bug.png`). It is part of the car's model
  (viewport 8, node `0x8001D0`, texture `0x002402E0`, flags textured +
  specular), at a depth of only 0.044-0.06 in front of the camera. Supermodel
  draws the same box at the same moment (captured 2026-11-20), and uses
  the same near plane (`NEAR_PLANE 1e-3`, New3D.cpp; culling only against
  the four side planes, no near test). MAME 0.289 does not show it
  (captured 2026-11-20): its renderer (model3_v.cpp, `draw_viewport`) uses a
  hard-coded near plane of 1.0 and clips the frustum before the divide.
  Tried here (2026-11-20, reverted): a near clip in r3d.vert
  (`gl_ClipDistance = w - N`, the projection and depth unchanged). At 1.0 it
  removes the box but also the race HUD's 3D POSITION digits (0.35 from the
  camera). At 0.25 the box is gone for the whole shot, but over a whole
  attract and a race many frames have polygons lying entirely nearer than
  0.25 over large parts of the screen, in overlay viewports (priorities 1-3,
  not the world): the game draws them that close on purpose, so a near
  plane at that distance is not what the hardware does, and MAME's missing
  box is a side effect of its own near plane. The viewport nodes' words
  0x2B and 0x2C (near and far in MAME's notes) are all 0 in this scene. The
  box polygons' headers are ordinary (h0 `& 0x300` clear; texture 32x32).
  Open: what hides it on the real board, if it is hidden. 2026-11-25: the
  user found footage of a cabinet's attract that seems to show the box
  too (a second source wanted before calling it the arcade's own); a fix for this shot alone (the car's
  viewport, polygons all within about 0.06 of the camera) would be a
  game-specific patch.
- In the attract's race demo, a wall the car scrapes along comes out solid
  white (frame 5060 of a scripted run): a spark or smoke effect, or a bug.
  Not looked at yet.
- The scene build takes about 16.5 ms a game frame on this laptop during a
  race (`LW_FRAMELOG`: nodes 7-8, track 4-5, pair 6), close to the 17.4 ms
  a game frame lasts; it runs on its own thread, but a slower CPU would
  fall behind. The pairing (`pair_copies`, `link_previous`) and the world
  tracking are the places to look.
- Sparks and tyre smoke are new polygons every frame in a viewport with no
  common motion: they are not interpolated (drawn where the game puts them).
- The laptop's iGPU draws about 15 images a second in a race with the
  default 4x MSAA at 1368x770 (GPU 55 ms an image): MSAA off, or a lighter
  default for small GPUs, is worth looking at.
- Linked play (`--link`, The network board) races two copies on one PC;
  between two PCs it links, but the players raced alone (The network
  board: the settings and the join window). Set from the NETWORK tab
  (2026-11-25) or the command line.
  Not tried: more than two cabinets, the pause menu while linked (it stops
  that copy's game, so the others wait for it; after 30 s they take the
  link as broken), a cabinet leaving at the selects, starting again after
  the link broke (the board stays broken until the game restarts it), and
  the Windows sockets (the code is there, not built).
- The sun clamp is set per game, not decoded from the JTAG mode word.
- Daytona's ROM is not read from the zip directly (`rom_zip.cpp`, `--rom`,
  still knows only Sega Rally 2's layout): `build.sh` extracts it to `data/<set>/`.

## Next

- **The dome's road crack: found and fixed (2026-11-24, third session;
  confirmed by the user in a race, 2026-11-25).** The cause: `r3d_widen_screen_fills`
  (r3d_screen.cpp) stretches x by the window's width over 4:3 for every
  triangle of a full-screen viewport that is not the world whose screen box
  covers the viewport (fades, flashes). The world tracking keeps the dome's
  far structures (viewport 8) as the world all race (its rule of keeping
  last frame's scenery), so the road (viewport 10) is not the world; a road
  triangle beside the car with a corner almost at the camera's plane
  projects to a box thousands of pixels wide, passed the test and was
  stretched (model `64955D`, x times 1.376): its edges no longer met its
  neighbours', and the crack showed what is under the road (the dome's
  girders, earth, the clear colour). Only for frames where such a triangle
  is near (several a second through the first corner, never in a replay:
  a replay's fresh tracking takes the road for the world). Fixed: a fill's
  corners at much the same depth (at most 2x; the fills seen are 0.25 to
  0.29 deep; the road triangle 0.96 to 9.9); the attract's flag swinging
  past the camera (0.002 to 0.009) was stretched too and no longer is.
  Checked: five of the user's cracked frames (`out/snap/dome_crack/run4`,
  replayed with `LW_WORLD_VP=8`, as live) show the crack before and not
  after.
  How it was found: F9 saved the frame before the one pictured (fixed);
  `LW_PICS=1` (a picture of every 3D frame of a race, `out/pics`) and
  `LW_RING=N` (F9 saves the last N frames, `out/snap/ring`) caught cracked
  frames; `LW_NEARLOG=path` logs the triangles near the camera of every
  frame drawn (live = replay); `LW_WORLD_VP=N` (as the scene dump numbers
  the viewports) reproduced it in a replay.
  Still open: the world tracking's choice in the dome (the road not the
  world: no atmosphere on it). With the road as the world (a replay), the
  wall's FOREST DOME letters (model `649AC9`, tex alpha, luminous) are not
  drawn at all; with the live choice they are, and seen from against the
  outer wall (a scripted race, frames 6996-7072) they are huge, black over
  the road's edge, which looks like the arcade's perspective but is not
  compared with Supermodel.
- **(Previous notes on the crack, kept for the record.)** Reported
  on the Bazzite PC (package of 2026-11-23 21:19, after the layered
  polygons): road around the car missing, black or blue, from the first
  touch with another car just after the start; after the first corner no
  touch brings it back. Reproduced on this laptop with the user playing
  (BEGINNER with VIEW held; `LW_SLOW=8,1500 --no-interp`, F9 while driving):
  a thin straight crack, dark with a blue edge, from beside the car to the
  window's right edge. It shows **after an F9** (the snapshot's stall):
  fine at first, back after a few presses. So a stall, or the hitch of the
  first collision, brings out something that builds up over the frames.
  - Evidence, kept in `out/snap/dome_crack/` (git ignores `out/`): the F9
    pictures that show it, 4130, 4206, 4248 (8x slow), 4416, 4438, 4460,
    4470, 4496 (8x slow, the whole texture RAM sent each frame), 4148,
    4202 (3x slow; saved before the dome flag below: replay them with
    `LW_REPLAY_DOME=1`, and their `.txt` has no `B` lines); and the
    Bazzite PC's `bazzite_241126_1746/snap_3454` (taken in the pause menu:
    its `.bmp` is the menu's blurred picture). F12 saves only the 2D layers
    and the sky: **F9** is the key for the 3D.
  - The same frame replayed (`--replay .../snap_4206.bin --no-interp`) is
    whole, and so was a film of the stretch (`LW_FILM`, no frames skipped,
    replayed with `--no-interp`).
  - Ruled out: the frame smoothing (`--no-interp` shows it); the dome flag
    (`[dome] on` once, never off); the sky pictures (F9 only saves PNGs); the
    texture uploads (the whole RAM sent every frame: still there); models
    starting with shared vertices (none: `prev_` carries over between
    models as in Supermodel); clipping (the builder does none).
  - The lead: live and replayed scene dumps of `snap_4438` hold the same
    triangles but one: viewport 10, tex `06d80000`, nearest z 2.465, its
    corner near the camera (bottom left) elsewhere live (bbox x -179.3 ..
    1300.5 live, -62.6 .. 1012.8 replayed); the long seam to the upper
    right is that triangle's edge. Also `R3D_WORLD` differs between live
    and replay (tracking state).
  - Next: print that triangle's vertices (model address, positions) in the
    scene dump, live (a new F9 run by the user) and replayed; then what
    moves a road vertex after a stall: the world tracking's lowering of
    cars and actors (`r3d_world.cpp`, `held` keys that a road piece could
    inherit), `settle_player_car`.
  - **Second run (2026-11-24, `LW_SLOW=8,race --no-interp`, 27 F9s, kept
    in `out/snap/dome_crack/run2`; the crack in 4166, 4188, 4270, 4282,
    4304): the F9 snapshots never held the frame pictured.** The `.bmp` is
    the next image presented, and the frame loop took a newer game frame
    before it (live HUD timer 3"561, the replay of the same `.bin` 3"526:
    two frames apart). So the `.bin` and the `.txt` were the frame before
    the picture, which is why every replay and every dump compared was
    clean (the scene dumps of all 27 equal their replays' in every
    position). Fixed: the snapshot is now saved after the pass's frame is
    chosen (app.cpp, `snap_now`); a scripted dome race's snapshots replay
    to the same picture as their `.bmp`, HUD and all. **All the
    evidence above (the lead included) is of the wrong frame: the next F9
    run is the first whose `.bin` holds a cracked frame.** Then: replay it
    (`--replay ... --shot 1 --no-interp`); if the replay shows the crack,
    the scene dump's near triangles (z < 20, now with each corner and its
    model, `model 64955D` is the banked road near the camera, with corners
    behind it) say which; if not, the renderer's state (the GPU side).
  - Also seen: live, the world tracker keeps viewport 8 (the dome's far
    structures, model DE9B64 among them) as the world for the whole race,
    by its rule of keeping last frame's scenery (3400 polygons, 4x of
    which beat the road's 7500); a replay takes viewport 10, the road. So
    live the dome's road has no `R3D_WORLD` (no atmosphere). Not the
    crack (replays forced to viewport 8 with `LW_WORLD_VP=8` are clean,
    though of the wrong frame), but to look at.
  - Debugging aids added: `LW_SLOW=N,race` (slow from the race's start:
    scene byte 0x10, whatever the menus took); `LW_WORLD_VP=N` (viewport N
    the world); the scene dump's `model` per triangle (`R3DScene::tri_model`)
    and the corners of those within 20 of the camera (`v`, with `prev`).
  - Done on the way: snapshots save the dome flag (`R3DFrameState::dome`, a
    byte at the end of the `.bin`; `LW_REPLAY_DOME=1` for older ones: dome
    replays drew PE's models); the scene dump lists the back faces left
    out (`B`); a keyboard that is also a joystick (Ducky One 3: ten axes
    resting at -32768) no longer steers (the steering axis counts once it
    moves, wheel.cpp).
- Linked play between the laptop (on mains power) and the Bazzite PC
  again, with SETS: both on the new build (link version 2), the second
  START during WAITING FOR YOUR ENTRY!. If they still race apart, both
  logs: whether the joining PC's `[link] the master's settings` line
  appears, and what each shows when the other starts. Then the internet: every frame waits for a round trip, so 30 ms of ping would
  slow the game to about 30 frames a second. To try: the blocks sent a few
  frames ahead (the game would see the others' blocks that many frames
  late, as it already sees them one frame late), keeping the frames in step
  without waiting for each round trip; whether the game's car positions and
  its own sync tolerate the delay is the question. The menu entry and
  finding the host on the network are done (below).
- **The NETWORK tab (2026-11-25).** OPTIONS, NETWORK: LINK (OFF, HOST,
  JOIN), PCS IN ALL (hosting, 2-8), HOST ADDRESS (joining), this PC's
  addresses (`net_local_addresses`, net_board.cpp: the up interfaces but
  the loopback and the bridges of docker, libvirt and veth) and NOW (the
  link this launch, or RESTART TO APPLY). settings.ini: `link`,
  `link_players`, `link_address`, `link_port` (no row: rarely changed);
  `options_from_settings` turns them into `--link`'s text, which the
  command line, parsed after, overrides (and `save_settings` keeps the
  file's own value for a key the command line changed). Applied at the next
  launch only: the board is started and LINK ID written to the EEPROM
  before the menu. HOST ADDRESS: Enter (or a click) starts typing it
  (`Frontend::address_key`): digits (the keypad too, mapped in
  win32_shim.cpp), `.` or Right to the next number, Up / Down +-1, LB / RB
  (Q / E) +-10, Backspace, Enter keeps, Esc puts the old one back; it
  starts from this PC's network with `.1`. Checked: a scripted menu run set
  JOIN 192.168.1.10; the next launch logged `[link] joining
  192.168.1.10:7700` and NOW showed JOINING (captures). Not tried: HOST
  from the menu between two PCs.
- **Finding the host (2026-11-25).** `--link auto` (HOST ADDRESS AUTO,
  settings.ini `link_find`, the default for JOIN): the joining PC's
  `connect_loop` asks before each try (`find_master`, net_board.cpp): a UDP
  `D2LINK?` on the link's port number to 255.255.255.255, each interface's
  broadcast address and 127.0.0.1 (two copies on one PC), and takes the
  first `D2LINK!` answer of the same link version and game set (the answer
  carries the TCP port). The master answers on that UDP port from its own
  thread (`answer_loop`) for the whole run. NOW follows it live
  (`link_status_now`, app.cpp: LOOKING FOR THE HOST, JOINING x, LINKED TO
  x). Checked: two copies on this laptop, headless (the second in its own
  folder, `--link auto`): `found the master at 192.168.1.10:7700`, linked as
  cabinet 2 of 2. Not tried between two PCs (a firewall needs 7700/udp
  open too) or on Windows (the interfaces from the host name: no
  per-interface broadcast, only 255.255.255.255).
- Ready for the user to test (2026-11-21, third build): both programs and
  the Bazzite package with the cars kept in the window's sides (The cars at
  the window's sides). The second build (the attract's burning car steady,
  the race HUD at the sides from the race's first picture) and the first
  (the per-game settings, the colour wipe): the user's Bazzite tests of the
  menus, START on a pad and Game Mode all good.
- The widened culling (Findings, The cars at the window's sides): seen by
  the user in a race (2026-11-25: all cars drawn). On the Bazzite PC the
  build's time with more cars drawn (`LW_FRAMELOG`) not measured.
- The per-game settings (The launch menu, 2026-11-21): seen in captures
  from both programs; the colours seen by the user on the Bazzite PC
  (2026-11-21: "great"). Not tried yet: the GAME tab from the pause menu
  (its row disabled), an other game with no EEPROM file (its rows
  disabled).
- The race HUD at the sides (Findings): to be seen by eye in the window,
  moving (with MOTION SMOOTH), and on the Bazzite PC. Not looked at yet: the
  HUD in Battle on the Edge's other courses, and anything the game draws
  across a band's split for a moment (that band then goes back to the
  middle for those frames).
- Try START on the wheel (Open issues; on a pad it works).

- Compare the waterfalls' fade with Supermodel (Findings, The waterfalls:
  the fade and its two translucent layers); the fix is confirmed by eye on
  the laptop (2026-11-20), the Bazzite PC still to see it.
- Done 2026-11-19: Battle on the Edge as a program of its own; both games'
  programs in the project's folder (`Daytona2PE`, `Daytona2BOTE`, `build.sh
  pe|bote|all`); the menu's GAME choice, the last game played opening at
  the start, PLAY saying which game it starts; each game's logo, fitted to
  its shape (the square ones larger, the entries under them); the Bazzite
  container build.
- On the Bazzite PC: a wheel there, the GAME switch (the second program
  starting from the first's folder). Game Mode and a pad: working
  (2026-11-21).
- Battle on the Edge: its advanced and expert courses, a race finished, and
  the pictures compared with Supermodel as Power Edition's were (its
  settings against the GAME tab: done 2026-11-20, The operator settings).
- Steering the race well enough to finish all its laps (by default 8 on the
  beginner course, 4 on advanced, 2 on expert: GAME MODE NORMAL (SPRINT)).
- How the controls and the drive board's force feedback feel. The wheel and the pedals' ADC channels, the VR buttons, the
  drive board and the sound checked against the hardware.
- **The dome in Power Edition** (branch `bote-course-in-pe`, begun
  2026-11-23): Battle on the Edge's BEGINNER course in Daytona2PE, so that
  Daytona2BOTE can go. The plan and its phases: [DOME_PLAN.md](DOME_PLAN.md);
  the findings: The courses of the two games. The dome's scenery is drawn
  (2026-11-23), and its objects (the roof, billboards, waterfalls, course
  map) through tools/transplant.py. Next step: the rock behind the
  waterfalls and the missing roof pieces (item 7d: the dome's scenery goes
  into PE's 13 world viewports with PE's settings, not BOTE's 16: give the
  dome BOTE's viewport set-up); then a whole
  race and the other cars, the per-course light (`0xE31A4`), the notice's
  look (it borrowed the achievement toast: "ACHIEVEMENT UNLOCKED", and
  queued; since 2026-11-26 the select's brackets turn blue instead), and
  the setting offered.
  Background (2026-11-19): BOTE has the same boards and chip map (CROM 4x2
  MB, VROM 16x4 MB, the same DSB and drive programs), but its banked CROM is
  8 chips of 8 MB (2 groups of 32 MB, so PE's `bank_offset` does not fit
  it). It boots as a ROM set of its own (`./build.sh bote`, `Daytona2BOTE`;
  `romtool.py`: its chips, the banked CROM mirrored as the board decodes it;
  `games.py`: its protection, its key 0x29250E16, `local_calls` for
  fn_000085B0; `analyze.py`: its absolute jump tables).
