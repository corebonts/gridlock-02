---
name: gridlock-verify-and-deploy
description: >-
  Use this skill when building GRIDLOCK '02, running headless verification
  suites, capturing look-dev or before/after screenshots with tools/shot.py, or
  deploying to an Android device over ADB/Tailscale.
---

# Build, Verify, Capture, and Deploy GRIDLOCK '02

Use this canonical fast loop for both Linux verification and Android ARM64 deployment. Do not fork `linux_main.cpp`, do not hand-write PPM→PNG converters, and do not poll background logs.

## 1. Canonical Linux Fast Loop

Run builds synchronously (the script uses auto-`ccache` and incremental TU compilation):

```sh
# 1) Fast syntax check on the single TU you edited
./linux/build.sh --check <tu>       # core | audio_dsp | world_kit | characters | vehicle_art | gridlock, or a piece: driving, replay, landmarks...

# 2) Incremental dev build (-O1) — or --asan for memory/UB checking
./linux/build.sh --dev

# 3) Static safety audit (headers, static atlas UVs, save compat, etc.)
python3 tools/gridlock_kit.py audit-static

# 4) Targeted verification without rebuilding
python3 tools/gridlock_kit.py verify --no-build --only <suite> --summary
```

Valid `--only <suite>` values: `landmarks`, `vehicles`, `casino`, `airfields`, `launcher`, `south`, `tunnel`, `all`.

Add `--landmark <slug>`, `--vehicle <slug>`, or `--vignette <slug>` when verifying a specific extension addition.

### Geometry gate (z-fighting, missing faces, holes)

`verify` (whole city with `all`, or just the named `--landmark` / `--vignette` / `--vehicle`) builds `linux/build/gridlock-audit` and fails on any finding that is new or larger than in `tools/geometry_baseline.json`.

```sh
python3 tools/gridlock_kit.py geometry                      # whole city, about 3 minutes plus the build
python3 tools/gridlock_kit.py geometry --at -1800 -1220 60  # only around a point
python3 tools/gridlock_kit.py geometry --write-baseline     # accept what is left, then give each new entry a reason
```

Kinds: `zfight` (two faces in one plane), `seethrough` (a one-sided face seen from behind), `backlit` (a two-sided face seen from behind), `hole` (walkable land with nothing drawn). Each comes with the source line and an `--inspect-point` command; all of them are in `/tmp/gridlock-inspect/geometry/geometry.json`. In shot specs `fov` is in radians.

## 2. Multi-Shot Visual Capture & Before/After Diffs

Use `tools/shot.py` instead of writing ad-hoc Python PIL scripts or copying `linux_main.cpp` to `/tmp`. It wraps `linux/build/gridlock --headless --no-audio --inspect-batch ...` in a **single startup**, converts PPM→PNG automatically, and builds a labeled contact sheet.

```sh
# Capture one or more shots from CLI or a JSON spec
python3 tools/shot.py capture --shot ...
python3 tools/shot.py capture --spec shots.json

# Build or re-label a contact sheet from existing PNGs
python3 tools/shot.py sheet ...

# Generate a side-by-side / diff comparison image
python3 tools/shot.py compare --before before.png --after after.png --out diff.png
```

Inspect the resulting PNG contact sheets directly before finishing any visual change.

## 3. Android / Tailscale Deploy (`com.gridlock02.app`)

`./android/deploy.sh` preflights ADB **before** building and fails fast in ≤3 seconds if no device is reachable.

```sh
# Fast dev APK over Tailscale wireless ADB (default port or explicit port)
./android/deploy.sh --tailscale --dev
./android/deploy.sh --tailscale <port> --dev

# Connect to an explicit wireless ADB host:port
./android/deploy.sh --connect <host:port> --dev

# Target a specific USB/wireless serial, skip rebuild, check ADB only, or capture logcat
./android/deploy.sh --serial <S> --dev
./android/deploy.sh --skip-build --connect <host:port>
./android/deploy.sh --check-only
./android/deploy.sh --logcat 15
```

- **Package ID**: `com.gridlock02.app`
- **Several connections**: with `--connect <host:port>` that address is used even if the same phone is also listed over mDNS. The game is stopped and started again after every install, so the new code is what runs.
- **Fail-fast rule**: If `--tailscale` or `--check-only` reports no reachable device, **stop immediately and ask the user for the current wireless ADB `host:port`**. Never run port scans or retry loops.
- Omit `--dev` only for a full release build + ART AOT `speed` compilation on device.

## 4. Zero-Polling Rule

- Run `./linux/build.sh`, `tools/gridlock_kit.py verify`, `tools/shot.py`, and `./android/deploy.sh` synchronously.
- **Never** redirect builds to `/tmp/*.log` and poll with `tail`, `ps`, or `sleep` loops.
- Keep verification output focused using `--summary` and `--only <suite>`.
