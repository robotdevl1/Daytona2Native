#!/usr/bin/env python3
"""dome_pages.py: the pages of Battle on the Edge's ROMs that Power Edition
serves in place of its own while the dome is the course (docs/DOME_PLAN.md,
the page overlay; src/runtime/dome.cpp reads the result).

  dome_pages.py OUT DOME_MAP --pe-race MAP... --pe-other MAP... --pe-pre MAP...

DOME_MAP: an LW_ROMMAP run of Daytona2BOTE racing BEGINNER (whole laps, from
the course's load on). --pe-race: Daytona2PE racing BEGINNER; --pe-other: PE
racing the other courses (with --pe-race they give what PE reads on every
course: its cars, HUD, effects); --pe-pre: PE's boot end, attract and
selects. The dome's pages are the dome run's, less: the fixed CROM's program
image (0x600000 on: PE keeps its own program), and every page PE reads on
every course or outside a race. Gaps of up to GAP pages between two dome
pages are filled (parts of a model or texture no run happened to read), when
PE needs none of them. Offsets are in Battle on the Edge's files; the banked
CROM's are its layout (hardware bank * 8 MB + offset), PE's maps are turned
into that. BOTE's bank 0 is left out: the runtime shows all of it in PE's
bank 5 (the course's scenery stream, which PE moved there).

OUT: one line per page, "<rom> <offset>"; only offsets (no ROM data), so it
can be kept in git (res/dome/pages.txt)."""
import argparse, collections

GAP = 16

def load(path):
    s = collections.defaultdict(set)
    for line in open(path):
        rom, off, _ = line.split()
        s[rom].add(int(off, 16))
    return s

def pe_banked_to_hw(x):
    # PE's banked file: 16 MB per group of four chips (bank >> 2), bank bit 0
    # the 8 MB half (runtime.cpp, bank_offset); the program only uses banks
    # with bit 1 clear (the system call 0x16), so the key is bank * 8 MB + offset
    return (((x >> 24) * 4 + ((x >> 23) & 1)) << 23) | (x & 0x7FFFFF)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out"); ap.add_argument("dome")
    ap.add_argument("--pe-race", nargs="+", required=True)
    ap.add_argument("--pe-other", nargs="+", required=True)
    ap.add_argument("--pe-pre", nargs="+", required=True)
    a = ap.parse_args()
    def merged(paths, hw=True):
        m = collections.defaultdict(set)
        for p in paths:
            for rom, pages in load(p).items():
                m[rom] |= {pe_banked_to_hw(x) for x in pages} if (hw and rom == "banked") else pages
        return m
    dome = load(a.dome)
    race, other, pre = merged(a.pe_race), merged(a.pe_other), merged(a.pe_pre)
    lines = []
    for rom in ("crom", "banked", "vrom"):
        keep = race[rom] & other[rom] | pre[rom]
        pages = {p for p in dome[rom] if p not in keep and not (rom == "crom" and p >= 0x600000)}
        if rom == "banked":   # BOTE's bank 0 (the scenery's stream) is shown whole in PE's bank 5 (dome.cpp)
            pages = {p for p in pages if p >= 0x800000}
        ordered = sorted(pages)
        for x, y in zip(ordered, ordered[1:]):
            gap = range(x + 0x1000, y, 0x1000)
            if 0 < len(gap) <= GAP and not any(g in keep for g in gap):
                pages.update(gap)
        dropped = len({p for p in dome[rom] if p in keep and not (rom == "crom" and p >= 0x600000)})
        print(f"{rom}: {len(pages) * 4} KB ({dropped * 4} KB of the dome run left to PE)")
        lines += [f"{rom} {p:08X}" for p in sorted(pages)]
    with open(a.out, "w") as f:
        f.write("# Battle on the Edge's pages served while the dome is the course: tools/dome_pages.py\n")
        f.write("\n".join(lines) + "\n")

main()
