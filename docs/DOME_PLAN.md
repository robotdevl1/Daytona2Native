# Plan: Battle on the Edge's dome course inside Power Edition

Goal: one program, `Daytona2PE`, plays every course of both games, so that
`Daytona2BOTE`, the GAME switch, the per-game settings and the second build
can go. Started 2026-11-23 on the branch `bote-course-in-pe`. The findings
behind this plan, with their addresses, are in
[DAYTONA2_TECH.md](DAYTONA2_TECH.md) (Findings, The courses of the two
games); this page is the plan and its state.

## What is missing from Power Edition

Checked 2026-11-23 (scripted races on each course of both games, the ROM
page map `LW_ROMMAP`, the course tables in both ROMs):

| Course | Power Edition | Battle on the Edge |
|---|---|---|
| BEGINNER | outdoor speedway | **the dome** (indoor, waterfalls): the same track (191 segments, the same racing-line block, 98% of its words identical), other scenery |
| ADVANCED | night course | the same scenery; 533 segments against 536 (PE retouched it) |
| EXPERT | city course | the same scenery; 1148 segments against 1149 |
| CHALLENGE (MIX) | 1986 segments | not in the game |

So the dome is the only course Power Edition does not have. What would also
go with Battle on the Edge: its slightly older ADVANCED and EXPERT tracks
(a few segments different, the same scenery), and anything else of the
older version (handling, its attract) that nobody has asked to keep.

The dome is the same racing track as Power Edition's BEGINNER with
different scenery. **So the plan treats the dome as a second set of scenery
for BEGINNER** (PE's laps, AI, timing, records and rules, BOTE's models,
textures and scenery data), not as a fifth course with its own rules.

## How the game picks a course (what the plan builds on)

- The course is the byte at `0x105FC4`, the same address in both programs.
  Its values are not the select's order: **0 CHALLENGE (PE) / a stub
  (BOTE), 1 BEGINNER, 2 ADVANCED, 3 EXPERT**; BOTE also has a stub 4.
- At the course's load, `fn_0001ACC4` (BOTE `fn_00019680`, the same code)
  takes a descriptor of 0x80 bytes per course from a table in the program
  (`0xDA11C` in PE, `0xCDD64` in BOTE). Its first five words point at small
  tables in the program (laps, cars, time limits, a start structure); the
  next ones point into a **directory of 16 pointers per course** in the
  fixed CROM (PE at `0xFF800000`, BOTE at `0xFF900000`), each pointing to a
  block of course data (track segments, scenery lists ...) in the fixed CROM.
- Models and textures are in the VROM (models by 24-bit word address, the
  textures uploaded through the texture port); some data is in the banked
  CROM.

What the dome race reads that the other BOTE races do not (first 25 s of
lap 1): about 3.3 MB of VROM, 264 KB of fixed CROM (the course's blocks)
and 676 KB of banked CROM. Power Edition rearranged its VROM: none of those
pages is identical in PE at the same address, **but none of them falls on a
page PE reads in every race either** (its cars, HUD, effects). The overlap
with PE's course-independent data is 0 KB in the VROM, 24 KB in the fixed
CROM and 100 KB in the banked CROM.

## The approach, as found in the proof of concept

Details and addresses: DAYTONA2_TECH.md, The courses of the two games (the
proof of concept). The dome is raced as PE's BEGINNER (course 1); from its
course's load (a hook at the start of `fn_0001ACC4`) to the next load of
another course, `src/runtime/dome.cpp` makes PE see BOTE's dome:

1. **A page overlay** of BOTE's ROMs (`res/dome/pages.txt`, offsets only,
   made by `tools/dome_pages.py` from `LW_ROMMAP` runs over two whole laps;
   BOTE's ROM files mapped from `data/daytona2/`): its fixed CROM's course
   blocks, its VROM's models and textures, and banked CROM pages, served at
   their own addresses in place of PE's. No relocation was needed: over two
   laps none of those pages falls on one PE needs on every course (the few
   that did were BOTE's own shared data).
2. **The course's directory**: course 1's descriptor (words 5-19) points at
   BOTE's directory entry.
3. **The scenery's stream**: PE's banked bank 5 shows BOTE's whole bank 0
   (the same per-course stream directory, moved by PE).
4. **The node trees and the node list**: BOTE's three culling blocks in
   culling words 0x80000-0xD09A8, BOTE's list in PE's list from entry 5328,
   course 1's list base, its number of stream groups (6) and BOTE's sixth
   group's set-up; all PE's words kept aside and put back after.
5. **The course's animated objects**: none for now (BOTE's need BOTE's code).

6. **The course's textures**: BOTE's 25 texture entries (texture page 0
   whole, page 1 at 0,0) written into texture RAM at the dome's load, PE's
   page 0 kept and put back at the name entry, the game's end or whenever
   PE sends page 0 itself; and **the stream's group mask** set to BOTE's
   (group 0 never drawn).

8. **When**: from a player's load of BEGINNER (`0x737B9C` set: not the
   attract's demo) to the name entry (scene byte `0x105005` = 0x19, checked
   at each ROM read) or the game's end.

7. **The dome's objects** (done 2026-11-23): BOTE's object code moved into
   PE's program by `tools/transplant.py` (run by `build.sh` when BOTE's ROM
   is there); a redirect (an entry hook) runs BOTE's texture-animation task
   in place of PE's, and PE's texture-animation table holds BOTE's.

Where it stands (2026-11-23): the dome is drawn in PE's race with PE's car
and HUD: scenery, roof, billboards, waterfalls, BOTE's course map; the
results and name entry after it are PE's own; the rock behind the
waterfalls and the fence along the outer wall are drawn (BOTE's section
visibility table, DAYTONA2_TECH.md 7d). To do, in order:

- check the roof pieces once more against BOTE, and the viewports (PE's 13
  against BOTE's 16, fog, sun, far distance);
- per-course visual values (`0xE31A4`, the light or fog) and anything else
  `course == 1` tests do for the outdoor course;
- then the plan's checks: a whole race, other cars than the default, the
  attract, linked play, the cost.

### Choosing the dome

The user's wish: on the game's own course select. Ways, in order of
cost:

- **A setting** (the user's choice, done 2026-11-23): GAME tab, BEGINNER COURSE: OUTDOOR / THE DOME
  (`settings.ini` `beginner_course`).
- **A variant on the course select** (the user's choice, done 2026-11-23;
  changed the same day at the user's wish): BEGINNER chosen with VIEW held
  is the dome (the other scenery than the setting's). Shown since
  2026-11-26 by the select's red corner brackets turning blue while VIEW
  is held on BEGINNER (the achievement-toast notices are gone). To do:
  perhaps BOTE's own BEGINNER preview on the select.
- **A fifth position on the wheel** (the user's preferred end state): the
  select's code changed for five entries, and the art for a fifth label and
  preview placed in the 2D layers or the select's 3D scene. The most work:
  the select screen's code, art and layout are not mapped yet.

The user chose the setting and the toggle (2026-11-23); the fifth
position waits for the select screen's mapping (phase 3).

## Phases

**Phase 0, research (begun 2026-11-23).** Done: what differs between the
games; the course byte, descriptor, directory and blocks in both; the pages
each course reads; the overlap analysis; `LW_ROMMAP`. To do: the page sets
over a whole race (several laps, both directions of the camera, the
attract's demo); what each directory block is (e0-e13); the collisions'
content.

**Phase 1, proof of concept (under way).** `LW_DOME=1`. Success: a race
on the dome in Daytona2PE that looks like Daytona2BOTE's, side by side
captures. Where it stands: above (The approach).

**Phase 2, make it right.** Gameplay blocks from PE, scenery from BOTE;
the collisions moved; the course-specific code and tables gone through;
a full race finished on the dome; the attract; linked play (the variant
sent with the master's settings, SETS, so both PCs race the same scenery);
the cost (the overlay's lookup in `model_word` is a hot path:
`LW_FRAMELOG`).

**Phase 3, the course select.** Map the select screen (its code, the wheel
to course mapping, where its labels and previews come from); then the
variant toggle or the fifth position, with art.

**Phase 4, retire Battle on the Edge's program.** Only when the dome is
right and the user agrees:
- remove `Daytona2BOTE` from `build.sh`, `tools/build_bazzite.sh` and
  CMake's `D2_SET` (keep `romtool.py`'s extraction of `daytona2.zip`: its
  data is still needed);
- remove the GAME row, `other_game_program()`, `start_other_game`, the
  launch-time hand-over to the last game played, the second game's settings
  (`Frontend::arcade[2]`, `dayto2pe_other_set`), the SETTINGS FOR row, the
  colour wipe or keep one colour;
- the docs (README, DAYTONA2.md, LINUX.md, PROMPT.md) and the Bazzite
  package say one program, and that `daytona2.zip` is needed for the dome
  (without it, the dome is simply not offered);
- `save/eeprom_daytona2.bin` and `backup_daytona2.bin` are left alone (the
  user's files).

## Risks and open questions

- Pointers from BOTE's course data into **BOTE's program** (RAM addresses of
  its tables or functions) would not work under PE's program; the
  overlay covers ROM only. Phase 1 will show whether there are any.
- PE's code may expect PE's newer data formats in some block (PE's blocks
  differ in size, e.g. e1 0x86F40 against 0x7D8C0).
- The page sets come from runs: a page read only in a part of the course no
  run reached would be served from PE (wrong scenery). Full laps, and a
  check that no BOTE-only page is ever read while the overlay is off.
- The select screen's art: a fifth entry needs labels and a preview that
  do not exist in PE's ROM.
- Records: the dome would share BEGINNER's records and best times (it is the
  same track); separate ones would need more of the backup RAM mapped.
- The work does not keep BOTE's own ADVANCED and EXPERT (near-identical
  tracks, same scenery).

## Log

- 2026-11-23: branch `bote-course-in-pe`; Phase 0 findings; `LW_ROMMAP`
  added; this plan.
- 2026-11-23: Phase 1 begun: the page overlay, the directory, the stream's
  bank, the node trees and list (dome.cpp); the setting and the VIEW
  toggle (hidden: `LW_DOME_TEST=1`). The dome's nodes are drawn, PE's
  outdoor scenery still over them. Debugging aids `LW_MODEL_LOG`,
  `LW_DMA_LOG`, `SR2_RAM_DUMPS_R3D`.
- 2026-11-23: step 1 done: the course's textures and the stream's group
  mask; the dome's scenery drawn. The objects mapped (`LW_OBJ_KILL`,
  `tools/match_functions.py`): the roof is one.
- 2026-11-23: the objects moved (`tools/transplant.py`, entry hooks for
  redirects, the texture-animation table): roof, billboards, waterfalls,
  course map drawn; two laps with no fault. Left: the rock behind the
  waterfalls, some roof pieces.
- 2026-11-23: the rock: the viewport layout found to differ (16 world
  viewports in BOTE, 13 in PE; fog, sun, far distance); several causes
  ruled out (DAYTONA2_TECH.md 7d).
- 2026-11-23: the viewports are per-course records with handlers, laid
  out differently in the two games; the rock's polygons are drawn (the
  blue's cause still open). The attract fixed: the dome only for a
  player's race.
- 2026-11-23: BOTE's textures in at the dome's load (the rolling start's
  first frames had PE's stickers on the road); the name entry PE's own again
  (the overlay off from scene `0x19`; the scene byte `0x105005` found); the
  course select's "screen step" found to be a frame counter (the VIEW toggle
  works only at frames 1413-1669: to fix).
- 2026-11-23: the fence and the rock behind the waterfalls: the moved code
  tested the dome's track sections against PE's section visibility table
  (CROM 0x7D0000, outside the page list); BOTE's now served while the dome
  is on.
- 2026-11-23: the VIEW toggle works for the whole course select (the
  selects' task's step `0x500338`), and its notice shows the new choice at
  once.
- 2026-11-23: offered without `LW_DOME_TEST` (tried on Bazzite). VIEW held
  as BEGINNER is chosen in place of the toggle; VIEW cycles the four views
  (it pressed only VIEW 1, the bonnet).
