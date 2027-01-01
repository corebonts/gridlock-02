# Vehicle Extension API Reference (`src/entities/ext/veh_ext_api.h`)

## Vehicle Local Coordinate Frame (Meters)
- `+x` = Forward (nose of vehicle)
- `+y` = Up (`y = 0` is the road surface!)
- `+z` = Right (passenger side); `-z` = Left (driver side)

## `VehSpec` Key Fields
- `half`: `{halfLength, halfHeight, halfWidth}` of the body box
- `cy`: vertical center of the body box above the road (`y = 0`)
- `wheelR, wheelW`: tire outer radius (0.29–0.48m) and width (0.18–0.30m)
- `axF, axR`: front (`> 0`) and rear (`< 0`) axle `x` positions
- `track`: half track width (`z` of wheel center; keep `track + wheelW*0.5 <= half.z + 0.02`)
- `mass` (kg), `power` (kW), `vmax` (m/s; 45 m/s ≈ 100 mph), `grip` (0.84–1.28), `brake` (0.72–1.20)
- `seat`: `{x, y, z}` driver hip position (`z` is negative for left-hand drive)
- `door`: `{x, 0, z}` where a character stands to enter (`z` around `-half.z - 0.58`)

## `VehExtMeta` Presets
- `audioBase`: `AUDIO_CAB`, `AUDIO_SEDAN`, `AUDIO_COMPACT`, `AUDIO_SPORT`, `AUDIO_MUSCLE`, `AUDIO_SUV`, `AUDIO_LIMO`, `AUDIO_POLICE`, `AUDIO_VAN`, `AUDIO_TRUCK`, `AUDIO_BUS`
- `feelPreset`: `FEEL_CAB`, `FEEL_SEDAN`, `FEEL_COMPACT`, `FEEL_SPORT`, `FEEL_MUSCLE`, `FEEL_SUV`, `FEEL_LIMO`, `FEEL_POLICE`, `FEEL_VAN`, `FEEL_TRUCK`, `FEEL_BUS`
- `hullPreset`: `HULL_SEDAN`, `HULL_HATCH`, `HULL_SPORT`, `HULL_MUSCLE`, `HULL_SUV`, `HULL_LIMO`, `HULL_VAN`, `HULL_TRUCK`, `HULL_BUS`
- `paintMode`:
  - `PAINT_CIVIL` — random muted NYC civilian colors
  - `PAINT_HOT` — bright sport/muscle colors
  - `PAINT_FIXED` — picks from `fixedColors[0..fixedColorCount)` (liveries, or a car that should keep to a few colors of its own)
- `wheels[]`: `WPR_COVER`, `WPR_POLICE`, `WPR_FIVE`, `WPR_MULTI`, `WPR_AERO`, `WPR_MUSCLE`, `WPR_EXOTIC`, `WPR_SIX`, `WPR_TRUCK`, `WPR_LIMO`, `WPR_BUS`
- `hasSiren`: `true` enables horn-key siren toggle + flashing `LT_RED`/`LT_BLUE` lights!
- `isService`: `true` for municipal, emergency, postal and company vehicles. Leave it `false` for every ordinary car, whatever its `paintMode`: then passers-by can be its owner and come running when it is rammed, as with the built-in cars. `isTaxi`, `isHeavy` and `hasSiren` rule out an owner too.
- `isTaxi`: `true` makes it a working cab: taxi shifts, passengers in the back of taken ones, kerbside stops, taxi plates. Model the roof lamp into `b.o.lit[LT_ROOF]`; it glows while the cab is free.

## `CarBuild` Meshes You Can Write Into
Inside `buildArt(CarBuildT &b)`:
- `MB m(&b.o.body);` — main vehicle body (moves & deforms with softbody lattice)
- `MB g(&b.o.part[VP_BUMP_F]);` — front bumper / push-bar (tears off in crashes)
- `MB lb(&b.o.lit[LT_RED]);` / `b.o.lit[LT_BLUE]` — emergency siren flashers (glow when `VL_SIREN` active)
- `MB br(&b.o.lit[LT_BRAKE]);` — brake lamp glow
- `MB hd(&b.o.lit[LT_HEAD_L]);` / `LT_HEAD_R` — headlight glow
- `b.van()`, `b.sedan()`, `b.cab()`, `b.compact()`, `b.sport()`, `b.muscle()`, `b.suv()`, `b.limo()`, `b.truck()`, `b.bus()` — invoke a proven complete base car before adding custom modules, racks, lightbars, decals, or stripes.

## Decal Quad Winding Reminder
- Right side (`+z`, outward normal `+z`): `(x0, y0, +z), (x1, y0, +z), (x1, y1, +z), (x0, y1, +z)`
- Left side (`-z`, outward normal `-z`): `(x1, y0, -z), (x0, y0, -z), (x0, y1, -z), (x1, y1, -z)`
- Rear (`-x`, outward normal `-x`): `(-x, y0, -z), (-x, y0, +z), (-x, y1, +z), (-x, y1, -z)`
- Roof (`+y`, outward normal `+y`): `(x0, y, +z), (x1, y, +z), (x1, y, -z), (x0, y, -z)`
- Offset decals by `0.006f` outside the body surface to prevent Z-fighting!

## Non-Road Craft Builders (Included by `src/entities/vehicle_art.cpp`)

For aircraft and small player-usable boats (`VC_BOAT`), reuse the shared builders instead of hand-coding hulls/wings:
- **Aircraft (`src/entities/ext/airframe.inl`)**:
  - `Airframe<CarBuildT>(b, VEH[kind], paneColour)` with `.trainer(...)`, `.sport(...)` or `.fighter(...)`, which take the prints painted in `paintSigns()`.
  - A new plane is cut from `AirBody` (a hull along x: half width, top, bottom, sill height and squareness as tables) and `AirWing` (an airfoil between a leading and a trailing edge). `skin`, `region`, `band`, `ring`, `print`, `along` and `flap` put paint, glass, seams and lettering on those surfaces.
  - Call `seatPilot(floorY, roofY, grip, ...)`: without it the pilot is seated under the plane. `VehSpec::seat` is his hip, about .80 m below the top of his head.
  - Check with `./tools/run_game_test.sh tools/test_planes.cpp --dev` (add `-- DIR [slug]` for pictures).
- **Watercraft (`src/entities/ext/watercraft.inl`)**:
  - `template <class Builder> void buildWatercraft(Builder& b, const VehSpec& s, int kind)` — local axes have `x = 0` center (`-L/2` stern .. `+L/2` bow), `y = 0` waterline, `+z` starboard. `kind`: `0` jetski, `1` runabout, `2` skiff, `3` sailboat, `4` rowboat.
  - Reusable helpers in the same file: `wcSmallHull(...)`, `wcOutboard(...)`, `wcSteeringHelm(...)`, `wcLifeRing(...)`, `wcHardware(...)`.
