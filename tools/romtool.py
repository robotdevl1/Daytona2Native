"""Extracts the memory regions of a Model 3 Step 2.x ROM set from the original
zip, without modifying it. Writes flat binaries to data/ and the set's name to
data/game.txt. The set is recognised by its chips' CRCs:
  srally2   Sega Rally 2 (Step 2.0)
  dayto2pe  Daytona USA 2 Power Edition (Step 2.1)

Usage: python tools/romtool.py <path to the zip> [output folder]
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
SRALLY2 = {
    "crom": dict(stride=8, chunk=2, swap=True, files=[
        ("epr-20635.20", 0x7937473F, 0x0000000),
        ("epr-20634.19", 0x45A09245, 0x0000002),
        ("epr-20633.18", 0xF5A24F24, 0x0000004),
        ("epr-20632.17", 0x6829A801, 0x0000006)]),
    "banked_crom": dict(stride=8, chunk=2, swap=True, files=[
        ("mpr-20605.4", 0x00513401, 0x0000000),
        ("mpr-20604.3", 0x99C5F396, 0x0000002),
        ("mpr-20603.2", 0xAD0D8EB8, 0x0000004),
        ("mpr-20602.1", 0x60CFA72A, 0x0000006),
        ("mpr-20609.8", 0xC03CC0E5, 0x1000000),
        ("mpr-20608.7", 0x0C9B0571, 0x1000002),
        ("mpr-20607.6", 0x6DA85AA3, 0x1000004),
        ("mpr-20606.5", 0x072498FD, 0x1000006),
        ("mpr-20613.12", 0x2938C0D9, 0x2000000),
        ("mpr-20612.11", 0x721A44B6, 0x2000002),
        ("mpr-20611.10", 0x5D9F8BA2, 0x2000004),
        ("mpr-20610.9", 0xB6E0FF4E, 0x2000006)]),
    "vrom": dict(stride=32, chunk=2, swap=False, files=[
        ("mpr-20616.26", 0xE11DCF8B, 0x0000000),
        ("mpr-20617.27", 0x96ACEF3F, 0x0000002),
        ("mpr-20618.28", 0x6C281281, 0x0000004),
        ("mpr-20619.29", 0x0FA65819, 0x0000006),
        ("mpr-20620.30", 0xEE79585F, 0x0000008),
        ("mpr-20621.31", 0x3A99148F, 0x000000A),
        ("mpr-20622.32", 0x0618F056, 0x000000C),
        ("mpr-20623.33", 0xCCF31B85, 0x000000E),
        ("mpr-20624.34", 0x90F30936, 0x0000010),
        ("mpr-20625.35", 0x04F804FA, 0x0000012),
        ("mpr-20626.36", 0x2D6C97D6, 0x0000014),
        ("mpr-20627.37", 0xA14EE871, 0x0000016),
        ("mpr-20628.38", 0xBBA829A3, 0x0000018),
        ("mpr-20629.39", 0xEAD2EB31, 0x000001A),
        ("mpr-20630.40", 0xCC5881B8, 0x000001C),
        ("mpr-20631.41", 0x5CB69FFD, 0x000001E)]),
    "sound_program": dict(stride=1, chunk=1, swap=True, files=[
        ("epr-20636.21", 0x7139EBF8, 0x0000000)]),
    "sound_samples": dict(stride=1, chunk=1, swap=True, files=[
        ("mpr-20614.22", 0xA3930E4A, 0x0000000),
        ("mpr-20615.24", 0x62E8A94A, 0x0400000)]),
    "dsb_program": dict(stride=1, chunk=1, swap=True, files=[
        ("epr-20641.2", 0xC9B82035, 0x0000000)]),
    "dsb_mpeg": dict(stride=1, chunk=1, swap=False, files=[
        ("mpr-20637.57", 0xD66E8A02, 0x0000000),
        ("mpr-20638.58", 0xD1513382, 0x0400000),
        ("mpr-20639.59", 0xF6603B7B, 0x0800000),
        ("mpr-20640.60", 0x9EEA07B7, 0x0C00000)]),
    "drive_program": dict(stride=1, chunk=1, swap=False, files=[
        ("epr-20512.bin", 0xCF64350D, 0x0000000)]),
}


# Daytona USA 2 Power Edition: same boards, 64 MB of banked CROM and 16 MB of
# SCSP samples (bank switched by the sound program: .22/.24 are the first
# 8 MB, as in Sega Rally 2, .23/.25 the second).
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

GAMES = {
    "srally2": ("Sega Rally 2", SRALLY2),
    "dayto2pe": ("Daytona USA 2 Power Edition", DAYTO2PE),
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
    out = bytearray(size)
    for off, data in parts:
        base, lane = off - off % stride, off % stride
        if stride == chunk:
            out[base:base + len(data)] = data
            continue
        for i in range(0, len(data), chunk):
            p = base + (i // chunk) * stride + lane
            out[p:p + chunk] = data[i:i + chunk]
    return bytes(out)


# Chip -> what it is, for the error when a set lacks it
NOTES = {
    "epr-20512.bin": "program of the force feedback board of the steering wheel",
    "epr-20985.bin": "program of the force feedback board of the steering wheel",
}


def detect(by_crc):
    """The set whose CROM chips are in the zip (srally2 when none is: its
    error message lists what is missing)."""
    for key, (_, regions) in GAMES.items():
        if all(crc in by_crc for _, crc, _ in regions["crom"]["files"]):
            return key
    return "srally2"


def check_set(zf, by_crc, game):
    """Every chip of every region, before anything is written: a set with a
    chip missing must not leave a half data folder that build.bat then takes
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
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    outdir = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(__file__), "..", "data")
    with zipfile.ZipFile(sys.argv[1]) as zf:
        by_crc = load_by_crc(zf)
        game = detect(by_crc)
        check_set(zf, by_crc, game)
        regions = GAMES[game][1]
        print(f"{GAMES[game][0]} ({game})")
        os.makedirs(outdir, exist_ok=True)
        with open(os.path.join(outdir, "game.txt"), "w") as f:
            f.write(game + "\n")
        # crom.bin last: build.bat takes data\crom.bin as "already extracted"
        for region in sorted(regions, key=lambda r: r == "crom"):
            spec = regions[region]
            data = build_region(zf, by_crc, spec)
            with open(os.path.join(outdir, region + ".bin"), "wb") as f:
                f.write(data)
            print(f"{region:14} {len(data):>10} bytes")


if __name__ == "__main__":
    main()
