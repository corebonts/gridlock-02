---
name: gridlock-add-vignette
description: >-
  Use this skill when adding a new Fall 2002 NYC storefront shop or a localized
  street/park/pier/NJ vignette (pocket seating, chess pavilion, food stall,
  skate spot, scenic overlook) to GRIDLOCK '02.
---

# Add a Storefront Shop or Street Vignette to GRIDLOCK '02

## Option A: Add a Storefront Shop (1 Line!)

Shops automatically generate painted signs, window neon, awnings, and furnished interiors across Midtown and Hell's Kitchen.

1. Read `docs/ATMOSPHERE_AND_STYLE.md` for Fall 2002 NYC shop naming & colors.
2. Run:
   ```sh
   python3 tools/gridlock_kit.py scaffold shop \
     --name "WEST SIDE ESPRESSO" \
     --sub "CAPPUCCINO * PASTRIES * CANNOLI" \
     --interior c --bg 0x3a2418 --fg 0xf6ebd2 --trim 0xc88a32 --neon "ESPRESSO"
   ```
   `--interior` choices: `s` (shelves), `c` (counter/cafe), `b` (bar/bottles), `n` (neon/media), `w` (wash/cleaners).
3. Verify:
   ```sh
   python3 tools/gridlock_kit.py verify
   ```

## Option B: Add a Localized Street / Park / Pier / NJ / North / South Vignette

Use vignettes for small environmental storytelling spots without replacing a full city block. All 7 `VigZone` values (defined in `src/world/ext/world_ext_api.h`):
- `block` (`VZ_BLOCK`): sidewalk corners, pocket plazas, alley skate spots
- `park` (`VZ_PARK`): Central Park (`x: 277..779, z: -1420..-926`) pavilions, chess tables, sculptures
- `shore` (`VZ_SHORE`): Hudson Piers & promenade (`x: -700..-440`)
- `east` (`VZ_EAST`): East River Promenade (`x: 1850..1908`)
- `jersey` (`VZ_JERSEY`): Palisade Heights NJ, industrial waterfront, Casino City & Ocean City (`x: -2450..-1200`)
- `north` (`VZ_NORTH`): Northern Manhattan, Hamilton & Northwood shoreline (`z <= stZ(68)`)
- `south` (`VZ_SOUTH`): Battery Point, Battery skatepark & Liberty Island (`z >= stZ(ST_LO)`)

### Steps

Verify also runs the geometry gate for this vignette (z-fighting, missing or inside-out faces, holes). Fix every new finding it names; see rule 7 in `AGENTS.md`.
1. Probe ground elevation and check for open clearance (away from road centerlines and building walls):
   ```sh
   python3 tools/gridlock_kit.py probe <X> <Z>
   ```
   Check `docs/WORLD_COORDS.md` for district boundaries before choosing coordinates.
2. Scaffold:
   ```sh
   python3 tools/gridlock_kit.py scaffold vignette <slug> --zone <block|park|shore|east|jersey|north|south> --x <X> --z <Z> --radius <R>
   ```
3. Edit `src/world/ext/vig_<slug>.inl`:
   - Keep all atlas UVs `inline static vec4`.
   - Use `terrainY(ax, az)` for ground elevation (essential in Central Park, North/South hills, and NJ!).
   - For **water-level or pier vignettes** where terrain dips near/under `WATER_Y`, clamp with `fmaxf(terrainY(ax, az), 0.5f)` (or match the pier apron height) and extend deck foundation solids down to `RIVERBED` (e.g., `solidPoly(p, RIVERBED, y, SF_CONCRETE)`) so players cannot clip underneath.
   - Use `LandKit` helpers (`extGrindLedge`, `extPlanter`, `extBox`, `extCanopy`, `extWarmLight`), `industrial_kit.inl` helpers where appropriate, plus `prop(PR_...)` and `sign(...)`.
   - Gate props and fine details behind `if (nr)`.
4. Verify & visually inspect:
   ```sh
   python3 tools/gridlock_kit.py audit-static
   python3 tools/gridlock_kit.py verify --no-build --vignette <slug> --summary
   ```
   For custom multi-angle views or before/after look-dev diffs, use `tools/shot.py`:
   ```sh
   python3 tools/shot.py capture --spec shots.json
   python3 tools/shot.py compare --before before.png --after after.png --out diff.png
   ```
   Inspect `/tmp/gridlock-inspect/<slug>/contact_sheet.png` (or your `shot.py` sheet) to confirm ground/waterline alignment, proportions, and zero clipping.
