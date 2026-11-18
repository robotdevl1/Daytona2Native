"""What the tools need to know per ROM set (romtool.py writes the set's name to
data/game.txt next to crom.bin; srally2 when it is missing)."""
import os
import struct

# boot_copies: what the boot code copies from the CROM to RAM before it jumps
# to 0x100 (the static analysis starts from that RAM image).
# extra_entries: function entries the walk cannot find by itself.
# runtime_code: a function(ram) that writes into the RAM image the code the
# program itself builds at run time (decrypted), so it is translated too.
GAMES = {
    # 0xFFF00000: bl 0xFFF01618 (PCI setup), bl 0xFFF018D0 (copy), ba 0x100
    "srally2": dict(
        title="Sega Rally 2",
        boot_copies=[(0xFF800000, 0x00000000, 0x200000)],
        extra_entries="extra_entries.txt"),
    # Sega's generic Step 2.x boot ROM: 0xFFF00100 probes for the MPC106
    # (0xFEC00000) or the MPC105, sets it up from a table, clears RAM
    # (0xFFF0365C) and copies 0x40000 words from 0xFFE00000 to RAM 0
    # (0xFFF03638), then jumps to 0x100
    "dayto2pe": dict(
        title="Daytona USA 2 Power Edition",
        boot_copies=[(0xFFE00000, 0x00000000, 0x100000)],
        extra_entries="extra_entries_dayto2pe.txt",
        runtime_code=lambda ram: dayto2pe_protection(ram)),
}

# Daytona USA 2 Power Edition's security board (315-5881, 317-5045-COM)
DAYTO2PE_KEY = 0x29222CC4


def dayto2pe_protection(ram):
    """fn_0007BA18 (power on) builds its protection code: 0x1D0 bytes at
    0xD98DC (count at 0xD98D8), each XORed with 0x98, at 0x55D000; that code
    hands the block at 0xD9AB4 (0x21C bytes, count at 0xD9AB0) to the 315-5881
    with sequence key 0x6671 and puts what comes back (0x218 bytes, count at
    0xD9AAC) at 0x55D800. The main loop (0x0009A39C) calls 0x55D800 every
    frame: it has the chip decrypt a block again and compares it with the
    expected text, and stops the game when they differ."""
    import crypt5881
    r32 = lambda a: struct.unpack_from(">I", ram, a)[0]   # noqa: E731
    n = r32(0xD98D8)
    ram[0x55D000:0x55D000 + n] = bytes(b ^ 0x98 for b in ram[0xD98DC:0xD98DC + n])
    src, n_in, n_out = 0xD9AB4, r32(0xD9AB0), r32(0xD9AAC)
    block = ram[src:src + n_in]
    # The chip's RAM takes the block as little-endian halfwords, and what it
    # gives back is stored the same way
    words = [block[i] | block[i + 1] << 8 for i in range(0, len(block) - 1, 2)]
    out = crypt5881.decrypt_stream(DAYTO2PE_KEY, 0x6671, words, (n_out + 1) // 2)
    plain = b"".join(struct.pack("<H", v) for v in out)[:n_out]
    ram[0x55D800:0x55D800 + n_out] = plain


def game_of(crom_path):
    """The set name romtool.py wrote next to crom_path."""
    p = os.path.join(os.path.dirname(os.path.abspath(crom_path)), "game.txt")
    if os.path.exists(p):
        name = open(p).read().strip()
        if name in GAMES:
            return name
    return "srally2"
