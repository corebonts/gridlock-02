#!/usr/bin/env python3
"""
GRIDLOCK '02 — Fail-Proof AI Extension Toolkit (zero external dependencies)

Commands:
  map [--district NAME] [--free-only]       Show Midtown block map & free slots
  check-block <AV> <ST>                     Check exact coords & conflicts for a block
  scaffold landmark <slug> --av AV --st ST --name "LABEL"
  scaffold vehicle  <slug> --base BASE --name "Name"
  scaffold vignette <slug> --zone ZONE --x X --z Z [--radius R]
  scaffold shop     --name "NAME" --sub "SUB" --interior s|c|b|n|w
  verify [--landmark SLUG] [--vehicle SLUG] [--vignette SLUG] [--all] [--asan] [--android]
"""

import argparse
import math
import os
import re
import struct
import subprocess
import sys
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


def south_bank(z: float, east: bool) -> float:
    t = max(0., min(1., (z - st_z(32)) / (st_z(19) - st_z(32))))
    width = .45 * math.sqrt(1 - t*t) + .55 * (1 - t*t*(3 - 2*t))
    bend = (65*math.sin(11*t + .8) + 28*math.sin(26*t) if east else 58*math.sin(13*t) - 42*math.sin(25*t))
    return 590 + ((1909.68524 if east else -478) - 590)*width + math.sin(math.pi*t)*bend


def north_bank(z: float, east: bool) -> float:
    t = min(1., max(0., (st_z(65) - z) / (st_z(65) - st_z(78))))
    base = 1916.59375 if east else -509.16455
    return base + (704 - base) * t*t*(2.5 - 1.5*t) + 22*math.sin(math.pi*t)*math.sin(2*math.pi*t)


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
    if n >= 68: return "HAMILTON HEIGHTS"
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


def scan_protected_points():
    occupied = {}
    files = [
        ("places", ROOT / "src/gameplay/places.inl"),
        ("player/refuge", ROOT / "src/gameplay/player.inl"),
        ("missions", ROOT / "src/gameplay/missions.inl"),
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


def cmd_check_block(args):
    i = resolve_av(args.av)
    n = int(args.st)
    if not valid_block(i, n):
        raise SystemExit(f"ERROR: Block ({args.av}, {n}) is outside the playable Manhattan grid.")
    x0, x1, z0, z1 = block_rect(i, n)
    pad_w = (x1 - x0) - 10.4
    pad_d = (z1 - z0) - 10.4
    cs = core_special_at(i, n)
    ext_lms = parse_ext_landmarks()
    es = [d for d in ext_lms if d["av"] <= i < d["av"] + d["av_span"] and d["st"] <= n < d["st"] + d["st_span"]]
    protected = scan_protected_points().get((i, n), [])
    bway = has_broadway_cut(i, n)
    bridge = has_bridge_viaduct(i, n)

    print(f"=== Block ({AV_LIST[i]}, {n}) : {AV_SHORT[i]}..{AV_SHORT[i+1]}, {n}th..{n+1}th St ===")
    print(f"  District:       {district_of(i, n)}")
    print(f"  Kerb bounds:    x=[{x0:.1f}, {x1:.1f}] ({x1-x0:.1f}m), z=[{z0:.1f}, {z1:.1f}] ({z1-z0:.1f}m)")
    print(f"  Safe pad (5.2m): {pad_w:.1f}m (E-W) x {pad_d:.1f}m (N-S), center=({(x0+x1)*0.5:.1f}, {(z0+z1)*0.5:.1f})")
    print(f"  Core landmark:  {cs or 'NONE'}")
    print(f"  Ext landmark:   {es[0]['slug'] if es else 'NONE'}")
    print(f"  Broadway cut:   {'YES (avoid or handle split pad!)' if bway else 'No'}")
    print(f"  57th viaduct:   {'YES (overhead bridge deck!)' if bridge else 'No'}")
    print(f"  Gameplay pts:   {len(protected)}")
    for tag, x, y, z in protected[:8]:
        print(f"    - [{tag}] ({x:.1f}, {y:.1f}, {z:.1f})")
    safe = (not cs) and (not es) and (not bway) and (not bridge) and (len(protected) == 0)
    print(f"  VERDICT:        {'SAFE & CLEAR FOR NEW LANDMARK' if safe else 'CAUTION / BLOCKED (see above)'}")
    if not safe:
        sys.exit(2)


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
  m.spawn.cityWeight = 2.0f;
  m.spawn.hellsWeight = 2.0f;
  m.spawn.njWeight = 2.0f;
  m.spawn.parkedWeight = 0.02f;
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


def run_static_checks():
    bad_headers = re.compile(r'#include\s*[<"](SDL|X11|wayland|linux/|sys/epoll)')
    issues = []
    for ext_dir in (ROOT / "src/world/ext", ROOT / "src/entities/ext"):
        if not ext_dir.exists():
            continue
        for p in ext_dir.rglob("*"):
            if p.is_file() and p.suffix in (".inl", ".h", ".inc"):
                txt = p.read_text(errors="replace")
                if bad_headers.search(txt):
                    issues.append(f"Non-portable Linux-only header in {p.relative_to(ROOT)} (must compile on Android too!)")
    if issues:
        for msg in issues:
            print(f"STATIC CHECK FAIL: {msg}", file=sys.stderr)
        sys.exit(1)
    print("PASS: Static portability checks clean (Linux + Android safe).")


def run_headless(bin_path: Path, extra_args: list):
    cmd = [str(bin_path)] + extra_args
    res = subprocess.run(cmd, cwd=ROOT)
    if res.returncode != 0:
        env = os.environ.copy()
        env["LIBGL_ALWAYS_SOFTWARE"] = "1"
        print("Retrying headless command with LIBGL_ALWAYS_SOFTWARE=1 ...")
        res = subprocess.run(cmd, cwd=ROOT, env=env)
    if res.returncode != 0:
        sys.exit(res.returncode)


def cmd_verify(args):
    run_static_checks()
    mode_flag = "--asan" if args.asan else "--dev"
    print(f"==> Building Linux host ({mode_flag})...")
    subprocess.run([str(ROOT / "linux/build.sh"), mode_flag], cwd=ROOT, check=True)
    bin_path = ROOT / ("linux/build/gridlock-asan" if args.asan else "linux/build/gridlock")

    print("==> Running --verify-all-ext & --smoke-test...")
    run_headless(bin_path, ["--headless", "--verify-all-ext", "--smoke-test", "--width", "320", "--height", "180"])

    for field in ("hudson_municipal", "palisade_airfield", "vigilance"):
        convert_and_stitch(Path("/tmp/gridlock-inspect") / field)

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

    for kind, slug in inspect_targets:
        out_dir = Path(f"/tmp/gridlock-inspect/{slug}")
        out_dir.mkdir(parents=True, exist_ok=True)
        print(f"==> Rendering inspection shots for {kind} '{slug}' -> {out_dir}...")
        run_headless(
            bin_path,
            [f"--inspect-{kind}", slug, "--out-dir", str(out_dir), "--width", str(args.width), "--height", str(args.height)],
        )
        sheet = convert_and_stitch(out_dir)
        if sheet:
            print(f"  CONTACT SHEET READY: {sheet}")

    if args.android:
        print("==> Building Android ARM64 dev APK...")
        subprocess.run([str(ROOT / "android/build.sh"), "--dev"], cwd=ROOT, check=True)

    print("==> ALL VERIFICATION CHECKS PASSED!")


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
    p_ver.add_argument("--all", action="store_true")
    p_ver.add_argument("--asan", action="store_true")
    p_ver.add_argument("--android", action="store_true")
    p_ver.add_argument("--width", type=int, default=640)
    p_ver.add_argument("--height", type=int, default=360)
    p_ver.set_defaults(func=cmd_verify)

    args = ap.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
