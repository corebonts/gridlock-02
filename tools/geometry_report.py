#!/usr/bin/env python3
"""
GRIDLOCK '02 — turns the geometry audit's findings into source lines and a verdict.

The audit itself is `gridlock-audit --verify-suite geometry` (see linux/geometry_checks.inl):

    python3 tools/gridlock_kit.py geometry                    # whole city, judged against the baseline
    python3 tools/gridlock_kit.py geometry --at -1800 -1220 60
    python3 tools/gridlock_kit.py geometry --write-baseline   # after a deliberate decision to keep something

Findings are grouped by the source lines that emitted the faces, so that one faulty helper is one entry.
"""

import argparse
import json
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BIN = ROOT / "linux/build/gridlock-audit"
BASELINE = ROOT / "tools/geometry_baseline.json"
OUT = Path("/tmp/gridlock-inspect/geometry")

# Frames that only pass vertices through: the source line that matters is their caller.
PLUMBING = ("core/renderer.inl", "core/math.inl", "core/core.cpp", "/usr/include/")

EXPLAIN = {
    "hole": "walkable land with nothing drawn on it",
    "seethrough": "culled face seen from behind (wrong winding, or a missing face)",
    "backlit": "solid two-sided face seen from behind (wrong winding, lit inside out)",
    "zfight": "two faces in one plane, fighting for depth",
}


def resolve(binary, addresses):
    """address -> list of 'file:line' from innermost outwards, plumbing left out."""
    addresses = sorted(addresses)
    frames = {}
    if not addresses:
        return frames
    res = subprocess.run(
        ["addr2line", "-e", str(binary), "-a", "-i"], input="\n".join(addresses) + "\n",
        capture_output=True, text=True, check=True,
    )
    current = None
    for line in res.stdout.splitlines():
        if line.startswith("0x"):
            current = format(int(line, 16), "x")
            frames[current] = []
            continue
        place = line.split(" (discriminator")[0]
        if current is None or place.startswith("??") or any(p in place for p in PLUMBING):
            continue
        place = place.replace(str(ROOT) + "/", "")
        if not frames[current] or frames[current][-1] != place:
            frames[current].append(place)
    return frames


def chain_places(chain, frames):
    places = []
    for address in chain.split(","):
        for place in frames.get(format(int(address, 16), "x"), []):
            if not places or places[-1] != place:
                places.append(place)
    return places


def read_findings(path, binary):
    rows = [line.rstrip("\n").split("\t") for line in path.read_text().splitlines() if line]
    named = all(not r[1].startswith("mat") for r in rows)
    addresses = set()
    if named:
        for r in rows:
            for chain in (r[1], r[2]):
                if chain != "-":
                    addresses.update(chain.split(","))
    frames = resolve(binary, addresses)

    def places(chain):
        if chain == "-":
            return []
        return chain_places(chain, frames) if named else [chain]

    groups = {}
    for kind, a, b, count, area, lod, pos, eye, mat, where in rows:
        pa, pb = places(a), places(b)
        sa, sb = (pa[0] if pa else "?"), (pb[0] if pb else "?")
        if kind == "hole":
            # Holes have no source line: they are told apart by where they are.
            x, _, z = (float(v) for v in pos.split(","))
            key = f"hole {where} {round(x / 16) * 16} {round(z / 16) * 16}"
            sites = []
        else:
            sites = sorted({sa, sb}) if kind == "zfight" else [sa]
            key = " ".join([kind] + sorted(strip_line(s) for s in sites))  # by their text: line numbers change
        g = groups.setdefault(key, {
            "kind": kind, "sites": sites, "count": 0, "area": 0.0, "lod": 9, "best": -1.0,
            "callers": [], "pos": pos, "eye": eye, "where": where,
        })
        g["count"] += int(count)
        g["area"] += float(area)
        g["lod"] = min(g["lod"], int(lod))
        if float(area) > g["best"]:
            g.update(best=float(area), pos=pos, eye=eye, where=where,
                     sites=sorted({sa, sb}) if kind == "zfight" else sites,
                     callers=[" < ".join(p[1:4]) for p in ([pa, pb] if kind == "zfight" else [pa]) if len(p) > 1])
    return groups


_SOURCE = {}


def strip_line(site):
    """A key that survives lines being added above: the file and the text of the line."""
    name, _, number = site.rpartition(":")
    if not name or not number.isdigit():
        return site
    if name not in _SOURCE:
        path = ROOT / name
        _SOURCE[name] = path.read_text(errors="replace").splitlines() if path.exists() else []
    lines = _SOURCE[name]
    n = int(number) - 1
    text = " ".join(lines[n].split()) if 0 <= n < len(lines) else number
    return f"{name}[{text[:80]}]"


def show(key, g):
    size = f"{g['area']:.0f} m2" if g["kind"] in ("hole", "zfight") else f"{g['count']} rays"
    lod = f", from detail level {g['lod']}" if g["kind"] == "zfight" and g["lod"] else ""
    print(f"  [{g['kind']}] {' + '.join(g['sites']) or g['where']}  ({size}{lod}, {g['where']})")
    for caller in dict.fromkeys(g["callers"]):
        print(f"        via {caller}")
    p, e = g["pos"], g["eye"]
    print(f"        at {p}   look: linux/build/gridlock --headless --no-audio --inspect-point {e} --look {p} "
          f"--screenshot /tmp/gridlock-inspect/geometry/look.ppm")


def run(at=None, write_baseline=False, limit=25, binary=BIN, build=True, baseline=BASELINE):
    if build:
        res = subprocess.run([str(ROOT / "linux/build.sh"), "--audit"], cwd=ROOT, capture_output=True, text=True)
        if res.returncode:
            sys.stderr.write((res.stdout or "")[-3000:] + (res.stderr or "")[-3000:])
            return res.returncode
    if not Path(binary).exists():
        sys.stderr.write(f"ERROR: {binary} not found: drop --no-build\n")
        return 1
    OUT.mkdir(parents=True, exist_ok=True)
    tsv = OUT / "geometry.tsv"
    if tsv.exists():
        tsv.unlink()
    cmd = [str(binary), "--headless", "--no-audio", "--verify-suite", "geometry", "--out-dir", str(OUT),
           "--width", "320", "--height", "180"]
    if at:
        cmd += ["--audit-at", ",".join(str(v) for v in at)]
    res = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if res.returncode or not tsv.exists():
        sys.stderr.write((res.stdout + res.stderr)[-4000:])
        return res.returncode or 1
    for line in (res.stdout + res.stderr).splitlines():
        if "triangles per detail level" in line:
            print(line[line.index("GEOMETRY"):])
    groups = read_findings(tsv, binary)

    known = json.loads(baseline.read_text()) if baseline.exists() else {}
    if write_baseline:
        out = {k: {"area": round(g["area"] * 1.0, 3), "reason": known.get(k, {}).get("reason", "")}
               for k, g in sorted(groups.items())}
        baseline.write_text(json.dumps(out, indent=1, sort_keys=True) + "\n")
        print(f"Baseline written: {baseline.relative_to(ROOT)} ({len(out)} entries)")
        blank = [k for k, v in out.items() if not v["reason"]]
        if blank:
            print(f"{len(blank)} entries have no reason yet; fill in \"reason\" for each, or fix them:")
            for k in blank[:40]:
                print(f"  {k}")
        return 0

    def worse(key, g):
        old = known.get(key)
        # A little slack: which of two neighbouring cells reports a shared face depends on rounding.
        return old is None or g["area"] > old["area"] * 1.2 + .5

    new = {k: g for k, g in groups.items() if worse(k, g)}
    totals = defaultdict(int)
    for g in new.values():
        totals[g["kind"]] += 1
    print(f"GEOMETRY: {len(groups)} finding(s), {len(groups) - len(new)} in the baseline, {len(new)} new or grown")
    order = ["hole", "seethrough", "backlit", "zfight"]
    for kind in order:
        items = sorted(((k, g) for k, g in new.items() if g["kind"] == kind), key=lambda kg: -kg[1]["area"])
        if not items:
            continue
        print(f"\n== {kind}: {len(items)} — {EXPLAIN[kind]}")
        for key, g in items[:limit]:
            show(key, g)
        if len(items) > limit:
            print(f"  ... {len(items) - limit} more (--limit)")
    (OUT / "geometry.json").write_text(json.dumps(groups, indent=1))
    if new:
        print(f"\nGEOMETRY FAIL ({', '.join(f'{k} {v}' for k, v in totals.items())}). All of them: {OUT / 'geometry.json'}")
        return 1
    print("GEOMETRY PASS")
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--at", nargs=3, type=float, metavar=("X", "Z", "R"), help="keep to a circle")
    ap.add_argument("--write-baseline", action="store_true")
    ap.add_argument("--no-build", action="store_true")
    ap.add_argument("--limit", type=int, default=25)
    args = ap.parse_args()
    if args.write_baseline and args.at:
        ap.error("the baseline covers the whole city: drop --at")
    sys.exit(run(args.at, args.write_baseline, args.limit, build=not args.no_build))


if __name__ == "__main__":
    main()
