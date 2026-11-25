"""Builds res/app.ico, the program's icon: a waving checkered flag on a dark
blue rounded square with a yellow rim (the menu's colours). Our own drawing,
no font or picture from anywhere. Each size is drawn on its own, 4x4
supersampled, as a PNG inside the .ico (Windows Vista and later).

Usage: python3 tools/make_icon.py   (Python's standard library only)
"""
import math
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DST = os.path.join(ROOT, "res", "app.ico")
SIZES = (16, 24, 32, 48, 64, 128, 256)
NAVY = (14, 30, 74)
YELLOW = (240, 190, 24)
WHITE = (246, 246, 246)
BLACK = (16, 16, 20)


def inside_rounded(x, y, x0, y0, x1, y1, r):
    """(x, y) inside the rounded rectangle"""
    cx = min(max(x, x0 + r), x1 - r)
    cy = min(max(y, y0 + r), y1 - r)
    return (x - cx) ** 2 + (y - cy) ** 2 <= r * r


def colour_at(u, v, size):
    """The icon's colour at (u, v) in 0..1, or None outside it"""
    r = 0.2
    if not inside_rounded(u, v, 0, 0, 1, 1, r):
        return None
    rim = 0.07 if size >= 24 else 0.09
    if not inside_rounded(u, v, rim, rim, 1 - rim, 1 - rim, r - rim):
        return YELLOW
    # The flag: a 5 x 4 check, waving (each column lifted by a sine), with a pole
    fx0, fx1, fy0, fy1 = 0.24, 0.80, 0.24, 0.66
    if 0.18 <= u < 0.22 and 0.20 <= v < 0.82:
        return WHITE   # the pole
    if fx0 <= u < fx1:
        t = (u - fx0) / (fx1 - fx0)
        lift = 0.05 * math.sin(t * math.pi * 1.6)
        top, bottom = fy0 - lift, fy1 - lift
        if top <= v < bottom:
            cols = 5 if size >= 32 else 3
            rows = 4 if size >= 32 else 3
            ci = int(t * cols)
            ri = int((v - top) / (bottom - top) * rows)
            return WHITE if (ci + ri) % 2 == 0 else BLACK
    return NAVY


def draw(size, ss=4):
    px = bytearray(size * size * 4)
    for y in range(size):
        for x in range(size):
            acc = [0, 0, 0, 0]
            for j in range(ss):
                for i in range(ss):
                    c = colour_at((x + (i + 0.5) / ss) / size, (y + (j + 0.5) / ss) / size, size)
                    if c is not None:
                        acc[0] += c[0]
                        acc[1] += c[1]
                        acc[2] += c[2]
                        acc[3] += 1
            n = acc[3]
            o = (y * size + x) * 4
            if n:
                px[o:o + 4] = bytes((acc[0] // n, acc[1] // n, acc[2] // n, 255 * n // (ss * ss)))
    return px


def png(size, rgba):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    raw = b"".join(b"\0" + bytes(rgba[y * size * 4:(y + 1) * size * 4]) for y in range(size))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def main():
    images = [png(s, draw(s)) for s in SIZES]
    out = struct.pack("<HHH", 0, 1, len(images))
    offset = 6 + 16 * len(images)
    for s, data in zip(SIZES, images):
        out += struct.pack("<BBBBHHII", s % 256, s % 256, 0, 0, 1, 32, len(data), offset)
        offset += len(data)
    out += b"".join(images)
    with open(DST, "wb") as f:
        f.write(out)
    print(DST)


if __name__ == "__main__":
    main()
