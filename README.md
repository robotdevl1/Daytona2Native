# Daytona USA 2 Native

**Sega's 1998 arcade racer Daytona USA 2 Power Edition, running natively on
PC, with the original Battle on the Edge's dome as its BEGINNER course's
other scenery.** Not an emulator: the original PowerPC code recompiled to C++, around a
model of the Model 3 board, with a Vulkan renderer. Work in progress.

It is built on [Sega Rally 2 Native](https://github.com/snicolast/SegaRally2Native)
by snicolast: its recompiler, runtime, renderer and front end, extended for
Daytona USA 2 (its kernel and system calls, banked ROM, the 315-5881
security chip, its controls, its 2D and colours, its operator settings).
The licence and its additional terms are in [LICENSE](LICENSE).
Daytona USA is a trademark of SEGA; this project is not affiliated with or
endorsed by SEGA. The menu's pictures are not part of the port: their
sources and terms are in [docs/DAYTONA2.md](docs/DAYTONA2.md)
(Menu art credits).

## What works

A whole game: the boot, the attract, a coin, the course, car and gear
selects, the rolling start, a race with its HUD and pit stops, GAME OVER, the
name entry and the results. A launch menu (placeholder art) with the
picture, sound and controls settings and the arcade's own (difficulty, game
mode and laps, country and language, vocal, free play, wheel force). The
colours match Supermodel's.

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
cabinets do. Both need the same game and the same build.

```
./Daytona2PE --link host            # on the first PC (the host)
./Daytona2PE --link 192.168.1.20    # on the other, with the host's address
```

(`daytona-usa-2.sh --link ...` in the Bazzite package.) The host's address: `ip -4 addr` on it. Port
7700 must be reachable on the host (`--link-port` to change it; on Fedora
or Bazzite, if its firewall blocks it, `sudo firewall-cmd
--add-port=7700/tcp`). The screens show THIS IS MASTER CONTROLLER and THIS
IS SLAVE MACHINE, then the linked attract. To race together, one player
presses START; the other presses START while their screen shows WAITING
FOR YOUR ENTRY! (about 15 seconds), or races alone. The joining PC uses the
host's race settings (country, difficulty, game mode, laps) while linked.

Each picture waits for the other PC, so both run at the slower one's
speed: every PC must run the game smoothly on its own (a laptop on mains
power, not battery), on a fast home network. Pausing one pauses both. More
in [docs/DAYTONA2.md](docs/DAYTONA2.md) (Linked play).

For Bazzite or another Linux with an older glibc than the build machine's,
`tools/build_bazzite.sh` builds the game in a container and packages it
to copy over ([docs/LINUX.md](docs/LINUX.md#for-bazzite-or-another-machine)).

## Working on it

Start with [docs/DAYTONA2_TECH.md](docs/DAYTONA2_TECH.md) (everything
found so far, how to test, and what is next) and
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
