# Daytona USA 2 Power Edition (experiment)

Daytona USA 2 Power Edition (`dayto2pe`, Model 3 Step 2.1) runs on the same
recompiler and runtime as Sega Rally 2. **Work in progress:** it boots, passes
its protection and runs its main loop, but its 3D picture is black past the
power-on screens. There is no menu, HD HUD or achievements: those hook into
Sega Rally 2's RAM.

## Build (Linux)

```
tools/build_dayto2pe.sh path/to/dayto2pe.zip   # the zip only the first time
cd dayto2pe && ./Daytona2
```

Everything of its own goes in `dayto2pe/` (ignored by git): the extracted ROM,
`save/` (its EEPROM), `out/` and the program. On a small GPU, the ray tracing
and the effects make the first scenes take seconds each; for now:

```
./Daytona2 --no-interp --rt off --no-gi --no-ao --no-bloom --no-shadows --no-reflections --msaa 1 --no-haze
```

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

The protection: at power on, `fn_0007BA18` builds code at `0x55D000` (XOR
`0x98`); it hands a block to the 315-5881 (key `0x29222CC4`, from MAME) and
runs what comes back at `0x55D800` from the main loop (`0x0009A39C`) every
frame. That code has the chip decrypt a text again and stops the game if it
is wrong. The static analysis decrypts both (`games.py`), so they are
translated like the rest; the runtime's chip decrypts for real.

## Next

- The black 3D picture past the power-on screens. Some code reads and writes
  through float values used as pointers (`0x3F800000`, `0xC0245000`) and at
  `0x60000000` (from `0x0008F0EC`): a translation bug or something the game
  waits on that the runtime does not give it yet.
- Daytona's ROM read from the zip directly (`rom_zip.cpp` knows only `srally2`).
- Controls (the wheel and the pedals' ADC channels, the VR buttons), the
  drive board, and the sound checked against the hardware.
