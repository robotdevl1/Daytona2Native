"""Static analysis of a Model 3 Step 2.x PowerPC program (CROM).

Walks the code from the reset vector and the exception vectors,
following branches and calls, discovers functions and generates:
  out/listing.asm    disassembly of all reachable code
  out/functions.txt  functions (address, size, calls)
  out/report.txt     statistics for the recompiler

Usage: python tools/analyze.py [data/<set>/crom.bin]
"""
import bisect
import collections
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
from ppc import decode, sx  # noqa: E402
from games import GAMES, game_of  # noqa: E402

CROM_BASE = 0xFF800000          # 8 MB fixed CROM at the end of the 32-bit address space (Step 2.1)
RESET = 0xFFF00100
VECTORS = [0xFFF00000 + v for v in range(0x100, 0x1500, 0x100)]
RAM_SIZE = 8 * 1024 * 1024
# The boot code copies part of the CROM to RAM 0 and jumps to 0x100 (per game:
# tools/games.py): there is no copy table as in Lost World
RAM_ENTRY = 0x00000100
RAM_VECTORS = list(range(0x100, 0x1500, 0x100))


class Memory:
    """Fixed CROM at 0xFF800000 + RAM image rebuilt the same way the boot code does."""

    def __init__(self, rom, game="dayto2pe"):
        self.rom = rom
        self.game = game
        self.ram = bytearray(RAM_SIZE)
        self.copies = []
        for src, dst, n in GAMES[game]["boot_copies"]:
            off = src - CROM_BASE
            self.ram[dst:dst + n] = rom[off:off + n]
            self.copies.append((src, dst, n))
        if "runtime_code" in GAMES[game]:
            GAMES[game]["runtime_code"](self.ram)

    def valid(self, a):
        return a < RAM_SIZE or CROM_BASE <= a < CROM_BASE + len(self.rom)

    def r32(self, a):
        if a < RAM_SIZE:
            return struct.unpack_from(">I", self.ram, a)[0]
        return struct.unpack_from(">I", self.rom, a - CROM_BASE)[0]


def jump_table(mem, insns, a):
    """Recognizes the compiler's typical switch pattern:
        cmplwi crN, rI, MAX ; bgt crN, default ; ... lis/addi rT, TABLE ;
        lwzx ; add rX, r0, rT ; mtctr rX ; bctr
    The table holds offsets relative to its own address."""
    base = limit = None
    for k in range(1, 64):
        ins = insns.get(a - 4 * k)
        if ins is None:
            break
        w = ins.word
        op = w >> 26
        if base is None and op == 14 and k > 1:
            prev = insns.get(a - 4 * (k + 1))
            if prev is not None and prev.word >> 26 == 15:
                base = ((prev.word & 0xFFFF) << 16) + sx(w & 0xFFFF, 16)
                base &= 0xFFFFFFFF
        if op == 10 and limit is None:
            limit = (w & 0xFFFF) + 1
            break
    if base is None or limit is None or limit > 1024:
        return []
    targets = []
    for i in range(limit):
        t = (base + sx(mem.r32(base + 4 * i), 32)) & 0xFFFFFFFF
        if mem.valid(t) and t % 4 == 0:
            targets.append(t)
    return targets


def discover(mem):
    """Discovers functions and reachable code. Returns a dict with:
    insns {addr: Insn}, entries (set), callers, heuristic, outside,
    indirect [bctr addr], jumptables {bctr addr: [targets]}."""
    word = mem.r32
    insns = {}
    func_entries = set([RESET, RAM_ENTRY]) | set(VECTORS) | set(RAM_VECTORS)
    # Functions called through pointers: Sega's compiler generates the prologue
    # "stwu r1,-N(r1)" (sometimes preceded by "mflr r0"). We take them as
    # candidates within the code copied to RAM.
    heuristic = set()
    for src, dst, n in mem.copies:
        for a in range(dst & ~3, dst + n, 4):
            w = word(a)
            if (w >> 16) == 0x9421 and w & 0x8000:
                prev = word(a - 4) if a >= 4 else 0
                start = a - 4 if prev == 0x7C0802A6 else a
                heuristic.add(start)
    func_entries |= heuristic
    # Extra entries: those the runtime detected while running
    # (out/missing_<set>.txt) and those added by hand (tools/extra_entries_<set>.txt).
    for extra in (f"out/missing_{mem.game}.txt", os.path.join(os.path.dirname(__file__), GAMES[mem.game]["extra_entries"])):
        if os.path.exists(extra):
            for line in open(extra):
                line = line.split("#")[0].strip()
                if line:
                    func_entries.add(int(line, 16))
    func_entries |= set(GAMES[mem.game].get("more_entries", lambda: [])())
    callers = collections.defaultdict(set)
    work = list(func_entries)
    outside = collections.Counter()
    indirect = []
    jumptables = {}
    scanned = set()
    while True:
        _walk(mem, work, insns, func_entries, callers, outside, indirect, jumptables)
        # blr / bclr that jump to a constant kept in a register (saved_constant_lr)
        entries_sorted = sorted(func_entries)
        for a in sorted(insns):
            ins = insns[a]
            if a in jumptables or not is_bclr(ins):
                continue
            i = bisect.bisect_right(entries_sorted, a) - 1
            t = saved_constant_lr(mem, a, entries_sorted[i] if i >= 0 else None)
            if t is not None and mem.valid(t):
                jumptables[a] = [t]
                work.append(t)
        if work:
            continue
        # Function addresses built with "lis rX,hi ; addi/ori rY,rX,lo"
        # (function pointers stored in tables or variables)
        work = []
        for a in sorted(set(insns) - scanned):
            scanned.add(a)
            w = insns[a].word
            if w >> 26 != 15 or (w >> 16) & 31:
                continue
            rx, hi = (w >> 21) & 31, (w & 0xFFFF) << 16
            for k in range(1, 9):
                n = insns.get(a + 4 * k)
                if n is None:
                    break
                op = n.word >> 26
                if op in (14, 24) and (n.word >> 16) & 31 == rx:
                    lo = n.word & 0xFFFF
                    t = (hi + (sx(lo, 16) if op == 14 else lo)) & 0xFFFFFFFF
                    if t not in func_entries and looks_like_function(mem, t, built_at=a):
                        func_entries.add(t)
                        heuristic.add(t)
                        work.append(t)
                    break
                if (n.word >> 21) & 31 == rx and op not in (36, 37, 38, 44, 47):
                    break
        if not work:
            # Function pointers stored in data tables (state machines, task
            # lists): words of the RAM image, outside the code found so far,
            # whose value is a plausible start of unreached code. Small leaf
            # functions without a prologue are only found this way.
            code_end = max(a for a in insns if a < RAM_SIZE)
            for src, dst, n in mem.copies:
                for a in range(dst & ~3, dst + n, 4):
                    # (a word below code_end has primary opcode 0, never a
                    # real instruction, so data the walk ran into counts too)
                    t = word(a)
                    if (RAM_ENTRY <= t <= code_end and t not in insns and t not in func_entries
                            and looks_like_function(mem, t)):
                        func_entries.add(t)
                        heuristic.add(t)
                        work.append(t)
            if not work:
                break
            continue

    # A local call's target is part of its function, whatever else found it
    func_entries -= {insns[a].branch for a in GAMES[mem.game].get("local_calls", ()) if a in insns}
    return dict(insns=insns, entries=func_entries, callers=callers, heuristic=heuristic,
                outside=outside, indirect=indirect, jumptables=jumptables)


def constant_lr(insns, a):
    """A blr that is a jump: "lis rX,hi ; addi/ori rX,rX,lo ; mtlr rX ; blr"
    (Daytona USA 2's start code goes on into the program this way). The
    target, or None."""
    k = a - 4
    ins = insns.get(k)
    if ins is None or ins.word & 0xFC1FFFFF != 0x7C0803A6:   # mtlr rX
        return None
    rx = (ins.word >> 21) & 31
    lo = insns.get(k - 4)
    hi = insns.get(k - 8)
    if lo is None or hi is None:
        return None
    if hi.word >> 26 != 15 or (hi.word >> 16) & 31 or (hi.word >> 21) & 31 != rx:   # lis rX
        return None
    op = lo.word >> 26
    if op not in (14, 24) or (lo.word >> 16) & 31 != rx or (lo.word >> 21) & 31 != rx:
        return None
    v = (hi.word & 0xFFFF) << 16
    v += sx(lo.word & 0xFFFF, 16) if op == 14 else lo.word & 0xFFFF
    return v & 0xFFFFFFFF


def is_bclr(ins):
    """blr and its conditional forms (bgelr...), without link."""
    w = ins.word
    return w >> 26 == 19 and (w >> 1) & 0x3FF == 16 and not w & 1


# Instructions that cannot write a GPR (traps, compares, branches, stores, floating point)
_NO_GPR_WRITE = {2, 3, 10, 11, 16, 18, 19, 36, 37, 38, 39, 44, 45, 47, 48, 49, 50, 51, 52, 53, 54, 55, 59, 63}
_X_NO_GPR_WRITE = {0, 4, 32, 54, 86, 144, 150, 151, 183, 210, 215, 242, 246, 247, 278, 306, 407, 438, 439, 467,
                   470, 566, 598, 662, 663, 695, 727, 759, 854, 918, 982, 983, 1014}


def _may_write(w, rx):
    """Conservative: True unless the instruction surely leaves rx alone."""
    op = w >> 26
    if op in _NO_GPR_WRITE:
        return False
    if op == 31 and (w >> 1) & 0x3FF in _X_NO_GPR_WRITE:
        return False
    if op == 46:   # lmw rD: rD to r31
        return (w >> 21) & 31 <= rx
    return (w >> 21) & 31 == rx or (w >> 16) & 31 == rx


def saved_constant_lr(mem, a, entry):
    """A blr / bclr after "mtlr rX" where rX holds a constant set in the
    function (entry to a): a jump to it. Daytona USA 2's fn_00026298 keeps an
    address inside its own loop in r31 and goes back to it with "mtlr r31 ;
    bgelr" from a tail it branches to. Within the function, rX must be written
    only by "lis rX,hi ; addi/ori rX,rX,lo" (always the same value) and by
    "lwz rX,n(r1)" (the epilogue's restore, on the way out). The target, or None."""
    for k in range(1, 6):   # the mtlr, just before
        w = mem.r32(a - 4 * k)
        if w & 0xFC1FFFFF == 0x7C0803A6:
            rx = (w >> 21) & 31
            break
        if w >> 26 == 18 or (w >> 26 == 19 and (w >> 1) & 0x3FF in (16, 528)):
            return None
    else:
        return None
    if rx in (0, 1, 2) or entry is None or not 0 < a - entry < 0x4000:
        return None
    value = None
    b = entry
    while b < a - 4 * k:
        w = mem.r32(b)
        op = w >> 26
        if op == 15 and (w >> 21) & 31 == rx and not (w >> 16) & 31:   # lis rX
            lo = mem.r32(b + 4)
            if lo >> 26 == 14 and (lo >> 21) & 31 == rx and (lo >> 16) & 31 == rx:
                v = (((w & 0xFFFF) << 16) + sx(lo & 0xFFFF, 16)) & 0xFFFFFFFF
            elif lo >> 26 == 24 and (lo >> 21) & 31 == rx and (lo >> 16) & 31 == rx:
                v = (((w & 0xFFFF) << 16) | (lo & 0xFFFF)) & 0xFFFFFFFF
            else:
                return None
            if value is not None and value != v:
                return None
            value = v
            b += 8
            continue
        if op == 32 and (w >> 21) & 31 == rx and (w >> 16) & 31 == 1:   # lwz rX,n(r1): a restore
            b += 4
            continue
        if _may_write(w, rx):
            return None
        b += 4
    if value is None or not entry <= value < a or value % 4:
        return None
    return value


def computed_lr(mem, a):
    """A blr that jumps into a table of code: "mulli rS,rN,M ; lis rB,hi ;
    addi rB,rB,lo ; add rL,rB,rS ; mtlr rL ; ... ; blr", LR = base + M * n
    (the PCI configuration accessors of the boot ROM and of Daytona USA 2's
    system calls jump to their 1, 2 or 4 byte access this way). The possible
    targets (n = 1 to 4), or []."""
    seq = [mem.r32(a - 4 * k) for k in range(1, 9)]   # the 8 words before the blr, nearest first
    for i, w in enumerate(seq):
        if w & 0xFC1FFFFF == 0x7C0803A6:   # mtlr rL
            rl = (w >> 21) & 31
            rest = seq[i + 1:]
            break
    else:
        return []
    if len(rest) < 4:
        return []
    add, lo, hi, mul = rest[0], rest[1], rest[2], rest[3]
    if add >> 26 != 31 or (add >> 1) & 0x3FF != 266 or (add >> 21) & 31 != rl:
        return []
    rb, rs = (add >> 16) & 31, (add >> 11) & 31
    if lo >> 26 != 14 or (lo >> 21) & 31 != rb or (lo >> 16) & 31 != rb:
        return []
    if hi >> 26 != 15 or (hi >> 21) & 31 != rb or (hi >> 16) & 31:
        return []
    if mul >> 26 != 7 or (mul >> 21) & 31 != rs:
        return []
    base = (((hi & 0xFFFF) << 16) + sx(lo & 0xFFFF, 16)) & 0xFFFFFFFF
    m = sx(mul & 0xFFFF, 16)
    if not 4 <= m <= 64 or m % 4:
        return []
    return [(base + m * n) & 0xFFFFFFFF for n in range(1, 5)]


def absolute_jump_table(mem, a):
    """A bctr through a table of absolute addresses: "lis rB,hi ; addi rB,rB,lo
    ; lwzx rT,rB,rI ; mtctr rT ; bctr", rI = index * 4. The index range from
    "cmpwi rN,MIN" and "cmpwi rN,MAX" before it (the index clamped, and
    maybe negative: Battle on the Edge's fn_000085B0 switches on a signed
    character, -0x61 to 0x20, through the table at 0xAA934), else from the
    table's start up to the first word that is not code near the bctr.
    The targets, or []."""
    seq = [mem.r32(a - 4 * k) for k in range(1, 5)]
    mtctr, lwzx, lo, hi = seq
    if mtctr & 0xFC1FFFFF != 0x7C0903A6:
        return []
    rt = (mtctr >> 21) & 31
    if lwzx >> 26 != 31 or (lwzx >> 1) & 0x3FF != 23 or (lwzx >> 21) & 31 != rt:
        return []
    ra, ri = (lwzx >> 16) & 31, (lwzx >> 11) & 31
    rb = (lo >> 21) & 31
    if rb == ri:
        ri = ra
    if lo >> 26 != 14 or rb not in (ra, (lwzx >> 11) & 31) or (lo >> 16) & 31 != rb:
        return []
    if hi >> 26 != 15 or (hi >> 21) & 31 != rb or (hi >> 16) & 31:
        return []
    base = (((hi & 0xFFFF) << 16) + sx(lo & 0xFFFF, 16)) & 0xFFFFFFFF
    near = lambda t: t % 4 == 0 and abs(t - a) <= 0x1000 and mem.valid(t)   # noqa: E731
    bounds = []
    for k in range(5, 20):   # cmpwi crN, rX, imm (rX the index before it is scaled)
        w = mem.r32(a - 4 * k)
        if w >> 26 == 11:
            bounds.append(sx(w & 0xFFFF, 16))
    if len(bounds) >= 2:
        first, last = min(bounds[:2]), max(bounds[:2])
        if last - first > 1024:
            return []
        targets = [mem.r32(base + 4 * n) for n in range(first, last + 1) if mem.valid(base + 4 * n)]
        return targets if targets and all(near(t) for t in targets) else []
    targets = []
    for n in range(256):
        if not mem.valid(base + 4 * n) or not near(mem.r32(base + 4 * n)):
            break
        targets.append(mem.r32(base + 4 * n))
    return targets


def table_lr(mem, a):
    """A blr that jumps through a table of absolute addresses: "rlwinm rI,rN,2
    ; lis rB,hi ; addi rB,rB,lo ; lwzx rL,rI,rB ; [twi] ; mtlr rL ; blr".
    Daytona USA 2 (Battle on the Edge)'s fn_00008AAC handles a string's control
    characters this way (the table at 0xAA9B8): taken as a return, it left
    without restoring r28-r31. The targets: the table's words up to the first
    that is not code within 0x400 bytes of the blr, or []."""
    seq = [mem.r32(a - 4 * k) for k in range(1, 7)]
    for i, w in enumerate(seq):
        if w & 0xFC1FFFFF == 0x7C0803A6:   # mtlr rL
            rl = (w >> 21) & 31
            rest = [x for x in seq[i + 1:] if x >> 26 != 3]   # (twi: a trap the program never takes)
            break
    else:
        return []
    if len(rest) < 3:
        return []
    lwzx, lo, hi = rest[0], rest[1], rest[2]
    if lwzx >> 26 != 31 or (lwzx >> 1) & 0x3FF != 23 or (lwzx >> 21) & 31 != rl:
        return []
    ra, rb = (lwzx >> 16) & 31, (lwzx >> 11) & 31
    rt = (lo >> 21) & 31
    if lo >> 26 != 14 or rt not in (ra, rb) or (lo >> 16) & 31 != rt:
        return []
    if hi >> 26 != 15 or (hi >> 21) & 31 != rt or (hi >> 16) & 31:
        return []
    base = (((hi & 0xFFFF) << 16) + sx(lo & 0xFFFF, 16)) & 0xFFFFFFFF
    targets = []
    for n in range(256):
        if not mem.valid(base + 4 * n):
            break
        t = mem.r32(base + 4 * n)
        if t % 4 or abs(t - a) > 0x400 or not mem.valid(t):
            break
        targets.append(t)
    return targets


def looks_like_function(mem, t, built_at=None):
    """Plausible function start: aligned, within the code copied to RAM,
    and right after a function end (blr, b, rfi or padding).
    An address the code builds with lis/addi (built_at: where) is also taken
    when it starts with a prologue (addi or stwu on r1, mflr r0), follows a
    stack pop (addi r1,r1,+N, the end of a function whose blr came earlier),
    or is built just before itself (a "go on from here" pointer, stored in
    an object as its next step): Daytona USA 2's objects keep such pointers."""
    if t % 4 or not any(dst <= t < dst + n for _, dst, n in mem.copies):
        return False
    w = mem.r32(t)
    if decode(w, t).mnem == ".word":
        return False
    prev = mem.r32(t - 4)
    if prev in (0x4E800020, 0x4C000064, 0) or prev >> 26 == 18 and not prev & 1:
        return True
    if built_at is None:
        return False
    if w >> 16 == 0x3821 and w & 0x8000 or w >> 16 == 0x9421 and w & 0x8000 or w == 0x7C0802A6:
        return True
    if prev >> 16 == 0x3821 and not prev & 0x8000:
        return True
    return 0 < t - built_at <= 0x20


def _walk(mem, work, insns, func_entries, callers, outside, indirect, jumptables):
    word = mem.r32
    local_calls = GAMES[mem.game].get("local_calls", set())
    while work:
        a = work.pop()
        while mem.valid(a) and a not in insns:
            ins = decode(word(a), a)
            insns[a] = ins
            if ins.mnem == ".word":
                break
            if ins.branch is not None:
                t = ins.branch
                if mem.valid(t):
                    if ins.call and a not in local_calls:
                        func_entries.add(t)
                        callers[t].add(a)
                    work.append(t)
                else:
                    outside[t] += 1
            if ins.indirect and not ins.call and not ins.cond and ins.mnem.startswith("bctr"):
                indirect.append(a)
                tg = jump_table(mem, insns, a) or absolute_jump_table(mem, a)
                jumptables[a] = tg
                work.extend(tg)
            if ins.mnem == "blr" and a not in jumptables:
                t = constant_lr(insns, a)
                if t is not None and mem.valid(t):
                    jumptables[a] = [t]   # recomp.py: switch on LR, a plain return otherwise
                    func_entries.add(t)
                    callers[t].add(a)
                    work.append(t)
                else:
                    tg = [t for t in computed_lr(mem, a) or table_lr(mem, a) if mem.valid(t)]
                    if tg:
                        jumptables[a] = tg   # jumps inside the function
                        work.extend(tg)
            if ins.ends_block:
                break
            a += 4


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "data/dayto2pe/crom.bin"
    rom = open(path, "rb").read()
    mem = Memory(rom, game_of(path))
    print(GAMES[mem.game]["title"])
    word = mem.r32
    for src, dst, n in mem.copies:
        print(f"copy {src:08X} -> RAM {dst:08X} ({n} bytes)")
    with open(os.path.join(os.path.dirname(os.path.abspath(path)), "ram_boot.bin"), "wb") as fo:
        fo.write(mem.ram)

    d = discover(mem)
    insns, func_entries, callers = d["insns"], d["entries"], d["callers"]
    heuristic, outside, indirect = d["heuristic"], d["outside"], d["indirect"]

    # Functions: range from each entry up to the next entry
    entries = sorted(func_entries)
    os.makedirs("out", exist_ok=True)
    mnem = collections.Counter(i.mnem.rstrip(".") for i in insns.values())
    bad = [i for i in insns.values() if i.mnem == ".word"]
    mmio = collections.Counter()
    for i in insns.values():
        if i.mnem == "lis":
            hi = int(i.ops[1], 16)
            if hi >= 0x8000:
                mmio[hi << 16] += 1

    with open("out/listing.asm", "w") as fo:
        prev = None
        for a in sorted(insns):
            if prev is not None and a != prev + 4:
                fo.write("\n")
            if a in func_entries:
                fo.write(f"\nfn_{a:08X}:   ; called from {len(callers[a])} sites\n")
            fo.write(f"  {a:08X}: {insns[a].word:08X}  {insns[a].text()}\n")
            prev = a
    with open("out/functions.txt", "w") as fo:
        for e in entries:
            n = 0
            a = e
            while a in insns and (a == e or a not in func_entries):
                n += 1
                a += 4
            fo.write(f"fn_{e:08X}  {n:6} insns  callers={len(callers[e])}\n")
    with open("out/report.txt", "w", encoding="utf-8") as fo:
        fo.write(f"Reachable instructions: {len(insns)} ({len(insns) * 4 // 1024} KB of code)\n")
        fo.write(f"Functions: {len(entries)} ({len(heuristic)} of them found by their prologue)\n")
        fo.write(f"Indirect bctr branches (jump tables): {len(indirect)}\n")
        fo.write(f"Unrecognized opcodes in reachable code: {len(bad)}\n")
        for i in bad[:20]:
            fo.write(f"   {i.addr:08X}: {i.word:08X}\n")
        fo.write("\nBranches outside the CROM (code copied to RAM or other):\n")
        for t, c in outside.most_common(20):
            fo.write(f"   {t:08X} x{c}\n")
        fo.write("\nHigh memory bases loaded with lis (hardware registers):\n")
        for t, c in sorted(mmio.items()):
            fo.write(f"   {t:08X} x{c}\n")
        fo.write("\nMost used mnemonics:\n")
        for m, c in mnem.most_common(60):
            fo.write(f"   {m:10} {c}\n")
    print(open("out/report.txt", encoding="utf-8").read()[:2500])


if __name__ == "__main__":
    main()
