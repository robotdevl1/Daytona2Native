#!/usr/bin/env python3
"""match_functions.py SET_A SET_B ADDR...: for each function of SET_A at
ADDR (hex), the function of SET_B whose code is the same, or the closest.
The two Daytona USA 2 programs are near-identical code moved around, so
instructions are compared with branch targets and constants of 0x1000 or
more left out (addresses, which differ), and small constants kept.

Reads the translated programs' disassembly (build/gen_<set>/fn_*.cpp's
comments). Prints: A's function, its length, B's best match, the
similarity (1.0 = the same instructions), the runner-up."""
import difflib, glob, re, sys


def functions(game_set):
    funcs, cur = {}, None
    for f in sorted(glob.glob(f"build/gen_{game_set}/fn_*.cpp")):
        for line in open(f):
            m = re.match(r"void fn_([0-9A-F]{8})", line)
            if m:
                cur = int(m.group(1), 16)
                funcs[cur] = []
                continue
            m = re.search(r"/\* ([0-9A-F]{8}) (.*?) \*/", line)
            if m and cur is not None:
                funcs[cur].append(norm(m.group(2)))
    return funcs


def norm(ins):
    parts = ins.split(None, 1)
    op = parts[0]
    args = parts[1] if len(parts) > 1 else ""
    if op.startswith("b"):   # branches: the target is an address
        args = re.sub(r"0x[0-9A-F]+", "T", args)
    def small(m):
        v = int(m.group(0), 16)
        return m.group(0) if v < 0x1000 else "K"
    args = re.sub(r"-?0x[0-9A-F]+", small, args)
    return op + " " + args


def main():
    a_set, b_set = sys.argv[1], sys.argv[2]
    fa, fb = functions(a_set), functions(b_set)
    by_len = {}
    for addr, body in fb.items():
        by_len.setdefault(len(body), []).append(addr)
    for want in sys.argv[3:]:
        a = int(want, 16)
        body = fa.get(a)
        if body is None:
            print(f"{a:08X}: not a function of {a_set}")
            continue
        exact = [b for b in by_len.get(len(body), []) if fb[b] == body]
        if exact:
            print(f"{a:08X} ({len(body)}): {' '.join('%08X' % b for b in exact)} exact")
            continue
        scored = []
        for b, other in fb.items():
            if abs(len(other) - len(body)) > max(8, len(body) // 4):
                continue
            sm = difflib.SequenceMatcher(None, body, other, autojunk=False)
            if sm.real_quick_ratio() < 0.6 or sm.quick_ratio() < 0.6:
                continue
            scored.append((sm.ratio(), b))
        scored.sort(reverse=True)
        best = " ".join(f"{b:08X} {r:.3f}" for r, b in scored[:2]) or "none"
        print(f"{a:08X} ({len(body)}): {best}")


main()
