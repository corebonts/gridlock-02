# `LandKit` API Reference (`src/world/ext/land_kit.inl`, bodies in `land_kit.cpp`)

Every `src/world/ext/lm_<slug>.inl` is included inside `Landmarks`, a class on top of `gridlock_kit_impl::Kit` (`src/world/landmarks.cpp`), giving you direct access to `LandKit` helpers plus core `Kit` primitives.

## Coordinate System
- `+x` = East, `-x` = West
- `+y` = Up (`0` = road asphalt, `CURB` = `0.14f` = sidewalk top)
- `+z` = South (downtown), `-z` = North (uptown)
- Standard Manhattan block kerb footprint: ~160m (E–W) × ~64m (N–S).
- Safe buildable `ExtPad` (after 5.2m sidewalk inset): ~149m × ~53m.

## `LandKit` Helpers

### `ExtPad extBlockBase(const Block &b, bool nr, float walkInset = 5.2f)`
Lays perimeter roads, sidewalks, kerbs, corner streetlamps, and sidewalk trees. Returns:
- `pad.x0, pad.x1, pad.z0, pad.z1`: safe buildable rectangle
- `pad.cx, pad.cz`: center of block
- `pad.w, pad.d`: buildable width (E–W) and depth (N–S)

### `void extFacadeBox(x0, x1, z0, z1, y0, y1, wallCol, mat, style, trimCol, seed, nr, baseH = 4.2f, insetRoof = false)`
Draws a complete NYC building volume with procedural windows (`M_FACADE`, `M_CURTAIN`, `M_BRICK`, or `M_STONE`), stone base plinth, top cornice, gravel roof (`M_ROOF`), and collision solid when `nr == true`.
- `style`: `0..7` selects window bay style for `M_FACADE`.
- `baseH`: ground-floor stone plinth height (set `0.f` on upper setback tiers).
- `insetRoof`: when `true`, raises the gravel roof to cornice top (`y1 + 0.55f`) and insets it inside four stone parapet strips so the roof shares edges with the cornice instead of Z-fighting or covering its top.

### `void extSetbackTower(cx, cz, tiers, nTiers, wallCol, trimCol, mat, style, seed, nr)`
Stacks an array of `ExtTier{hw, hd, y0, y1}` into a classic stepped NYC skyscraper.

### `void extBox(vec3 lo, vec3 hi, Finish f, int surf, bool nr, bool thin = false)`
Draws an axis-aligned box and adds a `solidBox` when `nr && surf >= 0`.
- `surf`: `SF_CONCRETE`, `SF_BRICK`, `SF_METAL`, `SF_WOOD`, `SF_GRASS`, or `-1` (no solid).

### `void extPlaza(x0, x1, z0, z1, y, stoneCol, nr)`
Paved stone/granite plaza slab (`M_PAVER`) with solid ground.

### `void extGrindLedge(vec3 lo, vec3 hi, unsigned stoneCol, unsigned capCol, const char *name, bool nr)`
Granite/concrete ledge with metal coping and skateable `Rail` edges.

### `void extPlanter(vec3 lo, vec3 hi, unsigned stoneCol, int seed, bool nr, bool withTree = true)`
Stone planter box with soil, optional autumn tree (near prop + far billboard tree), and skateable rim.

### `void extCanopy(float cx, float cz, float y, float hw, float hd, unsigned col, bool nr)`
Fabric awning / steel marquee canopy.

### `void extRooftopKit(x0, x1, z0, z1, roofY, seed, nr)`
Adds a brick stair bulkhead, classic wooden NYC water tower, and HVAC boxes (near LOD only).

### `void extWarmLight(vec3 p, float radius = 14.f, vec3 col = {1.f, .82f, .54f})`
Adds a warm night-time point light (clamped to safe radius & intensity).

## Useful Core `Kit` Helpers Also Available
- `sign(vec3 origin, vec3 rightVec, vec3 upVec, vec4 uv, float emis = 0)` — places a painted `gAtlas` decal quad.
- `prop(PR_BENCH | PR_LANTERN | PR_TRASH | PR_HYDRANT | PR_BOLLARD | PR_BIKERACK | PR_CAFE_UMBRELLA | PR_PRECINCT_LAMP | PR_TREE_A..C, vec3 pos, float yaw)`
- `rail({p0, p1, ...}, SF_METAL | SF_CONCRETE, "Spot Name")` — custom grind rail.
- `MB m = mb(); m.st = S(hex, Mat, rough, emis, param); m.bbox(...); m.cyl(...); m.quad(...);`
- `gAtlas.add(w, h, [](Paint &p){ p.all(...); p.frame(...); p.fill(...); p.text(...); });` (call ONLY inside `lm_<slug>_paint()`).

## Related Extension Kits

### Industrial & Maritime Kit (`src/world/ext/industrial_kit.inl`)
Reusable LOD-aware helpers (included inside `Kit`) for factories, air-cargo hubs, quarries, rail yards, and harbors. Atlas UVs are initialized by `paintIndustrialKit()` (`tIndAirCargo`, `tIndFoundry`, `tIndPortGate`, `tIndRefinery`, `tIndQuarry`, `tIndConPower`):
- `indSawtoothFactory(o, w, d, wallH, bays, brickCol, alongX, fine, signUv = nullptr)`
- `indDriveThruWarehouse(o, w, d, h, driveAlongX, wallCol, fine, signUv = nullptr)` (8.4 m truck lane; wing solids flush for `Fracture::tag`)
- `indTankFarm(o, cols, rows, r, h, horizontal, tankCol, bandCol, fine, signUv = nullptr)`
- `indPipeBridge(a, b, clearY, pipes, fine)`
- `indSubstation(o, w, d, fine)`
- `indWeighGate(o, yaw, fine, signUv = nullptr)`
- `indYardCrane(o, span, height, alongX, col, fine)`
- `indRailSpur(a, b, fine, numCars = 0, seed = 0)`
- `indAggregateHopper(o, yaw, fine)`
- `indHighMastLight(p, h, fine, emitLight = true)` / `indHarborBeacon(p, red, fine)`
- `indQuayEdge(a, b, y, fine, addLadder = true)` / `indCoastalTanker(p, yaw, L, B, fine, selfPropelled = true)`
- `indPaving(t, bed, y, asphalt, fine)` (uses `cutGround` to avoid Z-fighting)
- `indTrailers(start, bays, pitch, facing, seed, fine)` / `indStacks(origin, bays, rows, tiers, seed, fine)`

### Vignette Dispatch API (`src/world/ext/vig_ext_api.inl` & `src/world/ext/world_ext_api.h`)
- `paintExtVignettes()` — dispatches `vig_<slug>_paint()` for every entry in `vignettes_registry.inc`.
- `extVignettesIn(int zone, float x0, float x1, float z0, float z1, bool nr)` — builds all vignettes registered in `zone` whose anchor `(ax, az)` falls inside `[x0, x1) × [z0, z1)`.
- `VigZone` enum (`world_ext_api.h`): `VZ_BLOCK`, `VZ_PARK`, `VZ_SHORE`, `VZ_EAST`, `VZ_JERSEY`, `VZ_NORTH`, `VZ_SOUTH`.
