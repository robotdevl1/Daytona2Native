# Daytona USA 2

Daytona USA 2 Power Edition (`dayto2pe`, Model 3 Step 2.1) and the original,
Battle on the Edge (`daytona2`, Step 2.1), built on the recompiler and
runtime of Sega Rally 2 Native. Each set is a program of its own:
`Daytona2PE` and `Daytona2BOTE`. **Work in progress:** Power Edition boots, passes
its protection, runs its attract mode and plays through: a coin, START, the
course, car and transmission selects, the rolling start, a race with its HUD
and pit stops, the time running out, GAME OVER, the name entry and the
results, and back to the attract. Battle on the Edge does
the same on its own course, Astro Waterfall Speedway. It starts on a menu
(PLAY, GAME, OPTIONS, QUIT; Esc during the game pauses it). There is no HD HUD or achievements: those
hook into Sega Rally 2's RAM.

With the default settings the game is set to JAPAN, so its selects are in
Japanese: OPTIONS, GAME, COUNTRY USA gives English ones.

## Build (Linux)

```
./build.sh path/to/dayto2pe.zip path/to/daytona2.zip   # the zips only the first time (or in roms/)
./Daytona2PE      # Power Edition
./Daytona2BOTE    # Battle on the Edge
```

`./build.sh` (re)builds every game whose ROM is there; `./build.sh pe`,
`./build.sh bote` or `./build.sh all` the ones named. A zip given is
recognised by its chips, so the order and the file names do not matter.

Both games live in the project's folder (all ignored by git): the extracted
ROMs in `data/dayto2pe/` and `data/daytona2/`, the programs, the settings in
`save/` (shared, but each game its own EEPROM, `save/eeprom_dayto2pe.bin` and
`save/eeprom_daytona2.bin`, and its own backup RAM, `save/backup_dayto2pe.bin`
and `save/backup_daytona2.bin`: the cabinet's battery-backed memory, kept
between runs), captures in `out/`. The first start after these files are
made shows BACKUP RAM: BROKEN DATA HAS DETECTED once, as a new board would. They can be started from any
folder: they find their own.

For Bazzite (or another machine with an older glibc), build a release with
`tools/build_bazzite.sh` and copy `dist/Daytona2Native-bazzite/` over
([LINUX.md](LINUX.md#for-bazzite-or-another-machine)).

**Keys.** 5 coin, 1 start (6 / 2 player 2), Up / Down accelerator and brake,
Left / Right steer, A / Z shift up / down, V VIEW, F2 TEST, F3 SERVICE,
F11 or Alt+Enter full screen, F12 a capture to `out/`, Esc pauses. A pad or a
wheel works as for Sega Rally 2, except for START (below). VIEW (V, a pad's
top face button: Y on an Xbox pad) goes through the four views in turn.

**The dome (Power Edition).** With Battle on the Edge built too, Power
Edition can race BEGINNER in Battle on the Edge's indoor speedway: hold
VIEW as you choose BEGINNER on the course select (a notice says so as
BEGINNER is highlighted, and another confirms THE DOME). The GAME tab's
BEGINNER COURSE makes THE DOME the usual one instead; VIEW held then
gives the outdoor course.

**START on a pad or wheel.** Outside a race (the attract, the selects, the
name entry) a press is the game's START: it starts a game on free play or
with a credit in, and goes on through the selects. Hold it (about half a
second) to open the pause menu instead. During a race a press opens the
pause menu, as before; just after a coin from the pad (BACK) or the wheel,
it is the game's START once. On the keyboard, 1 is always START and Esc
always the menu.

**The menu.** At launch: PLAY, GAME, OPTIONS, QUIT, while the game's power-on
screens go by unseen behind it (PLAY before they are over shows the rest).
GAME (when both programs are built) chooses POWER EDITION or BATTLE ON THE
EDGE with Left / Right or Enter; the logo follows it, the menus' colour too
(Power Edition blue, Battle on the Edge red, swept across the screen as it
changes), and PLAY's line says which
game it starts. PLAY with the other game chosen closes this one and
starts the other's program straight into its game (`--play`). The game last
played is kept in `save/settings.ini` (`game = dayto2pe` or `daytona2`) and
opens whichever program is started: with Battle on the Edge last played,
`./Daytona2PE` hands over to `Daytona2BOTE` at once, so one launcher serves
both (`--no-menu` and test runs start the program's own game).
Esc in the game pauses it: RESUME, SETTINGS, MAIN MENU (PLAY then carries on
where it stopped). OPTIONS has Sega Rally 2's display, graphics, sound and
controls settings (saved in `save/settings.ini`; the command line
still wins, `./Daytona2PE --help`); in the sound settings, MENU MUSIC plays a
tune of the arcade's music board that the game itself never uses, looped,
in the menus of both games (your own `third_party/menu/music.mp3` takes its
place if you add one). Those are shared by both games: the settings page says
BOTH GAMES beside its title. GAME has the arcade's own settings, which each
game keeps for itself: the tag beside the title then names the game, and the
first row, GAME, switches between Power Edition's and Battle on the Edge's
(Left / Right; it chooses that game on the main menu too). A game never
played yet has no settings to change until it has been run once. From the
pause menu the GAME tab shows the game being played. In GAME:

| GAME | |
|---|---|
| DIFFICULTY | EASY, NORMAL, HARD, HARDEST |
| GAME MODE | SPRINT, GRAND PRIX, 100 to 500 MILES |
| BEGINNER / ADVANCED / EXPERT LAPS | 8-16, 4-12, 2-8 (SPRINT) |
| COUNTRY | JAPAN (Japanese text), USA (English, speeds in mph, a parental advisory screen), EXPORT, AUSTRALIA, KOREA (English, km/h); the courses, cars and modes are the same in all |
| VOCAL | DENNIS or MITSUYOSHI |
| ATTRACT SOUND | the demo's sound |
| FREE PLAY | START without a coin |
| WHEEL FORCE | the force feedback, 50-100% |

They change at once and are kept where the arcade keeps them, in each game's
EEPROM (`save/eeprom_dayto2pe.bin`, `save/eeprom_daytona2.bin`; deleting one
brings back that game's defaults). The
game's own TEST menu has the rest (F2 opens it, F3 moves the arrow, F2 picks).
`--no-menu` starts the game straight away, as before.

A PC has no network board, so the game is a single cabinet: LINK ID is
kept at SINGLE, from the first start (no NETWORK BOARD NOT PRESENT), and
put back if it is changed in the TEST menu.

**Linked play (work in progress).** Two or more PCs on the same network
can race each other, as linked cabinets do in the arcade. On one PC start
the game with `--link host` (or `--link host:3` for three PCs in all, up to
8); on each of the others with `--link ADDRESS`, the first PC's address
(`--link-port` if port 7700 is taken; it must be open on the first PC:
`ip -4 addr` there gives its address, and on Fedora or Bazzite `sudo
firewall-cmd --add-port=7700/tcp` opens the port if needed, though between
the laptop and the Bazzite PC nothing was). All must run the same build
(another is turned away: "another game or version") and the same game: with `--link` the program started is the one that
runs (`./Daytona2PE` or `./Daytona2BOTE`, or `daytona-usa-2.sh` in the
Bazzite package, which starts Power Edition's), whichever game was last
played. Each shows THIS IS MASTER CONTROLLER or THIS IS
SLAVE MACHINE, then the linked attract (UP TO 2 PLAYERS MAY RACE AT ONCE).
When one player starts, the others' screens show WAITING FOR YOUR ENTRY!
with a countdown (about 15 seconds): press START before it ends to join
that race, or you race on your own. While linked, every PC runs the
first PC's race settings (COUNTRY, DIFFICULTY, GAME MODE, the laps), so they
need not match; each PC's own settings are left as they were for single
play, and the coins, VOCAL and WHEEL FORCE stay each PC's own. LINK ID
and CAR NUMBER are set for you (LINK ID goes back to SINGLE the next time
the game starts without `--link`). Keep a laptop on mains power: on
battery it may run the game at half speed, and every linked PC waits for
the slowest. For now: the
command line only; a race of two is checked with two copies on one PC,
while between two PCs on a home network they link but a race of two is
not confirmed yet; a fast local network is needed (each picture waits for
the others),
and pausing one game holds up the others.

**Menu art.** For now a drawn placeholder: the backdrop and the title in
letters. Pictures named `background.png` (or `.jpg`) and `logo.png` (with
transparency) in `third_party/menu/dayto2pe/` replace them; each set's own
logo, `dayto2pe_logo.png` (Power Edition) or `daytona2_logo.png` (Battle on
the Edge), comes before `logo.png`. A logo is fitted in a box above the
menu: at most 640 x 389 pixels at 1080p (36% of the window high), so a
square-ish one is drawn taller than a wide one and the entries move down
under it; on the options pages, at most 300 x 140 at the top right. Any
transparent margin counts as part of the picture: trim it.

**Menu art credits.** The pictures in `third_party/menu/dayto2pe/` are not in
git and not part of the port; these are the ones used here:

- `background.jpg`: "A racetrack curve and grandstands are shown" (Daytona
  International Speedway), photo by
  [Haomeng Yang](https://unsplash.com/@haomeng_yang) on
  [Unsplash](https://unsplash.com/photos/a-racetrack-curve-and-grandstands-are-shown-gEEHEm6yxIY),
  published 2025-02-28. Free to use under the
  [Unsplash License](https://unsplash.com/license): commercial and
  non-commercial use without asking, attribution not required but
  appreciated (given here); it may not be sold without significant
  changes, nor gathered with other Unsplash photos into a competing
  service.
- `dayto2pe_logo.png` (Power Edition) and `daytona2_logo.png` (Battle on the
  Edge): the games' logos, from French Wikipedia's
  [Daytona USA 2 Power Edition Logo.png](https://fr.wikipedia.org/wiki/Fichier:Daytona_USA_2_Power_Edition_Logo.png)
  and
  [Daytona USA 2 Battle on the Edge Logo.png](https://fr.wikipedia.org/wiki/Fichier:Daytona_USA_2_Battle_on_the_Edge_Logo.png)
  (both uploaded 2025-09-28, author given as unknown, source the LaunchBox
  games database). They are **not free**: Wikipedia files them as non-free
  logos under its {{Marque déposée}} notice, "Ce logo est la représentation
  graphique d'une marque déposée soumise au droit des marques" (this logo
  is the graphic representation of a registered trademark, subject to
  trademark law), used there only under the trademark-law exceptions for
  illustrating the article. Daytona USA is a trademark of SEGA, and the
  logos' artwork is SEGA's. Keep them for your own copy, like the ROMs: do
  not commit or share them (the Bazzite package copies `third_party/menu/`,
  so a package made with them in place must not be shared either).

**Picture.** Daytona is drawn as Supermodel draws it (compared frame by frame
with Supermodel 0.4: the same colours, contrast and brightness within a few
percent). The looks added for Sega Rally 2 are off for it: its warmer sun,
HDR, bloom, haze, ambient occlusion, global illumination, traced shadows and
reflections. Each can be turned on again: `--sun`, `--hdr`, `--bloom`,
`--haze`, `--rt ao`, `--gi low`. On a small GPU (a laptop's integrated
graphics), OPTIONS, ANTI-ALIASING OFF (or `--msaa 1`) helps: with the
default 4x MSAA such a GPU may draw only 15-20 images a second, which the
window's title shows (`Hz display`).

**Widescreen.** The 3D view fills a wide window; the 2D picture (the texts,
the screens between races) stays in the 4:3 middle, its outermost columns
carried on to the window's sides. In a race the HUD spreads out: LAP and the
lap times to the left side, POSITION, TRAFFIC and the course map to the
right, the rev counter and speed in the middle (on a screen wider than 16:9,
no further out than a 16:9 screen's sides). `--hud-centre` keeps it all in
the middle. The HUD goes out from the race's first picture. The banners that slide across the screen (ROLLING START!!,
RESULTS' place) come in at one side of the window and go out at the other.

**Motion.** The arcade board makes about 57.5 pictures a second; with
OPTIONS, MOTION SMOOTH (the default) the port draws the pictures in between
for your screen's refresh rate, so the motion is even. MOTION ORIGINAL (or
`--no-interp`) shows the game's own pictures only. If something looks wrong
only while it moves (pieces of scenery shaking, joints opening), try
ORIGINAL: if that cures it, it is a fault of the smoothing worth reporting.

**Cars at the sides.** The game leaves out the cars it finds outside its
own 4:3 view; in a wide window its test is widened to the window, so the
cars in the sides stay (and it allows them the polygons for it).

## Technical notes

How it is built, what differs from Sega Rally 2, everything found so far,
the debugging aids, how to test it and what is next:
[DAYTONA2_TECH.md](DAYTONA2_TECH.md).
