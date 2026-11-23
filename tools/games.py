"""What the tools need to know per ROM set (romtool.py writes the set's name to
data/game.txt next to crom.bin)."""
import os
import struct

# boot_copies: what the boot code copies from the CROM to RAM before it jumps
# to 0x100 (the static analysis starts from that RAM image).
# extra_entries: function entries the walk cannot find by itself.
# local_calls: "bl" instructions that are jumps within their own function
# (to a piece of it used as a subroutine, which may leave by another way
# than back to the bl): translated as LR = the next address and a goto, and
# the function's plain blr as a switch on LR over those return points.
# runtime_code: a function(ram) that writes into the RAM image the code the
# program itself builds at run time (decrypted), so it is translated too.
# insn_hooks: C++ emitted right after the instruction at that address (it must
# not be a branch): small changes to what the game does, each explained here.

# The opponents' culling (both sets, docs/DAYTONA2_TECH.md, "The cars at the
# window's sides"): for each car the game puts its position in view space and
# leaves it out (detail level 0) when |x| > -z * tan(fov / 2) + a margin, and
# the same for y; f19 holds tan(fov / 2) for both tests (after the detail
# distances were already scaled by it). Times the window's width over 4:3,
# the cars in a wide window's sides are kept
_CULL_WIDE = "c.f[19].d = rs(c.f[19].d * rt_cull_wide());"
# The dome in Power Edition (src/runtime/dome.h, docs/DOME_PLAN.md): at the
# start of the course's load, fn_0001ACC4, before it reads the course number
# (0x105FC4) and course 1's descriptor, the runtime turns the dome's page
# overlay on or off and points the descriptor at Battle on the Edge's course
# directory or back at Power Edition's (the scenery's stream, in the banked
# CROM, is remapped by the runtime: dome.cpp, banked())
_DOME = "rt_dome_course_load();"
# ... and the polygon budget after that loop: while the cars' total cost (by
# detail level) is over it, the farthest car drawn loses a level. The extra
# cars kept in the sides would take detail from the others: the budget
# (r20, from a table by 0x105FC4) grows in the same proportion
_BUDGET_WIDE = "c.r[20] = uint32_t(double(c.r[20]) * rt_cull_wide());"

GAMES = {
    # Sega's generic Step 2.x boot ROM: 0xFFF00100 probes for the MPC106
    # (0xFEC00000) or the MPC105, sets it up from a table, clears RAM
    # (0xFFF0365C) and copies 0x40000 words from 0xFFE00000 to RAM 0
    # (0xFFF03638), then jumps to 0x100
    "dayto2pe": dict(
        title="Daytona USA 2 Power Edition",
        boot_copies=[(0xFFE00000, 0x00000000, 0x100000)],
        extra_entries="extra_entries_dayto2pe.txt",
        runtime_code=lambda ram: (protection(ram, "dayto2pe"), dome_transplant(ram)),
        more_entries=lambda: dome_transplant_entries(),
        entry_hooks=lambda: dome_redirects(),
        insn_hooks={0x427D0: _CULL_WIDE,    # (fmr f19, f1: in the car loop at 0x42740)
                    0x42A54: _BUDGET_WIDE,     # (li r20, 5000: the budget in the attract's race)
                    0x42A70: _BUDGET_WIDE,     # (lwzx r20: the budget from the table; also after the li)
                    0x1ACC4: _DOME}),          # (addi r1: the first instruction of the course's load)          # (addi r1: the first instruction of the course's load)
    # The original (Battle on the Edge): the same boot ROM
    "daytona2": dict(
        title="Daytona USA 2 (Battle on the Edge)",
        boot_copies=[(0xFFE00000, 0x00000000, 0x100000)],
        extra_entries="extra_entries_daytona2.txt",
        runtime_code=lambda ram: protection(ram, "daytona2"),
        # fn_0000851C (text into a 2D layer) calls 0x85B0 for each character:
        # a switch on it through the table at 0xAA934 whose cases go on in the
        # loop (b 0x8570 / 0x8588), return to the bl (0x8720) or, at the end of
        # the string, pop the loop's frame and return from fn_0000851C (0x85E8)
        local_calls={0x857C, 0x8594},
        insn_hooks={0x41E9C: _CULL_WIDE, 0x42014: _BUDGET_WIDE}),   # (Power Edition's 0x427D0, 0x42A70)
}

# The security board (315-5881) of each set: its key (MAME), and where the
# program keeps the protection code it builds at power on (protection())
PROTECTION = {
    #           key         code count  code at   block count  copied to
    "dayto2pe": (0x29222CC4, 0xD98D8, 0x55D000, 0xD9AB0, 0x55D800),
    "daytona2": (0x29250E16, 0xCC08C, 0x63D000, 0xCC264, 0x63D800),
}


def protection(ram, game):
    """At power on (Power Edition: fn_0007BA18; Battle on the Edge:
    fn_0008460C) the program builds its protection code: N bytes (N at
    `count`, the bytes after it), each XORed with 0x98, at `code`; that code
    hands the block after `block` (its size there, the size of the result
    the word before) to the 315-5881 with sequence key 0x6671 and puts what
    comes back at `copied`. The main loop calls that every frame: it has the
    chip decrypt a block again and compares it with the expected text, and
    stops the game when they differ."""
    import crypt5881
    key, count, code, block, copied = PROTECTION[game]
    r32 = lambda a: struct.unpack_from(">I", ram, a)[0]   # noqa: E731
    n = r32(count)
    ram[code:code + n] = bytes(b ^ 0x98 for b in ram[count + 4:count + 4 + n])
    src, n_in, n_out = block + 4, r32(block), r32(block - 4)
    data = ram[src:src + n_in]
    # The chip's RAM takes the block as little-endian halfwords, and what it
    # gives back is stored the same way
    words = [data[i] | data[i + 1] << 8 for i in range(0, len(data) - 1, 2)]
    out = crypt5881.decrypt_stream(key, 0x6671, words, (n_out + 1) // 2)
    plain = b"".join(struct.pack("<H", v) for v in out)[:n_out]
    ram[copied:copied + n_out] = plain


# The dome's object code (tools/transplant.py; docs/DOME_PLAN.md): Battle on
# the Edge's course-object functions moved into Power Edition's free RAM,
# made from the user's ROMs (data/dayto2pe/dome_transplant.bin, not in git).
# Its bytes go into the RAM image before the analysis, and its functions are
# entry points (only reached through the objects' step pointers)
DOME_TRANSPLANT = "data/dayto2pe/dome_transplant.bin"


def _dome_file():
    if not os.path.exists(DOME_TRANSPLANT):
        return None
    d = open(DOME_TRANSPLANT, "rb").read()
    if d[:4] != b"DOMT":
        return None
    _, at, n = struct.unpack_from(">III", d, 4)
    data = d[16:16 + n]
    k = 16 + n
    count = struct.unpack_from(">I", d, k)[0]
    entries = list(struct.unpack_from(f">{count}I", d, k + 4))
    k += 4 + 4 * count + 4   # (then the object list's address)
    redirects = {}
    if len(d) >= k + 4:
        nr = struct.unpack_from(">I", d, k)[0]
        for i in range(nr):
            pe, new = struct.unpack_from(">II", d, k + 4 + 8 * i)
            redirects[pe] = new
    return at, data, entries, redirects


def dome_transplant(ram):
    f = _dome_file()
    if f:
        at, data, _, _ = f
        ram[at:at + len(data)] = data


def dome_transplant_entries():
    f = _dome_file()
    return f[2] if f else []


def dome_redirects():
    """PE functions that, while the dome is on, run BOTE's moved function in
    their place (tools/transplant.py REDIRECTS): C++ at their entry."""
    f = _dome_file()
    if not f:
        return {}
    return {pe: f"if (rt_dome_on()) {{ fn_{new:08X}(c); return; }}   // the dome: BOTE's" for pe, new in f[3].items()}


def game_of(crom_path):
    """The set name romtool.py wrote next to crom_path."""
    p = os.path.join(os.path.dirname(os.path.abspath(crom_path)), "game.txt")
    if os.path.exists(p):
        name = open(p).read().strip()
        if name in GAMES:
            return name
    return "dayto2pe"
