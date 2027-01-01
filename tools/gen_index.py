#!/usr/bin/env python3
"""Generate compact, high-signal repository maps: docs/CODE_MAP.md and docs/WORLD_COORDS.md.

Usage:
  python3 tools/gen_index.py          # regenerate both docs
  python3 tools/gen_index.py --check  # exit 0 if up-to-date, 1 if stale/missing
"""

from __future__ import annotations

import math
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
CODE_MAP_PATH = ROOT / "docs/CODE_MAP.md"
WORLD_COORDS_PATH = ROOT / "docs/WORLD_COORDS.md"

MONOLITHS = [
    "src/world/kit_river_nj.cpp",
    "src/gameplay/player.inl",
    "src/gameplay/player.cpp",
    "src/gameplay/police.cpp",
    "src/entities/vehicle_art.cpp",
    "src/audio/audio_dsp.cpp",
    "src/world/kit_props.cpp",
    "src/world/kit_east.cpp",
    "src/gameplay/driving.inl",
    "src/gameplay/driving.cpp",
    "src/gameplay/bikes.cpp",
    "src/gameplay/vehicle_draw.cpp",
    "src/gameplay/ai_drivers.cpp",
    "src/gameplay/street_life.inl",
    "src/gameplay/street_life.cpp",
    "src/gameplay/life/reactions.cpp",
    "src/gameplay/life/pastimes.cpp",
    "src/gameplay/life/skaters.cpp",
    "src/world/kit_blocks.cpp",
    "src/core/renderer.inl",
    "src/world/kit_west.cpp",
    "src/gameplay/missions.inl",
    "src/gameplay/missions.cpp",
    "src/gameplay/story.cpp",
    "src/gameplay/cold_front.cpp",
    "src/gameplay/side_jobs.cpp",
    "src/gameplay/replay_camera.inl",
    "src/gameplay/replay.cpp",
    "src/gameplay/cameras.cpp",
    "src/gameplay/moments.cpp",
    "src/entities/characters.cpp",
    "src/gameplay/traffic.cpp",
    "src/ui/hud.cpp",
    "src/core/roadmap.inl",
    "src/gameplay/skating.inl",
    "src/gameplay/skating.cpp",
    "src/entities/vehicles.inl",
    "src/entities/vehicles.cpp",
    "src/ui/city_plan.cpp",
    "src/gameplay/places.inl",
    "src/gameplay/places.cpp",
    "src/ui/front_end.cpp",
    "src/world/destruction.inl",
    "src/world/destruction.cpp",
    "src/world/fracture_runtime.cpp",
    "src/world/world_stream.inl",
    "src/world/world_stream.cpp",
    "linux/linux_main.cpp",
]

# Short, human-readable 6-file sync checklist for world geography edits.
SYNC_FILES = [
    ("`src/core/roadmap.inl`", "grid/shore/bridge/NJ/tunnel/airfield constants, `inRiver()`, `terrainY()`, `NJ_AV`/`NJ_ST`"),
    ("`src/world/kit_*.cpp`", "near/far terrain, cliffs, piers, roads, props matching `roadmap.inl` constants"),
    ("`src/world/world_stream.inl` / `.cpp`", "`GX`/`GZ`, `addTile()` bounds, `TileKind` dispatch, `dist()` overrides"),
    ("`src/ui/city_plan.cpp`", "2D radar/map polygons, road bands, labels, and region fills"),
    ("`tools/gridlock_kit.py`", "CLI map ASCII grid, block checks, and landmark/vignette scaffolding bounds"),
    ("`linux/linux_main.cpp`", "headless smoke tests, `--inspect-*` camera anchors, and verification sweeps"),
]


def read_lines(rel: str) -> list[str]:
    return (ROOT / rel).read_text(encoding="utf-8").splitlines()


def count_lines(rel: str) -> int:
    p = ROOT / rel
    return len(p.read_text(encoding="utf-8").splitlines()) if p.exists() else 0


def resolve_local_include(from_rel: str, inc: str) -> str | None:
    """Resolve a quoted #include relative to src/ or the including file's directory."""
    candidates = [
        (ROOT / "src" / inc),
        (ROOT / from_rel).parent / inc,
        (ROOT / inc),
    ]
    for c in candidates:
        try:
            r = c.resolve().relative_to(ROOT)
        except ValueError:
            continue
        if c.is_file():
            return r.as_posix()
    return None


def direct_includes(rel: str) -> list[str]:
    """Return quoted non-compat #include targets in exact order, deduplicated."""
    out: list[str] = []
    seen: set[str] = set()
    for line in read_lines(rel):
        m = re.match(r'^\s*#include\s+"([^"]+)"', line)
        if not m:
            continue
        inc = m.group(1)
        if "compat_" in inc or "android_main.cpp" in inc:
            continue
        resolved = resolve_local_include(rel, inc)
        if resolved and resolved not in seen:
            seen.add(resolved)
            out.append(resolved)
    return out


def expand_tu_includes(tu_rel: str) -> list[tuple[int, str, int]]:
    """Expand direct + notable nested includes for a TU as (depth, rel_path, lines)."""
    skip_suffixes = (
        "_includes.inc",
        "_registry.inc",
        "shops_ext.inc",
        "veh_ext_api.h",
        "world_ext_api.h",
    )
    skip_prefixes = ("src/world/ext/lm_", "src/world/ext/vig_", "src/entities/ext/veh_")
    items: list[tuple[int, str, int]] = []
    seen: set[str] = {tu_rel}

    def walk(rel: str, depth: int) -> None:
        if depth > 2:
            return
        for child in direct_includes(rel):
            if child in seen:
                continue
            if child.endswith(skip_suffixes) or child.startswith(skip_prefixes):
                continue
            # Avoid re-expanding core.h inside other headers of gridlock.cpp
            if depth >= 1 and child in ("src/core/core.h", "src/entities/characters.h", "src/entities/vehicle_types.h", "src/world/world_kit.h", "src/audio/audio_dsp.h"):
                continue
            seen.add(child)
            items.append((depth, child, count_lines(child)))
            if child in (
                "src/core/core.h",
                "src/world/world.inl",
                "src/world/world_stream.inl",
                "src/world/destruction.inl",
                "src/gameplay/driving.inl",
                "src/game.h",
                "src/app/game_loop.h",
            ):
                walk(child, depth + 1)

    walk(tu_rel, 0)
    return items


def clean_banner(s: str) -> str:
    txt = re.sub(r"^//\s*[-=]+\s*", "", s)
    txt = re.sub(r"\s*[-=]+$", "", txt).strip()
    txt = re.sub(r"\s+", " ", txt)
    # Trim verbose trailing explanations after common separators
    for sep in (" (", ": ", "; ", ". "):
        idx = txt.find(sep)
        if 6 <= idx <= 38:
            txt = txt[:idx].strip()
            break
    if txt.count("(") > txt.count(")"):
        txt = txt.split("(", 1)[0].strip()
    if len(txt) > 38:
        txt = txt[:35].rstrip(" ,.;:-") + "..."
    return txt.rstrip(" ,.;:-")


def extract_anchors(rel: str, max_items: int = 12) -> list[tuple[int, str]]:
    """Extract up to max_items high-signal section/struct anchors from a monolith file."""
    lines = read_lines(rel)
    banners: list[tuple[int, str]] = []
    types: list[tuple[int, str]] = []
    skip_types = {"V", "L", "P", "Nt", "Ln", "Ev", "Pk", "Bl", "Ad", "Q", "Hit", "Fn", "Ref", "Row", "Sec", "Key"}

    i = 1
    while i <= len(lines):
        raw = lines[i - 1]
        s = raw.strip()
        if not s:
            i += 1
            continue
        # 3-line block banner:
        #   // -----
        #   // TITLE
        #   // -----
        if (
            re.match(r"^//\s*[-=]{12,}$", s)
            and i + 2 <= len(lines)
            and re.match(r"^//\s*[-=]{12,}$", lines[i + 1].strip())
            and lines[i].strip().startswith("//")
        ):
            inner = lines[i].strip()[2:].strip()
            if i > 10 and inner and len(inner) >= 3:
                banners.append((i + 1, clean_banner(inner)))
            i += 3
            continue
        # Numbered file header banner: //  14. THE PLAYER
        if re.match(r"^//\s*\d+[a-z]?[\.\)]\s+[A-Z0-9]", s) and i > 1 and "==" in lines[i - 2]:
            banners.append((i, clean_banner(s[2:].strip())))
            i += 1
            continue
        # Single-line // --- section --- or // === section ===
        if re.match(r"^//\s*[-=]{3,}\s*[^-=]+[-=]*$", s):
            txt = clean_banner(s)
            if len(txt) >= 3 and not re.match(r"^[-=\s]+$", txt):
                banners.append((i, txt))
            i += 1
            continue
        # Top-level (0 or 2 spaces indent) struct/namespace/class
        if len(raw) - len(raw.lstrip(" ")) <= 2:
            m = re.match(r"^(?:struct|namespace|class)\s+([A-Z][A-Za-z0-9_]{2,})\s*(?:[:{]|$)", s)
            if m and m.group(1) not in skip_types:
                types.append((i, m.group(1)))
            elif rel == "linux/linux_main.cpp":
                fm = re.match(r"^(?:static\s+)?(?:int|bool|void)\s+(parseArgs|runHeadless|runHeaded|main)\s*\(", s)
                if fm:
                    types.append((i, fm.group(1) + "()"))
        i += 1

    # Deduplicate near-identical consecutive lines, keep all banners first then fill with top-level types
    def dedup(seq: list[tuple[int, str]]) -> list[tuple[int, str]]:
        out: list[tuple[int, str]] = []
        last_line = -5
        last_lbl = ""
        for ln, lbl in seq:
            if lbl.lower() == last_lbl.lower() or (ln - last_line <= 1 and lbl == last_lbl):
                continue
            out.append((ln, lbl))
            last_line = ln
            last_lbl = lbl
        return out

    b_clean = dedup(banners)
    t_clean = dedup(types)

    # Prefer section banners; supplement with top-level types (evenly sampled if many)
    chosen: list[tuple[int, str]] = []
    if len(b_clean) >= max_items:
        # Always keep first and last, evenly sample the rest
        step = (len(b_clean) - 1) / (max_items - 1)
        chosen = [b_clean[round(k * step)] for k in range(max_items)]
    else:
        chosen = list(b_clean)
        used_lines = {ln for ln, _ in chosen}
        rem_types = [t for t in t_clean if all(abs(t[0] - u) > 3 for u in used_lines)]
        need = max_items - len(chosen)
        if need > 0 and rem_types:
            if len(rem_types) <= need:
                chosen.extend(rem_types)
            else:
                step = (len(rem_types) - 1) / max(1, need - 1)
                chosen.extend(rem_types[round(k * step)] for k in range(need))

    # Deduplicate by line and sort ascending
    seen_ln: set[int] = set()
    final: list[tuple[int, str]] = []
    for ln, lbl in sorted(chosen, key=lambda x: x[0]):
        if ln not in seen_ln:
            seen_ln.add(ln)
            final.append((ln, lbl))
    return final[:max_items]


def registry_inventory() -> list[tuple[str, int, str]]:
    """Return (path, count, detail) for the extension registries."""
    specs = [
        ("src/world/ext/landmarks_registry.inc", r"^GRIDLOCK_EXT_LANDMARK\(", "landmarks (`lm_<slug>.inl`)"),
        ("src/entities/ext/vehicles_registry.inc", r"^GRIDLOCK_EXT_VEHICLE\(", "vehicles (`veh_<slug>.inl`)"),
        ("src/world/ext/vignettes_registry.inc", r"^GRIDLOCK_EXT_VIGNETTE\(", "vignettes (`vig_<slug>.inl`)"),
        ("src/gameplay/ext/features_registry.inc", r"^GRIDLOCK_FEATURE\(", "gameplay features (`ft_<slug>.inl`)"),
        ("src/world/ext/shops_ext.inc", r'^\{"', "storefront shops (1 line each)"),
    ]
    out = []
    for rel, pat, desc in specs:
        lines = read_lines(rel)
        n = sum(1 for l in lines if re.match(pat, l.strip()))
        out.append((rel, n, desc))
    return out


def extract_cli_flags() -> tuple[list[str], list[str]]:
    """Parse CLI flags directly from linux/linux_main.cpp, split into inspection/test vs runtime."""
    text = (ROOT / "linux/linux_main.cpp").read_text(encoding="utf-8")
    flags = sorted(set(re.findall(r'"(--[a-zA-Z][a-zA-Z0-9_-]*)"', text)))
    inspect_kw = ("inspect", "verify", "smoke", "test", "dump", "check", "profile")
    test_flags = [f for f in flags if any(k in f for k in inspect_kw)]
    run_flags = [f for f in flags if f not in test_flags]
    return run_flags, test_flags


def extract_save_invariants() -> tuple[int, list[str]]:
    """Parse Saves::VERSION and keys in file order (SAVE_ORDER) from src/ui/saves.inl."""
    text = (ROOT / "src/ui/saves.inl").read_text(encoding="utf-8")
    vm = re.search(r"static\s+const\s+int\s+VERSION\s*=\s*(\d+)", text)
    version = int(vm.group(1)) if vm else -1
    om = re.search(r"SAVE_ORDER\[\] = \{(.*?)\};", text, re.S)
    keys: list[str] = re.findall(r'"([^"]+)"', om.group(1)) if om else []
    return version, keys


def build_code_map() -> str:
    tus = [
        ("src/core/core.cpp", "globals, `gMap`, `gAtlas`, `R`, `ui`, `NJ_TRACK`"),
        ("src/audio/audio_dsp.cpp", "procedural DSP, engine/siren/foley/radio synth"),
        ("src/world/world_kit.cpp", "world mesh/solid builder (`gridlock_kit_impl::Kit`)"),
        ("src/entities/characters.cpp", "rigged/skinned ped & player meshes"),
        ("src/entities/vehicle_art.cpp", "vehicle specs, skins, LOD meshes, ext registry"),
        ("src/gridlock.cpp", "main unity entry TU (gameplay, UI, platform main)"),
    ]

    out: list[str] = [
        "# GRIDLOCK '02 — Code Map",
        "",
        "<!-- Auto-generated by tools/gen_index.py — do not hand-edit. Run `python3 tools/gen_index.py --check`. -->",
        "",
        "Compact index of the 6-TU unity build, monolith section anchors, extension registries, CLI flags, and save invariants.",
        "",
        "## 1. 6-TU Unity Build Map",
        "",
    ]

    total_tu = 0
    for tu_rel, role in tus:
        n = count_lines(tu_rel)
        total_tu += n
        incs = expand_tu_includes(tu_rel)
        out.append(f"- **`{tu_rel}`** ({n}L) — {role}")
        if incs:
            # Show depth-0 includes one per line; fold nested children onto their parent line.
            for idx, (depth, p, ln) in enumerate(incs):
                short = p.removeprefix("src/")
                if depth == 0:
                    children = []
                    j = idx + 1
                    while j < len(incs) and incs[j][0] > 0:
                        cd, cp, cln = incs[j]
                        cshort = cp.removeprefix("src/")
                        prefix = "↳ " if cd == 2 else ""
                        children.append(f"{prefix}`{cshort}` ({cln}L)")
                        j += 1
                    tail = f"  _(includes: {', '.join(children)})_" if children else ""
                    out.append(f"  - `{short}` ({ln}L){tail}")

    out.extend([
        "",
        "## 2. Monolith Section & Symbol TOC (>800L)",
        "",
        "| File | Lines | Key Anchors (line numbers) |",
        "|---|---:|---|",
    ])

    for rel in MONOLITHS:
        lines = count_lines(rel)
        anchors = extract_anchors(rel, max_items=10)
        anc_str = ", ".join(f"`L{ln}` {lbl}" for ln, lbl in anchors)
        out.append(f"| `{rel}` | {lines} | {anc_str} |")

    out.extend([
        "",
        "## 3. Extension Registry Inventory",
        "",
        "| Registry | Count | Entries |",
        "|---|---:|---|",
    ])
    for rel, cnt, desc in registry_inventory():
        out.append(f"| `{rel}` | {cnt} | {desc} |")

    run_flags, test_flags = extract_cli_flags()
    out.extend([
        "",
        "## 4. Headless & Desktop CLI Flags (`linux/linux_main.cpp`)",
        "",
        f"- **Runtime / Capture ({len(run_flags)})**: " + ", ".join(f"`{f}`" for f in run_flags),
        f"- **Inspect / Verify ({len(test_flags)})**: " + ", ".join(f"`{f}`" for f in test_flags),
    ])

    ver, save_keys = extract_save_invariants()
    out.extend([
        "",
        f"## 5. SaveData Invariants (`src/ui/saves.inl`, `VERSION = {ver}`)",
        "",
        "Never rename, remove, or reorder enum/bitmask indices stored in `save.txt` (unknown lines skipped; new keys need safe defaults).",
        f"- **Keys ({len(save_keys)})**: " + ", ".join(f"`{k}`" for k in save_keys),
        "",
        "## 6. Key Extension Entrypoints",
        "",
        "- Landmarks: `src/world/ext/lm_<slug>.inl` + `landmarks_registry.inc` + `landmarks_includes.inc` (static UVs only: `inline static vec4`).",
        "- Vehicles: `src/entities/ext/veh_<slug>.inl` + `vehicles_registry.inc` + `vehicles_includes.inc` (built-in `VK_*` indices 0–14 frozen).",
        "- Vignettes: `src/world/ext/vig_<slug>.inl` + `vignettes_registry.inc` + `vignettes_includes.inc` (zones: `VZ_BLOCK..VZ_SOUTH`).",
        "- Shops: `src/world/ext/shops_ext.inc` (single line per storefront).",
        "- Tooling: `tools/gridlock_kit.py` (`map`, `check-block`, `scaffold`, `verify`), `tools/gen_index.py --check`.",
        "",
    ])

    return "\n".join(out)


def parse_scalar_constants(text: str) -> dict[str, float]:
    """Parse simple numeric static const / constexpr declarations in roadmap.inl."""
    env: dict[str, float] = {}
    # Match declarations like: static const float A = 1, B = -2.5f, C = A + 10;
    decl_re = re.compile(r"\bstatic\s+(?:const|constexpr)\s+(?:int|float)\s+([^;]+);")
    for m in decl_re.finditer(text):
        body = m.group(1)
        # Split on commas outside parentheses
        parts: list[str] = []
        depth = 0
        cur: list[str] = []
        for ch in body:
            if ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
            elif ch == "," and depth == 0:
                parts.append("".join(cur))
                cur = []
                continue
            cur.append(ch)
        if cur:
            parts.append("".join(cur))
        for p in parts:
            pm = re.match(r"\s*([A-Z][A-Z0-9_]*)\s*=\s*(.+?)\s*$", p)
            if not pm:
                continue
            name, expr = pm.group(1), pm.group(2)
            # Strip trailing C++ float suffix 'f'
            expr_py = re.sub(r"(\d+(?:\.\d*)?|\.\d+)f\b", r"\1", expr)
            expr_py = re.sub(r"\bstd::min\b", "min", expr_py)
            if re.search(r"[^A-Za-z0-9_+\-*/(). ]", expr_py):
                continue
            try:
                val = eval(expr_py, {"__builtins__": {}}, env)
                if isinstance(val, (int, float)):
                    env[name] = float(val)
            except Exception:
                pass
    return env


def fmt_num(v: float) -> str:
    if abs(v - round(v)) < 1e-4:
        return str(int(round(v)))
    return f"{v:.2f}".rstrip("0").rstrip(".")


def build_world_coords() -> str:
    rm = (ROOT / "src/core/roadmap.inl").read_text(encoding="utf-8")
    cc = (ROOT / "src/core/casino_city.inl").read_text(encoding="utf-8")
    ws = (ROOT / "src/world/world_stream.inl").read_text(encoding="utf-8")
    vr = (ROOT / "src/world/ext/vignettes_registry.inc").read_text(encoding="utf-8")
    env = parse_scalar_constants(rm)

    def g(k: str) -> float:
        if k not in env:
            raise KeyError(f"Missing constant {k} in roadmap.inl")
        return env[k]

    def av_x(i: int) -> float:
        return g("AV_X0") + g("AV_P") * i

    def st_z(n: int) -> float:
        return (47 - n) * g("ST_P")

    # Parse AV_NAME array
    av_names_m = re.search(r"AV_NAME\[AV_N\]\s*=\s*\{([^}]+)\}", rm)
    av_names = re.findall(r'"([^"]+)"', av_names_m.group(1)) if av_names_m else []

    # Parse NJ_AV, NJ_AV_NAME, NJ_ST, NJ_ST_N
    nj_av_m = re.search(r"NJ_AV\[3\]\s*=\s*\{([^}]+)\}", rm)
    nj_av = [x.strip() for x in nj_av_m.group(1).split(",")] if nj_av_m else []
    nj_avn_m = re.search(r"NJ_AV_NAME\[3\]\s*=\s*\{([^}]+)\}", rm)
    nj_avn = re.findall(r'"([^"]+)"', nj_avn_m.group(1)) if nj_avn_m else []
    nj_st_m = re.search(r"NJ_ST\[10\]\s*=\s*\{([^}]+)\}", rm)
    nj_st = [x.strip().replace("BR_Z", fmt_num(g("BR_Z"))) for x in nj_st_m.group(1).split(",")] if nj_st_m else []
    nj_stn_m = re.search(r"NJ_ST_N\[2\]\s*=\s*\{([^}]+)\}", rm)
    nj_stn = [x.strip() for x in nj_stn_m.group(1).split(",")] if nj_stn_m else []

    # Parse vec2/vec3 constants
    def parse_vec(name: str) -> tuple[float, ...]:
        m = re.search(rf"\b{name}\s*\{{([^}}]+)\}}", rm)
        if not m:
            return ()
        vals = []
        for tok in m.group(1).split(","):
            t = re.sub(r"(\d+(?:\.\d*)?|\.\d+)f\b", r"\1", tok.strip())
            vals.append(float(eval(t, {"__builtins__": {}}, env)))
        return tuple(vals)

    bway_a = parse_vec("BWAY_A")
    bway_b = parse_vec("BWAY_B")
    pond = parse_vec("POND")
    ramp_foot = parse_vec("RAMP_FOOT")
    ramp_fork = parse_vec("RAMP_FORK")
    nj_yard = parse_vec("NJ_YARD")
    secret_tape = parse_vec("SECRET_TAPE_POS")
    carrier_stern = parse_vec("CARRIER_STERN")

    # AIRFIELD[]
    af0_x, af0_y, af0_z = -736.0, g("CURB"), 365.0
    af1_x, af1_y, af1_z = g("AIRPORT_RD") - 200.0, g("NJ_Y") + 0.06, g("BR_Z") + 460.0
    af_m = re.search(r"AIRFIELD\[\]\s*=\s*\{\{([^}]+)\},\s*\{([^}]+)\}\}", rm)
    if af_m:
        def eval_triplet(s: str) -> tuple[float, float, float]:
            parts = [eval(re.sub(r"(\d+(?:\.\d*)?|\.\d+)f\b", r"\1", t.strip()), {"__builtins__": {}}, env) for t in s.split(",")]
            return (float(parts[0]), float(parts[1]), float(parts[2]))
        af0_x, af0_y, af0_z = eval_triplet(af_m.group(1))
        af1_x, af1_y, af1_z = eval_triplet(af_m.group(2))

    # Casino City constants
    cc_x_m = re.search(r"constexpr\s+float\s+X\[\]\s*=\s*\{([^}]+)\}", cc)
    cc_z_m = re.search(r"constexpr\s+float\s+Z\[\]\s*=\s*\{([^}]+)\}", cc)
    cc_av_m = re.search(r"avenues\[\]\s*=\s*\{([^}]+)\}", cc)
    cc_st_m = re.search(r"streets\[\]\s*=\s*\{([^}]+)\}", cc)
    cc_ap_m = re.search(r"airportZ\s*=\s*([-\d.]+)", cc)
    cc_x = [x.strip() for x in cc_x_m.group(1).split(",")] if cc_x_m else []
    cc_z = [x.strip() for x in cc_z_m.group(1).split(",")] if cc_z_m else []
    cc_av = re.findall(r'"([^"]+)"', cc_av_m.group(1)) if cc_av_m else []
    cc_st = re.findall(r'"([^"]+)"', cc_st_m.group(1)) if cc_st_m else []
    cc_ap = cc_ap_m.group(1) if cc_ap_m else "?"

    # Vignette anchors for Ocean City Boardwalk & Liberty Island
    def vig_anchor(slug: str) -> tuple[str, str, str, str]:
        m = re.search(rf"GRIDLOCK_EXT_VIGNETTE\({slug},\s*(\w+),\s*([-\d.]+)f?,\s*([-\d.]+)f?,\s*([-\d.]+)f?\)", vr)
        if not m:
            return ("?", "?", "?", "?")
        z, x, y, r = m.groups()
        return (z, fmt_num(float(x)), fmt_num(float(y)), fmt_num(float(r)))

    oc_zone, oc_x, oc_z, oc_r = vig_anchor("ocean_city_boardwalk")
    lib_zone, lib_x, lib_z, lib_r = vig_anchor("liberty_island")

    # World streaming constants
    ws_gc_m = re.search(r"GC\s*=\s*([\d.]+)", ws)
    ws_near_m = re.search(r"NEAR_R\s*=\s*([\d.]+)", ws)
    ws_drop_m = re.search(r"DROP_R\s*=\s*([\d.]+)", ws)
    ws_dropd_m = re.search(r"DROP_R_DAMAGED\s*=\s*([\d.]+)", ws)
    ws_swap_m = re.search(r"SWAP\s*=\s*([\d.]+)", ws)
    ws_gx_m = re.search(r"GX\s*=\s*(\d+)\s*\+\s*NJ_EXTENSION\s*/\s*8", ws)
    ws_gz_m = re.search(r"GZ\s*=\s*(\d+)\s*\+\s*\(NORTH_EXTENSION\s*\+\s*SOUTH_EXTENSION\)\s*/\s*8", ws)
    tk_m = re.search(r"enum\s+TileKind\s*\{([^}]+)\}", ws)
    tk_list = [x.strip() for x in tk_m.group(1).split(",")] if tk_m else []
    gx_val = int(ws_gx_m.group(1)) + int(g("NJ_EXTENSION")) // 8 if ws_gx_m else 0
    gz_val = int(ws_gz_m.group(1)) + int(g("NORTH_EXTENSION") + g("SOUTH_EXTENSION")) // 8 if ws_gz_m else 0

    # Derive Ocean City origin if present
    oc_src = (ROOT / "src/world/ext/vig_ocean_city_boardwalk.inl").read_text(encoding="utf-8")
    oc_orig_m = re.search(r"o\{([-\d.]+),\s*terrainY\([^)]+\)\s*\+\s*CURB,\s*([-\d.]+)\}", oc_src)
    oc_orig = f"({oc_orig_m.group(1)}, {oc_orig_m.group(2)})" if oc_orig_m else f"({oc_x}, {oc_z})"

    out: list[str] = [
        "# GRIDLOCK '02 — World Coordinates",
        "",
        "<!-- Auto-generated by tools/gen_index.py — do not hand-edit. Run `python3 tools/gen_index.py --check`. -->",
        "",
        "Axis convention: `+x` east, `+z` south, `+y` up (metres). 47th St = `z = 0`. World bounds: `x ∈ ["
        f"{fmt_num(g('MAP_X0'))}, {fmt_num(g('MAP_X1'))}]`, `z ∈ [{fmt_num(g('MAP_Z0'))}, {fmt_num(g('MAP_Z1'))}]`.",
        "",
        "## 1. Manhattan Grid Constants (`src/core/roadmap.inl`)",
        "",
        f"- **Spacing**: `AV_P = {fmt_num(g('AV_P'))}`, `ST_P = {fmt_num(g('ST_P'))}`, `AV_X0 = {fmt_num(g('AV_X0'))}`, `AV_N = {fmt_num(g('AV_N'))}`, `CURB = {fmt_num(g('CURB'))}`, `WALK_AV = {fmt_num(g('WALK_AV'))}`, `WALK_ST = {fmt_num(g('WALK_ST'))}`",
        f"- **Broadway diagonal**: `BWAY_A = ({fmt_num(bway_a[0])}, {fmt_num(bway_a[1])})` → `BWAY_B = ({fmt_num(bway_b[0])}, {fmt_num(bway_b[1])})`, `BWAY_HW = {fmt_num(g('BWAY_HW'))}`, `BWAY_WALK = {fmt_num(g('BWAY_WALK'))}` (1-way downtown)",
        "",
        "| Idx | Avenue | X (m) | Road HW (m) | Traffic Dir |",
        "|---:|---|---:|---:|---|",
    ]

    def av_hw(i: int) -> str:
        return "13" if i == 0 else ("11" if i == 9 else "8")

    def av_dir(i: int) -> str:
        return "2-way" if i in (0, 9) else ("Uptown (−z)" if i in (2, 4, 6, 8, 11, 13) else "Downtown (+z)")

    for i, name in enumerate(av_names):
        out.append(f"| {i} | {name} | {fmt_num(av_x(i))} | {av_hw(i)} | {av_dir(i)} |")

    out.extend([
        "",
        "| Cross-Street | Z (m) | HW (m) | Note |",
        "|---|---:|---:|---|",
        f"| 78th (`ST_TIP`) | {fmt_num(st_z(int(g('ST_TIP'))))} | 6 | North headland tip (`TIP_X={fmt_num(g('TIP_X'))}`) |",
        f"| 72nd (`ST_HI`) | {fmt_num(st_z(int(g('ST_HI'))))} | 6 | Upper grid limit |",
        f"| 65th (`ST_FULL`) | {fmt_num(st_z(int(g('ST_FULL'))))} | 6 | North bank taper start |",
        f"| 59th | {fmt_num(st_z(59))} | 9 | 2-way, Central Park South |",
        f"| 57th | {fmt_num(st_z(57))} | 9 | 2-way, Hudson Bridge corridor |",
        f"| 47th | 0 | 6 | World Z origin |",
        f"| 42nd | {fmt_num(st_z(42))} | 9 | 2-way major crosstown |",
        f"| 34th | {fmt_num(st_z(34))} | 9 | 2-way major crosstown |",
        f"| 33rd (`ST_SOUTH`) | {fmt_num(st_z(int(g('ST_SOUTH'))))} | 6 | South bank taper start / Tunnel |",
        f"| 24th (`ST_LO`) | {fmt_num(st_z(int(g('ST_LO'))))} | 6 | Lower grid limit |",
        f"| 19th (`ST_POINT`) | {fmt_num(st_z(int(g('ST_POINT'))))} | 6 | South headland tip (`SOUTH_X={fmt_num(g('SOUTH_X'))}`) |",
        "",
        "## 2. Shorelines & Islands (`src/core/roadmap.inl`)",
        "",
        f"- **Water levels**: `WATER_Y = {fmt_num(g('WATER_Y'))}`, `RIVERBED = {fmt_num(g('RIVERBED'))}`",
        f"- **Core banks**: `SHORE_W = {fmt_num(g('SHORE_W'))}`, `SHORE_E = {fmt_num(g('SHORE_E'))}`, `NJ_SHORE = {fmt_num(g('NJ_SHORE'))}`, `queensShoreX(z) ≈ 2175 ± 62`",
        f"- **Headland curves**: `northWestBank`/`northEastBank` taper `65th → 78th` to `TIP_X = {fmt_num(g('TIP_X'))}` (`z={fmt_num(st_z(int(g('ST_TIP'))))}`); `southBank` tapers `32nd → 19th` to `SOUTH_X = {fmt_num(g('SOUTH_X'))}` (`z={fmt_num(st_z(int(g('ST_POINT'))))}`)",
        f"- **Roosevelt Island**: `rooseveltCX(z) ≈ 2046 ± 10`, `z ∈ [-1560, -95]`, half-width ≤ 45 m",
        f"- **North Shoal**: `({fmt_num(g('SHOAL_X'))}, {fmt_num(g('SHOAL_Z'))})`, radii `rx={fmt_num(g('SHOAL_RX'))}`, `rz={fmt_num(g('SHOAL_RZ'))}`",
        f"- **Liberty Island** (`vig_liberty_island.inl`): anchor `({lib_x}, {lib_z})`, radius `{lib_r}` m, zone `{lib_zone}`",
        "",
        "## 3. Non-Manhattan Regions & Elevations",
        "",
        "### Central Park & Hudson Bridge",
        f"- **Central Park**: `x ∈ [{fmt_num(g('PARK_X0'))}, {fmt_num(g('PARK_X1'))}]`, `z ∈ [{fmt_num(g('PARK_Z0'))}, {fmt_num(g('PARK_Z1'))}]`; Pond `({fmt_num(pond[0])}, {fmt_num(pond[1])})`, `r={fmt_num(g('POND_R'))}`, `y={fmt_num(g('POND_Y'))}`",
        f"- **57th St Bridge**: `BR_Z = {fmt_num(g('BR_Z'))}`, `x: {fmt_num(g('BR_X0'))} → {fmt_num(g('BR_X1'))} → {fmt_num(g('BR_X2'))}`, `y: 0 → {fmt_num(g('BR_Y1'))} → peak {fmt_num(g('BR_YM'))} → {fmt_num(g('NJ_Y'))}`, towers `{fmt_num(g('BR_TOWER_E'))}` / `{fmt_num(g('BR_TOWER_W'))}` (`H={fmt_num(g('BR_TOWER_H'))}`), `TOLL_X = {fmt_num(g('TOLL_X'))}`",
        f"- **East Tower Interchange**: `RAMP_FOOT = ({fmt_num(ramp_foot[0])}, {fmt_num(ramp_foot[1])}, {fmt_num(ramp_foot[2])})` (12th Ave/52nd), `RAMP_FORK = ({fmt_num(ramp_fork[0])}, {fmt_num(ramp_fork[1])}, {fmt_num(ramp_fork[2])})`",
        f"- **East River Drive**: `EDR_X = {fmt_num(g('EDR_X'))}`, `EDR_HW = {fmt_num(g('EDR_HW'))}`",
        "",
        "### NJ Palisades, Quarry & Waterfront",
        f"- **Plateau & Bluff**: `NJ_Z0 = {fmt_num(g('NJ_Z0'))}`, `NJ_Z1 = {fmt_num(g('NJ_Z1'))}`, `NJ_OLD_EDGE = {fmt_num(g('NJ_OLD_EDGE'))}`, `NJ_TOP = {fmt_num(g('NJ_TOP'))}`, `NJ_Y = {fmt_num(g('NJ_Y'))}`, `NJ_LOW = {fmt_num(g('NJ_LOW'))}`, `NJ_TILE_NORTH = {fmt_num(g('NJ_TILE_NORTH'))}` (`{fmt_num(g('NJ_NORTH_ROWS'))}` rows)",
        f"- **Extensions**: `NJ_EXTENSION = {fmt_num(g('NJ_EXTENSION'))}`, `NORTH_EXTENSION = {fmt_num(g('NORTH_EXTENSION'))}`, `SOUTH_EXTENSION = {fmt_num(g('SOUTH_EXTENSION'))}`",
        f"- **NJ Grid**: `NJ_HW = {fmt_num(g('NJ_HW'))}`, `RIVER_RD = {fmt_num(g('RIVER_RD'))}`; Avenues: " + ", ".join(f"{n} (`{x}`)" for n, x in zip(nj_avn, nj_av)),
        f"- **NJ Streets**: `NJ_ST` = [{', '.join(nj_st)}]; `NJ_ST_N` = [{', '.join(nj_stn)}]",
        f"- **Quarry / Yards**: Pit `x ∈ [{fmt_num(g('PIT_X0'))}, {fmt_num(g('PIT_X1'))}]`, `z ∈ [{fmt_num(g('PIT_Z0'))}, {fmt_num(g('PIT_Z1'))}]`, `y={fmt_num(g('PIT_Y'))}`; Export Yard `x→{fmt_num(g('YARD_X'))}`, `z ∈ [{fmt_num(g('YARD_Z0'))}, {fmt_num(g('YARD_Z1'))}]` (`NJ_YARD = ({fmt_num(nj_yard[0])}, {fmt_num(nj_yard[1])}, {fmt_num(nj_yard[2])})`); Oil Wharf `x→{fmt_num(g('OIL_X'))}`, `z ∈ [{fmt_num(g('OIL_Z0'))}, {fmt_num(g('OIL_Z1'))}]`",
        "",
        "### Casino City (`src/core/casino_city.inl`) & Boardwalk",
        f"- **Casino Grid** (`y = NJ_Y = {fmt_num(g('NJ_Y'))}`): `X = [{', '.join(cc_x)}]`, `Z = [{', '.join(cc_z)}]`, `airportZ = {cc_ap}`",
        "- **Casino Avenues**: " + ", ".join(cc_av),
        "- **Casino Streets**: " + ", ".join(cc_st),
        "- **`casinoClimb()`**: River Rd `(-1300, -1330, y=2)` → Boulevard East `(-1420, -1890, y=40)`",
        f"- **Ocean City Boardwalk** (`vig_ocean_city_boardwalk.inl`): anchor `({oc_x}, {oc_z})`, origin `{oc_orig}`, radius `{oc_r}` m, zone `{oc_zone}`",
        "",
        "### Palisade Heights Golf Club (`src/core/golf_course.inl`, `src/world/ext/golf_blocks.cpp`)",
        "- **Grounds**: `x ∈ [-3048, -2326]`, `z ∈ [-1468, -792]`, range to `x = -2164` from `z = -900`; holes, bunkers, lake and paths are tables and grids in `namespace Golf`; `Golf::land().lie(x, z)` tells tee, fairway, rough, fringe, green, sand, path and water apart",
        "- **Clubhouse** `(-2460, -883)`, level at `NJ_Y`; drive `CLUBHOUSE DR` from Bridge Plaza at `x = -2460`; cart barn `(-2405, -914)`; practice green `(-2418, -846)`; range mats `x = -2373`",
        "",
        "### Palisade Tunnel & Caisson Skate Park (`src/core/roadmap.inl`, `src/world/kit_tunnel.cpp`)",
        f"- **Main twin-bore**: `TUN_Z = {fmt_num(g('TUN_Z'))}`, `TUN_Y = {fmt_num(g('TUN_Y'))}`, `TUN_H = {fmt_num(g('TUN_H'))}`, `TUN_HW = {fmt_num(g('TUN_HW'))}` (`BORE_OFF = {fmt_num(g('TUN_BORE_OFF'))}`, `DIV_HW = {fmt_num(g('TUN_DIV_HW'))}`)",
        f"- **X profile**: Manhattan entry `TUN_E0={fmt_num(g('TUN_E0'))}` → E portal `{fmt_num(g('TUN_PORTAL_E'))}` → flat `[{fmt_num(g('TUN_FLAT_W'))}, {fmt_num(g('TUN_FLAT_E'))}]` → NJ portal `{fmt_num(g('TUN_PORTAL_W'))}` → exit `TUN_W0={fmt_num(g('TUN_W0'))}`",
        f"- **Maintenance Bay & Valve Room**: bay `x ∈ [{fmt_num(g('TUN_MAINT_X0'))}, {fmt_num(g('TUN_MAINT_X1'))}]`, `z ∈ [{fmt_num(g('TUN_MAINT_Z0'))}, {fmt_num(g('TUN_MAINT_Z1'))}]`; valve east `x→{fmt_num(g('TUN_VALVE_X1'))}`, `z ∈ [{fmt_num(g('TUN_VALVE_Z0'))}, {fmt_num(g('TUN_VALVE_Z1'))}]`",
        f"- **The Caisson Skate Park**: corridor `x ∈ [{fmt_num(g('TUN_CORR_X0'))}, {fmt_num(g('TUN_CORR_X1'))}]`, `z ∈ [{fmt_num(g('TUN_CORR_Z0'))}, {fmt_num(g('TUN_CORR_Z1'))}]`; hall `x ∈ [{fmt_num(g('TUN_SKATE_X0'))}, {fmt_num(g('TUN_SKATE_X1'))}]`, `z ∈ [{fmt_num(g('TUN_SKATE_Z0'))}, {fmt_num(g('TUN_SKATE_Z1'))}]`, `y ∈ [{fmt_num(g('TUN_SKATE_Y'))}, {fmt_num(g('TUN_SKATE_CEIL'))}]`; center `({fmt_num(g('TUN_SKATE_CX'))}, {fmt_num(g('TUN_SKATE_CZ'))})`",
        f"- **Secret Tape**: `SECRET_TAPE_POS = ({fmt_num(secret_tape[0])}, {fmt_num(secret_tape[1])}, {fmt_num(secret_tape[2])})`",
        "",
        "### NJ Industrial & Airfields (`src/core/roadmap.inl`, `src/world/ext/airfield.inl`)",
        f"- **NJ Industrial**: `IND_WEST_X = {fmt_num(g('IND_WEST_X'))}`, `IND_ST_M = {fmt_num(g('IND_ST_M'))}`, `IND_ST_S = {fmt_num(g('IND_ST_S'))}`, `AIRPORT_RD = {fmt_num(g('AIRPORT_RD'))}`",
        f"- **Airfield 0 (Hudson Municipal)**: `({fmt_num(af0_x)}, {fmt_num(af0_y)}, {fmt_num(af0_z)})` (pier off 12th Ave)",
        f"- **Airfield 1 (Palisade Airfield)**: `({fmt_num(af1_x)}, {fmt_num(af1_y)}, {fmt_num(af1_z)})` (west of `AIRPORT_RD`)",
        f"- **Carrier**: `CARRIER_STERN = ({fmt_num(carrier_stern[0])}, {fmt_num(carrier_stern[1])}, {fmt_num(carrier_stern[2])})`, `L = {fmt_num(g('CARRIER_LENGTH'))}` m",
        "",
        "## 4. Streaming Grid & Minimap Sync (`src/world/world_stream.inl`, `.cpp`)",
        "",
        f"- **Collision hash**: `GC = {ws_gc_m.group(1) if ws_gc_m else '?'} m`, `GX = {gx_val}`, `GZ = {gz_val}` (origin shift `x+{int(2060 + g('NJ_EXTENSION'))}`, `z+{int(1520 + g('NORTH_EXTENSION'))}`)",
        f"- **LOD radii**: `NEAR_R = {ws_near_m.group(1) if ws_near_m else '?'} m`, `DROP_R = {ws_drop_m.group(1) if ws_drop_m else '?'} m`, `DROP_R_DAMAGED = {ws_dropd_m.group(1) if ws_dropd_m else '?'} m`, `SWAP = {ws_swap_m.group(1) if ws_swap_m else '?'} s`",
        f"- **Tile kinds ({len(tk_list)})**: " + ", ".join(f"`{t}`" for t in tk_list),
        "- **Tile cells**: `TK_PARK` 4×4 (132×127 m); `TK_BRIDGE` 13×100 m; `TK_TUNNEL` 10×92 m + 1 skate/maint tile; `TK_JERSEY` `i∈[-7,3]`, `j∈[-5,19]` (175×135 m); `TK_AIRFIELD` 2 tiles; `TK_EDGE_N`/`TK_EDGE_S` per cross-street row",
        "",
        "### 6-File Geography / District Sync Checklist",
        "",
    ])

    for i, (path, what) in enumerate(SYNC_FILES, 1):
        out.append(f"{i}. {path} — {what}")
    out.append("")
    return "\n".join(out)


def main() -> int:
    check = "--check" in sys.argv[1:]
    if any(a not in ("--check", "-h", "--help") for a in sys.argv[1:]):
        print(__doc__, file=sys.stderr)
        return 2
    if "-h" in sys.argv[1:] or "--help" in sys.argv[1:]:
        print(__doc__)
        return 0

    targets = [
        (CODE_MAP_PATH, build_code_map()),
        (WORLD_COORDS_PATH, build_world_coords()),
    ]

    if check:
        stale = []
        for path, expected in targets:
            if not path.exists() or path.read_text(encoding="utf-8") != expected:
                stale.append(path.relative_to(ROOT).as_posix())
        if stale:
            print(f"gen_index: stale or missing docs: {', '.join(stale)}. Run `python3 tools/gen_index.py`.", file=sys.stderr)
            return 1
        print("gen_index: docs/CODE_MAP.md and docs/WORLD_COORDS.md are up-to-date.")
        return 0

    for path, content in targets:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")
        print(f"wrote {path.relative_to(ROOT)} ({len(content.splitlines())} lines, {len(content.encode('utf-8'))} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
