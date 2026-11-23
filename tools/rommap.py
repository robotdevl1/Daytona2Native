#!/usr/bin/env python3
"""rommap.py: reading LW_ROMMAP files (4 KB pages read, with the first frame).
  rommap.py ranges MAP [ROM]        the pages read, merged into ranges
  rommap.py only A B [C...]         pages in A and in none of the others
ROM: crom, banked or vrom."""
import collections, sys

def load(path):
    pages = collections.defaultdict(dict)
    for l in open(path):
        rom, off, frame = l.split()
        pages[rom][int(off, 16)] = int(frame)
    return pages

def runs(offsets):
    out = []
    for o in sorted(offsets):
        if out and o <= out[-1][1] + 0x1000: out[-1][1] = o
        else: out.append([o, o])
    return out

def main():
    cmd, args = sys.argv[1], sys.argv[2:]
    if cmd == "ranges":
        m = load(args[0])
        for rom in ("crom", "banked", "vrom"):
            if len(args) > 1 and rom != args[1]: continue
            r = runs(m[rom])
            print(f"{rom}: {len(m[rom]) * 4} KB in {len(r)} ranges")
            for a, b in r:
                frames = [m[rom][p] for p in range(a, b + 0x1000, 0x1000) if p in m[rom]]
                print(f"  {a:08X}-{b + 0x1000:08X} {(b - a + 0x1000) // 1024:6d} KB  frames {min(frames)}-{max(frames)}")
    elif cmd == "only":
        maps = [load(p) for p in args]
        for rom in ("crom", "banked", "vrom"):
            only = set(maps[0][rom])
            for m in maps[1:]: only -= set(m[rom])
            print(f"{rom}: {len(only) * 4} KB only in {args[0]}")
            for a, b in runs(only): print(f"  {a:08X}-{b + 0x1000:08X} {(b - a + 0x1000) // 1024} KB")

main()
