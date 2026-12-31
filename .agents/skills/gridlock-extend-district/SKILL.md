---
name: gridlock-extend-district
description: >-
  Use this skill when extending GRIDLOCK '02 with a new district, island,
  shoreline, NJ expansion, under-river tunnel, road connection, or minimap
  geography update. Covers the 7-file geography sync checklist and common
  water/terrain/camera pitfalls.
---

# Extend a District, Island, Shoreline, or Tunnel in GRIDLOCK '02

Unlike standalone landmarks (`lm_*.inl`) or vignettes (`vig_*.inl`), expanding playable geography touches shared bounds, streaming, minimap rendering, and world assertions. Follow this checklist so roads, terrain, water, traffic, and maps stay in sync.

## Step 1: Read the Maps & Probe First

Never dump 4k–6k `.inl` monoliths or guess coordinates.
1. Read `docs/WORLD_COORDS.md` and `docs/CODE_MAP.md` first (regenerate with `python3 tools/gen_index.py` if stale).
2. Probe ground elevation, shore edges, and district membership at key points:
   ```sh
   python3 tools/gridlock_kit.py probe <X> <Z>
   python3 tools/gridlock_kit.py check-blocks A11:41 A9:48 --compact
   ```
3. Plan transitions against existing `District` constants (`DS_*`) and road grid helpers (`avX`, `stZ`, `westShoreX`, `eastShoreX`, `njShoreX`, `onFill`, `inUnderRiverTunnel`) in `src/core/roadmap.inl`.

## Step 2: The 7-File Geography Sync Checklist

Update **all** applicable files together so nothing drifts out of sync:

1. **`src/core/roadmap.inl`** — District enum (`DS_*`) and `DS_NAME[]`, `districtAt()`, shore/fill functions (`njShoreX`, `westShoreX`, `eastShoreX`, `onFill`), `inUnderRiverTunnel()`, avenue/street bounds (`ST_TIP`, `ST_POINT`, `ST_LO`, `ST_HI`, `ST_SOUTH`), road cuts, and `extLandmarkSpecialAt()`.
2. **World tile builders** — Choose the matching file(s):
   - `src/world/kit_river_nj.cpp`: Hudson piers (`VZ_SHORE`), East River (`VZ_EAST`), Palisade Heights NJ (`VZ_JERSEY`), boardwalk/cliff drives, waterfront quays.
   - `src/world/kit_north.cpp`: Northern Manhattan (`VZ_NORTH`) and southern Manhattan / Battery / harbor islands (`VZ_SOUTH`).
   - `src/world/kit_tunnel.cpp`: Under-river tunnel portals, shafts, divider caps, dry road deck, lighting, and ventilation structures.
   - Call `extVignettesIn(zone, x0, x1, z0, z1, fine)` for any new vignette zone coverage.
3. **`src/world/world_stream.inl` / `world_stream.cpp`** — Extend tile streaming bounds, active chunk predicates, and far/near LOD coverage so new land, islands, and tunnels load seamlessly before the player arrives.
4. **`src/ui/city_plan.cpp`** — **Easy to forget!** Update minimap and full-screen city map coastline polygons, island outlines, roads/bridges/tunnels, skatepark/district shading, and map labels (`BK_EXT_*` pulls automatically from `landmarks_registry.inc`, while district/park labels live here).
5. **`src/gameplay/street_life.inl` / `street_life.cpp`** — Wire pedestrian, parked-car, and traffic/spawn region checks (`traffic.cpp` / `boating.inl` if new road loops or boat passages are affected).
6. **`tools/gridlock_kit.py`** — Sync map bounds, zone extents, and block conflict checks so future agents accurately inspect and scaffold inside the new area.
7. **`linux/linux_main.cpp`** (plus `linux/casino_checks.inl` / `linux/flight_checks.inl` when applicable) — Add or update headless assertions for streamed ground elevation, continuous driving routes, boat-passage clearance, tunnel dryness, and zero GL errors.

## Step 3: Common Pitfalls

- **`M_RIVER` vs raw `p.y` in `src/core/renderer.inl`**: Water detection in env-map baking explicitly checks `mat == M_RIVER || mat == M_WATER` (skipping horizontal water quads). Never assume water is identified purely by `p.y`, and never paint dry tunnel roads, ramps, or low piers with `M_RIVER`/`M_WATER`.
- **Pier & waterfront heights**: Ground shoreline decks above `WATER_Y` (e.g., `fmaxf(terrainY(x, z), 0.5f)` where terrain dips near water, or `terrainY(...) + CURB` on solid aprons), and extend foundation solids down to `RIVERBED` (`solidPoly(p, RIVERBED, y, SF_CONCRETE)`) so players cannot clip underneath piers. Check harbor camera angles aren't blocked by seawalls or low deck undersides.
- **Terrain road cuts & Z-fighting**: Cut terrain/asphalt away with `cutGround` / `indPaving` pads rather than stacking two horizontal slabs at the same `y`. On tall roofs, use `insetRoof = true` on `extFacadeBox(...)` so the gravel roof doesn't Z-fight over the stone cornice top.
- **Save backwards compatibility**: Never reorder existing `DS_*`, `VK_*`, or `BK_*` values referenced by `save.txt`. Append new enums cleanly.

## Step 4: Verify & Regenerate Index

Run `python3 tools/gridlock_kit.py geometry` after any geography change: land that is walkable but not drawn, shore gaps and overlapping road or pad surfaces show up there (`--at X Z R` while iterating).

1. Compile and run static audits + targeted verification suite:
   ```sh
   ./linux/build.sh --dev
   python3 tools/gridlock_kit.py audit-static
   python3 tools/gridlock_kit.py verify --no-build --only <casino|airfields|launcher|south|tunnel|all> --summary
   ```
2. Capture multi-angle screenshots (overview, street-level approach, shore/minimap seams) in a single run with `tools/shot.py`:
   ```sh
   python3 tools/shot.py capture --spec shots.json
   ```
   Use `python3 tools/shot.py compare --before A --after B --out diff.png` for before/after regressions. Inspect the PNG contact sheets visually.
3. Regenerate the repo index docs once coordinates or files change:
   ```sh
   python3 tools/gen_index.py
   ```
