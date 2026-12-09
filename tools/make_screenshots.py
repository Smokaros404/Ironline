#!/usr/bin/env python3
"""Converts the preview harness's PPM frames into PNG screenshots.

For every shot it writes:
  <name>_top.png      the 400x240 top screen
  <name>_bottom.png   the 320x240 touch screen
  <name>_console.png  both screens stacked the way the 3DS shell lays them out

Pure Python (zlib + struct), so no third-party packages are needed.
Usage: make_screenshots.py <raw_dir> <out_dir>
"""
import glob
import os
import struct
import sys
import zlib

BG = (28, 31, 38)          # desk / shell colour behind the screens
SHELL = (58, 62, 72)       # bottom screen bezel
TOP_BEZEL = (12, 12, 14)   # top screen bezel
PAD_X, PAD_Y, GAP, BEZEL = 40, 36, 14, 6


def read_ppm(path):
    with open(path, "rb") as f:
        data = f.read()
    magic, dims, _maxval, pixels = data.split(b"\n", 3)
    if magic != b"P6":
        raise ValueError(f"{path}: not a P6 file")
    w, h = (int(v) for v in dims.split())
    if len(pixels) != w * h * 3:
        raise ValueError(f"{path}: pixel data size mismatch")
    return w, h, pixels


def write_png(path, w, h, rgb):
    stride = w * 3
    raw = bytearray()
    for y in range(h):
        raw.append(0)  # filter type: none
        raw += rgb[y * stride:(y + 1) * stride]

    def chunk(kind, body):
        return (struct.pack(">I", len(body)) + kind + body +
                struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF))

    png = (b"\x89PNG\r\n\x1a\n" +
           chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) +
           chunk(b"IDAT", zlib.compress(bytes(raw), 9)) +
           chunk(b"IEND", b""))
    with open(path, "wb") as f:
        f.write(png)


def fill(canvas, cw, x, y, w, h, color):
    row = bytes(color) * w
    for r in range(h):
        o = ((y + r) * cw + x) * 3
        canvas[o:o + w * 3] = row


def blit(canvas, cw, w, h, src, x, y):
    row = w * 3
    for r in range(h):
        o = ((y + r) * cw + x) * 3
        canvas[o:o + row] = src[r * row:(r + 1) * row]


def compose(tw, th, tpx, bw, bh, bpx):
    cw = max(tw, bw) + PAD_X * 2
    ch = PAD_Y + th + GAP + bh + PAD_Y
    canvas = bytearray(bytes(BG) * (cw * ch))

    tx = (cw - tw) // 2
    fill(canvas, cw, tx - BEZEL, PAD_Y - BEZEL, tw + BEZEL * 2, th + BEZEL * 2, TOP_BEZEL)
    blit(canvas, cw, tw, th, tpx, tx, PAD_Y)

    by = PAD_Y + th + GAP
    bx = (cw - bw) // 2
    fill(canvas, cw, bx - BEZEL, by - BEZEL, bw + BEZEL * 2, bh + BEZEL * 2, SHELL)
    blit(canvas, cw, bw, bh, bpx, bx, by)
    return cw, ch, bytes(canvas)


def main():
    raw_dir = sys.argv[1] if len(sys.argv) > 1 else "shots/raw"
    out_dir = sys.argv[2] if len(sys.argv) > 2 else "screenshots"
    os.makedirs(out_dir, exist_ok=True)

    tops = sorted(glob.glob(os.path.join(raw_dir, "*_top.ppm")))
    if not tops:
        sys.exit(f"no *_top.ppm frames found in {raw_dir}")
    for top_path in tops:
        name = os.path.basename(top_path)[:-len("_top.ppm")]
        tw, th, tpx = read_ppm(top_path)
        bw, bh, bpx = read_ppm(os.path.join(raw_dir, name + "_bottom.ppm"))
        write_png(os.path.join(out_dir, name + "_top.png"), tw, th, tpx)
        write_png(os.path.join(out_dir, name + "_bottom.png"), bw, bh, bpx)
        cw, ch, cpx = compose(tw, th, tpx, bw, bh, bpx)
        write_png(os.path.join(out_dir, name + "_console.png"), cw, ch, cpx)
        print(f"wrote {name}: top {tw}x{th}, bottom {bw}x{bh}, console {cw}x{ch}")


if __name__ == "__main__":
    main()
