# Daytona USA 2 Power Edition (experiment)

Daytona USA 2 Power Edition (`dayto2pe`, Model 3 Step 2.1) runs on the same
recompiler and runtime as Sega Rally 2. **Work in progress:** it boots, passes
its protection, runs its attract mode and plays through: a coin, START, the
course, car and transmission selects, the rolling start, a race with its HUD
and pit stops, the time running out, GAME OVER, the name entry and the
results, and back to the attract. There is no menu, HD HUD or
achievements: those hook into Sega Rally 2's RAM.

With the default settings the game is set to JAPAN, so its selects are in
Japanese (TEST menu, GAME ASSIGNMENTS, to change it).

## Build (Linux)

```
tools/build_dayto2pe.sh path/to/dayto2pe.zip   # the zip only the first time
cd dayto2pe && ./Daytona2
```

Everything of its own goes in `dayto2pe/` (ignored by git): the extracted ROM,
`save/` (its EEPROM), `out/` and the program.

**Keys.** 5 coin, 1 start (6 / 2 player 2), Up / Down accelerator and brake,
Left / Right steer, A / Z shift up / down, V VIEW 1, F2 TEST, F3 SERVICE,
F11 or Alt+Enter full screen, F12 a capture to `out/`, Esc quits (there is no
pause menu for Daytona). A pad or a wheel works as for Sega Rally 2.

**Settings.** The arcade's own settings (there are no DIP switches for them:
Model 3 keeps them in the EEPROM) are in its TEST menu: F2 opens it, F3 moves
the arrow, F2 picks. GAME ASSIGNMENTS holds the game's settings (the
difficulty, the country and with it the language, LINK ID...), COIN
ASSIGNMENTS the credits. They are kept in `dayto2pe/save/eeprom.bin`; deleting
it brings back the defaults (LINK ID is set to SINGLE again on the next
start). The picture and sound options are on the command line
(`./Daytona2 --help`).

**Picture.** Daytona is drawn as Supermodel draws it (compared frame by frame
with Supermodel 0.4: the same colours, contrast and brightness within a few
percent). The looks added for Sega Rally 2 are off for it: its warmer sun,
HDR, bloom, haze, ambient occlusion, global illumination, traced shadows and
reflections. Each can be turned on again: `--sun`, `--hdr`, `--bloom`,
`--haze`, `--rt ao`, `--gi low`. On a small GPU, `--msaa 1` helps.

## Technical notes

How it is built, what differs from Sega Rally 2, everything found so far,
the debugging aids, how to test it and what is next:
[DAYTONA2_TECH.md](DAYTONA2_TECH.md).
