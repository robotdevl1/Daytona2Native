# Daytona USA 2 Power Edition (experiment)

Daytona USA 2 Power Edition (`dayto2pe`, Model 3 Step 2.1) runs on the same
recompiler and runtime as Sega Rally 2. **Work in progress:** it boots, passes
its protection, runs its attract mode and plays through: a coin, START, the
course, car and transmission selects, the rolling start, a race with its HUD
and pit stops, the time running out, GAME OVER, the name entry and the
results, and back to the attract. There is no menu, HD HUD or
achievements: those hook into Sega Rally 2's RAM.

Controls are Sega Rally 2's (README): 5 coin, 1 start, Up / Down the
pedals, Left / Right the wheel, A / Z the shifter, V VIEW 1. With the default
EEPROM the game is set to JAPAN, so its selects are in Japanese (TEST menu,
GAME ASSIGNMENTS, to change it).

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
with Supermodel 0.4, the attract and the selects: the same colours, contrast
and brightness within a few percent). The looks added for Sega Rally 2 are off
for it: its warmer sun, HDR, bloom, haze, ambient occlusion, global
illumination, traced shadows and reflections (each can be turned on again:
`--sun`, `--hdr`, `--bloom`, `--haze`, `--rt ao`, `--gi low`), and its fixes to
its own scenes (`set_sr2_tweaks`: the paint's shine layer left out, which took
Daytona's fire and explosions away; its car and its rivals found, lit with a
fill light and a clear coat, set down on the road; the blob shadows; the
contrast curve). The Real3D's sun clamp is off, as on Daytona's hardware:
surfaces turned away from the sun get less than the ambient light
(`R3D_UNCLAMPED_SUN`). On a small GPU, `--msaa 1` helps.

## What differs from Sega Rally 2

| | Sega Rally 2 | Daytona USA 2 PE | Where |
|---|---|---|---|
| ROM set | `srally2` | `dayto2pe`, recognised by CRC | `tools/romtool.py` (writes `data/game.txt`) |
| Boot | copies 2 MB of the CROM to RAM | Sega's generic boot ROM: 1 MB from `0xFFE00000` | `tools/games.py` |
| Program | runs as is | a small kernel: MMU (identity mapped), system calls, `rfi` into the program | `rt_rfi`, `rt_sc`, `exception()` |
| Indirect jumps | | `blr` used as a jump (a constant or a table in LR) | `analyze.py`: `constant_lr`, `computed_lr` |
| Banked CROM | 8 MB banks one after the other | 32 MB per group of four chips, half filled; a second window at `0xC3000000` | `bank_offset()` in `runtime.cpp` |
| Security board | not used | 315-5881 decrypts a block of the program at power on and checks itself every frame | `crypt5881.*`, `tools/crypt5881.py` |
| Sound samples | 8 MB | 16 MB, bank switched | `SoundBoard::sample_offset` |
| Operator settings | | defaults to a linked twin cabinet: LINK ID set to SINGLE | `dayto2pe_single_cabinet()` in `app.cpp` |
| Return addresses | | a function keeps an address inside its own loop in a register and goes back with `mtlr rX ; bgelr` | `analyze.py`: `saved_constant_lr` |
| FPSCR | never read | its square root and atan2 read the result class (FPRF) with `mcrfs` | `recomp.py`: `fprf_before`; `set_fprf` |
| Controls | VIEW, hand brake, shifter as an index | four VIEW buttons, a bit per gear (MAME) | `Inputs::player_port` |
| 2D layers | copied at the start of VBlank | copied at its end: the VBlank interrupt rewrites them (below) | `rt_event`, `video_snapshot` |
| Function pointers | after a blr, `stwu` prologue | objects keep callbacks that start with `addi r1,r1,-N` or right after a stack pop, and "go on from here" pointers | `analyze.py`: `looks_like_function` |

The protection: at power on, `fn_0007BA18` builds code at `0x55D000` (XOR
`0x98`); it hands a block to the 315-5881 (key `0x29222CC4`, from MAME) and
runs what comes back at `0x55D800` from the main loop (`0x0009A39C`) every
frame. That code has the chip decrypt a text again and stops the game if it
is wrong. The static analysis decrypts both (`games.py`), so they are
translated like the rest; the runtime's chip decrypts for real.

## What the black screen was

Three translation gaps, each found with a debugging aid now in the tools:

1. `fn_00026298` jumped back into its loop with `mtlr r31 ; bgelr`, which was
   translated as a return: its stack frame was never popped and the callers
   restored the wrong registers (found with `LW_SP_CHECK=1`, below).
2. The square root (`fn_0000D358`) and atan2 (`fn_0000C6F0`) classify their
   arguments from FPSCR (`frsp` then `mcrfs`). With FPRF never set, a loop
   that searches the course with the square root never ended, and the
   attract stayed on its black fade.
3. With atan2's signs wrong, the camera's left/right and top/bottom angles
   came out equal and its projection infinite (found with `LW_WATCH_STORES`).

Later, the TEST menu's GAME ASSIGNMENTS was black. Daytona draws its 2D
layers from a queue of calls (`fn_0000C154`, the queue at `0x735EEC`) run in
the VBlank interrupt, raised a line before VBlank. That screen clears all
four layers each frame (`fn_0000ADBC`) before it writes its text again, and
the runtime copied the layers at the start of VBlank, in the middle of the
clearing: always blank. Daytona's copy is now taken at the end of VBlank, as
the screen shows them (Sega Rally 2's stays where it was).

Debugging aids, set when generating the code (`tools/recomp.py`):
- `LW_SP_CHECK=1`: every call reports a stack pointer that comes back changed (`[sp]`).
- `LW_WATCH_STORES=1`: then `LW_WATCH=lo,hi` at run time prints the stores
  into that range with the instruction that made them (`[store]`).
- `tools/diff_unicorn.py` with `--diff FN@FRAME` works on Daytona too.

At run time:
- `--trace A,B` prints the registers of the first 3 calls of each, and the
  callers (the saved LRs of the stack's back chain); `LW_TRACE_FROM=N`: the
  first 3 from frame N on. A call through the kernel's system calls
  (`sc`, `fn_0000624C`) shows the kernel's stack: the program's return
  address is in r31 (SRR0), its LR in r27.
- F12 or `--shot N` also saves the 2D layers' memory, as the screen showed it,
  to `out/2d/capture_N_vram.bin` (registers at `0x180000`, tilegen.h).

## Next

- Steering the race well enough to finish all its laps (only a time out
  has been tried).
- How the controls and the drive board's force feedback feel; VIEW 2-4
  have no keys yet.
- The sun clamp is set per game; the hardware takes it from a JTAG mode word
  (Supermodel: the Mars ASIC's, bit 0x40000), which the runtime does not decode.
- Daytona's ROM read from the zip directly (`rom_zip.cpp` knows only `srally2`).
- Controls (the wheel and the pedals' ADC channels, the VR buttons), the
  drive board, and the sound checked against the hardware.
- An in-game menu for all of this, as Sega Rally 2 has: the TEST menu's
  game and coin assignments (difficulty, country, laps or time...) and the
  command-line picture and sound options, saved with the game.
- The other course from the original Daytona USA 2 (Battle on the Edge,
  `daytona2.zip`, in `roms/`): its own loop as an extra course, from that ROM
  set's data.
