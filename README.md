# Daytona USA 2 Native

**Sega's 1998 arcade racer Daytona USA 2 Power Edition, running natively on
PC.** Not an emulator: the original PowerPC code recompiled to C++, around a
model of the Model 3 board, with a Vulkan renderer. Work in progress.

It is built on [Sega Rally 2 Native](https://github.com/snicolast/SegaRally2Native)
by snicolast: its recompiler, runtime, renderer and front end, extended for
Daytona USA 2 (its kernel and system calls, banked ROM, the 315-5881
security chip, its controls, its 2D and colours, its operator settings).
The licence and its additional terms are in [LICENSE](LICENSE).

## What works

A whole game: the boot, the attract, a coin, the course, car and gear
selects, the rolling start, a race with its HUD and pit stops, GAME OVER, the
name entry and the results. A launch menu (placeholder art) with the
picture, sound and controls settings and the arcade's own (difficulty, game
mode and laps, country and language, vocal, free play, wheel force). The
colours match Supermodel's.

## Build (Linux)

You need your own ROM set, `dayto2pe.zip`. Python 3.10+, CMake 3.27+, Ninja,
a C++20 compiler, a Vulkan 1.3 driver and SDL3's build dependencies
([docs/LINUX.md](docs/LINUX.md)).

```
./build.sh path/to/dayto2pe.zip   # the zip only the first time (default: roms/dayto2pe.zip)
./Daytona2
```

The project's folder is the game's folder: `build.sh` extracts the ROM to
`data/` and puts `Daytona2` here, and the game keeps its settings and EEPROM
in `save/` and its captures in `out/` (all ignored by git). Started from
elsewhere (`~/src/Daytona2Native/Daytona2`), it finds its folder by itself.

Keys, the menu, the settings and the picture options:
[docs/DAYTONA2.md](docs/DAYTONA2.md).

## Working on it

Start with [PROMPT.md](PROMPT.md) (how the work is done) and
[docs/DAYTONA2_TECH.md](docs/DAYTONA2_TECH.md) (everything found so far,
and what is next).
