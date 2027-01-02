#!/usr/bin/env python3
"""
GRIDLOCK '02 — Headless Screenshot & Comparison Tool (zero required deps)

Subcommands:
  capture  Batch-capture shots via `linux/build/gridlock --inspect-batch`,
           convert PPM -> PNG, and stitch a labeled contact sheet.
  sheet    Stitch a directory or list of .ppm/.png files into a labeled grid.
  compare  Match filenames across --before and --after dirs and render a
           side-by-side labeled comparison contact sheet.
"""

import argparse
import json
import os
import re
import struct
import subprocess
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_BIN = ROOT / "linux/build/gridlock"

try:
    from PIL import Image as _PILImage  # optional acceleration / exotic PNG fallback
except ImportError:
    _PILImage = None

# ----------------------------------------------------------------------------
#  Built-in 5x7 bitmap font (uppercase ASCII + digits + common punctuation)
#  Each glyph is 7 rows of 5-bit ints (bit 4 = leftmost pixel).
# ----------------------------------------------------------------------------
_FONT_5X7 = {
    " ": (0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000),
    "A": (0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001),
    "B": (0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110),
    "C": (0b01110, 0b10001, 0b10000, 0b10000, 0b10000, 0b10001, 0b01110),
    "D": (0b11110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b11110),
    "E": (0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111),
    "F": (0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000),
    "G": (0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01111),
    "H": (0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001),
    "I": (0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110),
    "J": (0b00111, 0b00010, 0b00010, 0b00010, 0b10010, 0b10010, 0b01100),
    "K": (0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001),
    "L": (0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111),
    "M": (0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001),
    "N": (0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001, 0b10001),
    "O": (0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110),
    "P": (0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000),
    "Q": (0b01110, 0b10001, 0b10001, 0b10001, 0b10101, 0b10010, 0b01101),
    "R": (0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001),
    "S": (0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110),
    "T": (0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100),
    "U": (0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110),
    "V": (0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100),
    "W": (0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b11011, 0b10001),
    "X": (0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001),
    "Y": (0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100),
    "Z": (0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111),
    "0": (0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110),
    "1": (0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110),
    "2": (0b01110, 0b10001, 0b00001, 0b00110, 0b01000, 0b10000, 0b11111),
    "3": (0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110),
    "4": (0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010),
    "5": (0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110),
    "6": (0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110),
    "7": (0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000),
    "8": (0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110),
    "9": (0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100),
    ":": (0b00000, 0b00100, 0b00100, 0b00000, 0b00100, 0b00100, 0b00000),
    "-": (0b00000, 0b00000, 0b00000, 0b11111, 0b00000, 0b00000, 0b00000),
    "_": (0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111),
    ".": (0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b01100, 0b01100),
    ",": (0b00000, 0b00000, 0b00000, 0b00000, 0b00100, 0b00100, 0b01000),
    "/": (0b00001, 0b00010, 0b00010, 0b00100, 0b01000, 0b01000, 0b10000),
    "(": (0b00010, 0b00100, 0b01000, 0b01000, 0b01000, 0b00100, 0b00010),
    ")": (0b01000, 0b00100, 0b00010, 0b00010, 0b00010, 0b00100, 0b01000),
    "!": (0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00000, 0b00100),
    "?": (0b01110, 0b10001, 0b00010, 0b00100, 0b00100, 0b00000, 0b00100),
    "+": (0b00000, 0b00100, 0b00100, 0b11111, 0b00100, 0b00100, 0b00000),
    "=": (0b00000, 0b00000, 0b11111, 0b00000, 0b11111, 0b00000, 0b00000),
    "'": (0b00100, 0b00100, 0b01000, 0b00000, 0b00000, 0b00000, 0b00000),
}


def draw_label(buf: bytearray, img_w: int, img_h: int, text: str, x: int = 8, y: int = 8, scale: int = 2, fg=(248, 244, 232), bg=(18, 20, 26), alpha: float = 0.80):
    """Draw a crisp bitmap caption with a darkened pill background."""
    s = text.upper()
    if not s:
        return
    char_w = 5 * scale
    gap = scale
    tw = len(s) * (char_w + gap) - gap
    th = 7 * scale
    pad_x = max(4, 3 * scale)
    pad_y = max(3, 2 * scale)
    rx0 = max(0, x)
    ry0 = max(0, y)
    rx1 = min(img_w, x + tw + pad_x * 2)
    ry1 = min(img_h, y + th + pad_y * 2)
    inv = 1.0 - alpha
    br, bg_c, bb = bg
    # Dark translucent backdrop
    for py in range(ry0, ry1):
        row_off = py * img_w * 3
        for px in range(rx0, rx1):
            idx = row_off + px * 3
            buf[idx] = int(buf[idx] * inv + br * alpha)
            buf[idx + 1] = int(buf[idx + 1] * inv + bg_c * alpha)
            buf[idx + 2] = int(buf[idx + 2] * inv + bb * alpha)
    # Glyph pixels
    fr, fg_c, fb = fg
    ox = x + pad_x
    oy = y + pad_y
    for ch in s:
        glyph = _FONT_5X7.get(ch, _FONT_5X7["?"])
        for row_i, bits in enumerate(glyph):
            for col_i in range(5):
                if not (bits & (1 << (4 - col_i))):
                    continue
                gx0 = ox + col_i * scale
                gy0 = oy + row_i * scale
                for dy in range(scale):
                    py = gy0 + dy
                    if py < 0 or py >= img_h:
                        continue
                    row_off = py * img_w * 3
                    for dx in range(scale):
                        px = gx0 + dx
                        if px < 0 or px >= img_w:
                            continue
                        idx = row_off + px * 3
                        buf[idx] = fr
                        buf[idx + 1] = fg_c
                        buf[idx + 2] = fb
        ox += char_w + gap


# ----------------------------------------------------------------------------
#  Pure-Python Image I/O (PPM P6 + PNG read/write + resize)
# ----------------------------------------------------------------------------
def read_ppm(path: Path):
    data = path.read_bytes()
    if not data.startswith(b"P6"):
        raise ValueError(f"Unsupported PPM format in {path} (expected P6)")
    idx = 2
    tokens = []
    while len(tokens) < 3:
        while idx < len(data) and data[idx] in b" \t\r\n":
            idx += 1
        if data[idx:idx + 1] == b"#":
            while idx < len(data) and data[idx:idx + 1] != b"\n":
                idx += 1
            continue
        start = idx
        while idx < len(data) and data[idx] not in b" \t\r\n":
            idx += 1
        tokens.append(data[start:idx].decode("ascii"))
    w, h, maxv = int(tokens[0]), int(tokens[1]), int(tokens[2])
    if maxv != 255:
        raise ValueError(f"Unsupported PPM maxval {maxv} in {path}")
    idx += 1  # single whitespace byte after maxval
    rgb = data[idx:idx + w * h * 3]
    if len(rgb) != w * h * 3:
        raise ValueError(f"Truncated PPM data in {path}")
    return w, h, rgb


def _paeth(a: int, b: int, c: int) -> int:
    p = a + b - c
    pa = abs(p - a)
    pb = abs(p - b)
    pc = abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def _read_png_pure(path: Path):
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"Not a valid PNG file: {path}")
    pos = 8
    w = h = bit_depth = color_type = interlace = 0
    idat = bytearray()
    while pos + 8 <= len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        tag = data[pos + 4:pos + 8]
        payload = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if tag == b"IHDR":
            w, h, bit_depth, color_type, _comp, _filt, interlace = struct.unpack(">IIBBBBB", payload)
        elif tag == b"IDAT":
            idat.extend(payload)
        elif tag == b"IEND":
            break
    if bit_depth != 8 or interlace != 0 or color_type not in (0, 2, 4, 6):
        raise ValueError(f"Unsupported PNG format in {path} (depth={bit_depth}, color={color_type}, interlace={interlace})")
    bpp = {0: 1, 2: 3, 4: 2, 6: 4}[color_type]
    stride = w * bpp
    raw = zlib.decompress(bytes(idat))
    if len(raw) < h * (stride + 1):
        raise ValueError(f"Truncated PNG IDAT in {path}")

    prev = bytearray(stride)
    rgb = bytearray(w * h * 3)
    in_pos = 0
    for y in range(h):
        ftype = raw[in_pos]
        in_pos += 1
        row = bytearray(raw[in_pos:in_pos + stride])
        in_pos += stride
        if ftype == 1:  # Sub
            for i in range(bpp, stride):
                row[i] = (row[i] + row[i - bpp]) & 0xFF
        elif ftype == 2:  # Up
            for i in range(stride):
                row[i] = (row[i] + prev[i]) & 0xFF
        elif ftype == 3:  # Average
            for i in range(stride):
                a = row[i - bpp] if i >= bpp else 0
                row[i] = (row[i] + ((a + prev[i]) >> 1)) & 0xFF
        elif ftype == 4:  # Paeth
            for i in range(stride):
                a = row[i - bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i - bpp] if i >= bpp else 0
                row[i] = (row[i] + _paeth(a, b, c)) & 0xFF
        elif ftype != 0:
            raise ValueError(f"Unknown PNG filter {ftype} in {path}")
        prev = row

        dst = y * w * 3
        if color_type == 2:
            rgb[dst:dst + w * 3] = row
        elif color_type == 6:
            for x in range(w):
                rgb[dst + x * 3] = row[x * 4]
                rgb[dst + x * 3 + 1] = row[x * 4 + 1]
                rgb[dst + x * 3 + 2] = row[x * 4 + 2]
        elif color_type == 0:
            for x in range(w):
                v = row[x]
                rgb[dst + x * 3:dst + x * 3 + 3] = bytes((v, v, v))
        else:  # color_type == 4 (gray+alpha)
            for x in range(w):
                v = row[x * 2]
                rgb[dst + x * 3:dst + x * 3 + 3] = bytes((v, v, v))
    return w, h, bytes(rgb)


def read_image(path: Path):
    suf = path.suffix.lower()
    if suf == ".ppm":
        return read_ppm(path)
    if suf == ".png":
        if _PILImage is not None:
            with _PILImage.open(path) as im:
                im = im.convert("RGB")
                return im.width, im.height, im.tobytes()
        return _read_png_pure(path)
    raise ValueError(f"Unsupported image extension: {path}")


def write_png(path: Path, w: int, h: int, rgb: bytes):
    path.parent.mkdir(parents=True, exist_ok=True)
    if _PILImage is not None:
        im = _PILImage.frombytes("RGB", (w, h), rgb)
        im.save(path, format="PNG")
        return

    def chunk(tag: bytes, payload: bytes) -> bytes:
        crc = zlib.crc32(tag + payload) & 0xFFFFFFFF
        return struct.pack(">I", len(payload)) + tag + payload + struct.pack(">I", crc)

    raw = bytearray()
    stride = w * 3
    for y in range(h):
        raw.append(0)
        raw.extend(rgb[y * stride:(y + 1) * stride])
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(bytes(raw), 6)) + chunk(b"IEND", b"")
    path.write_bytes(png)


def resize_rgb(w: int, h: int, rgb: bytes, new_w: int, new_h: int) -> bytes:
    if w == new_w and h == new_h:
        return rgb
    if _PILImage is not None:
        im = _PILImage.frombytes("RGB", (w, h), rgb).resize((new_w, new_h), _PILImage.Resampling.BILINEAR)
        return im.tobytes()
    out = bytearray(new_w * new_h * 3)
    sx = (w - 1) / max(1, new_w - 1)
    sy = (h - 1) / max(1, new_h - 1)
    for dy in range(new_h):
        fy = dy * sy
        y0 = int(fy)
        y1 = min(h - 1, y0 + 1)
        wy = fy - y0
        wy0 = 1.0 - wy
        row0 = y0 * w * 3
        row1 = y1 * w * 3
        dst_row = dy * new_w * 3
        for dx in range(new_w):
            fx = dx * sx
            x0 = int(fx)
            x1 = min(w - 1, x0 + 1)
            wx = fx - x0
            wx0 = 1.0 - wx
            i00 = row0 + x0 * 3
            i10 = row0 + x1 * 3
            i01 = row1 + x0 * 3
            i11 = row1 + x1 * 3
            di = dst_row + dx * 3
            for c in range(3):
                top = rgb[i00 + c] * wx0 + rgb[i10 + c] * wx
                bot = rgb[i01 + c] * wx0 + rgb[i11 + c] * wx
                out[di + c] = int(top * wy0 + bot * wy + 0.5)
    return bytes(out)


def make_placeholder(w: int, h: int, label: str) -> bytes:
    buf = bytearray(b"\x22\x1c\x20" * (w * h))
    # Subtle diagonal stripe so missing tiles stand out clearly
    for y in range(h):
        row = y * w * 3
        for x in range(w):
            if ((x + y) // 16) % 2 == 0:
                buf[row + x * 3] = 44
                buf[row + x * 3 + 1] = 30
                buf[row + x * 3 + 2] = 34
    scale = 2 if w >= 360 else 1
    draw_label(buf, w, h, label, x=8, y=8, scale=scale, fg=(255, 160, 140), bg=(32, 16, 18), alpha=0.88)
    return bytes(buf)


def build_contact_sheet(tiles, out_path: Path, cols: int = 2, tile_w: int = 0, pad: int = 8):
    """tiles: list of (label, w, h, rgb_bytes)."""
    if not tiles:
        return None
    norm = []
    if tile_w > 0:
        for label, w, h, rgb in tiles:
            nh = max(1, round(h * tile_w / w))
            norm.append((label, tile_w, nh, resize_rgb(w, h, rgb, tile_w, nh)))
    else:
        tw0 = tiles[0][1]
        for label, w, h, rgb in tiles:
            if w != tw0:
                nh = max(1, round(h * tw0 / w))
                norm.append((label, tw0, nh, resize_rgb(w, h, rgb, tw0, nh)))
            else:
                norm.append((label, w, h, rgb))

    cols = max(1, min(cols, len(norm)))
    rows = (len(norm) + cols - 1) // cols
    cell_w = max(t[1] for t in norm)
    cell_h = max(t[2] for t in norm)
    sw = cols * cell_w + (cols + 1) * pad
    sh = rows * cell_h + (rows + 1) * pad
    canvas = bytearray(b"\x14\x14\x18" * (sw * sh))

    for idx, (label, tw, th, rgb) in enumerate(norm):
        r, c = divmod(idx, cols)
        ox = pad + c * (cell_w + pad)
        oy = pad + r * (cell_h + pad)
        tile_buf = bytearray(rgb)
        scale = 2 if tw >= 480 else 1
        draw_label(tile_buf, tw, th, label, x=8, y=8, scale=scale)
        for y in range(th):
            src0 = y * tw * 3
            dst0 = ((oy + y) * sw + ox) * 3
            canvas[dst0:dst0 + tw * 3] = tile_buf[src0:src0 + tw * 3]

    write_png(out_path, sw, sh, bytes(canvas))
    return out_path


# ----------------------------------------------------------------------------
#  Manifest parsing & headless invocation
# ----------------------------------------------------------------------------
def _fmt_vec3(v, name: str) -> str:
    if isinstance(v, str):
        parts = [p.strip() for p in v.split(",")]
    elif isinstance(v, (list, tuple)):
        parts = [str(p) for p in v]
    else:
        raise ValueError(f"Shot field '{name}' must be [x,y,z] or 'x,y,z'")
    if len(parts) != 3:
        raise ValueError(f"Shot field '{name}' must have 3 coordinates, got {v!r}")
    return ",".join(f"{float(p):g}" for p in parts)


def _safe_name(name: str) -> str:
    s = re.sub(r"[^A-Za-z0-9_.-]+", "_", name.strip())
    if not s:
        raise ValueError(f"Empty shot name from {name!r}")
    return s


def parse_shot_cli(spec: str):
    parts = spec.split(":")
    if len(parts) < 3 or len(parts) > 8:
        raise SystemExit(
            f"ERROR: Invalid --shot '{spec}'. Expected name:ex,ey,ez:lx,ly,lz[:hour[:fov[:rain[:fog[:hero]]]]]"
        )
    shot = {
        "name": _safe_name(parts[0]),
        "eye": _fmt_vec3(parts[1], "eye"),
        "look": _fmt_vec3(parts[2], "look"),
    }
    keys = ("hour", "fov", "rain", "fog", "hero")
    for k, raw in zip(keys, parts[3:]):
        if raw.strip() != "":
            shot[k] = raw.strip()
    return shot


def load_spec_json(path: Path):
    data = json.loads(path.read_text())
    defaults = {}
    if isinstance(data, dict):
        shots_raw = data.get("shots", [])
        defaults = {k: data[k] for k in ("eye", "look", "hour", "fov", "rain", "fog", "hero", "wardrobe", "person") if k in data}
    elif isinstance(data, list):
        shots_raw = data
    else:
        raise SystemExit(f"ERROR: Spec {path} must be a JSON list or object with 'shots'")
    if not shots_raw:
        raise SystemExit(f"ERROR: Spec {path} contains no shots")
    shots = []
    for item in shots_raw:
        merged = dict(defaults)
        merged.update(item)
        if "wardrobe" in merged:
            merged.setdefault("eye", [0,0,0])
            merged.setdefault("look", [0,0,0])
        shot = {
            "name": _safe_name(str(merged["name"])),
            "eye": _fmt_vec3(merged["eye"], "eye"),
            "look": _fmt_vec3(merged["look"], "look"),
        }
        for k in ("hour", "fov", "rain", "fog", "hero", "wardrobe", "person"):
            if k in merged and merged[k] is not None and str(merged[k]).strip() != "":
                val = merged[k]
                if k == "hero" and isinstance(val, bool):
                    shot[k] = "1" if val else "0"
                else:
                    shot[k] = str(val).strip()
        shots.append(shot)
    return shots, data if isinstance(data, dict) else {}


def format_manifest_line(shot: dict) -> str:
    fields = [shot["name"], shot["eye"], shot["look"]]
    opt_keys = ("hour", "fov", "rain", "fog", "hero", "wardrobe", "person")
    opt_vals = [str(shot.get(k, "")).strip() for k in opt_keys]
    while opt_vals and opt_vals[-1] == "":
        opt_vals.pop()
    fields.extend(opt_vals)
    return "|".join(fields)


def run_batch(bin_path: Path, manifest_path: Path, out_dir: Path, width: int, height: int, scale=None, no_fsr: bool = False):
    cmd = [
        str(bin_path),
        "--headless",
        "--no-audio",
        "--inspect-batch", str(manifest_path),
        "--out-dir", str(out_dir),
        "--width", str(width),
        "--height", str(height),
    ]
    if scale is not None:
        cmd.extend(["--scale", str(scale)])
    if no_fsr:
        cmd.append("--no-fsr")
    res = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if res.returncode != 0:
        env = os.environ.copy()
        env["LIBGL_ALWAYS_SOFTWARE"] = "1"
        print("Retrying headless batch with LIBGL_ALWAYS_SOFTWARE=1 ...")
        res = subprocess.run(cmd, cwd=ROOT, env=env, capture_output=True, text=True)
    if res.returncode != 0:
        sys.stderr.write(res.stdout[-2000:])
        sys.stderr.write(res.stderr[-2000:])
        raise SystemExit(res.returncode)
    return res.stdout


def collect_images(paths):
    exts = (".png", ".ppm")
    found = []
    for raw in paths:
        p = Path(raw)
        if p.is_dir():
            # Prefer .png if both .png and .ppm share the same stem; skip contact sheets
            by_stem = {}
            for child in sorted(p.iterdir()):
                if not child.is_file() or child.suffix.lower() not in exts:
                    continue
                if child.stem in ("contact_sheet", "compare", "diff"):
                    continue
                prev = by_stem.get(child.stem)
                if prev is None or (prev.suffix.lower() == ".ppm" and child.suffix.lower() == ".png"):
                    by_stem[child.stem] = child
            found.extend(by_stem.values())
        elif p.is_file():
            found.append(p)
        else:
            raise SystemExit(f"ERROR: Input path not found: {p}")
    return found


def index_dir_by_stem(d: Path):
    if not d.is_dir():
        raise SystemExit(f"ERROR: Directory not found: {d}")
    by_stem = {}
    for child in sorted(d.iterdir()):
        if not child.is_file() or child.suffix.lower() not in (".png", ".ppm"):
            continue
        if child.stem in ("contact_sheet", "compare", "diff"):
            continue
        prev = by_stem.get(child.stem)
        if prev is None or (prev.suffix.lower() == ".ppm" and child.suffix.lower() == ".png"):
            by_stem[child.stem] = child
    return by_stem


# ----------------------------------------------------------------------------
#  Commands
# ----------------------------------------------------------------------------
def cmd_capture(args):
    if bool(args.spec) == bool(args.shot):
        raise SystemExit("ERROR: Provide either --spec <shots.json> OR one or more --shot arguments.")

    meta = {}
    if args.spec:
        shots, meta = load_spec_json(Path(args.spec))
    else:
        shots = [parse_shot_cli(s) for s in args.shot]

    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    width = int(args.width if args.width is not None else meta.get("width", 640))
    height = int(args.height if args.height is not None else meta.get("height", 360))
    cols = int(args.cols if args.cols is not None else meta.get("cols", 2))

    if args.build:
        print("==> Building Linux host (--dev)...")
        subprocess.run([str(ROOT / "linux/build.sh"), "--dev"], cwd=ROOT, check=True)

    bin_path = Path(args.bin)
    if not bin_path.exists():
        raise SystemExit(f"ERROR: Binary not found: {bin_path} (pass --build or run ./linux/build.sh --dev)")

    manifest_path = out_dir / "manifest.txt"
    lines = ["# Generated by tools/shot.py"] + [format_manifest_line(s) for s in shots]
    manifest_path.write_text("\n".join(lines) + "\n")

    stdout = run_batch(bin_path, manifest_path, out_dir, width, height, scale=args.scale, no_fsr=args.no_fsr)
    for line in stdout.splitlines():
        if line.startswith("PERSON "):
            print(line)
    ready_paths = [
        Path(line.split("BATCH SHOT READY:", 1)[1].strip())
        for line in stdout.splitlines()
        if "BATCH SHOT READY:" in line
    ]
    if not ready_paths:
        ready_paths = [out_dir / f"{s['name']}.ppm" for s in shots if (out_dir / f"{s['name']}.ppm").exists()]

    tiles = []
    png_paths = []
    for ppm_path in ready_paths:
        if not ppm_path.exists():
            print(f"WARN: Missing expected shot output: {ppm_path}", file=sys.stderr)
            continue
        w, h, rgb = read_ppm(ppm_path)
        png_path = ppm_path.with_suffix(".png")
        write_png(png_path, w, h, rgb)
        png_paths.append(png_path)
        tiles.append((ppm_path.stem, w, h, rgb))
        if not args.keep_ppm:
            ppm_path.unlink()

    if not png_paths:
        raise SystemExit("ERROR: No screenshots were produced.")

    print(f"Captured {len(png_paths)} shot(s) -> {out_dir}")
    for p in png_paths:
        print(f"  SHOT: {p}")

    if not args.no_sheet:
        sheet_path = out_dir / "contact_sheet.png"
        build_contact_sheet(tiles, sheet_path, cols=cols)
        print(f"  CONTACT SHEET READY: {sheet_path}")


def crop_rgb(w: int, h: int, rgb: bytes, box):
    """box: (left, top, right, bottom) as fractions of the image. Returns (w, h, rgb)."""
    x0, y0 = int(box[0] * w), int(box[1] * h)
    x1, y1 = max(x0 + 1, round(box[2] * w)), max(y0 + 1, round(box[3] * h))
    rows = (rgb[(y * w + x0) * 3:(y * w + x1) * 3] for y in range(y0, y1))
    return x1 - x0, y1 - y0, b"".join(rows)


def cmd_sheet(args):
    if args.crop:
        left, top, right, bottom = args.crop
        if not (0 <= left < right <= 1 and 0 <= top < bottom <= 1):
            raise SystemExit("ERROR: --crop takes fractions with 0 <= LEFT < RIGHT <= 1 and 0 <= TOP < BOTTOM <= 1.")
    files = collect_images(args.inputs)
    if not files:
        raise SystemExit("ERROR: No .ppm or .png images found.")
    tiles = []
    for p in files:
        w, h, rgb = read_image(p)
        if args.crop:
            w, h, rgb = crop_rgb(w, h, rgb, args.crop)
        tiles.append((p.stem, w, h, rgb))
    out_path = Path(args.out)
    build_contact_sheet(tiles, out_path, cols=args.cols, tile_w=args.tile_w)
    print(f"SHEET READY: {out_path} ({len(tiles)} tile(s), cols={min(args.cols, len(tiles))})")


def cmd_compare(args):
    if args.crop:
        left, top, right, bottom = args.crop
        if not (0 <= left < right <= 1 and 0 <= top < bottom <= 1):
            raise SystemExit("ERROR: --crop takes fractions with 0 <= LEFT < RIGHT <= 1 and 0 <= TOP < BOTTOM <= 1.")
    before = index_dir_by_stem(Path(args.before))
    after = index_dir_by_stem(Path(args.after))
    stems = sorted(set(before) | set(after))
    if not stems:
        raise SystemExit("ERROR: No matching .ppm or .png images found in --before / --after.")

    tile_w = args.tile_w
    tiles = []
    ref_h = max(1, round(tile_w * 9 / 16))
    for stem in stems:
        bp = before.get(stem)
        ap = after.get(stem)
        bw = bh = aw = ah = 0
        brgb = argb = None
        if bp is not None:
            bw, bh, brgb = read_image(bp)
            if args.crop:
                bw, bh, brgb = crop_rgb(bw, bh, brgb, args.crop)
            ref_h = max(1, round(bh * tile_w / bw))
        if ap is not None:
            aw, ah, argb = read_image(ap)
            if args.crop:
                aw, ah, argb = crop_rgb(aw, ah, argb, args.crop)
            if bp is None:
                ref_h = max(1, round(ah * tile_w / aw))
        if brgb is not None:
            tiles.append((f"BEFORE: {stem}", bw, bh, brgb))
        else:
            tiles.append((f"BEFORE: {stem} (MISSING)", tile_w, ref_h, make_placeholder(tile_w, ref_h, "MISSING")))
        if argb is not None:
            tiles.append((f"AFTER: {stem}", aw, ah, argb))
        else:
            tiles.append((f"AFTER: {stem} (MISSING)", tile_w, ref_h, make_placeholder(tile_w, ref_h, "MISSING")))

    out_path = Path(args.out)
    build_contact_sheet(tiles, out_path, cols=2, tile_w=tile_w)
    matched = len(set(before) & set(after))
    print(f"COMPARE READY: {out_path} ({len(stems)} pair(s), {matched} matched)")


def main():
    ap = argparse.ArgumentParser(description="GRIDLOCK '02 Screenshot & Comparison Tool")
    sub = ap.add_subparsers(dest="cmd", required=True)

    p_cap = sub.add_parser("capture", help="Batch-capture headless screenshots via --inspect-batch")
    p_cap.add_argument("--spec", default="", help="JSON spec file listing shots")
    p_cap.add_argument("--shot", action="append", default=[], help="name:ex,ey,ez:lx,ly,lz[:hour[:fov[:rain[:fog[:hero]]]]]")
    p_cap.add_argument("--out", default="/tmp/gridlock-shots", help="Output directory (default: /tmp/gridlock-shots)")
    p_cap.add_argument("--width", type=int, default=None, help="Shot width (default: 640)")
    p_cap.add_argument("--height", type=int, default=None, help="Shot height (default: 360)")
    p_cap.add_argument("--scale", type=float, default=None, help="Internal render scale override (e.g. 0.67)")
    p_cap.add_argument("--no-fsr", action="store_true", help="Disable FSR 1 upscaling (use bilinear fallback)")
    p_cap.add_argument("--cols", type=int, default=None, help="Contact sheet columns (default: 2)")
    p_cap.add_argument("--bin", default=str(DEFAULT_BIN), help="Path to gridlock binary")
    p_cap.add_argument("--build", action="store_true", help="Run ./linux/build.sh --dev first")
    p_cap.add_argument("--no-sheet", action="store_true", help="Skip generating contact_sheet.png")
    p_cap.add_argument("--keep-ppm", action="store_true", help="Keep raw .ppm files after PNG conversion")
    p_cap.set_defaults(func=cmd_capture)

    p_sh = sub.add_parser("sheet", help="Stitch .ppm/.png files into a labeled contact sheet")
    p_sh.add_argument("inputs", nargs="+", help="Input directories or image files")
    p_sh.add_argument("--out", required=True, help="Output PNG path")
    p_sh.add_argument("--cols", type=int, default=2, help="Grid columns (default: 2)")
    p_sh.add_argument("--tile-w", type=int, default=640, help="Tile width in pixels (default: 640)")
    p_sh.add_argument("--crop", type=float, nargs=4, metavar=("LEFT", "TOP", "RIGHT", "BOTTOM"),
                      help="Keep this part of every image, as fractions (0.25 0 0.75 1 = the middle half)")
    p_sh.set_defaults(func=cmd_sheet)

    p_cmp = sub.add_parser("compare", help="Side-by-side BEFORE vs AFTER contact sheet")
    p_cmp.add_argument("--before", required=True, help="Directory of 'before' images")
    p_cmp.add_argument("--after", required=True, help="Directory of 'after' images")
    p_cmp.add_argument("--out", required=True, help="Output PNG path")
    p_cmp.add_argument("--tile-w", type=int, default=560, help="Tile width in pixels (default: 560)")
    p_cmp.add_argument("--crop", type=float, nargs=4, metavar=("LEFT", "TOP", "RIGHT", "BOTTOM"),
                       help="Keep this part of every image, as fractions (0.28 0.24 0.68 0.64)")
    p_cmp.set_defaults(func=cmd_compare)

    args = ap.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
