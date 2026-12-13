#!/usr/bin/env python3
"""Generate every TikTok 3DS artifact from one vector outline.

Outputs:
  gfx/icon48.png / gfx/icon24.png   SMDH icons
  gfx/banner256.png                 banner texture (256x128)
  gfx/banner.wav                    banner jingle (bannertool converts to CWAV)
  source/logo_img.h                 RGB565 copies of the icon for the UI
  source/logo_mesh.h                extruded 3D note: vertices + triangles
  source/font8.h                    8x8 public domain font
"""
import math
import os
import re
import struct
import urllib.request
import wave

from PIL import Image, ImageDraw
import mapbox_earcut
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REF = os.path.join(ROOT, "tools", "ref")
SVG = os.path.join(REF, "tiktok.svg")
FONT = os.path.join(REF, "font8x8_basic.h")
SVG_URL = "https://raw.githubusercontent.com/simple-icons/simple-icons/develop/icons/tiktok.svg"
FONT_URL = "https://raw.githubusercontent.com/dhepper/font8x8/master/font8x8_basic.h"
CYAN = (37, 244, 238)
PINK = (254, 44, 85)
WHITE = (255, 255, 255)
BLACK = (10, 10, 12)


def ensure_refs():
    """Fetch the outline and the font once, so a fresh clone can rebuild."""
    os.makedirs(REF, exist_ok=True)
    for path, url in ((SVG, SVG_URL), (FONT, FONT_URL)):
        if not os.path.exists(path):
            print("downloading", url)
            urllib.request.urlretrieve(url, path)


# ---------------------------------------------------------------- svg parsing
NUM = re.compile(r"[-+]?(?:\d*\.\d+|\d+)(?:[eE][-+]?\d+)?")


def path_points(d, steps=18):
    """Flatten an SVG path (M,L,H,V,C,S,Q,T,Z, absolute + relative) to polygons."""
    tokens = re.findall(r"[MmLlHhVvCcSsQqTtAaZz]|" + NUM.pattern, d)
    i = 0
    polys, cur = [], []
    x = y = 0.0
    sx = sy = 0.0
    last_c = None
    cmd = None

    def flat_cubic(p0, p1, p2, p3):
        out = []
        for k in range(1, steps + 1):
            t = k / steps
            u = 1 - t
            out.append((
                u * u * u * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t * t * t * p3[0],
                u * u * u * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t * t * t * p3[1],
            ))
        return out

    while i < len(tokens):
        t = tokens[i]
        if t.isalpha():
            cmd = t
            i += 1
        n = {"M": 2, "L": 2, "H": 1, "V": 1, "C": 6, "S": 4, "Q": 4, "T": 2, "A": 7, "Z": 0}[cmd.upper()]
        args = [float(v) for v in tokens[i:i + n]]
        i += n
        rel = cmd.islower()
        C = cmd.upper()
        if C == "Z":
            if cur:
                polys.append(cur)
                cur = []
            x, y = sx, sy
        elif C == "M":
            if cur:
                polys.append(cur)
            x, y = (x + args[0], y + args[1]) if rel else (args[0], args[1])
            sx, sy = x, y
            cur = [(x, y)]
            last_c = None
        elif C == "L":
            x, y = (x + args[0], y + args[1]) if rel else (args[0], args[1])
            cur.append((x, y))
            last_c = None
        elif C == "H":
            x = x + args[0] if rel else args[0]
            cur.append((x, y))
            last_c = None
        elif C == "V":
            y = y + args[0] if rel else args[0]
            cur.append((x, y))
            last_c = None
        elif C == "C":
            p1 = (x + args[0], y + args[1]) if rel else (args[0], args[1])
            p2 = (x + args[2], y + args[3]) if rel else (args[2], args[3])
            p3 = (x + args[4], y + args[5]) if rel else (args[4], args[5])
            cur.extend(flat_cubic((x, y), p1, p2, p3))
            x, y = p3
            last_c = p2
        elif C == "S":
            p1 = (2 * x - last_c[0], 2 * y - last_c[1]) if last_c else (x, y)
            p2 = (x + args[0], y + args[1]) if rel else (args[0], args[1])
            p3 = (x + args[2], y + args[3]) if rel else (args[2], args[3])
            cur.extend(flat_cubic((x, y), p1, p2, p3))
            x, y = p3
            last_c = p2
        elif C == "Q":
            p1 = (x + args[0], y + args[1]) if rel else (args[0], args[1])
            p2 = (x + args[2], y + args[3]) if rel else (args[2], args[3])
            for k in range(1, steps + 1):
                t2 = k / steps
                u = 1 - t2
                cur.append((u * u * x + 2 * u * t2 * p1[0] + t2 * t2 * p2[0],
                            u * u * y + 2 * u * t2 * p1[1] + t2 * t2 * p2[1]))
            x, y = p2
            last_c = p1
        elif C == "T":
            p1 = (2 * x - last_c[0], 2 * y - last_c[1]) if last_c else (x, y)
            p2 = (x + args[0], y + args[1]) if rel else (args[0], args[1])
            for k in range(1, steps + 1):
                t2 = k / steps
                u = 1 - t2
                cur.append((u * u * x + 2 * u * t2 * p1[0] + t2 * t2 * p2[0],
                            u * u * y + 2 * u * t2 * p1[1] + t2 * t2 * p2[1]))
            x, y = p2
            last_c = p1
        elif C == "A":
            x, y = (x + args[5], y + args[6]) if rel else (args[5], args[6])
            cur.append((x, y))
            last_c = None
    if cur:
        polys.append(cur)
    return [[p for p in poly if p is not None] for poly in polys if len(poly) > 2]


def area(poly):
    s = 0.0
    for i in range(len(poly)):
        x1, y1 = poly[i]
        x2, y2 = poly[(i + 1) % len(poly)]
        s += x1 * y2 - x2 * y1
    return s / 2


# ------------------------------------------------------------------- rasterise
def load_shape():
    svg = open(SVG).read()
    d = re.search(r'<path d="([^"]+)"', svg).group(1)
    return path_points(d)


def mask_from(polys, size=1024, pad=0.06):
    xs = [p[0] for poly in polys for p in poly]
    ys = [p[1] for poly in polys for p in poly]
    w, h = max(xs) - min(xs), max(ys) - min(ys)
    scale = (size * (1 - 2 * pad)) / max(w, h)
    ox = (size - w * scale) / 2 - min(xs) * scale
    oy = (size - h * scale) / 2 - min(ys) * scale

    def tx(p):
        return (p[0] * scale + ox, p[1] * scale + oy)

    img = Image.new("L", (size, size), 0)
    # even-odd: xor the subpaths so the counter of the note stays open
    for poly in polys:
        m = Image.new("L", (size, size), 0)
        ImageDraw.Draw(m).polygon([tx(p) for p in poly], fill=255)
        img = Image.frombytes("L", (size, size), bytes(
            a ^ b for a, b in zip(img.tobytes(), m.tobytes())))
    return img, tx, scale


def colored_logo(mask, size, pad_ratio=0.032):
    """White note with cyan up-left and pink down-right offsets on black."""
    off = int(round(size * pad_ratio))
    canvas = Image.new("RGB", (size, size), BLACK)
    small = mask.resize((size, size), Image.LANCZOS)
    hard = small.point(lambda v: 255 if v > 128 else 0)
    for color, (dx, dy) in ((CYAN, (-off, -off)), (PINK, (off, off)), (WHITE, (0, 0))):
        layer = Image.new("RGB", (size, size), color)
        canvas.paste(layer, (dx, dy), hard)
    return canvas


def save_icon(img, size, path):
    img.resize((size, size), Image.LANCZOS).save(path)
    print("wrote", path)


# ----------------------------------------------------------------------- audio
SR = 32000


def write_wav(path, samples):
    with wave.open(path, "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(SR)
        f.writeframes(b"".join(struct.pack("<h", max(-32767, min(32767, int(s * 32767)))) for s in samples))
    print("wrote", path)


def note(freq, dur, amp=0.5, wave_shape="pluck"):
    n = int(SR * dur)
    out = []
    for i in range(n):
        t = i / SR
        env = math.exp(-t * 7.0) * (1 - math.exp(-t * 900))
        v = math.sin(2 * math.pi * freq * t)
        if wave_shape == "pluck":
            v = 0.7 * v + 0.2 * math.sin(4 * math.pi * freq * t) + 0.1 * math.sin(6 * math.pi * freq * t)
        out.append(amp * env * v)
    return out


def banner_jingle():
    """Two quick rising plucks, then a soft chord. Short, bright, not harsh."""
    total = [0.0] * int(SR * 2.1)
    for start, freq, amp in ((0.00, 783.99, 0.42), (0.14, 1046.5, 0.40), (0.30, 1318.5, 0.34)):
        s = note(freq, 0.9, amp)
        off = int(start * SR)
        for i, v in enumerate(s):
            if off + i < len(total):
                total[off + i] += v
    # soft pad underneath
    for freq, amp in ((261.63, 0.10), (392.0, 0.08)):
        n = int(SR * 1.5)
        for i in range(n):
            t = i / SR
            env = min(1.0, t * 8) * math.exp(-t * 2.2)
            total[int(0.05 * SR) + i] += amp * env * math.sin(2 * math.pi * freq * t)
    peak = max(abs(v) for v in total) or 1
    return [v / peak * 0.92 for v in total]


# ------------------------------------------------------------------- 3D mesh
def build_mesh(polys, height=0.30, max_dim=1.0):
    """Extrude the icon silhouette. cv2 traces the outer edge and the counter hole."""
    import cv2

    mask, _, _ = mask_from(polys, size=512, pad=0.0)
    arr = np.array(mask)
    contours, hierarchy = cv2.findContours(arr, cv2.RETR_CCOMP, cv2.CHAIN_APPROX_SIMPLE)
    if hierarchy is None:
        raise RuntimeError("no contour found in mask")

    eps = 1.5
    loops = []
    for cnt, h in zip(contours, hierarchy[0]):
        ap = cv2.approxPolyDP(cnt, eps, True)[:, 0, :].astype(float)
        if len(ap) < 3:
            continue
        loops.append((h[3], ap))            # (parent, points)  parent -1 = outer

    outers = [pts for parent, pts in loops if parent == -1]
    if not outers:
        raise RuntimeError("no outer contour")
    outer = max(outers, key=lambda pts: abs(area(pts)))
    holes = [pts for parent, pts in loops if parent != -1]

    allpts = np.vstack([outer] + holes)
    mn, mx = allpts.min(axis=0), allpts.max(axis=0)
    cx, cy = (mn + mx) / 2
    k = max_dim / max(mx[0] - mn[0], mx[1] - mn[1])

    def to_model(pts):
        return [((p[0] - cx) * k, (p[1] - cy) * k) for p in pts]

    outer = to_model(outer)
    holes = [to_model(h) for h in holes]

    # flat caps
    flat = [c for p in [outer] + holes for c in p]
    ends = [len(outer)]
    for hole in holes:
        ends.append(ends[-1] + len(hole))
    tris_idx = mapbox_earcut.triangulate_float32(
        np.array(flat, dtype=np.float32),
        np.array(ends, dtype=np.uint32),
    ).tolist()

    verts = []
    hz = height / 2
    for z in (hz, -hz):                     # 0..n front, n..2n back
        for (x, y) in flat:
            verts.append((x, y, z))
    n = len(flat)
    tris = []
    for i in range(0, len(tris_idx), 3):
        a, b, c = tris_idx[i], tris_idx[i + 1], tris_idx[i + 2]
        tris.append((a, b, c))              # front
        tris.append((n + c, n + b, n + a))  # back

    # side walls for every loop
    base = 0
    for loop in [outer] + holes:
        m = len(loop)
        for i in range(m):
            a = base + i
            b = base + (i + 1) % m
            tris.append((a, b, n + b))
            tris.append((a, n + b, n + a))
        base += m
    return verts, tris


def write_mesh_header(verts, tris, path):
    with open(path, "w") as f:
        f.write("// generated by tools/gen_assets.py - do not edit\n")
        f.write("#pragma once\n\n")
        f.write("#define LOGO_VERT_COUNT %d\n" % len(verts))
        f.write("#define LOGO_TRI_COUNT %d\n\n" % len(tris))
        f.write("static const float logo_verts[LOGO_VERT_COUNT][3] = {\n")
        for x, y, z in verts:
            f.write("  {%.4ff,%.4ff,%.4ff},\n" % (x, y, z))
        f.write("};\n\n")
        f.write("static const unsigned short logo_tris[LOGO_TRI_COUNT][3] = {\n")
        line = "  "
        for a, b, c in tris:
            item = "{%d,%d,%d}," % (a, b, c)
            if len(line) + len(item) > 108:
                f.write(line.rstrip() + "\n")
                line = "  "
            line += item
        f.write(line.rstrip() + "\n};\n")
    print("wrote", path, "| verts", len(verts), "tris", len(tris))


def write_logo_header(logo, path):
    """RGB565 bitmap of the icon for the in-app UI."""
    def pack(img, size):
        small = img.resize((size, size), Image.LANCZOS)
        px = small.load()
        out = []
        for y in range(size):
            for x in range(size):
                r, g, b = px[x, y][:3]
                out.append(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3))
        return out

    big = pack(logo, 48)
    tiny = pack(logo, 24)
    with open(path, "w") as f:
        f.write("// generated by tools/gen_assets.py - do not edit\n#pragma once\n#include <stdint.h>\n\n")
        f.write("#define LOGO_IMG_48 48\n#define LOGO_IMG_24 24\n\n")
        for name, data in (("logo_img48", big), ("logo_img24", tiny)):
            f.write("static const uint16_t %s[] = {\n" % name)
            line = "  "
            for v in data:
                item = "0x%04x," % v
                if len(line) + len(item) > 110:
                    f.write(line + "\n")
                    line = "  "
                line += item
            f.write(line + "\n};\n\n")
    print("wrote", path)


# ----------------------------------------------------------------------- font
def write_font_header(src, path):
    text = open(src).read()
    rows = re.findall(r"\{\s*((?:0x[0-9a-fA-F]{2},\s*){7}0x[0-9a-fA-F]{2})\s*\}", text)
    rows = rows[:128]
    with open(path, "w") as f:
        f.write("// 8x8 font: Daniel Hepper / Marcel Sondaar, public domain\n")
        f.write("#pragma once\n#include <stdint.h>\n\n")
        f.write("static const uint8_t font8x8[128][8] = {\n")
        for r in rows:
            vals = [v.strip() for v in r.split(",") if v.strip()]
            f.write("  {" + ",".join(vals) + "},\n")
        f.write("};\n")
    print("wrote", path, "| glyphs", len(rows))


def main():
    ensure_refs()
    os.makedirs(os.path.join(ROOT, "gfx"), exist_ok=True)
    os.makedirs(os.path.join(ROOT, "source"), exist_ok=True)
    polys = load_shape()
    mask, _, _ = mask_from(polys)

    logo = colored_logo(mask, 1024)
    logo.save(os.path.join(ROOT, "gfx", "logo.png"))
    print("wrote gfx/logo.png")

    save_icon(logo, 48, os.path.join(ROOT, "gfx", "icon48.png"))
    save_icon(logo, 24, os.path.join(ROOT, "gfx", "icon24.png"))

    # banner: 256x128, note on the left, wordmark block on the right
    banner = Image.new("RGB", (256, 128), BLACK)
    note_img = logo.resize((112, 112), Image.LANCZOS)
    banner.paste(note_img, (6, 8))
    banner.paste(logo.resize((44, 44), Image.LANCZOS), (214, 42))
    banner.save(os.path.join(ROOT, "gfx", "banner256.png"))
    print("wrote gfx/banner256.png")

    write_wav(os.path.join(ROOT, "gfx", "banner.wav"), banner_jingle())
    write_logo_header(logo, os.path.join(ROOT, "source", "logo_img.h"))

    verts, tris = build_mesh(polys)
    write_mesh_header(verts, tris, os.path.join(ROOT, "source", "logo_mesh.h"))
    write_font_header(FONT, os.path.join(ROOT, "source", "font8.h"))


if __name__ == "__main__":
    main()
