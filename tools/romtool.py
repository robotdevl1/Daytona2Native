"""Extracts the memory regions of a Daytona USA 2 ROM set (Model 3 Step 2.1) from the original
zip, without modifying it. Writes flat binaries to data/<set>/ and the set's
name to data/<set>/game.txt. The set is recognised by its chips' CRCs:
  dayto2pe  Daytona USA 2 Power Edition (Step 2.1)
  daytona2  Daytona USA 2, Battle on the Edge (Step 2.1)

Usage: python tools/romtool.py <path to the zip> [output folder]
       python tools/romtool.py --which <path to the zip>   prints the set's name
"""
import os
import sys
import zipfile
import zlib

# (file name, crc32, offset) per region. Layout taken from the
# hardware interleaving format: stride/chunk/byte_swap. Checked against the
# boot code: the reset vector at 0xFFF00100 decodes and copies CROM[0:2 MB] to
# RAM. dsb_* is the Digital Sound Board 2 (68000 + MPEG music and voices);
# drive_program the Z80 of the force feedback board.
# Daytona USA 2 Power Edition: 64 MB of banked CROM and 16 MB of SCSP
# samples (bank switched by the sound program: .22/.24 are the first 8 MB,
# .23/.25 the second).
DAYTO2PE = {
    "crom": dict(stride=8, chunk=2, swap=True, files=[
        ("epr-21181.20", 0xBF0007ED, 0x0000000),
        ("epr-21180.19", 0x6E7B98ED, 0x0000002),
        ("epr-21179.18", 0xD5FFB4D6, 0x0000004),
        ("epr-21178.17", 0x230BF8AC, 0x0000006)]),
    "banked_crom": dict(stride=8, chunk=2, swap=True, files=[
        ("mpr-21185.4", 0xB6D5D2A1, 0x0000000),
        ("mpr-21184.3", 0x25616403, 0x0000002),
        ("mpr-21183.2", 0xB4B44805, 0x0000004),
        ("mpr-21182.1", 0xBA8E667F, 0x0000006),
        ("mpr-21189.8", 0xCB439C45, 0x1000000),
        ("mpr-21188.7", 0x753FC2A5, 0x1000002),
        ("mpr-21187.6", 0x3BD14EE6, 0x1000004),
        ("mpr-21186.5", 0xA6128662, 0x1000006),
        ("mpr-21193.12", 0x4638FEF4, 0x2000000),
        ("mpr-21192.11", 0x60CBB1FA, 0x2000002),
        ("mpr-21191.10", 0xA2BDCFE0, 0x2000004),
        ("mpr-21190.9", 0x984D56EB, 0x2000006),
        ("mpr-21197.16", 0x04015247, 0x3000000),
        ("mpr-21196.15", 0x0AB46DB5, 0x3000002),
        ("mpr-21195.14", 0x7F39761C, 0x3000004),
        ("mpr-21194.13", 0x12C7A414, 0x3000006)]),
    "vrom": dict(stride=32, chunk=2, swap=False, files=[
        ("mpr-21198.26", 0x42EC9ED4, 0x0000000),
        ("mpr-21199.27", 0xFA28088C, 0x0000002),
        ("mpr-21200.28", 0xFBB5AA1D, 0x0000004),
        ("mpr-21201.29", 0xE6B13469, 0x0000006),
        ("mpr-21202.30", 0xE6B4C2BE, 0x0000008),
        ("mpr-21203.31", 0x32D08D33, 0x000000A),
        ("mpr-21204.32", 0xEF18FE0A, 0x000000C),
        ("mpr-21205.33", 0x4687BEA6, 0x000000E),
        ("mpr-21206.34", 0xEC2D6884, 0x0000010),
        ("mpr-21207.35", 0xEEAA510B, 0x0000012),
        ("mpr-21208.36", 0xB222FEF0, 0x0000014),
        ("mpr-21209.37", 0x170A28CE, 0x0000016),
        ("mpr-21210.38", 0x460CEFE0, 0x0000018),
        ("mpr-21211.39", 0xC84759CE, 0x000001A),
        ("mpr-21212.40", 0x6F8A75E0, 0x000001C),
        ("mpr-21213.41", 0xDE75BEC6, 0x000001E)]),
    "sound_program": dict(stride=1, chunk=1, swap=True, files=[
        ("epr-21325.21", 0x004AD6AD, 0x0000000)]),
    "sound_samples": dict(stride=1, chunk=1, swap=True, files=[
        ("mpr-21285.22", 0x7CDCA6AC, 0x0000000),
        ("mpr-21287.24", 0x06B66F17, 0x0400000),
        ("mpr-21286.23", 0x749DFEF0, 0x0800000),
        ("mpr-21288.25", 0x14BEE38E, 0x0C00000)]),
    "dsb_program": dict(stride=1, chunk=1, swap=True, files=[
        ("epr-20886.ic2", 0x65B05F98, 0x0000000)]),
    "dsb_mpeg": dict(stride=1, chunk=1, swap=False, files=[
        ("mpr-20887.ic18", 0xA0757684, 0x0000000),
        ("mpr-20888.ic20", 0xB495FE65, 0x0400000),
        ("mpr-20889.ic22", 0x18EEC79E, 0x0800000),
        ("mpr-20890.ic24", 0xAAC96FA2, 0x0C00000)]),
    "drive_program": dict(stride=1, chunk=1, swap=False, files=[
        ("epr-20985.bin", 0xB139481D, 0x0000000)]),
}

# Daytona USA 2 (Battle on the Edge, Rev A): the same boards as Power
# Edition; its banked CROM is 8 chips of 64 Mbit and 8 of 32 Mbit (96 MB)
DAYTONA2 = {
    "crom": dict(stride=8, chunk=2, swap=True, files=[
        ("epr-20864a.20", 0x5250F3A8, 0x0000000),
        ("epr-20863a.19", 0x1DEB4686, 0x0000002),
        ("epr-20862a.18", 0xE1B2CA61, 0x0000004),
        ("epr-20861a.17", 0x89BA8E78, 0x0000006)]),
    # Four groups of four chips, each group in a 32 MB slot of the bank
    # space as the board decodes it (bank bits 3-2 the group, 1-0 the 8 MB
    # within): the 64 Mbit chips fill their slot, the 32 Mbit ones half of
    # it and are mirrored in the other half. So bank b is at b * 8 MB
    "banked_crom": dict(stride=8, chunk=2, swap=True, slot=0x2000000, files=[
        ("mpr-20848.4", 0x5B6C8B7D, 0x0000000),
        ("mpr-20847.3", 0xEDA966EE, 0x0000002),
        ("mpr-20846.2", 0xF44C5C7A, 0x0000004),
        ("mpr-20845.1", 0x6037712C, 0x0000006),
        ("mpr-20852.8", 0xD606AD38, 0x2000000),
        ("mpr-20851.7", 0x6E7A64B7, 0x2000002),
        ("mpr-20850.6", 0xCB73758A, 0x2000004),
        ("mpr-20849.5", 0x50DEE4AF, 0x2000006),
        ("mpr-20856.12", 0x0367A242, 0x4000000),
        ("mpr-20855.11", 0xF1FF0794, 0x4000002),
        ("mpr-20854.10", 0x68D94CDF, 0x4000004),
        ("mpr-20853.9", 0x3245EE68, 0x4000006),
        ("mpr-20860.16", 0xE5CE2939, 0x6000000),
        ("mpr-20859.15", 0xE14F5C46, 0x6000002),
        ("mpr-20858.14", 0x407FBAD5, 0x6000004),
        ("mpr-20857.13", 0x1EAB9C62, 0x6000006)]),
    "vrom": dict(stride=32, chunk=2, swap=False, files=[
        ("mpr-20870.26", 0x7C9E573D, 0x0000000),
        ("mpr-20871.27", 0x47A1B789, 0x0000002),
        ("mpr-20872.28", 0x2F55B423, 0x0000004),
        ("mpr-20873.29", 0xC9000E48, 0x0000006),
        ("mpr-20874.30", 0x26A9CCA2, 0x0000008),
        ("mpr-20875.31", 0xBFEFD21E, 0x000000A),
        ("mpr-20876.32", 0xFA701B87, 0x000000C),
        ("mpr-20877.33", 0x2CD072F1, 0x000000E),
        ("mpr-20878.34", 0xE6D5BC01, 0x0000010),
        ("mpr-20879.35", 0xF1D727EC, 0x0000012),
        ("mpr-20880.36", 0x8B370602, 0x0000014),
        ("mpr-20881.37", 0x397322E7, 0x0000016),
        ("mpr-20882.38", 0x9185BE51, 0x0000018),
        ("mpr-20883.39", 0xD1E39E83, 0x000001A),
        ("mpr-20884.40", 0x63C4639A, 0x000001C),
        ("mpr-20885.41", 0x61C292CA, 0x000001E)]),
    "sound_program": dict(stride=1, chunk=1, swap=True, files=[
        ("epr-20865.21", 0xB70C2699, 0x0000000)]),
    "sound_samples": dict(stride=1, chunk=1, swap=True, files=[
        ("mpr-20866.22", 0x91F40C1C, 0x0000000),
        ("mpr-20868.24", 0xFA0C7EC0, 0x0400000),
        ("mpr-20867.23", 0xA579C884, 0x0800000),
        ("mpr-20869.25", 0x1F338832, 0x0C00000)]),
    "dsb_program": DAYTO2PE["dsb_program"],
    "dsb_mpeg": DAYTO2PE["dsb_mpeg"],
    "drive_program": DAYTO2PE["drive_program"],
}

GAMES = {
    "dayto2pe": ("Daytona USA 2 Power Edition", DAYTO2PE),
    "daytona2": ("Daytona USA 2 (Battle on the Edge)", DAYTONA2),
}


def load_by_crc(zf):
    return {info.CRC: info for info in zf.infolist()}


def byteswap16(data):
    b = bytearray(data)
    b[0::2], b[1::2] = data[1::2], data[0::2]
    return bytes(b)


def build_region(zf, by_crc, spec):
    parts = []
    for name, crc, off in spec["files"]:
        info = by_crc.get(crc)
        if info is None:
            raise SystemExit(f"{name} (crc {crc:08x}) missing from the zip")
        data = zf.read(info)
        if zlib.crc32(data) != crc:
            raise SystemExit(f"Bad CRC in {info.filename}")
        if spec["swap"]:
            data = byteswap16(data)
        parts.append((off, data))
    stride, chunk = spec["stride"], spec["chunk"]
    size = max(off - off % stride + len(d) * stride // chunk for off, d in parts)
    slot = spec.get("slot")
    if slot:
        size = (size + slot - 1) // slot * slot
    out = bytearray(size)
    for off, data in parts:
        base, lane = off - off % stride, off % stride
        if stride == chunk:
            out[base:base + len(data)] = data
            continue
        for i in range(0, len(data), chunk):
            p = base + (i // chunk) * stride + lane
            out[p:p + chunk] = data[i:i + chunk]
    if slot:   # a slot its chips fill only partly: mirrored, as the board decodes it
        for base in range(0, size, slot):
            filled = max((off - off % stride + len(d) * stride // chunk) - base
                         for off, d in parts if base <= off < base + slot)
            for p in range(base + filled, base + slot, filled):
                out[p:p + filled] = out[base:base + filled]
    return bytes(out)


# Chip -> what it is, for the error when a set lacks it
NOTES = {
    "epr-20985.bin": "program of the force feedback board of the steering wheel",
}


def detect(by_crc):
    """The set whose CROM chips are in the zip (dayto2pe when none is: its
    error message lists what is missing)."""
    for key, (_, regions) in GAMES.items():
        if all(crc in by_crc for _, crc, _ in regions["crom"]["files"]):
            return key
    return "dayto2pe"


def check_set(zf, by_crc, game):
    """Every chip of every region, before anything is written: a set with a
    chip missing must not leave a half data folder that build.sh then takes
    as extracted."""
    title, regions = GAMES[game]
    missing = [name for spec in regions.values() for name, crc, _ in spec["files"] if crc not in by_crc]
    if not missing:
        return
    lines = [f"{zf.filename} is not a complete {title} ROM ({game}).",
             "Missing (looked up by CRC, so the file names in the zip do not matter):"]
    total = sum(len(spec["files"]) for spec in regions.values())
    if len(missing) > 8:
        lines[1] = f"{len(missing)} of its {total} chips are missing: this is another game or another version."
        missing = []
    for name in missing:
        note = NOTES.get(name)
        lines.append(f"  {name}" + (f"  ({note})" if note else ""))
    lines.append(f"Get a complete {game}.zip and run the build again.")
    raise SystemExit("\n".join(lines))


def main():
    if len(sys.argv) < 2 or (sys.argv[1] == "--which" and len(sys.argv) < 3):
        raise SystemExit(__doc__)
    if sys.argv[1] == "--which":   # (build.sh: which program a zip is for)
        with zipfile.ZipFile(sys.argv[2]) as zf:
            print(detect(load_by_crc(zf)))
        return
    with zipfile.ZipFile(sys.argv[1]) as zf:
        by_crc = load_by_crc(zf)
        game = detect(by_crc)
        check_set(zf, by_crc, game)
        outdir = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(__file__), "..", "data", game)
        regions = GAMES[game][1]
        print(f"{GAMES[game][0]} ({game})")
        os.makedirs(outdir, exist_ok=True)
        with open(os.path.join(outdir, "game.txt"), "w") as f:
            f.write(game + "\n")
        # crom.bin last: build.sh takes data/<set>/crom.bin as "already extracted"
        for region in sorted(regions, key=lambda r: r == "crom"):
            spec = regions[region]
            data = build_region(zf, by_crc, spec)
            with open(os.path.join(outdir, region + ".bin"), "wb") as f:
                f.write(data)
            print(f"{region:14} {len(data):>10} bytes")


if __name__ == "__main__":
    main()
