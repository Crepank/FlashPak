#!/usr/bin/env python3
"""Make program/icon.ico (16, 32, 48 and 64 px) with no external packages."""

import os
import struct

BOLT = [(40, 5), (20, 35), (31, 35), (25, 59), (48, 26), (35, 26), (44, 5)]


def inside(x, y, poly):
    hit = False
    n = len(poly)
    j = n - 1
    for i in range(n):
        xi, yi = poly[i]
        xj, yj = poly[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
            hit = not hit
        j = i
    return hit


def pixel(x, y, size):
    u = (x + 0.5) / size * 64
    v = (y + 0.5) / size * 64
    # rounded square background
    r = 14
    dx = max(10 + r - u, 0, u - (54 - r))
    dy = max(10 + r - v, 0, v - (54 - r))
    if dx * dx + dy * dy > r * r or u < 10 or u > 54 or v < 10 or v > 54:
        return (0, 0, 0, 0)
    t = (u + v) / 128.0
    bg = (int(30 - 20 * t), int(50 - 30 * t), int(92 - 50 * t))
    if inside(u, v, BOLT):
        t2 = (v - 5) / 54.0
        return (int(254 - 8 * t2), int(232 - 92 * t2), int(120 - 100 * t2), 255)
    return (bg[0], bg[1], bg[2], 255)


def bmp_entry(size):
    rgba = [pixel(x, y, size) for y in range(size) for x in range(size)]
    xor = bytearray()
    for y in range(size - 1, -1, -1):
        for x in range(size):
            r, g, b, a = rgba[y * size + x]
            xor += bytes((b, g, r, a))
    row_bytes = ((size + 31) // 32) * 4
    and_mask = bytearray(row_bytes * size)
    for y in range(size):
        for x in range(size):
            if rgba[(size - 1 - y) * size + x][3] == 0:
                and_mask[y * row_bytes + x // 8] |= 0x80 >> (x % 8)
    header = struct.pack(
        "<IiiHHIIiiII", 40, size, size * 2, 1, 32, 0, len(xor) + len(and_mask), 0, 0, 0, 0
    )
    return header + bytes(xor) + bytes(and_mask)


def main():
    sizes = [16, 32, 48, 64]
    images = [bmp_entry(s) for s in sizes]
    offset = 6 + 16 * len(sizes)
    out = bytearray(struct.pack("<HHH", 0, 1, len(sizes)))
    for s, data in zip(sizes, images):
        w = s if s < 256 else 0
        out += struct.pack("<BBBBHHII", w, w, 0, 0, 1, 32, len(data), offset)
        offset += len(data)
    for data in images:
        out += data
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "icon.ico")
    with open(path, "wb") as f:
        f.write(out)
    print("wrote " + path)


if __name__ == "__main__":
    main()
