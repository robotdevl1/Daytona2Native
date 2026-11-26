# Daytona USA 2 Native

**Sega's 1998 arcade racer Daytona USA 2 Power Edition, running natively on
PC, with the original Battle on the Edge's dome as its BEGINNER course's
other scenery.** Not an emulator: the original PowerPC code recompiled to C++, around a
model of the Model 3 board, with a Vulkan renderer. Work in progress.

Based on [SegaRally2Native](https://github.com/snicolast/SegaRally2Native)
by snicolast: its recompiler, runtime, renderer and front end, extended for
Daytona USA 2 (its kernel and system calls, banked ROM, the 315-5881
security chip, its controls, its 2D and colours, its operator settings).
The licence and its additional terms are in [LICENSE](LICENSE).
Daytona USA is a trademark of SEGA; this project is not affiliated with or
endorsed by SEGA. The menu's pictures are not part of the port: their
sources and terms are in [docs/DAYTONA2.md](docs/DAYTONA2.md)
(Menu art credits).

## Nothing from the game is in this repository

This repository is **source code only**. Everything of SEGA's that the
game shows or plays is made **on your own machine, from your own ROMs**,
when you build or start it, into folders git ignores (`data/`, `build/`,
`save/`, `out/`). None of it is ever committed or published:

| What you see or hear | Where it comes from | What this repository holds |
|---|---|---|
| The game itself (its code) | your ROM's PowerPC program, translated to C++ by `tools/recomp.py` at build time, into `build/` | the translator, and addresses (never bytes) of the code it patches |
| The menu's logo | drawn by the build (`Daytona2PE --make-logo`): the game runs without a window to its own title screen, and that frame is drawn at a high resolution into `data/dayto2pe/logo.png`, with a thin white outline added round the black lettering | the drawing code and the hashes of the three title textures (to recognise them), not the textures |
| The menu music | two tunes of the arcade's music board the game never plays (its tracks 17 and 12), decoded from your ROM at the first launch into `data/menu_music_*.wav`, each looped where its music repeats | the track numbers and the loop points (sample positions), not the music |
| The title's sharper textures | upscaled from your ROM while the game runs | the upscaling code |
| The dome (Battle on the Edge's course) | its code and data moved from your `daytona2.zip` into Power Edition by `tools/transplant.py` at build time, into `data/` | the tool and the ROM offsets it reads (never the bytes) |

The only pictures in the repository are this project's own (the icon, the
padlocks), snicolast's credit, free CC0 button icons, and fonts under
their own open licences (Credits, below). The menu's photo is downloaded
by the build from Unsplash (free to use), not stored here. How this was
checked, file by file and through the whole history:
[docs/SHARING.md](docs/SHARING.md).

## Support

Questions, bug reports and help with this port belong here, in
[this repository's issues](https://github.com/robotdevl1/Daytona2Native/issues),
not on SegaRally2Native: snicolast does not work on, test or support the
Daytona port.

If you enjoy the port and want to support the work on it, you can sponsor
its author on [GitHub Sponsors](https://github.com/sponsors/robotdevl1).
It is entirely optional and buys nothing: there are no builds, early
versions or game files in return, and the game itself is not for sale
(see Terms, below).

## Terms

This is a **modified version** of
[Sega Rally 2 Native](https://github.com/snicolast/SegaRally2Native), the
original work of **snicolast**, shared under its licence:
[LICENSE](LICENSE), the MIT License with Additional Terms that win where the
two disagree. LICENSE is kept whole and names Sega Rally 2; its terms apply
in the same way to both Daytona USA 2 games here, Power Edition and Battle on
the Edge:

- **No ROMs and no game data.** This repository holds no ROM of either game
  and nothing made from one, and must never: no extracted data, translated
  or generated code, the dome's transplanted code, the menu logo the build
  draws, textures, models, music, sounds, snapshots or build output. All of
  it is made on your own machine, in folders git ignores.
- **No compiled builds.** Do not share the built program, or any package,
  installer or archive that runs the game (the portable Linux package
  included: it holds your ROMs), free or paid, and never in this repository's
  Releases. Everyone builds it from the source and their own ROMs.
- **Your own copy.** You need your own `dayto2pe.zip` (and `daytona2.zip`
  for the dome), and you alone are responsible for being entitled to them.
- **Forks** keep LICENSE whole, keep the credit to snicolast and say they
  are a modified version.
- **Not affiliated.** An unofficial, non-commercial fan project, not
  affiliated with, endorsed or sponsored by SEGA. Daytona USA, Daytona USA 2
  and all of their names, code, art, music and sounds belong to SEGA and
  their other owners; nothing here grants any right to them.
- **Unofficial downloads.** No ROM, game data or build of this project is
  distributed by its authors; any prebuilt download is in breach of these
  terms and not approved or supported.

## What works

A whole game: the boot, the attract, a coin, the course, car and gear
selects, the rolling start, a race with its HUD and pit stops, GAME OVER, the
name entry and the results. A launch menu (the game's logo drawn from your
ROM, a downloaded photo behind it, music of the arcade's) with the picture,
sound and controls settings, linked play, and the arcade's own (difficulty,
game mode and laps, country and language, vocal, free play, wheel force).
The colours match Supermodel's.

## The dome (Battle on the Edge's BEGINNER course)

Power Edition replaced the original Daytona USA 2's indoor speedway with
an outdoor one on the same track. With Battle on the Edge's ROM
(`daytona2.zip`) next to Power Edition's at build time, the dome comes back
as BEGINNER's other scenery:

1. Insert a coin and start a game as usual.
2. On the course select, steer to **BEGINNER**.
3. Hold **VIEW** (V on the keyboard, Y on an Xbox pad, the cabinet's VIEW
   button on a wheel). The flashing red corners around BEGINNER turn
   **blue**: the other scenery is chosen.
4. Keep VIEW held as you accept (GAS) or let the countdown run out. The
   race is in the dome.

Without VIEW, BEGINNER is the outdoor course. The launch menu's GAME tab
has a **BEGINNER COURSE** setting (OUTDOOR / THE DOME) that swaps the two:
set to THE DOME, BEGINNER is the dome, and blue corners (VIEW held) mean the
outdoor course. The dome is only offered when Battle on the Edge's ROM is
found in `data/daytona2/`.

How it works: the dome uses the same track as Power Edition's BEGINNER,
so the game races it as Power Edition's course with Battle on the Edge's
scenery. Battle on the Edge's ROM pages are served in place of Power
Edition's while the dome is the course, and its course objects' code is
moved over at build time by `tools/transplant.py`, which reads your ROM.
The details are here:

- [docs/DOME_PLAN.md](docs/DOME_PLAN.md): the plan, the approach found in
  the proof of concept, and a log of the work.
- [docs/DAYTONA2_TECH.md, The courses of the two games](docs/DAYTONA2_TECH.md#the-courses-of-the-two-games-for-the-dome-in-power-edition):
  the findings (how each game picks a course, the ROM pages, the
  transplanted objects, the course select and its blue corners).

## Build (Linux)

You need your own ROM sets: `dayto2pe.zip` (Power Edition) and, for the
dome, `daytona2.zip` (Battle on the Edge). Python 3.10+, CMake 3.27+, Ninja,
a C++20 compiler, a Vulkan 1.3 driver and SDL3's build dependencies
([docs/LINUX.md](docs/LINUX.md)).

```
./build.sh path/to/dayto2pe.zip path/to/daytona2.zip   # the zips only the first time (or put them in roms/)
./Daytona2PE
```

Power Edition is recompiled into one program, `Daytona2PE`, in the
project's folder, which is the game's folder. Battle on the Edge is not built
on its own: with its ROM there, Power Edition offers its dome (hold VIEW as
you choose BEGINNER). `build.sh` extracts each ROM to `data/<set>/`; the
game keeps its settings in `save/` (its EEPROM in `save/eeprom_dayto2pe.bin`)
and its captures in `out/` (all ignored by git). Started from elsewhere
(`~/src/Daytona2Native/Daytona2PE`), it finds its folder by itself.

Keys, the menu, the settings and the picture options:
[docs/DAYTONA2.md](docs/DAYTONA2.md).

## Build (Windows)

Not yet tested on a Windows PC: reports welcome. You need the same ROM sets
and [Python 3.10+](https://www.python.org/downloads/) (tick "Add python.exe
to PATH", or `winget install Python.Python.3.13`), and a GPU driver with
Vulkan 1.3.

```
build.bat D:\roms\dayto2pe.zip D:\roms\daytona2.zip   & rem the zips only the first time (or put them in roms\)
Daytona2PE.exe
```

With Visual Studio 2022 or later (the free Build Tools with "Desktop
development with C++" are enough) it builds with that, and fetches NVIDIA's
DLSS SDK for DLAA and DLSS. Without it (or with `build.bat --mingw`) it
downloads llvm-mingw, CMake and Ninja into `build\toolchain\` (about 300 MB
unpacked, nothing installed); that build has no DLAA/DLSS (MSAA instead).
Every download is checked against its SHA256; one that keeps failing can be
saved with a browser into `third_party\downloads\` under the same name. The
details are at the top of `tools/windows/build.py`.

On Linux, `python3 tools/windows/build.py --mingw` cross-compiles the
Windows program (`build/win64/Daytona2PE.exe`, after `./build.sh`), to check
that the Windows code still builds.

## Linked play (work in progress)

Two PCs on the same network can race each other, as linked arcade
cabinets do. Both need the same game and the same build. In OPTIONS,
NETWORK: LINK HOST on the first PC, LINK JOIN on the other (HOST ADDRESS
AUTO finds the host by itself; or type the address the host shows under
THIS PC), then start the game again on both. Or from the command line:

```
./Daytona2PE --link host            # on the first PC (the host)
./Daytona2PE --link auto            # on the other: finds the host on the network
./Daytona2PE --link 192.168.1.20    # ... or with the host's address
```

(`daytona-usa-2.sh --link ...` in the portable package.) Port 7700 must be
reachable on the host (`--link-port` to change it; on Fedora or Bazzite,
if its firewall blocks it, `sudo firewall-cmd --add-port=7700/tcp
--add-port=7700/udp`, UDP for AUTO). The screens show THIS IS MASTER CONTROLLER and THIS
IS SLAVE MACHINE, then the linked attract. To race together, one player
presses START; the other presses START while their screen shows WAITING
FOR YOUR ENTRY! (about 15 seconds), or races alone. The joining PC uses the
host's race settings (country, difficulty, game mode, laps) while linked.

Each picture waits for the other PC, so both run at the slower one's
speed: every PC must run the game smoothly on its own (a laptop on mains
power, not battery), on a fast home network. Pausing one pauses both. More
in [docs/DAYTONA2.md](docs/DAYTONA2.md) (Linked play).

For another Linux PC (Bazzite, SteamOS, Fedora...), `tools/build_ubuntu24.sh`
builds the game in an Ubuntu 24.04 container (Docker or Podman) and packages
it as `dist/Daytona2Native.tar.gz`, which runs on any Linux with glibc 2.39
or newer ([docs/LINUX.md](docs/LINUX.md#a-portable-build-for-another-linux-pc)).

## Working on it

Start with [docs/DAYTONA2_TECH.md](docs/DAYTONA2_TECH.md) (everything
found so far, how to test, and what is next) and
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Credits

- **snicolast**: [Sega Rally 2 Native](https://github.com/snicolast/SegaRally2Native),
  the recompiler, runtime, renderer and front end this port is based on.
  The main menu says so: "Based on SegaRally2Native by snicolast".
- The menu's backdrop photo, downloaded by the build: by
  [Haomeng Yang](https://unsplash.com/@haomeng_yang) on
  [Unsplash](https://unsplash.com/photos/a-racetrack-curve-and-grandstands-are-shown-gEEHEm6yxIY)
  (Unsplash License; [docs/DAYTONA2.md](docs/DAYTONA2.md), Menu art credits).
- Gamepad button icons (`res/pad/`): "Controller Input Icons" by
  ElDuderino, [CC0](https://opengameart.org/content/controller-input-icons).
- The program's icon (`tools/make_icon.py`) and the achievement padlocks
  (`res/achievements/`, Sega Rally 2's): drawn for these projects.
- Third-party code in `third_party/`, each under its own licence (in its
  folder): [glslang](https://github.com/KhronosGroup/glslang) (BSD-3-Clause
  and others), [Vulkan-Headers](https://github.com/KhronosGroup/Vulkan-Headers)
  (Apache-2.0 / MIT), [volk](https://github.com/zeux/volk) (MIT),
  [Musashi](https://github.com/kstenerud/Musashi) (MIT, the sound board's
  68000; its SoftFloat under its own terms), a Z80 core by Nicolas Allemand
  (MIT), [stb](https://github.com/nothings/stb) (public domain / MIT),
  [minimp3](https://github.com/lieff/minimp3) (CC0); downloaded at build
  time: [SDL3](https://github.com/libsdl-org/SDL) (zlib) and
  [miniz](https://github.com/richgel999/miniz) (MIT); on Windows without
  Visual Studio, [llvm-mingw](https://github.com/mstorsjo/llvm-mingw),
  [CMake](https://cmake.org) and [Ninja](https://ninja-build.org); with it,
  optionally, NVIDIA's [DLSS SDK](https://github.com/NVIDIA/DLSS) (its own
  licence, not redistributed).
- Fonts (`third_party/fonts/`): Saira, Barlow, Share Tech Mono and others
  from Google Fonts, under the SIL Open Font License 1.1 (each OFL file
  beside them).
