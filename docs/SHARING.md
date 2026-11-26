# Sharing the code

What can be shared, what must never be, and what was settled before
the project went to GitHub (robotdevl1/Daytona2Native, private at first). Checked 2026-11-23, 2026-11-25 and 2026-11-26 (`main`):
every file tracked in git, and every file ever added in its history.

## The rule

Only the source code is shared. Every player builds the program on their own
machine from their own ROMs: `dayto2pe.zip` (Power Edition), and for the dome
also `daytona2.zip` (Battle on the Edge). Nothing made from a ROM is ever
committed, uploaded or sent to anyone.

This comes from the licence inherited from Sega Rally 2 Native
([LICENSE](../LICENSE): MIT plus Additional Terms, which win where the two
disagree):

1. **No compiled builds**: no executables, installers, archives or packages
   that run the game, free or paid. That includes the portable Linux
   package (`dist/Daytona2Native*`, `tools/build_ubuntu24.sh`): it holds the ROMs and is for your own
   machines only (docs/LINUX.md).
2. **No game data**: no ROM, nor anything made from one (extracted data,
   translated code, textures, models, music, sounds, snapshots, build output).
3. **Forks**: the source may be shared under the same terms. Keep LICENSE
   whole and unchanged, keep the credit to snicolast (the original author:
   README's first lines, the attract's credit line, the splash), and say
   clearly that this is a modified version.
4. **Not affiliated** with SEGA.
5. **Your own copy**: each user is responsible for being entitled to their
   ROMs.

LICENSE names only Sega Rally 2 and must stay whole, so the Daytona
equivalents live in README (Daytona USA is SEGA's trademark, no affiliation,
where the menu's pictures come from). README's Terms section says it in so many
words: no Daytona USA 2 ROMs or anything made from them, no builds, the same
terms as LICENSE for both games.

## What is in git and why it is safe

- **Source code** (`src/`, `tools/`, `tests/`, `CMakeLists.txt`, `build.sh`):
  our own and snicolast's. The game's program is never stored: `tools/recomp.py`
  translates it on the user's machine into `build/gen_<set>/` (ignored).
- **Addresses and offsets, never bytes**: `tools/games.py` (hooks, patches by
  address), `tools/extra_entries_*.txt` (function addresses),
  `res/dome/pages.txt` (which 4 KB pages of BOTE's ROMs the dome uses: offsets
  only).
- **The dome's moved object code** is built locally by `tools/transplant.py`
  from both ROMs into `data/dayto2pe/dome_transplant.bin`, its address map in
  `build/transplant_map.txt`: both in ignored folders. The transplant script
  itself holds no game code.
- **Docs**: addresses, explanations, a few quoted table values and short
  instruction excerpts to explain a finding. That is commentary, not game
  data; keep it that way (no dumps of tables, code listings or pictures from
  the game).
- **Third-party code and fonts** (`third_party/`): each with its own licence
  (glslang, Vulkan headers, volk, Musashi, stb, minimp3, Z80 core; the fonts
  are SIL OFL, their licences beside them). The Jurassic Park font is not
  free and is ignored.
- **Ignored by `.gitignore`**: `data/`, `roms/`, `*.zip`, `save/`, `out/`,
  `build/`, `dist/`, the programs, `achievements/`, `third_party/menu/`,
  `third_party/downloads/`, `third_party/ngx/`, Supermodel. Keep anything new
  made from a ROM in one of these.

## Art: what to settle before sharing

| File | What it is | Status |
|---|---|---|
| `third_party/menu/dayto2pe/background.jpg` | the Daytona menu's photo | downloaded by the build (`tools/get_background.py`), ignored by git. Free under the Unsplash License (credit in docs/DAYTONA2.md, Menu art credits); a user's own picture there wins |
| `data/dayto2pe/logo.png` | the Daytona menu's logo | drawn from the user's ROM by the build, ignored, never shared (SEGA's art). A `third_party/menu/dayto2pe/logo.png` of the user's own wins |
| `data/menu_music_*.wav` | the menu music: the music board's tracks 17 and 12, looped | decoded from the user's ROM at launch (`Dsb2::extract_track`, app.cpp `kMenuTracks`), ignored, never shared (SEGA's music). The code holds the track numbers and loop points (sample positions) only. A `third_party/menu/music.mp3` of the user's own wins |
| `res/app.ico` | the program's icon: a checkered flag on navy with a yellow rim | our own drawing (`tools/make_icon.py`, 2026-11-25), in place of Sega Rally 2's "SR2" |
| (removed 2026-11-25) | Sega Rally 2's `res/menu/logo.png`, `res/menu/background.png`, `textures/text/` (its HUD letters) | no longer in the tree; still in the history inherited from Sega Rally 2 Native, which publishes them |
| `res/menu/snicolast.png`, `splash_snicolast.*` | the original author's credit | keep (licence term 3) |
| `res/pad/`, `res/achievements/` | button and achievement icons | inherited; check their sources in README |

**The Daytona logo** (settled 2026-11-25): drawn from the user's own ROM at
build time (`Daytona2PE --make-logo`, src/runtime/menu_logo.h) into
`data/dayto2pe/logo.png`, ignored with the rest of `data/`, never committed.
The code holds only the hashes of the title's three textures, not the
textures. A `logo.png` of the user's own in `third_party/menu/dayto2pe/`
still comes first; the Wikipedia logo is no longer needed. Since 2026-11-26
the drawing adds a white outline round the lettering (our own touch on the
locally made picture; `data/dayto2pe/logo.version` says which drawing it
is): still made and kept on the user's machine only.

**The menu music** (settled 2026-11-26): decoded from the user's own ROM
at the first launch into `data/menu_music_<track>_<loop>.wav`, ignored.
The analysis that chose the loops ran on local decodes in `out/music/`
(ignored); its results in the code and the tech doc are sample positions
and measurements, not audio.

## Checklist before publishing

- [x] `git log --all --format= --name-only --diff-filter=A | sort -u`: no ROM,
      dump, snapshot, `.bin`, generated code or picture from the game, ever.
      If one slipped in, the history must be rewritten before the push.
      (2026-11-25, after the history rewrite: nothing from either Daytona
      ROM. The history inherited from Sega Rally 2 Native keeps the files
      snicolast published there, since removed from the tree: its HD car
      art, texture replacements and five screenshots in `docs/img/`.)
- [x] README: the no-ROM, no-build terms for both Daytona games; the credit to
      snicolast and "a modified version" (licence term 3). (2026-11-25:
      README, Terms; and Credits, which LICENSE points to for the
      third-party licences.)
- [x] The inherited art above settled (kept with its source, or removed).
      (2026-11-25: Sega Rally 2's logo, painting and HUD atlas removed, the
      icon redrawn; the pad icons are CC0 with their source in
      `res/pad/README.md`; the achievement padlocks were drawn for Sega
      Rally 2 Native, SVG sources beside them; snicolast's credit kept.)
- [x] README's first page says what is made from the user's ROM (the code,
      the logo, the menu music, the textures, the dome) and that none of it
      is in the repository (2026-11-26: "Nothing from the game is in this
      repository"); `git ls-files` holds no audio, and its only pictures
      are the project's own, snicolast's credit, the CC0 pad icons and the
      fonts.
- [x] No `dist/` package, no program, no `data/` in the published tree.
      (2026-11-25: none tracked; `.gitignore` covers them.)
- [x] Debugging notes that name personal paths or the user's machine removed
      or made generic (2026-11-25: the author's identity rewritten in the
      history, the working brief PROMPT.md taken out of it and kept local).
