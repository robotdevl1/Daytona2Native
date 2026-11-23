#!/usr/bin/env python3
"""disasm_refs.py SET ADDR [ADDR...]: the instructions of the translated
program (build/gen_<SET>/fn_*.cpp's comments) where a lis + addi / load /
store pair forms one of the addresses (hex). --cmp ADDR: for each byte load
of ADDR, the immediate it is compared with next (or "table")."""
import collections, glob, re, sys

def listing(game_set):
    out = []
    for f in sorted(glob.glob(f"build/gen_{game_set}/fn_*.cpp")):
        for l in open(f):
            m = re.match(r"void (fn_[0-9A-F]{8})", l)
            if m: out.append("; " + m.group(1)); continue
            m = re.search(r"/\* ([0-9A-F]{8}) (.*?) \*/", l)
            if m: out.append(m.group(1) + " " + m.group(2))
    return out

OPS = ("addi", "ori", "lwz", "lbz", "lhz", "lha", "stw", "stb", "sth", "lfs", "stfs", "lfd", "stfd", "lwzu", "stwu")

def refs(lines, want):
    lis = {}
    for i, l in enumerate(lines):
        if l.startswith("; fn_"): lis = {}; continue
        m = re.match(r"([0-9A-F]{8}) lis\s+r(\d+), (-?0x[0-9A-F]+|-?\d+)", l)
        if m: lis[m.group(2)] = (int(m.group(3), 0) << 16) & 0xFFFFFFFF; continue
        m = re.match(r"([0-9A-F]{8}) (\w+)\s+r(\d+), (?:r(\d+), (-?0x[0-9A-F]+|-?\d+)|(-?0x[0-9A-F]+|-?\d+)\(r(\d+)\))", l)
        if not m or m.group(2) not in OPS: continue
        base = m.group(4) or m.group(7); d = int(m.group(5) or m.group(6), 0)
        if base in lis:
            ea = (lis[base] | d) if m.group(2) == "ori" else (lis[base] + d) & 0xFFFFFFFF
            if ea in want: yield i, l, m.group(3)

def main():
    args = sys.argv[1:]
    cmp = args[1] == "--cmp"
    if cmp: del args[1]
    lines = listing(args[0])
    want = {int(a, 16) for a in args[1:]}
    if not cmp:
        for _, l, _ in refs(lines, want): print(l)
        return
    count = collections.Counter(); sites = collections.defaultdict(list)
    for i, l, reg in refs(lines, want):
        if " lbz " not in l: continue
        kind = "table"
        for j in range(i + 1, min(i + 7, len(lines))):
            c = re.match(r"([0-9A-F]{8}) cmp(?:l)?wi\s+cr\d, r(\d+), (0x[0-9A-F]+|\d+)", lines[j])
            if c and c.group(2) == reg: kind = "== %d" % int(c.group(3), 0); break
            if re.match(r"[0-9A-F]{8} (b|bl|blr|bctr)\b", lines[j]): break
        count[kind] += 1; sites[kind].append(l[:8])
    for k in sorted(count): print(f"{k:8s} {count[k]:4d}  {' '.join(sites[k])}")

main()
