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

## The approach: a per-course page overlay

The ROMs are ours to serve: every CPU read of the CROM windows goes through
`rom_ptr()`, every model read through `R3DSceneBuilder::model_word()`,
every texture upload through `texture_port_word()`. So while the dome is the
course, the runtime can serve **BOTE's pages at their own BOTE addresses**
for the pages the dome needs, and PE's everywhere else. BOTE's course data
then needs no relocation: its pointers find BOTE's data where they expect
it. Only the few colliding pages need moving.

Pieces:

1. **The dome's page sets** (offline tool, `tools/`): the pages of each ROM
   (fixed CROM, banked CROM by hardware bank, VROM) that the dome's course
   load and a whole race read, from `LW_ROMMAP` runs of BOTE over full laps
   (and the attract's demo if it shows the dome), minus the pages BOTE reads
   on every course (its cars and HUD, which PE replaces with its own). Kept
   as a small pack (a few MB, made from the user's ROMs at build time, never
   in git), or read from `data/daytona2/` directly.
2. **The overlay in the runtime**: a page table per ROM, switched on from the
   dome's course load to the end of the race (and off for every other
   course). `rom_ptr()`, `model_word()` and the texture port look a page up
   in it. The banked CROM's two layouts (PE 64 MB, BOTE 128 MB) are handled
   by indexing the overlay by hardware bank and offset.
3. **The course's descriptor and directory**: for the dome, PE's descriptor
   for course 1 keeps its first four words (PE's laps, cars and time limits)
   and takes BOTE's directory entry for its scenery blocks; which blocks are
   gameplay (keep PE's: the track segments and racing line, e0, e3-e5) and
   which are scenery (take BOTE's: e1, e2, e6-e13) is the first thing to
   settle by experiment. Done with an `insn_hooks` patch in `fn_0001ACC4` or
   by serving a patched descriptor page while the dome is chosen.
4. **Collisions**: the 24 KB of fixed CROM and 100 KB of banked CROM that PE
   needs and the dome also wants at the same address: find what they are
   (they may be BOTE's own common data the dome does not need), else move
   the dome's copy elsewhere and patch the pointers to it.
5. **Course-specific code**: PE tests `course == 1` in 29 places, BOTE in
   16, and reads 160-odd per-course tables by the course number. Each test
   PE makes for BEGINNER must be checked: gameplay (keep) or the outdoor
   scenery (sky, clouds, sun, objects: give the dome BOTE's behaviour
   instead). Per-course tables that are visual (fog, colours, lighting, the
   sky) take BOTE's values for the dome. The dome's waterfalls and the rock
   cross-fade are probably driven from such code.
6. **Sound**: the two games' sound programs and samples differ (different
   chips). Whether the dome has sounds of its own (the crowd, echo,
   announcer lines) is to be heard; at first it runs on PE's sound.
7. **Choosing it**: see below.

### Choosing the dome

The user's wish: on the game's own course select. Ways, in order of
cost:

- **A setting** (first, as the proof of concept's switch, and kept as a
  fallback): GAME tab, BEGINNER COURSE: OUTDOOR / DOME.
- **A variant on the course select**: with BEGINNER highlighted, a button
  (a VIEW button or the shifter) toggles OUTDOOR / DOME, the preview and
  label changing with it. Needs the select's code (the wheel position to
  course mapping) and art for the label (BOTE's own beginner preview may be
  usable through the same overlay).
- **A fifth position on the wheel** (the user's preferred end state): the
  select's code changed for five entries, and the art for a fifth label and
  preview placed in the 2D layers or the select's 3D scene. The most work:
  the select screen's code, art and layout are not mapped yet.

The first two can be done without knowing the whole select screen; the
third waits for that mapping (phase 3).

## Phases

**Phase 0, research (begun 2026-11-23).** Done: what differs between the
games; the course byte, descriptor, directory and blocks in both; the pages
each course reads; the overlap analysis; `LW_ROMMAP`. To do: the page sets
over a whole race (several laps, both directions of the camera, the
attract's demo); what each directory block is (e0-e13); the collisions'
content.

**Phase 1, proof of concept.** An environment switch (`LW_DOME=1`) that,
for BEGINNER, overlays every page the BOTE dome race read and points the
course's directory at BOTE's. Success: a race on the dome in Daytona2PE
that looks like Daytona2BOTE's, side by side captures. Expect breakage
(missing scenery, wrong colours, a crash in course-specific code); each one
is a finding.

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
