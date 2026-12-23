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

## Option B: Add a Localized Street / Park / Pier / NJ Vignette

Use vignettes for small environmental storytelling spots without replacing a full city block:
- `block`: sidewalk corners, pocket plazas, alley skate spots
- `park`: Central Park (`x: 277..779, z: -1420..-926`) pavilions, chess tables, sculptures
- `shore`: Hudson Piers & promenade (`x: -700..-440`)
- `east`: East River Promenade (`x: 1850..1908`)
- `jersey`: Palisade Heights NJ (`x: -1960..-1200`) diners, overlooks, roadside spots

### Steps
1. Pick safe open coordinates (away from road centerlines and building walls).
2. Scaffold:
   ```sh
   python3 tools/gridlock_kit.py scaffold vignette <slug> --zone <block|park|shore|east|jersey> --x <X> --z <Z> --radius <R>
   ```
3. Edit `src/world/ext/vig_<slug>.inl`:
   - Keep all atlas UVs `inline static vec4`.
   - Use `terrainY(ax, az)` for ground elevation (essential in Central Park & NJ hills!).
   - Use `LandKit` helpers (`extGrindLedge`, `extPlanter`, `extBox`, `extCanopy`, `extWarmLight`) + `prop(PR_...)` + `sign(...)`.
   - Gate props and fine details behind `if (nr)`.
4. Verify & visually inspect:
   ```sh
   python3 tools/gridlock_kit.py verify --vignette <slug>
   ```
   Open `/tmp/gridlock-inspect/<slug>/contact_sheet.png` to confirm ground alignment, proportions, and zero clipping.
