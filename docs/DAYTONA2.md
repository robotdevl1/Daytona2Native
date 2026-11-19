# Daytona USA 2 Power Edition

Daytona USA 2 Power Edition (`dayto2pe`, Model 3 Step 2.1), built on the
recompiler and runtime of Sega Rally 2 Native. **Work in progress:** it boots, passes
its protection, runs its attract mode and plays through: a coin, START, the
course, car and transmission selects, the rolling start, a race with its HUD
and pit stops, the time running out, GAME OVER, the name entry and the
results, and back to the attract. It starts on a menu (PLAY, OPTIONS, QUIT;
Esc during the game pauses it). There is no HD HUD or achievements: those
hook into Sega Rally 2's RAM.

With the default settings the game is set to JAPAN, so its selects are in
Japanese: OPTIONS, GAME, COUNTRY USA gives English ones.

## Build (Linux)

```
./build.sh path/to/dayto2pe.zip   # the zip only the first time (default: roms/dayto2pe.zip)
./Daytona2
```

The game lives in the project's folder (all ignored by git): the extracted
ROM in `data/`, the program `Daytona2`, its settings and EEPROM in `save/`,
captures in `out/`. It can be started from any folder: it finds its own.

**Keys.** 5 coin, 1 start (6 / 2 player 2), Up / Down accelerator and brake,
Left / Right steer, A / Z shift up / down, V VIEW 1, F2 TEST, F3 SERVICE,
F11 or Alt+Enter full screen, F12 a capture to `out/`, Esc pauses. A pad or a
wheel works as for Sega Rally 2.

**The menu.** At launch: PLAY, OPTIONS, QUIT, while the game's power-on
screens go by unseen behind it (PLAY before they are over shows the rest).
Esc in the game pauses it: RESUME, SETTINGS, MAIN MENU (PLAY then carries on
where it stopped). OPTIONS has Sega Rally 2's display, graphics, sound and
controls settings (saved in `save/settings.ini`; the command line
still wins, `./Daytona2 --help`), and in GAME the arcade's own:

| GAME | |
|---|---|
| DIFFICULTY | EASY, NORMAL, HARD, HARDEST |
| GAME MODE | SPRINT, GRAND PRIX, 100 to 500 MILES |
| BEGINNER / ADVANCED / EXPERT LAPS | 8-16, 4-12, 2-8 (SPRINT) |
| COUNTRY | JAPAN (Japanese selects), USA, EXPORT, AUSTRALIA, KOREA |
| VOCAL | DENNIS or MITSUYOSHI |
| ATTRACT SOUND | the demo's sound |
| FREE PLAY | START without a coin |
| WHEEL FORCE | the force feedback, 50-100% |

They change at once and are kept where the arcade keeps them, in its EEPROM
(`save/eeprom.bin`; deleting it brings back the defaults). The
game's own TEST menu has the rest (F2 opens it, F3 moves the arrow, F2 picks).
`--no-menu` starts the game straight away, as before.

**Menu art.** For now a drawn placeholder: the backdrop and the title in
letters. Pictures named `background.png` (or `.jpg`) and `logo.png` (with
transparency) in `third_party/menu/dayto2pe/` replace them.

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
