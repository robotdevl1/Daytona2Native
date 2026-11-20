# Daytona USA 2 Native

**Sega's 1998 arcade racer Daytona USA 2, running natively on PC: Power
Edition, and the original, Battle on the Edge.** Not an emulator: the original PowerPC code recompiled to C++, around a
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

You need your own ROM sets: `dayto2pe.zip` (Power Edition) and/or
`daytona2.zip` (Battle on the Edge). Python 3.10+, CMake 3.27+, Ninja,
a C++20 compiler, a Vulkan 1.3 driver and SDL3's build dependencies
([docs/LINUX.md](docs/LINUX.md)).

```
./build.sh path/to/dayto2pe.zip path/to/daytona2.zip   # the zips only the first time (or put them in roms/)
./Daytona2PE      # Power Edition
./Daytona2BOTE    # Battle on the Edge
```

Each set is recompiled into a program of its own; both go in the project's
folder, which is the games' folder. `./build.sh` (re)builds every game whose
ROM it has; `./build.sh pe` or `./build.sh bote` only that one. With both
built, the main menu's GAME choice switches between them. `build.sh` extracts
each ROM to `data/<set>/`; the games keep their settings in `save/` (each its
own EEPROM, `save/eeprom_<set>.bin`) and their captures in `out/` (all
ignored by git). Started from elsewhere (`~/src/Daytona2Native/Daytona2PE`),
a game finds its folder by itself.

Keys, the menu, the settings and the picture options:
[docs/DAYTONA2.md](docs/DAYTONA2.md).

For Bazzite or another Linux with an older glibc than the build machine's,
`tools/build_bazzite.sh` builds both games in a container and packages them
to copy over ([docs/LINUX.md](docs/LINUX.md#for-bazzite-or-another-machine)).

## Working on it

Start with [PROMPT.md](PROMPT.md) (how the work is done) and
[docs/DAYTONA2_TECH.md](docs/DAYTONA2_TECH.md) (everything found so far,
and what is next).
