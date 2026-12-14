#!/usr/bin/env python3
"""Draws lithrez-studio.png (256x256) and lithrez-studio.ico (the same image,
for Windows): a crate in LithTech orange on dark slate. Pure Python, so it
needs nothing installed. Run it in this directory."""
import struct
import zlib

N = 256


def inside_round_rect(x, y, x0, y0, x1, y1, r):
    if x < x0 or x > x1 or y < y0 or y > y1:
        return False
    cx = min(max(x, x0 + r), x1 - r)
    cy = min(max(y, y0 + r), y1 - r)
    return (x - cx) ** 2 + (y - cy) ** 2 <= r * r


def pixel(x, y):
    if not inside_round_rect(x, y, 8, 8, 247, 247, 40):
        return (0, 0, 0, 0)
    t = y / N
    bg = (int(38 + 20 * t), int(44 + 18 * t), int(56 + 22 * t), 255)
    # the crate
    if 56 <= x <= 200 and 64 <= y <= 200:
        edge = x < 68 or x > 188 or y < 76 or y > 188
        diag = abs((x - 56) - (y - 64)) < 9 or abs((x - 56) - (200 - y)) < 9
        if edge or diag:
            return (250, 150, 40, 255)
        return (196, 104, 30, 255)
    # lid
    if 48 <= x <= 208 and 44 <= y <= 64:
        return (255, 176, 70, 255)
    return bg


rows = b"".join(b"\0" + b"".join(struct.pack("4B", *pixel(x, y)) for x in range(N)) for y in range(N))


def chunk(t, d):
    return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)


png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", N, N, 8, 6, 0, 0, 0)) + \
    chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b"")
open("lithrez-studio.png", "wb").write(png)

# The Windows icon (the exe's icon resource: Explorer and the taskbar show
# it, and so do the file types that Settings registers). Windows picks the
# size it needs, so the small sizes are drawn too, each pixel the mean of
# 8x8 samples of the 256x256 drawing. Each image is stored as PNG, which ICO
# allows since Windows Vista; width and height 0 mean 256.
def png_of(n):
    if n == N:
        return png
    k = 8
    out = []
    for y in range(n):
        row = [b"\0"]
        for x in range(n):
            acc = [0, 0, 0, 0]
            for sy in range(k):
                for sx in range(k):
                    px = pixel(int((x + (sx + 0.5) / k) * N / n), int((y + (sy + 0.5) / k) * N / n))
                    a = px[3]
                    for c in range(3):
                        acc[c] += px[c] * a
                    acc[3] += a
            a = acc[3]
            col = [round(acc[c] / a) if a else 0 for c in range(3)] + [round(a / (k * k))]
            row.append(struct.pack("4B", *col))
        out.append(b"".join(row))
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", n, n, 8, 6, 0, 0, 0)) + \
        chunk(b"IDAT", zlib.compress(b"".join(out), 9)) + chunk(b"IEND", b"")


sizes = [16, 24, 32, 48, 64, 256]
images = [png_of(n) for n in sizes]
offset = 6 + 16 * len(sizes)
ico = struct.pack("<HHH", 0, 1, len(sizes))
for n, data in zip(sizes, images):
    ico += struct.pack("<BBBBHHII", n % 256, n % 256, 0, 0, 1, 32, len(data), offset)
    offset += len(data)
ico += b"".join(images)
open("lithrez-studio.ico", "wb").write(ico)
