#!/usr/bin/env python3
"""
GRIDLOCK '02 — Fail-Proof AI Extension Toolkit (zero external dependencies)

Commands:
  map [--district NAME] [--free-only]       Show Midtown block map & free slots
  check-block <AV> <ST>                     Check exact coords & conflicts for a block
  check-blocks <AV:ST ...> [--compact]      Batch check multiple blocks
  probe <X> <Z> [X2 Z2 ...]                 Query live world data via headless binary
  audit-static                              Fast (<1s) pre-compile static checks
  scaffold landmark <slug> --av AV --st ST --name "LABEL"
  scaffold vehicle  <slug> --base BASE --name "Name"
  scaffold vignette <slug> --zone ZONE --x X --z Z [--radius R]
  scaffold shop     --name "NAME" --sub "SUB" --interior s|c|b|n|w
  verify [--landmark SLUG] [--vehicle SLUG] [--vignette SLUG ...] [--all] [--all-vignettes]
         [--only CSV] [--no-build] [--summary] [--asan] [--android]
  geometry [--at X Z R] [--write-baseline] [--no-build] [--limit N]
                                            Z-fighting, missing / inside-out faces and ground holes
"""

import argparse
import json
import math
import os
import re
import struct
import subprocess
import sys
import time
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

AV_LIST = ["A12", "A11", "A10", "A9", "A8", "A7", "A6", "A5", "AMAD", "APARK", "ALEX", "A3", "A2", "A1"]
AV_SHORT = ["12AV", "11AV", "10AV", "9AV", "8AV", "7AV", "6AV", "5AV", "MAD", "PARK", "LEX", "3AV", "2AV", "1AV"]
AV_X0 = -440.0
AV_P = 176.0
ST_P = 76.0
ST_LO = 24
ST_HI = 72

BWAY_A = (264.0, -912.0)
BWAY_B = (616.0, 988.0)
BWAY_HW = 7.0


def av_x(i: int) -> float:
    return AV_X0 + AV_P * i


def st_z(n: int) -> float:
    return (47 - n) * ST_P


def av_hw(i: int) -> float:
    if i == 0:
        return 13.0
    if i == 9:
        return 11.0
    return 8.0


def st_hw(n: int) -> float:
    return 9.0 if n in (34, 42, 57, 59) else 6.0


def bway_x(z: float) -> float:
    return BWAY_A[0] + (BWAY_B[0] - BWAY_A[0]) * (z - BWAY_A[1]) / (BWAY_B[1] - BWAY_A[1])


def street_inset(st: int) -> int:
    # Must match streetInset() in roadmap.inl. Both ends of a block must fit the taper.
    if st < 33: return min(4, (33 - st) // 2)
    return 0 if st <= 65 else 1 if st <= 68 else 2 if st <= 70 else 4


def valid_block(i: int, n: int) -> bool:
    inset = max(street_inset(n), street_inset(n + 1))
    return ST_LO <= n < ST_HI and inset <= i < 13 - inset


TIP_X = 915.0
SOUTH_X = 590.0


def south_bank(z: float, east: bool) -> float:
    t = max(0., min(1., (z - st_z(32)) / (st_z(19) - st_z(32))))
    if t >= 1.0:
        return SOUTH_X
    width = .45 * math.sqrt(1 - t*t) + .55 * (1 - t*t*(3 - 2*t))
    bend = (65*math.sin(11*t + .8) + 28*math.sin(26*t) if east else 58*math.sin(13*t) - 42*math.sin(25*t))
    return SOUTH_X + ((1909.68524 if east else -478) - SOUTH_X)*width + math.sin(math.pi*t)*bend


def north_bank(z: float, east: bool) -> float:
    # Must match northWestBank()/northEastBank() in src/core/roadmap.inl.
    t = min(1.0, max(0.0, (st_z(65) - z) / (st_z(65) - st_z(78))))
    env = math.sin(math.pi * t) * (1.0 - 0.15 * t)
    if east:
        s = 0.36 * math.sqrt(max(0.0, 1.0 - t * t)) + 0.64 * (1.0 - t * t * (2.65 - 1.65 * t))
        wob = env * (88.0 * math.sin(math.pi * t * 1.45 - 0.65) - 62.0 * math.sin(math.pi * t * 3.05 + 0.85) + 28.0 * math.sin(math.pi * t * 5.2 - 0.4))
        return TIP_X + (1916.59375 - TIP_X) * s + wob
    s = 0.48 * math.sqrt(max(0.0, 1.0 - t * t)) + 0.52 * (1.0 - t * t * (3.0 - 2.0 * t))
    wob = env * (-72.0 * math.sin(math.pi * t * 1.75 + 0.45) + 46.0 * math.sin(math.pi * t * 3.35 - 0.75) - 24.0 * math.sin(math.pi * t * 5.8 + 0.3))
    return TIP_X + (-509.16455 - TIP_X) * s + wob


def core_special_at(i: int, n: int) -> str:
    A12, A11, A10, A9, A8, A7, A6, A5, AMAD, APARK, ALEX, A3, A2, A1 = range(14)
    if i == A10 and n in (46, 47): return "SKATE"
    if i in (A8, A7) and 42 <= n <= 46: return "TIMES"
    if i == A6 and n == 33: return "EMPIRE"
    if i == A7 and n == 34: return "HERALD"
    if i == A8 and n == 33: return "GARDEN"
    if i == A9 and n == 33: return "POST"
    if i == A6 and n in (40, 41): return "BRYANT"
    if i == A6 and 48 <= n <= 50: return "ROCK"
    if i == A6 and n == 53: return "MOMA"
    if i == A5 and n == 50: return "PATRICK"
    if i == APARK and n in (42, 43): return "CENTRAL"
    if i in (AMAD, APARK) and n == 45: return "HELMSLEY"
    if i == ALEX and n == 42: return "CHRYSLER"
    if i == ALEX and n == 53: return "CITICORP"
    if i == A6 and n == 58: return "PLAZA"
    if i == A7 and n == 56: return "CARNEGIE"
    if i == A9 and n in (40, 41): return "PORTAUTH"
    if i == A12 and 34 <= n <= 37: return "JAVITS"
    if i == APARK and n in (52, 53): return "LEVER"
    if i == A8 and n == 58: return "CIRCLE"
    if A8 <= i <= A6 and 59 <= n < 66: return "PARK"
    return ""


def district_of(i: int, n: int) -> str:
    cx = (av_x(i) + av_x(i + 1)) * 0.5
    if 4 <= i <= 6 and 59 <= n < 66:
        return "CENTRAL PARK"
    if n >= 72: return "NORTHWOOD PARK"
    if n >= 68: return "HAMILTON HEIGHTS"
    if n < 24: return "BATTERY PROMENADE"
    if 29 <= n <= 33 and 7 <= i < 10: return "LANTERN DISTRICT"
    if 29 <= n <= 33 and i < 3: return "HUDSON FREIGHT"
    if n < 33: return "SOUTH VILLAGE"
    if n > 59:
        return "UPPER SIDE"
    if cx < av_x(4):
        return "GARMENT DISTRICT" if n < 41 else "HELL'S KITCHEN"
    if cx < av_x(6):
        return "GARMENT DISTRICT" if n < 40 else "THEATER DISTRICT"
    if cx < av_x(9):
        return "MIDTOWN"
    return "TURTLE BAY" if (cx > av_x(11) and 40 < n < 51) else "MIDTOWN EAST"


def district_at_xz(x: float, z: float, y: float = 0.0) -> str:
    # Approximate twin of districtAt() in roadmap.inl plus Casino City bounds.
    if y < -1.0 and -1296.0 <= x <= -276.0 and 872.0 <= z <= 1060.0:
        return "PALISADE TUNNEL"
    if -2485.0 <= x <= -1386.0 and -2050.0 <= z <= -1460.0:
        return "CASINO CITY"
    if (-3048.0 < x < -2326.0 and -1468.0 < z < -792.0) or (-2326.0 <= x < -2164.0 and -900.0 < z < -792.0):
        return "GOLF CLUB"
    if x < -1270.0:
        return "PALISADE HEIGHTS, NJ"
    if abs(z + 760.0) < 16.0 and x < -98.0 and y > 4.0:
        return "HUDSON BRIDGE"
    if z <= st_z(78):
        return "HUDSON RIVER" if x < TIP_X else "EAST RIVER"
    if z >= st_z(19):
        return "HUDSON RIVER" if x < SOUTH_X else "EAST RIVER"
    sw = north_bank(z, False) if z < st_z(65) else south_bank(z, False) if z >= st_z(33) else -478.0
    se = north_bank(z, True) if z < st_z(65) else south_bank(z, True) if z >= st_z(33) else 1908.0
    if x > se:
        return "EAST RIVER"
    if x < sw:
        return "HUDSON PIERS" if (st_z(65) <= z <= st_z(32) and y > -1.0) else "HUDSON RIVER"
    if z < st_z(72) - st_hw(72):
        return "NORTHWOOD PARK"
    if z <= st_z(68):
        return "HAMILTON HEIGHTS"
    if 277.0 < x < 779.0 and -1420.0 <= z < -926.0:
        return "CENTRAL PARK"
    if z > st_z(24) + st_hw(24):
        return "BATTERY PROMENADE"
    if st_z(34) < z < st_z(29) and av_x(7) <= x < av_x(10):
        return "LANTERN DISTRICT"
    if st_z(34) < z < st_z(29) and av_x(0) < x < av_x(3):
        return "HUDSON FREIGHT"
    if z > st_z(33):
        return "SOUTH VILLAGE"
    if x < av_x(0) + 14.0:
        return "HUDSON PIERS"
    n = 47.0 - z / ST_P
    if n > 59.0:
        return "UPPER SIDE"
    if x < av_x(4):
        return "GARMENT DISTRICT" if n < 41.0 else "HELL'S KITCHEN"
    if x < av_x(6):
        return "GARMENT DISTRICT" if n < 40.0 else "THEATER DISTRICT"
    if x < av_x(9):
        return "MIDTOWN"
    return "TURTLE BAY" if (x > av_x(11) and 40.0 < n < 51.0) else "MIDTOWN EAST"


def parse_ext_landmarks():
    reg = ROOT / "src/world/ext/landmarks_registry.inc"
    out = []
    if not reg.exists():
        return out
    pat = re.compile(
        r'GRIDLOCK_EXT_LANDMARK\(\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*"([^"]*)"\s*,\s*(\d+)\s*\)'
    )
    for line in reg.read_text().splitlines():
        if line.lstrip().startswith("//"):
            continue
        m = pat.search(line)
        if m:
            out.append({
                "id": m.group(1),
                "slug": m.group(2),
                "av": AV_LIST.index(m.group(3)),
                "av_name": m.group(3),
                "st": int(m.group(4)),
                "av_span": int(m.group(5)),
                "st_span": int(m.group(6)),
                "label": m.group(7),
                "tier": int(m.group(8)),
            })
    return out


def parse_ext_vehicles():
    reg = ROOT / "src/entities/ext/vehicles_registry.inc"
    out = []
    if not reg.exists():
        return out
    pat = re.compile(r'GRIDLOCK_EXT_VEHICLE\(\s*(\w+)\s*,\s*(\w+)\s*,\s*"([^"]*)"\s*\)')
    for line in reg.read_text().splitlines():
        if line.lstrip().startswith("//"):
            continue
        m = pat.search(line)
        if m:
            out.append({"id": m.group(1), "slug": m.group(2), "path": m.group(3)})
    return out


def parse_ext_vignettes():
    reg = ROOT / "src/world/ext/vignettes_registry.inc"
    out = []
    if not reg.exists():
        return out
    pat = re.compile(
        r'GRIDLOCK_EXT_VIGNETTE\(\s*(\w+)\s*,\s*(\w+)\s*,\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(-?\d+(?:\.\d+)?)f?\s*,\s*(\d+(?:\.\d+)?)f?\s*\)'
    )
    for line in reg.read_text().splitlines():
        if line.lstrip().startswith("//"):
            continue
        m = pat.search(line)
        if m:
            out.append({
                "slug": m.group(1),
                "zone": m.group(2),
                "x": float(m.group(3)),
                "z": float(m.group(4)),
                "radius": float(m.group(5)),
            })
    return out


def scan_protected_points():
    occupied = {}
    files = [
        *(("places", ROOT / "src/gameplay" / n) for n in ("places.inl", "places.cpp")),
        *(("feature " + p.stem[3:], p) for p in sorted((ROOT / "src/gameplay/ext").glob("ft_*.inl"))),
        *(("player/refuge", ROOT / "src/gameplay" / n) for n in ("player.inl", "player.cpp", "skating.cpp", "police.cpp")),
        *(("missions", ROOT / "src/gameplay" / n) for n in ("missions.inl", "missions.cpp", "story.cpp", "cold_front.cpp", "side_jobs.cpp")),
    ]
    pat = re.compile(r'\{(-?\d+(?:\.\d+)?)f?,\s*(-?\d+(?:\.\d+)?)f?,\s*(-?\d+(?:\.\d+)?)f?\}')
    for tag, path in files:
        if not path.exists():
            continue
        for m in pat.finditer(path.read_text()):
            x, y, z = float(m.group(1)), float(m.group(2)), float(m.group(3))
            if abs(x) < 2000 and st_z(ST_HI) <= z <= st_z(ST_LO) and -5 <= y <= 80:
                i = math.floor((x - AV_X0) / AV_P)
                n = math.floor(47.0 - z / ST_P)
                if valid_block(i, n):
                    occupied.setdefault((i, n), []).append((tag, x, y, z))
    return occupied


def block_rect(i: int, n: int):
    x0 = av_x(i) + av_hw(i)
    x1 = av_x(i + 1) - av_hw(i + 1)
    z0 = st_z(n + 1) + st_hw(n + 1)
    z1 = st_z(n) - st_hw(n)
    return x0, x1, z0, z1


def has_broadway_cut(i: int, n: int) -> bool:
    if not (34 <= n <= 58):
        return False
    x0, x1, z0, z1 = block_rect(i, n)
    xa, xb = bway_x(z0), bway_x(z1)
    return max(xa, xb) + BWAY_HW > x0 and min(xa, xb) - BWAY_HW < x1


def has_bridge_viaduct(i: int, n: int) -> bool:
    return i in (0, 1) and n in (56, 57)


def resolve_av(token: str) -> int:
    t = token.strip().upper()
    if t in AV_LIST:
        return AV_LIST.index(t)
    if t in AV_SHORT:
        return AV_SHORT.index(t)
    raise SystemExit(f"ERROR: Unknown avenue '{token}'. Valid: {', '.join(AV_LIST[:13])}")


# ----------------------------------------------------------------------------
#  Pure-Python PPM -> PNG encoder & 2x2 Contact Sheet stitcher (stdlib only)
# ----------------------------------------------------------------------------
def read_ppm(path: Path):
    data = path.read_bytes()
    if not data.startswith(b"P6"):
        raise ValueError(f"Unsupported PPM format in {path}")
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
        raise ValueError(f"Unsupported PPM maxval {maxv}")
    idx += 1  # single whitespace byte after maxval
    rgb = data[idx:idx + w * h * 3]
    return w, h, rgb


def write_png(path: Path, w: int, h: int, rgb: bytes):
    def chunk(tag: bytes, payload: bytes) -> bytes:
        crc = zlib.crc32(tag + payload) & 0xFFFFFFFF
        return struct.pack(">I", len(payload)) + tag + payload + struct.pack(">I", crc)

    raw = bytearray()
    stride = w * 3
    for y in range(h):
        raw.append(0)  # filter type 0 (None)
        raw.extend(rgb[y * stride:(y + 1) * stride])
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(bytes(raw), 6)) + chunk(b"IEND", b"")
    path.write_bytes(png)


def convert_and_stitch(out_dir: Path):
    ppms = sorted(out_dir.glob("*.ppm"))
    if not ppms:
        return None
    imgs = []
    for p in ppms:
        w, h, rgb = read_ppm(p)
        png_path = p.with_suffix(".png")
        write_png(png_path, w, h, rgb)
        imgs.append((p.stem, w, h, rgb))
    # Stitch up to 4 images into a 2x2 contact sheet
    w, h = imgs[0][1], imgs[0][2]
    cols = 2 if len(imgs) >= 2 else 1
    rows = (min(4, len(imgs)) + cols - 1) // cols
    pad = 8
    sw = cols * w + (cols + 1) * pad
    sh = rows * h + (rows + 1) * pad
    canvas = bytearray(b"\x14\x14\x18" * (sw * sh))
    for idx, (_, iw, ih, rgb) in enumerate(imgs[:4]):
        if iw != w or ih != h:
            continue
        r, c = divmod(idx, cols)
        ox = pad + c * (w + pad)
        oy = pad + r * (h + pad)
        for y in range(h):
            src0 = y * w * 3
            dst0 = ((oy + y) * sw + ox) * 3
            canvas[dst0:dst0 + w * 3] = rgb[src0:src0 + w * 3]
    sheet = out_dir / "contact_sheet.png"
    write_png(sheet, sw, sh, bytes(canvas))
    return sheet


# ----------------------------------------------------------------------------
#  Commands
# ----------------------------------------------------------------------------
def cmd_map(args):
    ext_lms = parse_ext_landmarks()
    ext_by_cell = {}
    for d in ext_lms:
        for di in range(d["av_span"]):
            for dn in range(d["st_span"]):
                ext_by_cell[(d["av"] + di, d["st"] + dn)] = "*" + d["slug"][:5]
    protected = scan_protected_points()

    print("GRIDLOCK '02 — Midtown Block Map (Legend: '.'=free, '!'=has pickup/mission, '~'=Broadway cut, '='=57th viaduct, '*'=ext landmark)")
    print("ST  " + " ".join(f"{AV_LIST[i]:<7}" for i in range(13)))
    free_clean = 0
    free_list = []
    for n in range(ST_HI - 1, ST_LO - 1, -1):
        row = [f"{n:<3}"]
        for i in range(13):
            if not valid_block(i, n):
                row.append("       ")
                continue
            dist = district_of(i, n)
            if args.district and args.district.upper() not in dist:
                row.append("       ")
                continue
            cs = core_special_at(i, n)
            es = ext_by_cell.get((i, n), "")
            if cs:
                cell = cs[:7] if not args.free_only else "   -   "
            elif es:
                cell = es[:7] if not args.free_only else "   *   "
            else:
                flags = ""
                if (i, n) in protected:
                    flags += "!"
                if has_broadway_cut(i, n):
                    flags += "~"
                if has_bridge_viaduct(i, n):
                    flags += "="
                if not flags:
                    free_clean += 1
                    free_list.append((AV_LIST[i], n, dist))
                cell = "." if not flags else f".{flags}"
            row.append(f"{cell:<7}")
        print(" ".join(row))
    print(f"\nClean conflict-free blocks ('.'): {free_clean} | Registered ext landmarks: {len(ext_lms)} | Registered ext vehicles: {len(parse_ext_vehicles())}")


def _block_report(i: int, n: int, ext_lms, protected_map):
    x0, x1, z0, z1 = block_rect(i, n)
    pad_w = (x1 - x0) - 10.4
    pad_d = (z1 - z0) - 10.4
    cx, cz = (x0 + x1) * 0.5, (z0 + z1) * 0.5
    cs = core_special_at(i, n)
    es = [d for d in ext_lms if d["av"] <= i < d["av"] + d["av_span"] and d["st"] <= n < d["st"] + d["st_span"]]
    protected = protected_map.get((i, n), [])
    bway = has_broadway_cut(i, n)
    bridge = has_bridge_viaduct(i, n)
    reasons = []
    if cs:
        reasons.append(f"core:{cs}")
    if es:
        reasons.append(f"ext:{es[0]['slug']}")
    if bway:
        reasons.append("broadway")
    if bridge:
        reasons.append("viaduct")
    if protected:
        reasons.append(f"pts:{len(protected)}")
    return {
        "i": i, "n": n, "dist": district_of(i, n),
        "x0": x0, "x1": x1, "z0": z0, "z1": z1,
        "pad_w": pad_w, "pad_d": pad_d, "cx": cx, "cz": cz,
        "cs": cs, "es": es, "protected": protected,
        "bway": bway, "bridge": bridge, "reasons": reasons,
        "safe": len(reasons) == 0,
    }


def _print_block_verbose(info: dict):
    i, n = info["i"], info["n"]
    print(f"=== Block ({AV_LIST[i]}, {n}) : {AV_SHORT[i]}..{AV_SHORT[i+1]}, {n}th..{n+1}th St ===")
    print(f"  District:       {info['dist']}")
    print(f"  Kerb bounds:    x=[{info['x0']:.1f}, {info['x1']:.1f}] ({info['x1']-info['x0']:.1f}m), z=[{info['z0']:.1f}, {info['z1']:.1f}] ({info['z1']-info['z0']:.1f}m)")
    print(f"  Safe pad (5.2m): {info['pad_w']:.1f}m (E-W) x {info['pad_d']:.1f}m (N-S), center=({info['cx']:.1f}, {info['cz']:.1f})")
    print(f"  Core landmark:  {info['cs'] or 'NONE'}")
    print(f"  Ext landmark:   {info['es'][0]['slug'] if info['es'] else 'NONE'}")
    print(f"  Broadway cut:   {'YES (avoid or handle split pad!)' if info['bway'] else 'No'}")
    print(f"  57th viaduct:   {'YES (overhead bridge deck!)' if info['bridge'] else 'No'}")
    print(f"  Gameplay pts:   {len(info['protected'])}")
    for tag, x, y, z in info["protected"][:8]:
        print(f"    - [{tag}] ({x:.1f}, {y:.1f}, {z:.1f})")
    print(f"  VERDICT:        {'SAFE & CLEAR FOR NEW LANDMARK' if info['safe'] else 'CAUTION / BLOCKED (see above)'}")


def cmd_check_block(args):
    i = resolve_av(args.av)
    n = int(args.st)
    if not valid_block(i, n):
        raise SystemExit(f"ERROR: Block ({args.av}, {n}) is outside the playable Manhattan grid.")
    info = _block_report(i, n, parse_ext_landmarks(), scan_protected_points())
    _print_block_verbose(info)
    if not info["safe"]:
        sys.exit(2)


def cmd_check_blocks(args):
    ext_lms = parse_ext_landmarks()
    protected_map = scan_protected_points()
    any_blocked = False
    for token in args.blocks:
        if ":" not in token:
            raise SystemExit(f"ERROR: Invalid block token '{token}'. Expected AV:ST (e.g. A11:41).")
        av_s, st_s = token.split(":", 1)
        i = resolve_av(av_s)
        try:
            n = int(st_s)
        except ValueError:
            raise SystemExit(f"ERROR: Invalid street number in '{token}'.")
        if not valid_block(i, n):
            any_blocked = True
            if args.compact:
                print(f"{AV_LIST[i]+':'+str(n):<9} INVALID outside Manhattan grid")
            else:
                print(f"=== Block ({AV_LIST[i]}, {n}): OUTSIDE PLAYABLE GRID ===")
            continue
        info = _block_report(i, n, ext_lms, protected_map)
        if not info["safe"]:
            any_blocked = True
        if args.compact:
            status = "SAFE" if info["safe"] else "BLOCKED"
            extra = f"  reasons={','.join(info['reasons'])}" if info["reasons"] else ""
            print(
                f"{AV_LIST[i]+':'+str(n):<9} {status:<7} {info['dist']:<18} "
                f"pad={info['pad_w']:.1f}x{info['pad_d']:.1f}m center=({info['cx']:.1f},{info['cz']:.1f}){extra}"
            )
        else:
            _print_block_verbose(info)
    if any_blocked:
        sys.exit(2)


def cmd_probe(args):
    vals = args.coords
    if len(vals) < 2 or len(vals) % 2 != 0:
        raise SystemExit("ERROR: Provide pairs of coordinates: probe <X> <Z> [X2 Z2 ...]")
    bin_path = ROOT / "linux/build/gridlock"
    if not bin_path.exists():
        raise SystemExit(f"ERROR: Binary not found: {bin_path}. Build first with ./linux/build.sh --dev")
    cmd = [str(bin_path), "--headless", "--no-audio"]
    pairs = []
    for k in range(0, len(vals), 2):
        x, z = float(vals[k]), float(vals[k + 1])
        pairs.append((x, z))
        cmd.extend(["--probe-point", f"{x:g},{z:g}"])

    res = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if res.returncode != 0:
        env = os.environ.copy()
        env["LIBGL_ALWAYS_SOFTWARE"] = "1"
        res = subprocess.run(cmd, cwd=ROOT, env=env, capture_output=True, text=True)
    if res.returncode != 0:
        sys.stderr.write(res.stdout[-1500:])
        sys.stderr.write(res.stderr[-1500:])
        raise SystemExit(res.returncode)

    probes = []
    for line in res.stdout.splitlines():
        if line.startswith("PROBE_JSON:"):
            raw = line.split("PROBE_JSON:", 1)[1].strip()
            probes.append(json.loads(raw))
    if not probes:
        raise SystemExit("ERROR: Binary returned no PROBE_JSON output (does it support --probe-point?).")

    for idx, p in enumerate(probes):
        if args.json:
            print(json.dumps(p))
            continue
        x = p.get("x", pairs[idx][0] if idx < len(pairs) else 0.0)
        z = p.get("z", pairs[idx][1] if idx < len(pairs) else 0.0)
        print(f"=== Probe ({x:.1f}, {z:.1f}) ===")
        for k, v in p.items():
            if k in ("x", "z"):
                continue
            print(f"  {k:<16} {v}")


def validate_slug(slug: str):
    if not re.match(r"^[a-z][a-z0-9_]{1,28}$", slug):
        raise SystemExit(f"ERROR: Invalid slug '{slug}'. Use lowercase letters, digits, underscores (2-29 chars).")


def cmd_scaffold_landmark(args):
    validate_slug(args.slug)
    i = resolve_av(args.av)
    n = int(args.st)
    if not valid_block(i, n):
        raise SystemExit("ERROR: Block outside the playable Manhattan grid.")
    if core_special_at(i, n):
        raise SystemExit(f"ERROR: Block ({AV_LIST[i]}, {n}) is a built-in landmark ({core_special_at(i, n)}). Pick a free block.")
    for d in parse_ext_landmarks():
        if d["slug"] == args.slug:
            raise SystemExit(f"ERROR: Landmark slug '{args.slug}' already exists.")
        if d["av"] <= i < d["av"] + d["av_span"] and d["st"] <= n < d["st"] + d["st_span"]:
            raise SystemExit(f"ERROR: Block ({AV_LIST[i]}, {n}) is already claimed by ext landmark '{d['slug']}'.")

    enum_id = "BK_EXT_" + args.slug.upper()
    out_file = ROOT / f"src/world/ext/lm_{args.slug}.inl"
    if out_file.exists():
        raise SystemExit(f"ERROR: {out_file} already exists.")

    template = f"""// ============================================================================
//  Extension Landmark: {args.name}
//  Block: ({AV_LIST[i]}, {n}) — {AV_SHORT[i]} to {AV_SHORT[i+1]}, {n}th to {n+1}th St
// ============================================================================

inline static vec4 lm_{args.slug}_tSign;

void lm_{args.slug}_paint() {{
  auto &A = gAtlas;
  lm_{args.slug}_tSign = A.add(512, 96, [](Paint &p) {{
    p.all(0xc9bfa8);
    p.frame(0x6e6556, 5, 4);
    p.text("{args.name.upper()}", F_COPPER, 42, 256, 54, 0x24201c, 470);
  }});
}}

void lm_{args.slug}_build(const Block &b, bool nr) {{
  const ExtPad pad = extBlockBase(b, nr, 5.2f);

  // Main building volume (replace with your custom Fall 2002 NYC architecture!)
  extFacadeBox(pad.x0 + 2.f, pad.x1 - 2.f, pad.z0 + 2.f, pad.z1 - 2.f,
               CURB, CURB + 26.f, 0x9c6248, M_BRICK, 1, 0xc8bfa8, b.id + 5, nr, 4.4f);

  // Entrance sign facing south street
  sign({{pad.cx - 7.f, CURB + 4.8f, pad.z1 - 1.85f}}, {{14.f, 0, 0}}, {{0, 2.0f, 0}}, lm_{args.slug}_tSign);

  if (nr) {{
    extRooftopKit(pad.x0 + 3.f, pad.x1 - 3.f, pad.z0 + 3.f, pad.z1 - 3.f, CURB + 26.f, b.id + 17, nr);
    extWarmLight({{pad.cx, CURB + 4.0f, pad.z1 - 0.5f}}, 14.f);
  }}
}}
"""
    out_file.write_text(template)
    reg = ROOT / "src/world/ext/landmarks_registry.inc"
    with reg.open("a") as f:
        f.write(f'GRIDLOCK_EXT_LANDMARK({enum_id}, {args.slug}, {AV_LIST[i]}, {n}, 1, 1, "{args.name.upper()}", {args.tier})\n')
    inc = ROOT / "src/world/ext/landmarks_includes.inc"
    with inc.open("a") as f:
        f.write(f'#include "world/ext/lm_{args.slug}.inl"\n')
    print(f"Scaffolded landmark '{args.slug}' at ({AV_LIST[i]}, {n}):")
    print(f"  File:     {out_file.relative_to(ROOT)}")
    print(f"  Registry: {reg.relative_to(ROOT)}")
    print(f"  Next:     Edit {out_file.relative_to(ROOT)}, then run:")
    print(f"            python3 tools/gridlock_kit.py verify --landmark {args.slug}")


def cmd_scaffold_vehicle(args):
    validate_slug(args.slug)
    bases = {
        "sedan":   ("VK_SEDAN",   "AUDIO_SEDAN",   "FEEL_SEDAN",   "HULL_SEDAN",   "sedan",   "{2.64f, .62f, .97f}, .80f, .33f, .22f, 1.56f, -1.42f, .80f, 1650, 150, 52"),
        "compact": ("VK_COMPACT", "AUDIO_COMPACT", "FEEL_COMPACT", "HULL_HATCH",   "compact", "{1.95f, .66f, .84f}, .80f, .29f, .18f, 1.22f, -1.20f, .72f, 1020, 82, 46"),
        "sport":   ("VK_SPORT",   "AUDIO_SPORT",   "FEEL_SPORT",   "HULL_SPORT",   "sport",   "{2.22f, .50f, .95f}, .64f, .33f, .27f, 1.36f, -1.24f, .81f, 1420, 320, 76"),
        "muscle":  ("VK_MUSCLE",  "AUDIO_MUSCLE",  "FEEL_MUSCLE",  "HULL_MUSCLE",  "muscle",  "{2.46f, .56f, .97f}, .74f, .34f, .26f, 1.44f, -1.36f, .80f, 1610, 290, 68"),
        "suv":     ("VK_SUV",     "AUDIO_SUV",     "FEEL_SUV",     "HULL_SUV",     "suv",     "{2.52f, .82f, 1.02f}, 1.06f, .40f, .26f, 1.52f, -1.50f, .86f, 2480, 220, 48"),
        "limo":    ("VK_LIMO",    "AUDIO_LIMO",    "FEEL_LIMO",    "HULL_LIMO",    "limo",    "{4.05f, .62f, .97f}, .80f, .34f, .23f, 2.95f, -2.75f, .80f, 2700, 190, 46"),
        "van":     ("VK_VAN",     "AUDIO_VAN",     "FEEL_VAN",     "HULL_VAN",     "van",     "{2.72f, .98f, 1.00f}, 1.18f, .36f, .22f, 1.74f, -1.62f, .84f, 2400, 135, 42"),
        "truck":   ("VK_TRUCK",   "AUDIO_TRUCK",   "FEEL_TRUCK",   "HULL_TRUCK",   "truck",   "{3.75f, 1.45f, 1.14f}, 1.75f, .44f, .28f, 2.30f, -2.20f, .95f, 5200, 165, 34"),
        "bus":     ("VK_BUS",     "AUDIO_BUS",     "FEEL_BUS",     "HULL_BUS",     "bus",     "{5.65f, 1.42f, 1.27f}, 1.68f, .48f, .30f, 4.15f, -2.90f, 1.10f, 12500, 210, 27"),
    }
    if args.base not in bases:
        raise SystemExit(f"ERROR: Unknown base '{args.base}'. Choose from: {', '.join(bases)}")
    for v in parse_ext_vehicles():
        if v["slug"] == args.slug:
            raise SystemExit(f"ERROR: Vehicle slug '{args.slug}' already exists.")

    vk_base, aud, feel, hull, bfn, dims = bases[args.base]
    enum_id = "VK_" + args.slug.upper()
    out_file = ROOT / f"src/entities/ext/veh_{args.slug}.inl"
    if out_file.exists():
        raise SystemExit(f"ERROR: {out_file} already exists.")

    template = f"""// ============================================================================
//  Extension Vehicle: {args.name} ({enum_id})
//  Base chassis: {args.base}
// ============================================================================

namespace veh_ext_{args.slug} {{

inline vec4 tDecal;

inline VehSpec spec() {{
  return {{
      "{args.name}",
      VC_CAR,
      {dims},
      .98f, .90f, .58f, .55f, 0.0f, 4,
      {{.15f, .65f, -.38f}}, {{.30f, 0, -1.55f}}, 18000
  }};
}}

inline VehExtMeta meta() {{
  VehExtMeta m;
  m.slug = "{args.slug}";
  m.audioBase = {aud};
  m.feelPreset = {feel};
  m.hullPreset = {hull};
  m.paintMode = PAINT_CIVIL;
  m.wheels[0] = WPR_COVER;
  m.wheelCount = 1;
  m.suspTravel = 0.24f;
  m.hornPitch = 1.0f;
  m.towLabel = "{args.name} Skitch";
  // Rolling weights are normalized inside each category (civilian/taxi/work/emergency)
  // and parkedWeight also drives NJ/pier/Casino parking lots automatically.
  m.spawn.cityWeight = 5.0f;
  m.spawn.hellsWeight = 6.0f;
  m.spawn.njWeight = 7.5f;
  m.spawn.parkedWeight = 0.12f;
  return m;
}}

inline void paintSigns() {{
  tDecal = gAtlas.add(384, 96, [](Paint &p) {{
    p.all(0xf2f0e8);
    p.text("{args.name.upper()}", F_COND, 44, 192, 48, 0x1a222a, 350);
  }});
}}

template <class CarBuildT>
inline CarDef makeDef() {{
  CarDef d = CarBuildT::defOf({vk_base});
  const VehSpec s = spec();
  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.ra = s.wheelR + .055f;
  return d;
}}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {{
  b.{bfn}();
  // Add custom Fall 2002 NYC trim, roof racks, lightbars, boxes, or decals via MB(&b.o.body)!
}}

}}  // namespace veh_ext_{args.slug}
"""
    out_file.write_text(template)
    reg = ROOT / "src/entities/ext/vehicles_registry.inc"
    with reg.open("a") as f:
        f.write(f'GRIDLOCK_EXT_VEHICLE({enum_id}, {args.slug}, "entities/ext/veh_{args.slug}.inl")\n')
    inc = ROOT / "src/entities/ext/vehicles_includes.inc"
    with inc.open("a") as f:
        f.write(f'#include "entities/ext/veh_{args.slug}.inl"\n')
    print(f"Scaffolded vehicle '{args.slug}' ({enum_id}) based on {args.base}:")
    print(f"  File:     {out_file.relative_to(ROOT)}")
    print(f"  Registry: {reg.relative_to(ROOT)}")
    print(f"  Next:     Edit {out_file.relative_to(ROOT)}, then run:")
    print(f"            python3 tools/gridlock_kit.py verify --vehicle {args.slug} --asan")


def cmd_scaffold_vignette(args):
    validate_slug(args.slug)
    zones = {"block": "VZ_BLOCK", "park": "VZ_PARK", "shore": "VZ_SHORE", "east": "VZ_EAST", "jersey": "VZ_JERSEY", "north": "VZ_NORTH", "south": "VZ_SOUTH"}
    if args.zone == "south":
        if not st_z(33) <= args.z < st_z(19):
            raise SystemExit("ERROR: Outside the southern headland.")
        west, east = south_bank(args.z, False), south_bank(args.z, True)
        # Tiles own their northern edge and exclude their southern edge.
        row = math.ceil(47 - args.z / ST_P) - 1
        inset = street_inset(row)
        if not west <= args.x < east or (row >= ST_LO and av_x(inset) <= args.x < av_x(13-inset)):
            raise SystemExit("ERROR: South anchor must be on the shore or in the park, outside the street grid.")
        print(f"Southern banks at z={args.z}: {west:.2f} .. {east:.2f}")
    if args.zone == "north":
        if not st_z(78) <= args.z < st_z(65):
            raise SystemExit("ERROR: Outside the northern headland.")
        west, east = north_bank(args.z, False), north_bank(args.z, True)
        row = math.floor(47 - args.z / ST_P)
        inset = street_inset(row + 1)
        if not west <= args.x <= east or (row < ST_HI and av_x(inset) <= args.x < av_x(13-inset)):
            raise SystemExit("ERROR: North anchor must be on the shore or in the woods, outside the street grid.")
        print(f"Northern banks at z={args.z}: {west:.2f} .. {east:.2f}")
    if args.zone not in zones:
        raise SystemExit(f"ERROR: Unknown zone '{args.zone}'. Choose from: {', '.join(zones)}")
    out_file = ROOT / f"src/world/ext/vig_{args.slug}.inl"
    if out_file.exists():
        raise SystemExit(f"ERROR: {out_file} already exists.")

    template = f"""// ============================================================================
//  Extension Street Vignette: {args.slug}
//  Zone: {zones[args.zone]} at ({args.x:.1f}, {args.z:.1f}), radius {args.radius:.1f}m
// ============================================================================

inline static vec4 vig_{args.slug}_tSign;

void vig_{args.slug}_paint() {{
  vig_{args.slug}_tSign = gAtlas.add(256, 96, [](Paint &p) {{
    p.all(0x2a3a30);
    p.frame(0xd8c89c, 4, 3);
    p.text("{args.slug.replace('_', ' ').upper()}", F_COND, 32, 128, 48, 0xf6f0dc, 230);
  }});
}}

void vig_{args.slug}_build(bool nr) {{
  const float ax = {args.x:.2f}f, az = {args.z:.2f}f;
  const float gy = terrainY(ax, az) + CURB;
  extGrindLedge({{ax - 2.5f, gy, az - 0.6f}}, {{ax + 2.5f, gy + 0.52f, az + 0.6f}}, 0x989086, 0x5c6268, "{args.slug} Ledge", nr);
  if (nr) {{
    prop(PR_BENCH, {{ax, gy, az + 1.8f}}, 0);
    prop(PR_LANTERN, {{ax + 3.2f, gy, az}}, 0);
    extWarmLight({{ax + 3.2f, gy + 3.4f, az}}, 12.f);
  }}
}}
"""
    out_file.write_text(template)
    reg = ROOT / "src/world/ext/vignettes_registry.inc"
    with reg.open("a") as f:
        f.write(f"GRIDLOCK_EXT_VIGNETTE({args.slug}, {zones[args.zone]}, {args.x:.2f}f, {args.z:.2f}f, {args.radius:.1f}f)\n")
    inc = ROOT / "src/world/ext/vignettes_includes.inc"
    with inc.open("a") as f:
        f.write(f'#include "world/ext/vig_{args.slug}.inl"\n')
    print(f"Scaffolded vignette '{args.slug}' in {zones[args.zone]} at ({args.x}, {args.z}):")
    print(f"  File:     {out_file.relative_to(ROOT)}")
    print(f"  Next:     Edit {out_file.relative_to(ROOT)}, then run:")
    print(f"            python3 tools/gridlock_kit.py verify --vignette {args.slug}")


def cmd_scaffold_shop(args):
    if args.interior not in ("s", "c", "b", "n", "w"):
        raise SystemExit("ERROR: --interior must be one of s, c, b, n, w")
    shops_file = ROOT / "src/world/ext/shops_ext.inc"
    line = (
        f'{{"{args.name.upper()}", "{args.sub.upper()}", {args.bg}, {args.fg}, {args.trim}, '
        f'{args.font}, {args.awning}, "{args.neon.upper()}", {args.neon_col}, \'{args.interior}\'}},\n'
    )
    with shops_file.open("a") as f:
        f.write(line)
    print(f"Added shop to {shops_file.relative_to(ROOT)}:")
    print(f"  {line.strip()}")


def _strip_cpp_comments_and_strings(text: str) -> str:
    """Replace comments and string literals with spaces while preserving newlines."""
    out = []
    i = 0
    n = len(text)
    while i < n:
        ch = text[i]
        nxt = text[i + 1:i + 2]
        if ch == "/" and nxt == "/":
            while i < n and text[i] != "\n":
                i += 1
        elif ch == "/" and nxt == "*":
            i += 2
            while i + 1 < n and not (text[i] == "*" and text[i + 1] == "/"):
                if text[i] == "\n":
                    out.append("\n")
                i += 1
            i += 2
        elif ch == '"':
            out.append('"')
            i += 1
            while i < n and text[i] != '"':
                if text[i] == "\\" and i + 1 < n:
                    if text[i + 1] == "\n":
                        out.append("\n")
                    i += 2
                    continue
                if text[i] == "\n":
                    out.append("\n")
                i += 1
            out.append('"')
            i += 1
        else:
            out.append(ch)
            i += 1
    return "".join(out)


def _git_show(rel_path: str):
    res = subprocess.run(["git", "show", f"HEAD:{rel_path}"], cwd=ROOT, capture_output=True, text=True)
    return res.stdout if res.returncode == 0 else None


def _extract_vk_base_enums(text: str):
    m = re.search(r"enum\s+VehKind\s*\{([^}]*)\}", text)
    if not m:
        return []
    body = _strip_cpp_comments_and_strings(m.group(1))
    out = []
    for line in body.splitlines():
        s = line.strip()
        if not s or s.startswith("#"):
            continue
        for part in s.split(","):
            tok = part.strip().split("=")[0].strip()
            if tok.startswith("VK_") and tok != "VK_N":
                out.append(tok)
    return out


def _extract_bk_base_enums(text: str):
    m = re.search(r"enum\s+Special\s*\{([^}]*)\}", text)
    if not m:
        return []
    body = _strip_cpp_comments_and_strings(m.group(1))
    out = []
    for line in body.splitlines():
        s = line.strip()
        if not s or s.startswith("#"):
            continue
        for part in s.split(","):
            tok = part.strip().split("=")[0].strip()
            if tok.startswith("BK_"):
                if tok == "BK_EXT_START":
                    return out
                out.append(tok)
    return out


def _extract_save_keys_and_version(text: str):
    clean = _strip_cpp_comments_and_strings(text)
    vm = re.search(r"static\s+const\s+int\s+VERSION\s*=\s*(\d+)\s*;", clean)
    version = int(vm.group(1)) if vm else None
    keys = re.findall(r'\bv\.(?:set|num|row|cars|names)\(\s*"([^"]+)"', text)
    return version, keys


def _check_linux_headers(errors: list):
    angle_bad = re.compile(r'#\s*include\s*[<"](SDL|X11/|wayland|linux/|sys/epoll)')
    linux_cond = re.compile(r"__linux__")
    src_root = ROOT / "src"
    for p in sorted(src_root.rglob("*")):
        if not p.is_file() or p.suffix not in (".inl", ".h", ".hpp", ".inc", ".cpp", ".c"):
            continue
        # Track simple preprocessor #if/#elif/#else/#endif stack for __linux__ guards.
        stack = []
        for lineno, raw in enumerate(p.read_text(errors="replace").splitlines(), 1):
            st = raw.strip()
            if re.match(r"#\s*(if|ifdef|ifndef)\b", st):
                stack.append(bool(linux_cond.search(st)) and "ANDROID" not in st)
                continue
            if re.match(r"#\s*elif\b", st):
                if stack:
                    stack[-1] = bool(linux_cond.search(st)) and "ANDROID" not in st
                continue
            if re.match(r"#\s*else\b", st):
                if stack:
                    stack[-1] = False
                continue
            if re.match(r"#\s*endif\b", st):
                if stack:
                    stack.pop()
                continue
            if st.startswith("//"):
                continue
            m = angle_bad.search(st)
            if not m:
                continue
            # Allow `linux/compat_*.h` or `linux/linux_main.cpp` only inside an explicit __linux__ guard.
            if '"linux/' in st and any(stack):
                continue
            errors.append(f"Linux-only header in {p.relative_to(ROOT)}:{lineno}: {st}")


def _check_registries(errors: list):
    specs = [
        ("landmarks", ROOT / "src/world/ext/landmarks_registry.inc", ROOT / "src/world/ext/landmarks_includes.inc",
         re.compile(r'GRIDLOCK_EXT_LANDMARK\(\s*(\w+)\s*,\s*(\w+)\s*,'), lambda slug: f"world/ext/lm_{slug}.inl"),
        ("vehicles", ROOT / "src/entities/ext/vehicles_registry.inc", ROOT / "src/entities/ext/vehicles_includes.inc",
         re.compile(r'GRIDLOCK_EXT_VEHICLE\(\s*(\w+)\s*,\s*(\w+)\s*,\s*"([^"]+)"\s*\)'), None),
        ("vignettes", ROOT / "src/world/ext/vignettes_registry.inc", ROOT / "src/world/ext/vignettes_includes.inc",
         re.compile(r'GRIDLOCK_EXT_VIGNETTE\(\s*(\w+)\s*,'), lambda slug: f"world/ext/vig_{slug}.inl"),
    ]
    inc_pat = re.compile(r'#\s*include\s*"([^"]+)"')
    for label, reg_path, inc_path, entry_pat, path_fn in specs:
        if not reg_path.exists() or not inc_path.exists():
            errors.append(f"Missing {label} registry or includes file: {reg_path.relative_to(ROOT)}")
            continue
        includes = set(inc_pat.findall(inc_path.read_text(errors="replace")))
        seen_slugs = set()
        seen_ids = set()
        for lineno, line in enumerate(reg_path.read_text(errors="replace").splitlines(), 1):
            if line.lstrip().startswith("//"):
                continue
            m = entry_pat.search(line)
            if not m:
                continue
            if label == "vignettes":
                enum_id, slug, inc_rel = None, m.group(1), path_fn(m.group(1))
            elif label == "vehicles":
                enum_id, slug, inc_rel = m.group(1), m.group(2), m.group(3)
            else:
                enum_id, slug, inc_rel = m.group(1), m.group(2), path_fn(m.group(2))
            if slug in seen_slugs:
                errors.append(f"Duplicate {label} slug '{slug}' in {reg_path.relative_to(ROOT)}:{lineno}")
            seen_slugs.add(slug)
            if enum_id is not None:
                if enum_id in seen_ids:
                    errors.append(f"Duplicate {label} enum '{enum_id}' in {reg_path.relative_to(ROOT)}:{lineno}")
                seen_ids.add(enum_id)
            if inc_rel not in includes:
                errors.append(f"{label} '{slug}' missing #include \"{inc_rel}\" in {inc_path.relative_to(ROOT)}")
            if not (ROOT / "src" / inc_rel).exists():
                errors.append(f"{label} '{slug}' missing file src/{inc_rel}")


def _check_ext_vec4_statics(errors: list):
    # Track brace depth; flag `vec4 foo;` / `vec4 foo = ...;` at file, namespace, or struct scope
    # without `static` / `inline static` / `constexpr`.
    decl_pat = re.compile(r"\bvec4\s+([A-Za-z_]\w*)\b")
    scope_open_pat = re.compile(r"\b(namespace|struct|class)\b")
    files = sorted((ROOT / "src/world/ext").glob("lm_*.inl")) + sorted((ROOT / "src/world/ext").glob("vig_*.inl"))
    for p in files:
        raw_lines = p.read_text(errors="replace").splitlines()
        clean = _strip_cpp_comments_and_strings("\n".join(raw_lines)).splitlines()
        # Scope stack: entries are "ns" (namespace/struct/class) or "fn" (function/block)
        scopes = []
        pending_scope = None
        for lineno, line in enumerate(clean, 1):
            st = line.strip()
            if pending_scope is None and st:
                if scope_open_pat.search(st) and "{" in st:
                    pending_scope = None
                elif scope_open_pat.search(st) and not st.endswith(";"):
                    pending_scope = "ns"
            in_fn = "fn" in scopes
            if not in_fn and "vec4" in st:
                # Ignore function declarations/definitions (e.g. `void foo(vec4 uv)`) and qualified statics
                is_static = bool(re.search(r"\b(static|constexpr)\b", st))
                is_fn_sig = "(" in st and ")" in st and (re.search(r"\bvec4\s+\w+\s*\(", st) or re.search(r"\([^)]*\bvec4\s+\w+", st))
                is_using = st.startswith("using ") or st.startswith("typedef ")
                if not is_static and not is_fn_sig and not is_using:
                    m = decl_pat.search(st)
                    if m and (";" in st or "=" in st or "," in st):
                        # Double check it's not a local inside an inline lambda/function opened on the same line
                        if "{" not in st.split("vec4", 1)[0]:
                            errors.append(f"Non-static vec4 '{m.group(1)}' in {p.relative_to(ROOT)}:{lineno} (use `inline static vec4`)")
            # Update brace stack character by character
            for idx, ch in enumerate(st):
                if ch == "{":
                    prefix = st[:idx]
                    if pending_scope == "ns" or (scope_open_pat.search(prefix) and not re.search(r"\([^)]*\)\s*$", prefix)):
                        scopes.append("ns")
                        pending_scope = None
                    else:
                        scopes.append("fn")
                elif ch == "}" and scopes:
                    scopes.pop()


def _check_enum_compat(errors: list):
    # VK_CAB..VK_BMX
    cur_vh = (ROOT / "src/entities/vehicle_types.h").read_text(errors="replace")
    old_vh = _git_show("src/entities/vehicle_types.h")
    cur_vk = _extract_vk_base_enums(cur_vh)
    if len(cur_vk) != 15 or cur_vk[0] != "VK_CAB" or cur_vk[14] != "VK_BMX":
        errors.append(f"Built-in VehKind must keep VK_CAB..VK_BMX at indices 0..14 (found {len(cur_vk)}: {cur_vk[:3]}..{cur_vk[-2:]})")
    if old_vh is not None:
        old_vk = _extract_vk_base_enums(old_vh)
        if old_vk and cur_vk != old_vk:
            errors.append(f"Built-in VK_* enum changed vs HEAD! old={old_vk} new={cur_vk}")

    # BK_* before BK_EXT_START
    cur_rm = (ROOT / "src/core/roadmap.inl").read_text(errors="replace")
    old_rm = _git_show("src/core/roadmap.inl")
    cur_bk = _extract_bk_base_enums(cur_rm)
    if old_rm is not None:
        old_bk = _extract_bk_base_enums(old_rm)
        if old_bk and cur_bk != old_bk:
            errors.append(f"Built-in BK_* enum changed or reordered vs HEAD! old={old_bk} new={cur_bk}")


def _check_features(errors: list):
    ext = ROOT / "src/gameplay/ext"
    reg = (ext / "features_registry.inc").read_text(errors="replace")
    types = re.findall(r"^GRIDLOCK_FEATURE\(\s*(\w+)\s*,\s*(\w+)\s*\)", reg, re.M)
    includes = re.findall(r'^#include "gameplay/ext/(ft_\w+\.inl)"', (ext / "features_includes.inc").read_text(errors="replace"), re.M)
    text = {p.name: p.read_text(errors="replace") for p in ext.glob("ft_*.inl")}
    for name in sorted(set(text) ^ set(includes)):
        errors.append(f"src/gameplay/ext/{name} and features_includes.inc do not agree")
    for name, body in text.items():
        for t in re.findall(r"^struct (\w+)(?: final)? : (?:public )?Feature\b", body, re.M):
            if t not in [q[0] for q in types]:
                errors.append(f"Feature '{t}' in src/gameplay/ext/{name} is not in features_registry.inc")
    for t, inst in types:
        if not any(re.search(rf"^SHARED {t} {inst};", b, re.M) for b in text.values()):
            errors.append(f"features_registry.inc: no 'SHARED {t} {inst};' in any ft_*.inl")


def _check_split(errors: list):
    # A development build compiles the game in pieces (tools/build_units.sh): each piece would get its own copy of
    # a plain static object in a file that they share.
    units = set(re.findall(r'^\s*"\w+:\$ROOT_DIR/src/([\w/]+\.cpp)"', (ROOT / "tools/build_units.sh").read_text(), re.M))
    whole = set(re.findall(r'^#include "((?:ui|gameplay|world|entities)/[\w/]+\.cpp)"',
                           (ROOT / "src/gridlock.cpp").read_text() + (ROOT / "src/world/world_kit.cpp").read_text(), re.M))
    for u in sorted(units ^ whole):
        errors.append(f"src/{u} is not both in tools/build_units.sh and at the end of src/gridlock.cpp or src/world/world_kit.cpp")
    seen, todo = set(), [ROOT / "src/game.h"]
    while todo:
        p = todo.pop()
        if p in seen or not p.exists():
            continue
        seen.add(p)
        body = p.read_text(errors="replace")
        inside = depth = 0
        for i, line in enumerate(body.split("\n"), 1):
            rel = f"{p.relative_to(ROOT)}:{i}"
            m = re.match(r'#include "([^"]+)"', line)
            if m and depth == 0:  # one inside a struct is a piece of it, where static means something else
                todo += [ROOT / "src" / m.group(1), p.parent / m.group(1)]
            if depth == 0 and re.match(r"static (?!const\b|constexpr\b|inline\b)[^(=]*(;|=|\{)", line):
                errors.append(f"{rel}: a changing object that the pieces of the game share must be SHARED, not static (core/shared.h)")
            if depth == 0 and line.startswith("static ") and "(" in line:
                inside = i
            if inside and re.search(r"(?:^\s+|\{\s*)static (?!const\b|constexpr\b)\w", line):
                errors.append(f"{rel}: this function keeps something between calls, so it must be inline, not static (core/shared.h)")
            depth += line.count("{") - line.count("}")
            if depth <= 0:
                depth = 0
                if ";" in line or "}" in line:
                    inside = 0


def _check_saves_compat(errors: list, warnings: list):
    # Save keys live in saves.inl and in the features.
    cur_sv = (ROOT / "src/ui/saves.inl").read_text(errors="replace")
    old_sv = _git_show("src/ui/saves.inl")
    cur_ver, cur_keys = _extract_save_keys_and_version(cur_sv)
    for p in sorted((ROOT / "src/gameplay/ext").glob("ft_*.inl")):
        cur_keys += _extract_save_keys_and_version(p.read_text(errors="replace"))[1]
    for k in sorted({k for k in cur_keys if cur_keys.count(k) > 1}):
        errors.append(f"Save key '{k}' is used twice")
    om = re.search(r"SAVE_ORDER\[\] = \{(.*?)\};", cur_sv, re.S)
    lost = sorted(set(re.findall(r'"([^"]+)"', om.group(1))) - set(cur_keys)) if om else ["SAVE_ORDER"]
    if lost:
        errors.append(f"Save keys {lost} are in SAVE_ORDER but nothing reads or writes them")
    if old_sv is None:
        return
    old_ver, old_keys = _extract_save_keys_and_version(old_sv)
    names = subprocess.run(["git", "ls-tree", "--name-only", "HEAD", "src/gameplay/ext/"], cwd=ROOT, capture_output=True, text=True).stdout.split()
    for n in names:
        if re.search(r"/ft_\w+\.inl$", n):
            old_keys += _extract_save_keys_and_version(_git_show(n) or "")[1]
    old_set, cur_set = set(old_keys), set(cur_keys)
    removed = sorted(old_set - cur_set)
    if removed:
        if old_ver is not None and cur_ver is not None and cur_ver > old_ver:
            warnings.append(f"Save keys removed/renamed {removed} with VERSION bump {old_ver} -> {cur_ver} (verify migration!)")
        else:
            errors.append(f"Save keys removed/renamed {removed} WITHOUT VERSION bump (v{old_ver} -> v{cur_ver})")


def audit_static(quiet: bool = False) -> bool:
    t0 = time.perf_counter()
    errors = []
    warnings = []
    _check_linux_headers(errors)
    _check_registries(errors)
    _check_features(errors)
    _check_split(errors)
    _check_ext_vec4_statics(errors)
    _check_enum_compat(errors)
    _check_saves_compat(errors, warnings)
    ms = (time.perf_counter() - t0) * 1000.0
    for w in warnings:
        print(f"AUDIT WARN: {w}", file=sys.stderr)
    if errors:
        for e in errors:
            print(f"STATIC CHECK FAIL: {e}", file=sys.stderr)
        print(f"FAIL: audit-static found {len(errors)} violation(s) ({ms:.0f} ms).")
        return False
    if not quiet:
        print(f"PASS: audit-static clean (headers, registries, vec4 statics, enums, saves) [{ms:.0f} ms].")
    else:
        print(f"PASS: audit-static ({ms:.0f} ms)")
    return True


def run_static_checks():
    if not audit_static(quiet=False):
        sys.exit(1)


def cmd_audit_static(_args):
    if not audit_static(quiet=False):
        sys.exit(1)


def _filter_summary_lines(text: str):
    pat = re.compile(r"(PASS|FAIL|ERROR|WARN|SMOKE TEST|EXT-LANDMARK|EXT-VEHICLE|CONTACT SHEET|VERIFY SUITE|assert|Abort|SUMMARY)", re.IGNORECASE)
    lines = []
    for line in text.splitlines():
        s = line.strip()
        if s and pat.search(s):
            lines.append(s)
    return lines


def run_headless(bin_path: Path, extra_args: list, summary: bool = False):
    cmd = [str(bin_path)] + extra_args
    res = subprocess.run(cmd, cwd=ROOT, capture_output=summary, text=summary)
    if res.returncode != 0:
        env = os.environ.copy()
        env["LIBGL_ALWAYS_SOFTWARE"] = "1"
        if not summary:
            print("Retrying headless command with LIBGL_ALWAYS_SOFTWARE=1 ...")
        res = subprocess.run(cmd, cwd=ROOT, env=env, capture_output=summary, text=summary)
    if summary:
        combined = (res.stdout or "") + "\n" + (res.stderr or "")
        for line in _filter_summary_lines(combined):
            print(f"  {line}")
        if res.returncode != 0:
            tail = combined.splitlines()[-40:]
            print("--- tail on failure ---", file=sys.stderr)
            print("\n".join(tail), file=sys.stderr)
    if res.returncode != 0:
        sys.exit(res.returncode)


def cmd_geometry(args):
    import geometry_report

    if args.write_baseline and args.at:
        raise SystemExit("ERROR: the baseline covers the whole city: drop --at")
    rc = geometry_report.run(args.at, args.write_baseline, args.limit, build=not args.no_build)
    sys.exit(rc)


def geometry_circle(kind: str, slug: str):
    """Where the geometry audit must look for one extension: (x, z, radius); a negative radius means vehicle models only."""
    if kind == "vehicle":
        return (0.0, 0.0, -1.0)
    entries = parse_ext_landmarks() if kind == "landmark" else parse_ext_vignettes()
    d = next((e for e in entries if e["slug"] == slug), None)
    if d is None:
        raise SystemExit(f"ERROR: no registered {kind} '{slug}'")
    if kind == "vignette":
        return (d["x"], d["z"], d["radius"] + 16.0)
    x0, _, _, z1 = block_rect(d["av"], d["st"])
    _, x1, z0, _ = block_rect(d["av"] + d["av_span"] - 1, d["st"] + d["st_span"] - 1)
    return ((x0 + x1) / 2, (z0 + z1) / 2, math.hypot(x1 - x0, z1 - z0) / 2 + 12.0)


def cmd_verify(args):
    if not audit_static(quiet=args.summary):
        sys.exit(1)

    items = [("landmark", args.landmark)] if args.landmark else []
    items += [("vehicle", args.vehicle)] if args.vehicle else []
    items += [("vignette", slug) for slug in args.vignette]
    if args.only:
        suite_csv = args.only.strip()
    elif args.all or args.all_vignettes or not items:
        suite_csv = "all"
    else:
        parts = []
        if args.landmark or args.vignette:
            parts.append("landmarks")
        if args.vehicle:
            parts.append("vehicles")
        suite_csv = ",".join(parts)
    suites = {s.strip().lower() for s in suite_csv.split(",") if s.strip()}

    # Geometry runs from its own build (linux/build/gridlock-audit): the whole city, or just the named extensions.
    geometry = []
    if "all" in suites or ("geometry" in suites and not items):
        geometry = [None]
    elif items and ("geometry" in suites or not args.only):
        geometry = [geometry_circle(kind, slug) for kind, slug in items]
    game_csv = ",".join(s.strip() for s in suite_csv.split(",") if s.strip() and s.strip().lower() not in ("geometry", "tests"))
    need_game = bool(game_csv) or bool(items) or args.all or args.all_vignettes

    bin_path = ROOT / ("linux/build/gridlock-asan" if args.asan else "linux/build/gridlock")
    if not need_game:
        pass
    elif args.no_build:
        if not bin_path.exists():
            raise SystemExit(f"ERROR: --no-build specified, but binary not found: {bin_path}")
        if not args.summary:
            print(f"==> Skipping build (--no-build), using {bin_path.relative_to(ROOT)}")
    else:
        mode_flag = "--asan" if args.asan else "--dev"
        if not args.summary:
            print(f"==> Building Linux host ({mode_flag})...")
        b_res = subprocess.run([str(ROOT / "linux/build.sh"), mode_flag], cwd=ROOT, capture_output=args.summary, text=args.summary)
        if b_res.returncode != 0:
            if args.summary:
                sys.stderr.write((b_res.stdout or "")[-2000:])
                sys.stderr.write((b_res.stderr or "")[-2000:])
            sys.exit(b_res.returncode)

    if game_csv:
        if not args.summary:
            print(f"==> Running --verify-suite {game_csv} & --smoke-test...")
        run_headless(
            bin_path,
            ["--headless", "--no-audio", "--verify-suite", game_csv, "--smoke-test", "--width", "320", "--height", "180"],
            summary=args.summary,
        )

    if "all" in suites or "airfields" in suites:
        for field in ("hudson_municipal", "palisade_airfield", "vigilance"):
            sheet = convert_and_stitch(Path("/tmp/gridlock-inspect") / field)
            if sheet and args.summary:
                print(f"  CONTACT SHEET READY: {sheet}")

    inspect_targets = []
    if args.landmark:
        inspect_targets.append(("landmark", args.landmark))
    if args.vehicle:
        inspect_targets.append(("vehicle", args.vehicle))
    for slug in args.vignette:
        inspect_targets.append(("vignette", slug))
    if args.all:
        for d in parse_ext_landmarks():
            inspect_targets.append(("landmark", d["slug"]))
        for v in parse_ext_vehicles():
            inspect_targets.append(("vehicle", v["slug"]))
        if not args.all_vignettes:
            vcount = len(parse_ext_vignettes())
            print(f"NOTE: --all inspected landmarks + vehicles ({vcount} vignettes skipped; pass --all-vignettes to inspect all).")
    if args.all_vignettes:
        seen = {(k, s) for k, s in inspect_targets}
        for vg in parse_ext_vignettes():
            if ("vignette", vg["slug"]) not in seen:
                inspect_targets.append(("vignette", vg["slug"]))

    for kind, slug in inspect_targets:
        out_dir = Path(f"/tmp/gridlock-inspect/{slug}")
        out_dir.mkdir(parents=True, exist_ok=True)
        if not args.summary:
            print(f"==> Rendering inspection shots for {kind} '{slug}' -> {out_dir}...")
        run_headless(
            bin_path,
            ["--no-audio", f"--inspect-{kind}", slug, "--out-dir", str(out_dir), "--width", str(args.width), "--height", str(args.height)],
            summary=args.summary,
        )
        sheet = convert_and_stitch(out_dir)
        if sheet:
            print(f"  CONTACT SHEET READY: {sheet}")

    if args.android:
        if not args.summary:
            print("==> Building Android ARM64 dev APK...")
        a_res = subprocess.run([str(ROOT / "android/build.sh"), "--dev"], cwd=ROOT, capture_output=args.summary, text=args.summary)
        if a_res.returncode != 0:
            if args.summary:
                sys.stderr.write((a_res.stdout or "")[-2000:])
                sys.stderr.write((a_res.stderr or "")[-2000:])
            sys.exit(a_res.returncode)
        print("PASS: Android ARM64 dev APK built.")

    # tools/test_*.cpp, all in one program (linux/build/tests/test_all-*).
    if "all" in suites or "tests" in suites:
        print("==> Running tools/test_*.cpp...", flush=True)
        t_res = subprocess.run([str(ROOT / "tools/run_all_tests.sh"), "--asan" if args.asan else "--dev"], cwd=ROOT)
        if t_res.returncode != 0:
            sys.exit(t_res.returncode)

    # Last, so that everything else has reported before a finding stops the run.
    if geometry:
        import geometry_report

        failed = 0
        for i, at in enumerate(geometry):
            if not args.summary:
                print("==> Checking geometry" + (" of the whole city..." if at is None else f" at {at}..."))
            failed |= geometry_report.run(at, build=not args.no_build and i == 0)
        if failed:
            sys.exit(1)

    print("PASS: ALL VERIFICATION CHECKS PASSED!")


def main():
    ap = argparse.ArgumentParser(description="GRIDLOCK '02 Extension Toolkit")
    sub = ap.add_subparsers(dest="cmd", required=True)

    p_map = sub.add_parser("map", help="Show Midtown block grid and free slots")
    p_map.add_argument("--district", default="", help="Filter by district name substring")
    p_map.add_argument("--free-only", action="store_true", help="Hide built-in landmark names")
    p_map.set_defaults(func=cmd_map)

    p_chk = sub.add_parser("check-block", help="Inspect exact coordinates & conflicts for a block")
    p_chk.add_argument("av", help="Avenue (e.g. A10, A6, APARK)")
    p_chk.add_argument("st", type=int, help="Street number (24..71)")
    p_chk.set_defaults(func=cmd_check_block)

    p_chks = sub.add_parser("check-blocks", help="Batch-check multiple blocks (e.g. A11:41 A9:48)")
    p_chks.add_argument("blocks", nargs="+", help="Blocks in AV:ST format")
    p_chks.add_argument("--compact", action="store_true", help="Print one compact line per block")
    p_chks.set_defaults(func=cmd_check_blocks)

    p_pr = sub.add_parser("probe", help="Query world points via headless --probe-point")
    p_pr.add_argument("coords", nargs="+", type=float, help="Coordinate pairs: X Z [X2 Z2 ...]")
    p_pr.add_argument("--json", action="store_true", help="Print raw JSON lines")
    p_pr.set_defaults(func=cmd_probe)

    p_au = sub.add_parser("audit-static", help="Fast (<1s) pre-compile static checks")
    p_au.set_defaults(func=cmd_audit_static)

    p_sc = sub.add_parser("scaffold", help="Generate a new 1-file extension & register it")
    sc_sub = p_sc.add_subparsers(dest="kind", required=True)

    p_sl = sc_sub.add_parser("landmark", help="Scaffold a new landmark")
    p_sl.add_argument("slug")
    p_sl.add_argument("--av", required=True)
    p_sl.add_argument("--st", type=int, required=True)
    p_sl.add_argument("--name", required=True)
    p_sl.add_argument("--tier", type=int, default=1)
    p_sl.set_defaults(func=cmd_scaffold_landmark)

    p_sv = sc_sub.add_parser("vehicle", help="Scaffold a new vehicle")
    p_sv.add_argument("slug")
    p_sv.add_argument("--base", default="sedan")
    p_sv.add_argument("--name", required=True)
    p_sv.set_defaults(func=cmd_scaffold_vehicle)

    p_sg = sc_sub.add_parser("vignette", help="Scaffold a new street/park/pier/NJ/north/south vignette")
    p_sg.add_argument("slug")
    p_sg.add_argument("--zone", default="block")
    p_sg.add_argument("--x", type=float, required=True)
    p_sg.add_argument("--z", type=float, required=True)
    p_sg.add_argument("--radius", type=float, default=12.0)
    p_sg.set_defaults(func=cmd_scaffold_vignette)

    p_sh = sc_sub.add_parser("shop", help="Append a new Fall 2002 NYC storefront shop")
    p_sh.add_argument("--name", required=True)
    p_sh.add_argument("--sub", required=True)
    p_sh.add_argument("--interior", default="s", choices=["s", "c", "b", "n", "w"])
    p_sh.add_argument("--bg", default="0xf4ead0")
    p_sh.add_argument("--fg", default="0x1c2028")
    p_sh.add_argument("--trim", default="0x8c2418")
    p_sh.add_argument("--font", default="F_COND")
    p_sh.add_argument("--awning", type=int, default=1)
    p_sh.add_argument("--neon", default="OPEN")
    p_sh.add_argument("--neon-col", default="0xffa830")
    p_sh.set_defaults(func=cmd_scaffold_shop)

    p_ver = sub.add_parser("verify", help="Build, audit, smoke-test & render PNG contact sheets")
    p_ver.add_argument("--landmark", default="")
    p_ver.add_argument("--vehicle", default="")
    p_ver.add_argument("--vignette", action="append", default=[], help="Vignette to inspect (repeat for multiple sites)")
    p_ver.add_argument("--all", action="store_true", help="Inspect all landmarks and vehicles")
    p_ver.add_argument("--all-vignettes", action="store_true", help="Inspect all registered vignettes")
    p_ver.add_argument("--only", default="", help="Run only specific --verify-suite CSV (e.g. landmarks,vehicles,casino,tunnel,geometry,tests)")
    p_ver.add_argument("--no-build", action="store_true", help="Skip running linux/build.sh (use existing binary)")
    p_ver.add_argument("--summary", action="store_true", help="Compact output: PASS/FAIL, errors, and contact sheets only")
    p_ver.add_argument("--asan", action="store_true")
    p_ver.add_argument("--android", action="store_true")
    p_ver.add_argument("--width", type=int, default=640)
    p_ver.add_argument("--height", type=int, default=360)
    p_ver.set_defaults(func=cmd_verify)

    p_geo = sub.add_parser("geometry", help="Audit for z-fighting, missing / inside-out faces and ground holes")
    p_geo.add_argument("--at", nargs=3, type=float, metavar=("X", "Z", "R"), help="Keep to a circle (a few seconds instead of minutes)")
    p_geo.add_argument("--write-baseline", action="store_true", help="Accept the current findings (then give each new entry a reason)")
    p_geo.add_argument("--no-build", action="store_true", help="Use the existing linux/build/gridlock-audit")
    p_geo.add_argument("--limit", type=int, default=25)
    p_geo.set_defaults(func=cmd_geometry)

    args = ap.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
