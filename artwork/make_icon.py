#!/usr/bin/env python3
"""Writes Inkwell's vector icon (HVIF) as an .rdef resource and a binary file.

Usage: python3 make_icon.py <output folder>
The contents of inkwell-icon.rdef go into ../Inkwell.rdef.
"""
import sys

SOLID = 1
CLOSED, NO_CURVES = 0x02, 0x08
PATH_SOURCE = 10

OUTLINE = (12, 24, 48, 255)
PAGE = (250, 238, 205, 255)
FOLD = (222, 202, 160, 255)
INK = (24, 52, 100, 255)
BODY = (28, 66, 128, 255)
SHINE = (86, 136, 204, 255)
GOLD = (240, 182, 52, 255)
SHADOW = (0, 0, 0, 70)

def rect(x1, y1, x2, y2):
    return [(x1, y1), (x2, y1), (x2, y2), (x1, y2)]

# (color, polygon) on a 64 x 64 canvas, painted back to front.
SHAPES = [
    (SHADOW, [(12, 10), (44, 10), (56, 22), (56, 63), (12, 63)]),
    # page: outline, paper, folded corner
    (OUTLINE, [(5, 3), (39, 3), (52, 16), (52, 60), (5, 60)]),
    (PAGE, [(8, 6), (38, 6), (49, 17), (49, 57), (8, 57)]),
    (OUTLINE, [(36, 4), (51, 19), (36, 19)]),
    (FOLD, [(39, 10), (46, 17), (39, 17)]),
    # "#"
    (INK, [(17, 11), (21, 11), (18, 31), (14, 31)]),
    (INK, [(26, 11), (30, 11), (27, 31), (23, 31)]),
    (INK, rect(12, 15, 33, 18)),
    (INK, rect(11, 24, 32, 27)),
    # text lines
    (INK, rect(13, 36, 38, 39)),
    (INK, rect(13, 43, 33, 46)),
    (INK, rect(13, 50, 25, 53)),
    # pen, pointing down-left: barrel, highlight, gold band and nib
    (OUTLINE, [(54, 20), (63, 29), (47, 49), (36, 38)]),
    (BODY, [(54, 24), (59, 29), (46, 45), (40, 39)]),
    (SHINE, [(54, 26), (56, 28), (45, 41), (43, 39)]),
    (OUTLINE, [(35, 36), (49, 50), (44, 56), (24, 63), (30, 42)]),
    (GOLD, [(36, 40), (45, 49), (41, 54), (28, 59), (32, 44)]),
    (OUTLINE, [(27, 59), (36, 49), (38, 51), (29, 60)]),
    (OUTLINE, [(35, 47), (38, 46), (40, 49), (38, 52), (35, 50)]),
]

def coordinate(v):
    assert -32 <= v <= 95 and v == int(v)
    return bytes([int(v) + 32])

def encode():
    colors = []
    for color, _ in SHAPES:
        if color not in colors:
            colors.append(color)
    out = bytearray(b"ncif")
    out.append(len(colors))
    for color in colors:
        out.append(SOLID)
        out += bytes(color)
    out.append(len(SHAPES))
    for _, points in SHAPES:
        out += bytes([CLOSED | NO_CURVES, len(points)])
        for x, y in points:
            out += coordinate(x) + coordinate(y)
    out.append(len(SHAPES))
    for index, (color, _) in enumerate(SHAPES):
        out += bytes([PATH_SOURCE, colors.index(color), 1, index, 0])
    return bytes(out)

data = encode()
open(sys.argv[1] + "/inkwell.hvif", "wb").write(data)
lines = ['\t$"%s"' % data[i:i + 32].hex().upper() for i in range(0, len(data), 32)]
open(sys.argv[1] + "/inkwell-icon.rdef", "w").write(
    "resource vector_icon {\n" + "\n".join(lines) + "\n};\n")
print(len(data), "bytes")
