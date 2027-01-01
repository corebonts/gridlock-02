---
name: gridlock-add-vehicle
description: >-
  Use this skill when adding a new car, van, service vehicle, or truck to
  GRIDLOCK '02. Uses the 1-file Vehicle Extension Registry so audio, physics,
  softbody dents, traffic spawning, and saves work automatically.
---

# Add a New Vehicle to GRIDLOCK '02

Follow these steps in order. Do not edit `audio_dsp.cpp`, `driving.cpp`, `traffic.cpp`, or `saves.inl` — the 1-file vehicle registry handles all subsystems automatically.

## Step 1: Choose a Base Chassis & Read References

- Read `docs/ATMOSPHERE_AND_STYLE.md` for Fall 2002 NYC vehicle proportions, colors, and signage tone.
- Read `references/carbuild_api.md` for `VehSpec`, `VehExtMeta`, `CarDef`, and `CarBuild` primitives.
- Optionally skim `src/entities/ext/veh_ambulance.inl` as a working gold-standard example.

Pick the closest base chassis: `sedan`, `compact`, `sport`, `muscle`, `suv`, `limo`, `van`, `truck`, or `bus`.

## Step 2: Scaffold the Vehicle

```sh
python3 tools/gridlock_kit.py scaffold vehicle <slug> --base <base> --name "<Display Name>"
```
This creates `src/entities/ext/veh_<slug>.inl` and appends 1 line each to `vehicles_registry.inc` and `vehicles_includes.inc`.

## Step 3: Implement `veh_<slug>.inl`

Inside `namespace veh_ext_<slug>`:
1. **`spec()`**: Set realistic Fall 2002 dimensions (`half`, `cy`, `wheelR`, `wheelW`, `axF`, `axR`, `track`, `mass`, `power`, `vmax`, `seat`, `door`, `value`).
   - Keep `axF < half.x - wheelR` and `-axR < half.x - wheelR`.
   - Keep `door.z < -half.z - 0.50f` (left-hand driver door stand position).
2. **`meta()`**: Pick matching `audioBase`, `feelPreset`, `hullPreset`, `paintMode`, `wheels`, `hasSiren`, `isHeavy`, `isTall`, and `spawn` weights (`cityWeight`, `hellsWeight`, `njWeight`, `parkedWeight`).
   - An ordinary car must behave like every other car: set `isService = true` only for municipal, emergency, postal and company vehicles, and `isTaxi = true` only for cabs. `paintMode` only picks colors.
   - Gameplay code must ask these flags (`isTaxiKind(kind)`, `Life::private_(c)`), never guess from the paint or compare with `VK_CAB` alone.
   - Add the slug to the list of owned or unowned vehicles in `owner()` of `tools/test_street_scenes.cpp`.
3. **`paintSigns()`**: Paint crisp decals/liveries into `gAtlas.add(w, h, ...)` (keep each decal ≤ 640×256).
4. **`makeDef()`**: Start from `CarBuildT::defOf(VK_<BASE>)` and adjust `plan`, `sh`, `ctr`, `A[]`, `C[]`, `roofW`, `axF`, `axR`, `wy`, `ra` as needed.
5. **`buildArt(CarBuildT &b)`**: Call the base builder (`b.van()`, `b.sedan()`, `b.truck()`, etc.) or custom `CarBuild` panels, then add distinctive geometry (box module, roof rack, lightbar, satellite dish, boom, stripes, decals, brake/emergency `LT_*` glow meshes) via `MB m(&b.o.body)`.

## Step 4: Verify Build, Physics, ASan & 4-Angle Turntable

Verify also runs the geometry gate for this vehicle's models (z-fighting, missing or inside-out faces, holes). Fix every new finding it names; see rule 7 in `AGENTS.md`.

```sh
python3 tools/gridlock_kit.py verify --vehicle <slug> --asan
```
Check that:
- `EXT-VEHICLE PASS [<slug>]` prints with `lod0Tris <= 40000`, `moved >= 1.5m`, `finite=1`, and zero ASan/UBSan errors.
- `SMOKE TEST PASSED` prints with zero GL errors.
- If you can view images, open `/tmp/gridlock-inspect/<slug>/contact_sheet.png` and inspect all 4 turntable angles (`front_34`, `rear_34`, `side`, `top_34`) for wheel-arch alignment, ride height, decals, and 2002 NYC authenticity.
