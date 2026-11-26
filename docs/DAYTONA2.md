# Daytona USA 2

Daytona USA 2 Power Edition (`dayto2pe`, Model 3 Step 2.1), built on the
recompiler and runtime of Sega Rally 2 Native: one program, `Daytona2PE`.
With the original's ROM too (Battle on the Edge, `daytona2`), its BEGINNER
course can be raced in Battle on the Edge's dome (below); Battle on the
Edge's own program is no longer built. **Work in progress:** it boots, passes
its protection, runs its attract mode and plays through: a coin, START, the
course, car and transmission selects, the rolling start, a race with its HUD
and pit stops, the time running out, GAME OVER, the name entry and the
results, and back to the attract. It starts on a menu
(PLAY, OPTIONS, QUIT; Esc during the game pauses it). Sega Rally 2
Native's HD HUD, achievements, splash, update check and dust particles hooked
into Sega Rally 2's game and were removed (2026-11-26).

With the default settings the game is set to JAPAN, so its selects are in
Japanese: OPTIONS, GAME, COUNTRY USA gives English ones.

## Build (Linux)

```
./build.sh path/to/dayto2pe.zip path/to/daytona2.zip   # the zips only the first time (or in roms/)
./Daytona2PE
```

A zip given is recognised by its chips, so the order and the file names do
not matter; `daytona2.zip` is only needed for the dome.

The game lives in the project's folder (all ignored by git): the extracted
ROMs in `data/dayto2pe/` (and `data/daytona2/` for the dome), the program,
the settings in `save/` (its EEPROM, `save/eeprom_dayto2pe.bin`, and its
backup RAM, `save/backup_dayto2pe.bin`: the cabinet's battery-backed memory,
kept between runs), captures in `out/`. The first start after these files
are made shows BACKUP RAM: BROKEN DATA HAS DETECTED once, as a new board
would. It can be started from any folder: it finds its own. (From the
earlier two programs, `Daytona2BOTE` and Battle on the Edge's `save/` files
are no longer used.)

For another Linux PC (Bazzite, SteamOS, Fedora...), build a portable package
with `tools/build_ubuntu24.sh` and copy `dist/Daytona2Native/` over
([LINUX.md](LINUX.md#a-portable-build-for-another-linux-pc)).

**Keys.** 5 coin, 1 start (6 / 2 player 2), Up / Down accelerator and brake,
Left / Right steer, A / Z shift up / down, V VIEW, F2 TEST, F3 SERVICE,
F11 or Alt+Enter full screen, F12 a capture to `out/`, Esc pauses. A pad or a
wheel works as for Sega Rally 2, except for START (below). VIEW (V, a pad's
top face button: Y on an Xbox pad) goes through the four views in turn.

**The dome.** With Battle on the Edge's ROM there too (`data/daytona2/`), the
game can race BEGINNER in Battle on the Edge's indoor speedway: hold
VIEW as you choose BEGINNER on the course select (the red corners round
BEGINNER turn blue while VIEW is held). The GAME tab's
BEGINNER COURSE makes THE DOME the usual one instead; VIEW held then
gives the outdoor course.

**START on a pad or wheel.** Outside a race (the attract, the selects, the
name entry) a press is the game's START: it starts a game on free play or
with a credit in, and goes on through the selects. Hold it (about half a
second) to open the pause menu instead. During a race a press opens the
pause menu, as before; just after a coin from the pad (BACK) or the wheel,
it is the game's START once. On the keyboard, 1 is always START and Esc
always the menu.

**The menu.** At launch: PLAY, OPTIONS, QUIT, while the game's power-on
screens go by unseen behind it (PLAY before they are over shows the rest;
`--play` chooses PLAY at once). Esc in the game pauses it: RESUME, SETTINGS, MAIN MENU (PLAY then carries on
where it stopped). OPTIONS has Sega Rally 2's display, graphics (those that suit
Daytona: Picture, below), sound and controls settings, Daytona's game
and network settings (saved in `save/settings.ini`; the command line
still wins, `./Daytona2PE --help`); in the sound settings, MENU MUSIC plays
one of two tunes of the arcade's music board that the game itself never
uses, TRACK 17 (the default) or TRACK 12, or OFF, in the menus (your own
`third_party/menu/music.mp3` takes their place if you add one). They are
decoded from your ROM at the first launch into `data/menu_music_*.wav`
(made again if the loop changes), play once and then loop the part where
the music repeats; made from your ROM, they stay on your machine like the
rest of `data/`. GAME has the arcade's own settings:

| GAME | |
|---|---|
| DIFFICULTY | EASY, NORMAL, HARD, HARDEST |
| GAME MODE | SPRINT, GRAND PRIX, 100 to 500 MILES |
| BEGINNER / ADVANCED / EXPERT LAPS | 8-16, 4-12, 2-8 (SPRINT) |
| BEGINNER COURSE | OUTDOOR or THE DOME (with Battle on the Edge's ROM; not an arcade setting, kept in `save/settings.ini`) |
| COUNTRY | JAPAN (Japanese text), USA (English, speeds in mph, a parental advisory screen), EXPORT, AUSTRALIA, KOREA (English, km/h); the courses, cars and modes are the same in all |
| VOCAL | DENNIS or MITSUYOSHI |
| ATTRACT SOUND | the demo's sound |
| FREE PLAY | START without a coin |
| WHEEL FORCE | the force feedback, 50-100% |

They change at once and are kept where the arcade keeps them, in the
EEPROM (`save/eeprom_dayto2pe.bin`; deleting it brings back the defaults). The
game's own TEST menu has the rest (F2 opens it, F3 moves the arrow, F2 picks).
`--no-menu` starts the game straight away, as before.

A PC has no network board, so the game is a single cabinet: LINK ID is
kept at SINGLE, from the first start (no NETWORK BOARD NOT PRESENT), and
put back if it is changed in the TEST menu.

**Linked play (work in progress).** Two or more PCs on the same network
can race each other, as linked cabinets do in the arcade. In OPTIONS,
NETWORK: on one PC set LINK to HOST (and PCS IN ALL, 2 to 8); on each of
the others LINK to JOIN. HOST ADDRESS AUTO finds the host on the same
network by itself; if it does not (a network that stops broadcasts, or a
firewall), press Enter (A) on it and type the address the first PC shows
under THIS PC (Up / Down change each number on a pad). It takes effect the
next time the game starts (NOW says RESTART TO APPLY until then, then
LOOKING FOR THE HOST, JOINING and LINKED). From the command line the same
is `--link host` (or `--link host:3`) and `--link auto` or `--link
ADDRESS`, which win over the menu
(`--link-port`, or `link_port` in settings.ini, if port 7700 is taken; it must be open on the first PC:
`ip -4 addr` there also gives its address, and on Fedora or Bazzite `sudo
firewall-cmd --add-port=7700/tcp --add-port=7700/udp` opens the port (UDP
for AUTO) if needed, though between
the laptop and the Bazzite PC nothing was). All must run the same build
(another is turned away: "another game or version"). Each shows THIS IS MASTER CONTROLLER or THIS IS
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
the slowest. For now: a race of two is checked with two copies on one PC,
while between two PCs on a home network they link but a race of two is
not confirmed yet; a fast local network is needed (each picture waits for
the others),
and pausing one game holds up the others.

**Menu art.** The logo is the game's own: the build runs the game without a
window to the attract's title screen and draws its logo at a high
resolution into `data/dayto2pe/logo.png` (about half a minute, once; delete
the file to have it made again). DAYTONA USA is drawn from the game's own
polygons, so it is sharp at any size; the flags, the red 2 and POWER EDITION
are small textures, upscaled for it. The same three textures are drawn
upscaled in the game's own title screen. The black lettering gets a thin
white outline so it stands out on the dark photo (a build after that change
draws the logo again once: `data/dayto2pe/logo.version`). Made from your
ROM, the logo stays on your machine like the rest of `data/`. Without it (the step failed) the
menu shows the title in letters. The backdrop is a photo the build
downloads (below, `tools/get_background.py`; without it, a drawn one).
Pictures of your own named `background.png` (or `.jpg`) and `logo.png`
(with transparency) in `third_party/menu/dayto2pe/` replace them. A logo is fitted in a box above the
menu: at most 640 x 389 pixels at 1080p (36% of the window high), so a
square-ish one is drawn taller than a wide one and the entries move down
under it; on the options pages, at most 300 x 140 at the top right. Any
transparent margin counts as part of the picture: trim it.

**Menu art credits.**

- The backdrop, `third_party/menu/dayto2pe/background.jpg` (downloaded by
  the build, not kept in git): "A racetrack curve and grandstands are
  shown" (Daytona International Speedway), photo by
  [Haomeng Yang](https://unsplash.com/@haomeng_yang) on
  [Unsplash](https://unsplash.com/photos/a-racetrack-curve-and-grandstands-are-shown-gEEHEm6yxIY),
  published 2025-02-28, used under the
  [Unsplash License](https://unsplash.com/license): free to use, copy and
  change, commercially or not, without asking; credit is not required but
  is given here with thanks. It may not be sold without significant
  changes, nor gathered with other Unsplash photos into a similar or
  competing service.
- The logo, `data/dayto2pe/logo.png`, is drawn from your own ROM by the
  build (Menu art, above): the game's own title, SEGA's art, so it is never
  committed or shared. DAYTONA USA is a trademark of SEGA.
- The menu music, `data/menu_music_17_*.wav` and `data/menu_music_12_*.wav`,
  is decoded from your own ROM (The menu, above): SEGA's music, never
  committed or shared. The code holds only the track numbers and the loop
  points.

**Picture.** Daytona is drawn as Supermodel draws it (compared frame by frame
with Supermodel 0.4: the same colours, contrast and brightness within a few
percent). The looks added for Sega Rally 2 are off for it: its warmer sun,
HDR, bloom, haze, ambient occlusion, global illumination, traced shadows and
reflections. Each can be turned on again: `--sun`, `--hdr`, `--bloom`,
`--haze`, `--shadows`, `--rt ao`, `--gi low`. OPTIONS, GRAPHICS offers SUN
SHADOWS, HDR LIGHTING, AMBIENT OCCLUSION, BLOOM, DISTANCE HAZE, RAY TRACING
and GLOBAL ILLUMINATION; not SUN (it turns the faces away from the sun
almost black) or RT REFLECTIONS (it only draws on cars Sega Rally 2's scene
fixes mark, so in Daytona it shows nothing), which stay off. Ray traced
shadows need SUN SHADOWS on as well. On a small GPU (a laptop's integrated
graphics), OPTIONS, ANTI-ALIASING OFF (or `--msaa 1`) helps: with the
default 4x MSAA such a GPU may draw only 15-20 images a second, which the
window's title shows (`Hz display`).

**Aspect ratio.** OPTIONS, DISPLAY, ASPECT RATIO sets how wide the picture
may get: 4:3 ORIGINAL (the arcade's screen), 16:9 WIDESCREEN (the default),
21:9 ULTRAWIDE or 32:9 SUPER ULTRAWIDE. Each is the widest it gets: a
narrower screen is filled (16:9 also fills a 16:10 screen, so there is no
separate 16:10), a wider one gets black bars at the sides. It is the same
full screen or in a window; in a window, choosing one reshapes the window to
it (as wide as fits the monitor), and a window wider than 16:9 starts at that
shape. `--aspect A:B` sets it from the command line (also any other ratio);
settings.ini keeps it as `aspect = 4:3|16:9|21:9|32:9`. ULTRAWIDE is 2.4:1,
not 21:9's 2.33:1: the ultrawide screens sold as 21:9 are 2.37:1 (2560x1080,
3440x1440) to 2.4:1 (3840x1600).

**Menu colour.** OPTIONS, DISPLAY, MENU COLOUR: YELLOW (the default),
BLUE (Power Edition's) or RED (Battle on the Edge's); settings.ini
`menu_colour = yellow|blue|red`.

**Widescreen.** The 3D view fills a wide window; the 2D picture (the texts,
the screens between races) stays in the 4:3 middle, its outermost columns
carried on to the window's sides. In a race the HUD spreads out: LAP and the
lap times to the left side, POSITION, TRAFFIC and the course map to the
right, the rev counter and speed in the middle (on a screen wider than 16:9,
no further out than a 16:9 screen's sides). `--hud-centre` keeps it all in
the middle. The HUD goes out from the race's first picture. The banners that slide across the screen (ROLLING START!!,
RESULTS' place) come in at one side of the window and go out at the other.
The flames and the checks of GENTLEMEN, START YOUR ENGINES and of the title
(the attract's DAYTONA USA 2 logo) reach the window's sides.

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
