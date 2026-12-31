---
name: gridlock-add-landmark
description: >-
  Use this skill when adding a new custom landmark, plaza, or full-block
  building to GRIDLOCK '02. Provides the fail-proof 1-file workflow using
  LandKit, block conflict checks, Fall 2002 NYC art rules, and headless
  visual verification.
---

# Add a Custom Landmark to GRIDLOCK '02

Follow these steps in order. Do not edit `roadmap.inl`, `kit_*.cpp`, or `city_plan.cpp` — the extension registry wires everything automatically.

## Step 1: Pick & Verify a Conflict-Free Block

Run the map and conflict checker (never guess a block):
```sh
python3 tools/gridlock_kit.py map --free-only
python3 tools/gridlock_kit.py check-block <AV> <ST>
```
Only proceed if `VERDICT: SAFE & CLEAR FOR NEW LANDMARK`.

## Step 2: Read Style Rules & Reference Example

- Read `docs/ATMOSPHERE_AND_STYLE.md` for Fall 2002 NYC colors, `Mat` materials, and scale.
- Read `references/landkit_api.md` for all `LandKit` helper signatures.
- Optionally skim `src/world/ext/lm_clinton_firehouse.inl` as a working gold-standard example.

## Step 3: Scaffold the Landmark

```sh
python3 tools/gridlock_kit.py scaffold landmark <slug> --av <AV> --st <ST> --name "<MAP LABEL>"
```
This creates `src/world/ext/lm_<slug>.inl` and registers it in `landmarks_registry.inc` and `landmarks_includes.inc`.

## Step 4: Implement `lm_<slug>.inl`

Rules to prevent common failures:
1. **Static atlas UVs only**: Declare all `vec4` texture UVs as `inline static vec4 lm_<slug>_tFoo;`. Never add non-static members to `Kit`.
2. **Always start `lm_<slug>_build(const Block &b, bool nr)` with**:
   ```cpp
   const ExtPad pad = extBlockBase(b, nr, 5.2f);
   ```
   Keep all building walls and solids inside `[pad.x0..pad.x1]` and `[pad.z0..pad.z1]` so nothing protrudes into road lanes!
3. **Street-wall continuity**: Unless building an open park/plaza, fill the block with authentic NYC massing (e.g., main landmark + flanking pre-war buildings or courtyard walls) so it blends naturally with Midtown.
4. **Near (`nr == true`) vs Far (`nr == false`) LOD**:
   - Build main building volumes, plazas, and major signs for both `nr` and `!nr`.
   - Gate props (`prop(...)`), rooftop clutter (`extRooftopKit`), fine rails, and warm lights (`extWarmLight`) behind `if (nr)`.
5. **Skateability & Life**: Include at least 1–2 skateable ledges (`extGrindLedge`) or planter rims (`extPlanter`), warm night lights (`extWarmLight`), and crisp painted signage (`gAtlas.add(...)`, sizes ≤ 512×256).

## Step 5: Verify Build, Audit & Visual Contact Sheet

Verify also runs the geometry gate for this landmark (z-fighting, missing or inside-out faces, holes). Fix every new finding it names; see rule 7 in `AGENTS.md`.

```sh
python3 tools/gridlock_kit.py verify --landmark <slug>
```
Check that:
- `EXT-LANDMARK PASS [<slug>]` prints with `roadSpill=0`, `nearTris <= 45000`, `farTris <= 6000`, `solids <= 250`, `lights <= 24`.
- `SMOKE TEST PASSED` prints with zero GL errors.
- If you can view images, open `/tmp/gridlock-inspect/<slug>/contact_sheet.png` and verify silhouette, Fall 2002 NYC atmosphere, signage legibility, and street fit. Fix any visual issues and re-verify.
