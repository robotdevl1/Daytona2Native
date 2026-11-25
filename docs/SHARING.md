# Sharing the code

What can be shared, what must never be, and what is left to settle before
the project goes public. Checked 2026-11-23 (branch `bote-course-in-pe`):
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
   that run the game, free or paid. That includes the Bazzite package
   (`dist/Daytona2Native-bazzite*`): it holds the ROMs and is for your own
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
where the menu's pictures come from). Before going public, README should also
say in so many words: no Daytona USA 2 ROMs or anything made from them, no
builds, the same terms as LICENSE for both games.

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
| `res/menu/logo.png` | the SEGA RALLY 2 logo | inherited from Sega Rally 2 Native (public there); SEGA's trademark art; only loaded in Sega Rally mode. Decide: keep as upstream does, or remove |
| `res/menu/background.png` | a painting of a Lancia Stratos | inherited; origin not recorded here. Find its source or remove |
| `res/app.ico` | an "SR2" icon | inherited; a Daytona icon (our own drawing) would suit better |
| `textures/text/atlas.png`, `glyphs.txt` | Sega Rally 2's HUD letters redrawn with free fonts (`tools/make_text_atlas.py`); `glyphs.txt` holds hashes of the game's tiles, not the tiles | generated, not ripped; Sega Rally 2 only |
| `res/menu/snicolast.png`, `splash_snicolast.*` | the original author's credit | keep (licence term 3) |
| `res/pad/`, `res/achievements/` | button and achievement icons | inherited; check their sources in README |

**The Daytona logo** (settled 2026-11-25): drawn from the user's own ROM at
build time (`Daytona2PE --make-logo`, src/runtime/menu_logo.h) into
`data/dayto2pe/logo.png`, ignored with the rest of `data/`, never committed.
The code holds only the hashes of the title's three textures, not the
textures. A `logo.png` of the user's own in `third_party/menu/dayto2pe/`
still comes first; the Wikipedia logo is no longer needed.

## Checklist before publishing

- [ ] `git log --all --format= --name-only --diff-filter=A | sort -u`: no ROM,
      dump, snapshot, `.bin`, generated code or picture from the game, ever.
      If one slipped in, the history must be rewritten before the push.
- [ ] README: the no-ROM, no-build terms for both Daytona games; the credit to
      snicolast and "a modified version" (licence term 3).
- [ ] The inherited art above settled (kept with its source, or removed).
- [ ] No `dist/` package, no program, no `data/` in the published tree.
- [x] Debugging notes that name personal paths or the user's machine removed
      or made generic (2026-11-25: the author's identity rewritten in the
      history, the working brief PROMPT.md taken out of it and kept local).
