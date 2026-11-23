#!/usr/bin/env python3
"""transplant.py: Battle on the Edge's course-object code moved into Power
Edition's program, for the dome (docs/DOME_PLAN.md, src/runtime/dome.cpp).

The two programs are near-identical code at other addresses. BOTE's dome
objects run functions PE lacks; this takes every function they reach,
keeps PE's own where PE has the very same code, and relocates BOTE's copy
of the rest into free RAM in PE (FREE_AT), with its calls, the addresses
it builds (lis + addi / ori / a load or store) and the data it uses mapped
to PE's: addresses learnt from the functions both programs share, data
PE does not have copied along. Output (from the user's ROMs, so never in
git): data/dayto2pe/dome_transplant.bin, read by tools/games.py (the bytes
put in the RAM image before the translation, and the new functions' entry
points) and by dome.cpp (the same bytes written to RAM at run time, the
dome's object list).

  transplant.py report          what it would move, and what it cannot map
  transplant.py build           write data/dayto2pe/dome_transplant.bin

Needs both sets extracted and translated (build/gen_<set>/ for the
function lists)."""
import collections, difflib, glob, os, re, struct, sys

BUILD = os.environ.get("TRANSPLANT_BUILD", "build")   # build.sh's build folder (the Bazzite build has its own)

PROGRAM = 0x100000                  # the program the boot copies (RAM 0 .. 1 MB)
FREE_AT, FREE_END = 0x240000, 0x2E0000   # zero in every PE RAM dump (attract, selects, races)
BOTE_LIST, PE_LIST, LIST_AT = 0x7203F0, 0x711278, 5328   # the node list (dome.cpp: BOTE's at PE's entry 5328)
OBJECT_LIST = (0xBA8DC, 0xBB7BC)    # BOTE's BEGINNER course objects (descriptor word 4)
# BOTE variables PE does not have, given a word of their own at the end of
# the free RAM with BOTE's value on BEGINNER: [0x735048] is the base of node
# numbers flagged 0x4000 (fn_0000C8DC; 4597, where BOTE's list's second part
# starts), which PE's code dropped
DOME_VARS = {0x735048: 4597}
DOME_VARS_AT = FREE_END - 0x100
# PE functions that, while the dome is on, run BOTE's (moved) in their place
# (an entry hook, games.py): PE's start of the course's texture-animation
# task (0x4E768, its steps 0x4E854 / 0x4E8AC) -> BOTE's (0x4E2B0: on
# BEGINNER its step 0x4E3B0 fills the texture-port queue with the dome's
# animated textures, the waterfalls' among them, from BOTE's tables)
REDIRECTS = {0x4E768: 0x4E2B0}
# BOTE's node-list readers (node number -> culling address through its list
# at 0x7203F0): always moved, so that BOTE's numbers read the dome's part of
# PE's list (PE's copies of the same code read PE's list from entry 0)
LIST_READERS = {0xC61C, 0xC668, 0xC744, 0xC8DC, 0x10D64, 0x11070, 0x11138}
# BOTE's texture-animation table in RAM at 0x63F000 (10 lists of [VROM
# source, header, size] each ending in -1, then the animated textures'
# frames), copied there at boot from its banked file at 0x1FFF000 (the code
# at 0x4ACC): copied along (PE's own, which the shared functions learn, is
# PE's table)
DECRYPTED = (0x63F000, 0x63F600)


def image(game_set):
    c = open(f"data/{game_set}/crom.bin", "rb").read()
    return bytearray(c[0x600000:0x600000 + PROGRAM]) + bytearray(0x1000)   # (padded: a last function may run to the end)


def word(img, a):
    return struct.unpack_from(">I", img, a)[0]


def functions(game_set, img=None):
    """Function starts from the translation (fn_XXXXXXXX), each with its end
    (the next start). Code addresses the program builds (an object's next
    step) that are instructions but no function's start become starts too."""
    starts, insns = set(), set()
    for f in glob.glob(f"{BUILD}/gen_{game_set}/fn_*.cpp"):
        for line in open(f):
            m = re.match(r"void fn_([0-9A-F]{8})", line)
            if m:
                starts.add(int(m.group(1), 16))
                continue
            m = re.search(r"/\* ([0-9A-F]{8}) ", line)
            if m:
                insns.add(int(m.group(1), 16))
    starts = sorted(a for a in starts if a < PROGRAM)
    if img is not None:
        ends = {a: (b if b - a < 0x10000 else a + 0x1000) for a, b in zip(starts, starts[1:] + [PROGRAM])}
        extra = set()
        for a, e in ends.items():
            for (_, _, kind, t) in addresses(img, a, e):
                if kind not in ("call", "jump") and t in insns and t not in ends and t % 4 == 0 and t < PROGRAM:
                    extra.add(t)
        starts = sorted(set(starts) | extra)
    return {a: (b if b - a < 0x10000 else a + 0x1000) for a, b in zip(starts, starts[1:] + [PROGRAM])}


# ---- Decoding just what relocation needs ----
def sext(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def decode(w):
    op = w >> 26
    d = {"op": op, "rd": (w >> 21) & 31, "ra": (w >> 16) & 31, "simm": sext(w & 0xFFFF, 16), "uimm": w & 0xFFFF}
    return d


DFORM = {32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55}


def norm_word(w, pc):
    """An instruction with what differs between the programs (branch
    targets, constants of 0x1000 or more) left out."""
    d = decode(w)
    op = d["op"]
    if op == 18:
        return ("b", w & 3)
    if op == 16:
        return ("bc", (w >> 16) & 0x3FF, w & 3, sext(w & 0xFFFC, 16))   # (intra-function offsets kept)
    if op in (14, 15, 24, 25) or op in DFORM:
        imm = d["uimm"] if op in (24, 25) else d["simm"]
        if op == 15 and d["ra"] == 0:
            return (op, d["rd"], 0, "K")   # (lis: the high half of an address)
        return (op, d["rd"], d["ra"], imm if -0x1000 < imm < 0x1000 else "K")
    return w


def body(img, a, e):
    return tuple(norm_word(word(img, p), p) for p in range(a, e, 4))


def addresses(img, a, e):
    """The addresses a function builds: (pc of the lis, pc of the use, kind,
    address) for lis + addi / ori / a load or store; calls: (pc, 'call',
    target); branches out of the function: (pc, 'jump', target)."""
    lis = {}
    out = []
    for p in range(a, e, 4):
        w = word(img, p)
        d = decode(w)
        op = d["op"]
        if op == 18:
            t = (sext((w >> 2) & 0xFFFFFF, 24) << 2) + (0 if w & 2 else p)
            t &= 0xFFFFFFFF
            if w & 1:
                out.append((p, None, "call", t))
            elif not (a <= t < e):
                out.append((p, None, "jump", t))
            continue
        if op == 15 and d["ra"] == 0:
            lis[d["rd"]] = (p, d["uimm"] << 16)
            continue
        if op in (14, 24) or op in DFORM:
            base = d["ra"]
            if base in lis and (op != 14 or base != 0):
                lp, hi = lis[base]
                val = (hi | d["uimm"]) if op == 24 else (hi + d["simm"]) & 0xFFFFFFFF
                out.append((lp, p, "addi" if op == 14 else "ori" if op == 24 else "mem", val))
        # a register written by anything else no longer holds the lis
        if op in (14, 15, 24, 25) or 32 <= op <= 35 or 40 <= op <= 43 or 46 <= op <= 51 or op in (21, 31):
            r = d["rd"] if op not in (24, 25, 21, 31) else d["ra"]
            if op == 31:
                r = d["rd"]   # (most X-form ops write rD; loads and adds)
            if not (op in (14, 24) and d["ra"] in lis and r == d["ra"] and False):
                lis.pop(r, None) if not (op == 15 and d["ra"] == 0) else None
    return out


class Programs:
    def __init__(self):
        self.bote, self.pe = image("daytona2"), image("dayto2pe")
        self.fb, self.fp = functions("daytona2", self.bote), functions("dayto2pe", self.pe)
        self.bodies_b = {a: body(self.bote, a, e) for a, e in self.fb.items()}
        self.bodies_p = {a: body(self.pe, a, e) for a, e in self.fp.items()}
        by = collections.defaultdict(list)
        for a, bd in self.bodies_p.items():
            by[bd].append(a)
        self.exact = {}
        for a, bd in self.bodies_b.items():
            if len(by.get(bd, [])) == 1 and len(bd) >= 3:
                self.exact[a] = by[bd][0]
        self.learn()

    def learn(self):
        """Addresses from the functions both programs share: each address
        BOTE builds, and PE's at the same instruction."""
        votes = collections.defaultdict(collections.Counter)
        for a, pa in self.exact.items():
            ab = addresses(self.bote, a, self.fb[a])
            ap = addresses(self.pe, pa, self.fp[pa])
            if len(ab) != len(ap):
                continue
            for x, y in zip(ab, ap):
                if x[2] != y[2] or (x[0] - a) != (y[0] - pa):
                    continue
                votes[x[3]][y[3]] += 1
        self.near = self.near_matches()
        for a, (pa, _) in self.near.items():
            ab = addresses(self.bote, a, self.fb[a])
            ap = addresses(self.pe, pa, self.fp[pa])
            sm = difflib.SequenceMatcher(None, self.bodies_b[a], self.bodies_p[pa], autojunk=False)
            pos = {}   # BOTE instruction index -> PE's, where they agree
            for i, j, n in sm.get_matching_blocks():
                for k in range(n):
                    pos[i + k] = j + k
            byuse = {}
            for y in ap:
                byuse[(y[2], (y[1] if y[1] is not None else y[0]) - pa)] = y
            for x in ab:
                xi = ((x[1] if x[1] is not None else x[0]) - a) // 4
                if xi not in pos:
                    continue
                y = byuse.get((x[2], pos[xi] * 4))
                if y:
                    votes[x[3]][y[3]] += 1
        self.amap = {a: c.most_common(1)[0][0] for a, c in votes.items()}
        for a, (pa, r) in self.near.items():
            if r >= 0.97:
                self.amap.setdefault(a, pa)
        # functions map too (calls between shared functions)
        for a, pa in self.exact.items():
            self.amap.setdefault(a, pa)


    def near_matches(self):
        """BOTE functions without an exact copy -> (PE's closest, ratio), for
        ratios of 0.85 and more; cached in build/transplant_near.txt."""
        import os
        cache = f"{BUILD}/transplant_near.txt"
        if os.path.exists(cache):
            out = {}
            for line in open(cache):
                a, b, r = line.split()
                out[int(a, 16)] = (int(b, 16), float(r))
            return out
        by_len = collections.defaultdict(list)
        for b, bd in self.bodies_p.items():
            by_len[len(bd)].append(b)
        out = {}
        for a, bd in self.bodies_b.items():
            if a in self.exact or len(bd) < 4:
                continue
            band = max(4, len(bd) // 8)
            best = (0, None)
            for L in range(len(bd) - band, len(bd) + band + 1):
                for b in by_len.get(L, []):
                    sm = difflib.SequenceMatcher(None, bd, self.bodies_p[b], autojunk=False)
                    if sm.real_quick_ratio() < 0.85 or sm.quick_ratio() < 0.85:
                        continue
                    r = sm.ratio()
                    if r > best[0]:
                        best = (r, b)
            if best[0] >= 0.85:
                out[a] = (best[1], best[0])
        with open(cache, "w") as f:
            for a, (b, r) in sorted(out.items()):
                f.write(f"{a:08X} {b:08X} {r:.4f}\n")
        return out


# The kinds of object PE has too (the pit area's and the like, the same
# objects at the same places): the dome keeps PE's own BEGINNER list for
# them (PE's 0x56EDC, 0x581A4, 0x58330, 0x585CC, 0x55108)
SHARED_KINDS = {0x54C4C, 0x59574, 0x597F8, 0x57EB8, 0x5C110}


def records(P):
    return [r for r in range(OBJECT_LIST[0], OBJECT_LIST[1], 0x20)
            if word(P.bote, r + 0x14) not in SHARED_KINDS]


def roots(P):
    return {word(P.bote, r + 0x14) for r in records(P)} | set(REDIRECTS.values())


def closure(P):
    """Every BOTE function the dome's objects reach that PE does not have
    the very same: calls, jumps out, and code addresses built (the next
    steps of an object)."""
    todo, moved, used_pe = list(roots(P)), set(), set()
    while todo:
        f = todo.pop()
        if f in moved or f >= PROGRAM:
            continue
        if f in P.exact and f not in REDIRECTS.values() and f not in LIST_READERS:
            used_pe.add(f)
            continue
        if f not in P.fb:
            print(f"  ! {f:08X}: not a function start", file=sys.stderr)
            continue
        moved.add(f)
        for (_, _, kind, t) in addresses(P.bote, f, P.fb[f]):
            if kind in ("call", "jump") and t < 0x4000:
                continue   # the kernel's (system calls, the same in both)
            if kind in ("call", "jump") or (t in P.fb and t < PROGRAM):
                todo.append(t)
    return moved, used_pe


def report():
    P = Programs()
    print(f"functions: BOTE {len(P.fb)}, PE {len(P.fp)}, exact copies {len(P.exact)}, addresses learnt {len(P.amap)}")
    moved, used = closure(P)
    size = sum(P.fb[f] - f for f in moved)
    print(f"to move: {len(moved)} functions, {size // 1024} KB; PE's own used: {len(used)}")
    unmapped = collections.Counter()
    for f in moved:
        for (_, _, kind, t) in addresses(P.bote, f, P.fb[f]):
            if kind in ("call", "jump"):
                continue
            if t in P.amap or t in P.fb:
                continue
            unmapped["program data" if t < PROGRAM else "variables" if t < 0x800000 else "other"] += 1
    print("addresses built and not mapped:", dict(unmapped))
    vs = collections.Counter()
    for f in moved:
        for (_, _, kind, t) in addresses(P.bote, f, P.fb[f]):
            if kind not in ("call", "jump") and PROGRAM <= t < 0x800000 and t not in P.amap:
                vs[t] += 1
    print("unmapped variables (most used):", " ".join(f"{a:06X}x{n}" for a, n in vs.most_common(40)))
    print("moved:", " ".join(f"{f:06X}" for f in sorted(moved)))


def owner(P, t):
    """The BOTE function holding address t (a start or inside one)."""
    import bisect
    starts = P.starts_b
    i = bisect.bisect_right(starts, t) - 1
    if i >= 0 and t < P.fb[starts[i]]:
        return starts[i]
    return None


def build():
    P = Programs()
    P.starts_b = sorted(P.fb)
    moved, _ = closure(P)
    while True:   # code named only in data (tables of steps) is found while copying it
        need = build_once(P, set(moved))
        if not need:
            return
        print(f"  (also moving {' '.join('%06X' % f for f in sorted(need))}: named in data)")
        extra_todo = list(need)
        while extra_todo:   # with what they reach
            f = extra_todo.pop()
            if f in moved or (f in P.exact and f not in LIST_READERS) or f not in P.fb:
                continue
            moved.add(f)
            for (_, _, kind, t) in addresses(P.bote, f, P.fb[f]):
                if (kind in ("call", "jump") and t >= 0x4000) or (t in P.fb and t < PROGRAM):
                    extra_todo.append(t)


def build_once(P, moved):
    # functions jumped into in their middle that are not moved: their owner
    # is moved too if PE lacks it
    changed = True
    while changed:
        changed = False
        for f in list(moved):
            for (_, _, kind, t) in addresses(P.bote, f, P.fb[f]):
                if kind in ("call", "jump") and t >= 0x4000 and t not in P.fb:
                    o = owner(P, t)
                    if o is not None and o not in moved and o not in P.exact:
                        moved.add(o)
                        changed = True
    new = {}
    at = FREE_AT
    for f in sorted(moved):
        new[f] = at
        at += P.fb[f] - f
    code_end = at
    # every program-data address any BOTE function builds: the edges of the
    # data objects copied along
    edges = set()
    for f, e in P.fb.items():
        for (_, _, kind, t) in addresses(P.bote, f, e):
            if kind not in ("call", "jump") and 0x1000 <= t < PROGRAM and t not in P.fb:
                edges.add(t)
    # ... and every data pointer in BOTE's data: a word that is not an
    # instruction, whose value is a data address (0x80000 on, not code)
    insns = set()
    for fn in glob.glob(f"{BUILD}/gen_daytona2/fn_*.cpp"):
        for line in open(fn):
            m = re.search(r"/\* ([0-9A-F]{8}) ", line)
            if m:
                insns.add(int(m.group(1), 16))

    def data_pointer(v):
        return 0x80000 <= v < PROGRAM and v not in insns and v not in P.fb

    for q in range(0x80000, PROGRAM, 4):
        if q not in insns:
            v = word(P.bote, q)
            if data_pointer(v):
                edges.add(v)
    edges = sorted(edges | set(P.fb))
    blobs = []   # (BOTE start, end, its copy in PE): data copied along
    crom_b = open("data/daytona2/crom.bin", "rb").read()
    CROM = 0xFF800000

    banked_b = open("data/daytona2/banked_crom.bin", "rb").read()

    def source(a, n):   # BOTE bytes at a (program image, its decrypted block, or fixed CROM)
        if DECRYPTED[0] <= a < DECRYPTED[1]:   # (copied there at boot from the banked file, 0x4ACC)
            return banked_b[0x1FFF000 + (a - DECRYPTED[0]):0x1FFF000 + (a - DECRYPTED[0]) + n]
        return P.bote[a:a + n] if a < PROGRAM else crom_b[a - CROM:a - CROM + n]

    # every PE function's normalized code, for finding BOTE code PE has
    # somewhere (functions the translation's list misses, jumps into a middle)
    pe_norm = {}
    pe_n = [norm_word(word(P.pe, x), x) for x in range(0, PROGRAM, 4)]
    for q in range(0x4000 // 4, len(pe_n) - 8):
        pe_norm.setdefault(tuple(pe_n[q:q + 8]), q * 4)

    def pe_window(t):
        if t >= PROGRAM:
            return None
        key = tuple(norm_word(word(P.bote, x), x) for x in range(t, t + 32, 4))
        return pe_norm.get(key)
    out = bytearray(FREE_END - FREE_AT)
    data_at = [(code_end + 0xF) & ~0xF]
    problems = collections.Counter()
    need = set()

    def code_address(t):
        if t in new:
            return new[t]
        if t in LIST_READERS:
            need.add(t)
            return None
        o = owner(P, t)
        if o in new:
            return new[o] + (t - o)
        if t in P.exact:
            return P.exact[t]
        if o in P.exact:
            return P.exact[o] + (t - o)
        w = pe_window(t)
        if w is None and o is not None:
            need.add(o)
        return w

    # BOTE's program data (0xA0000 on) mirrored whole after the code, its
    # tables and structures kept together: an address there not learnt as one
    # of PE's own maps to the mirror (MIRROR_DELTA on)
    MIRROR_LO = 0xA0000
    mirror_at = (code_end + 0xFFF) & ~0xFFF
    MIRROR_DELTA = mirror_at - MIRROR_LO
    data_at[0] = mirror_at + (PROGRAM - MIRROR_LO)
    out[mirror_at - FREE_AT:mirror_at - FREE_AT + (PROGRAM - MIRROR_LO)] = P.bote[MIRROR_LO:PROGRAM]
    blobs.append((MIRROR_LO, PROGRAM, mirror_at))

    reached = set()

    def relocate_from(a):
        """The data object at a in the mirror (to the next edge, and on while
        its words are pointers: a table runs past an edge), its pointers made
        PE's, and what they point at the same way."""
        import bisect
        if a in reached or not (MIRROR_LO <= a < PROGRAM):
            return
        reached.add(a)
        i = bisect.bisect_right(edges, a)
        end = edges[i] if i < len(edges) else PROGRAM
        q = a & ~3
        while q < PROGRAM - 3:
            if q >= end:
                v = word(P.bote, q)
                if not (data_pointer(v) or (v in P.fb and v >= 0x4000)):
                    break
            if q not in insns:
                v = word(P.bote, q)
                m = None
                if data_pointer(v) and v >= MIRROR_LO:
                    m = v + MIRROR_DELTA
                    relocate_from(v)
                elif v in P.fb and v >= 0x4000:
                    m = code_address(v)
                if m is not None:
                    struct.pack_into(">I", out, mirror_at - FREE_AT + (q - MIRROR_LO), m)
            q += 4

    def blob(a):
        import bisect
        for (s0, e0, d0) in blobs:
            if s0 <= a < e0:
                return d0 + (a - s0)
        want = a
        if DECRYPTED[0] <= a < DECRYPTED[1]:
            a, end = DECRYPTED[0], DECRYPTED[1]
            for (s0, e0, d0) in blobs:
                if s0 == a:
                    return d0
        elif a < PROGRAM:
            i = bisect.bisect_right(edges, a)
            end = min(edges[i] if i < len(edges) else a + 0x100, a + 0x4000, PROGRAM)
        else:
            end = a + 0x8000   # (fixed CROM data: no edges known; its own pointers say more)
        at = data_at[0]
        if at + (end - a) > FREE_END:
            raise SystemExit("out of free space")
        blobs.append((a, end, at))
        data_at[0] = (at + (end - a) + 3) & ~3
        out[at - FREE_AT:at - FREE_AT + (end - a)] = source(a, end - a)
        if want != a:
            return at + (want - a)
        # pointers inside: words naming a function, a data object or the CROM
        edge_set = set(edges)
        for q in range(a & ~3, end - 3, 4):
            v = struct.unpack_from(">I", source(q, 4))[0]
            if (0x4000 <= v < PROGRAM and (v in P.fb or v in edge_set or data_pointer(v))) or (a >= CROM and a <= v < a + 0x40000):
                m = map_address(v)
                if m is not None:
                    struct.pack_into(">I", out, at - FREE_AT + (q - a), m)
        return at

    log = []

    def map_address(t):
        m = map_address_(t)
        log.append((t, m))
        return m

    def map_address_(t):
        if DECRYPTED[0] <= t < DECRYPTED[1]:
            return blob(t)
        if t in DOME_VARS:
            return DOME_VARS_AT + 4 * sorted(DOME_VARS).index(t)
        if BOTE_LIST <= t < BOTE_LIST + 4 * 6000:
            return PE_LIST + 4 * LIST_AT + (t - BOTE_LIST)
        if t < PROGRAM and (t in P.fb or owner(P, t) in new):
            c = code_address(t)
            if c is not None:
                return c
            if t in P.fb:
                return 0   # (moved on the next pass)
        if t in P.amap:
            return P.amap[t]
        if MIRROR_LO <= t < PROGRAM:
            relocate_from(t)
            return t + MIRROR_DELTA
        if 0x1000 <= t < PROGRAM:
            return blob(t)
        if t < 0x1000:
            return t
        if 0xFFE00000 + PROGRAM <= t:   # BOTE's data in its fixed CROM past the program
            return blob(t)
        problems[f"variable {t:06X} kept"] += 1
        return t

    for f in sorted(moved):
        e = P.fb[f]
        base = new[f] - FREE_AT
        out[base:base + (e - f)] = P.bote[f:e]
        uses = collections.defaultdict(list)   # lis pc -> [(use pc, kind, mapped)]
        for (lp, up, kind, t) in addresses(P.bote, f, e):
            if kind in ("call", "jump"):
                if t < 0x4000:
                    m = t
                elif t == 0x63D800:   # the protection's code, built at power on (games.py PROTECTION)
                    m = 0x55D800
                else:
                    m = code_address(t)
                if m is None:
                    problems[f"no target for {t:06X}"] += 1
                    continue
                w = word(P.bote, lp)
                npc = new[f] + (lp - f)
                rel = (m - npc) if not (w & 2) else m
                w = (w & 0xFC000003) | (rel & 0x03FFFFFC)
                struct.pack_into(">I", out, base + (lp - f), w)
                continue
            uses[lp].append((up, kind, map_address(t)))
        for lp, us in uses.items():
            his = set()
            for (up, kind, m) in us:
                lo = m & 0xFFFF
                his.add((m >> 16) if kind == "ori" else ((m - sext(lo, 16)) >> 16) & 0xFFFF)
            if len(his) != 1:
                problems[f"lis at {lp:06X} feeds addresses with different highs"] += 1
                continue
            hi = his.pop()
            w = word(P.bote, lp)
            struct.pack_into(">I", out, base + (lp - f), (w & 0xFFFF0000) | hi)
            for (up, kind, m) in us:
                w = word(P.bote, up)
                struct.pack_into(">I", out, base + (up - f), (w & 0xFFFF0000) | (m & 0xFFFF))
    # the dome's object list: BOTE's dome-only records, steps and data mapped,
    # after an include of PE's shared list (0xEEC58: the word -2) so PE's pit
    # area and the like stay; its -3 comes back to the word after the -2;
    # -1 ends
    recs = records(P)
    entry = bytearray()
    entry += struct.pack(">I", 0xFFFFFFFE)   # (one word: the -3 at the shared list's end comes back 4 bytes on)
    for r in recs:   # (their data copied first: the list goes after it)
        w = [word(P.bote, r + 4 * i) for i in range(8)]
        w[5] = code_address(w[5])
        if 0x1000 <= w[6] < PROGRAM:
            w[6] = map_address(w[6])
        entry += struct.pack(">8I", *w)
    entry += struct.pack(">8I", 0xFFFFFFFF, 0, 0, 0, 0, 0, 0, 0)
    lst = data_at[0] = (data_at[0] + 0x1F) & ~0x1F
    out[lst - FREE_AT:lst - FREE_AT + len(entry)] = entry
    for k, v in enumerate(sorted(DOME_VARS)):
        struct.pack_into(">I", out, DOME_VARS_AT - FREE_AT + 4 * k, DOME_VARS[v])
    used = max(lst + len(entry), DOME_VARS_AT + 4 * len(DOME_VARS))
    for k, n in problems.most_common():
        print(f"  ! {n} x {k}")
    print(f"moved {len(moved)} functions ({(code_end - FREE_AT) // 1024} KB) at {FREE_AT:06X}, "
          f"{len(blobs)} data objects copied, object list at {lst:06X} ({len(recs)} records), "
          f"{(used - FREE_AT) // 1024} KB used")
    if need:
        return need
    with open("data/dayto2pe/dome_transplant.bin", "wb") as f:
        f.write(b"DOMT" + struct.pack(">III", 1, FREE_AT, used - FREE_AT))
        f.write(out[:used - FREE_AT])
        ents = sorted(new.values())
        f.write(struct.pack(">I", len(ents)) + b"".join(struct.pack(">I", a) for a in ents))
        f.write(struct.pack(">I", lst))
        f.write(struct.pack(">I", len(REDIRECTS)))
        for pe, b in sorted(REDIRECTS.items()):
            f.write(struct.pack(">II", pe, new[b]))
    print("written data/dayto2pe/dome_transplant.bin")
    with open(f"{BUILD}/transplant_map.txt", "w") as f:
        for fn in sorted(new):
            f.write(f"function {fn:06X} -> {new[fn]:06X}\n")
        for (s0, e0, d0) in blobs:
            f.write(f"data {s0:08X}-{e0:08X} -> {d0:06X}\n")
        for t, m in sorted(set(log)):
            f.write(f"address {t:08X} -> {m:08X}\n")
    return set()


if __name__ == "__main__":
    {"report": report, "build": build}[sys.argv[1]]()
