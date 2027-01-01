# GRIDLOCK '02 — AI Contributor Rules (`AGENTS.md`)

**GRIDLOCK '02** is a procedural C++17 OpenGL ES 3.2 open-world game set in **Fall 2002 New York City** (Midtown Manhattan, Hell's Kitchen, Central Park, Hudson Piers, and Palisade Heights, NJ). It compiles for both **Linux** and **Android ARM64**.

## Golden Rules (Read Before Editing Anything)

1. **Stay strictly in Fall 2002 NYC.**
   - Read [`docs/ATMOSPHERE_AND_STYLE.md`](docs/ATMOSPHERE_AND_STYLE.md) before designing any building, vehicle, sign, or prop.
   - YES: brick, Indiana limestone, brownstone, cast iron, pre-war/Art Deco setbacks, weathered concrete, yellow cabs, payphones, VHS/CD/pager shops, warm sodium night lights, witty fictionalized NYC brand names (*Zip Cola*, *Metro EMS*, *Needle Drop Records*).
   - NO: cyberpunk neon strips, post-2005 glass blobs/supertalls, smartphones, modern EVs, untextured pastel plastic boxes, or copyrighted real-world logos.
2. **Use the 1-file extension registries — DO NOT edit core engine files unless explicitly asked.**
   - Landmarks: `src/world/ext/lm_<slug>.inl` + `landmarks_registry.inc` + `landmarks_includes.inc`
   - Vehicles: `src/entities/ext/veh_<slug>.inl` + `vehicles_registry.inc` + `vehicles_includes.inc`
   - Street Vignettes: `src/world/ext/vig_<slug>.inl` + `vignettes_registry.inc` + `vignettes_includes.inc`
   - Storefront Shops: `src/world/ext/shops_ext.inc` (1 line per shop)
   - Gameplay features: `src/gameplay/ext/ft_<slug>.inl` + `features_registry.inc` + `features_includes.inc`
   - Never reorder or change built-in `VK_CAB..VK_BMX` (indices 0–14) or built-in `BK_*` landmarks.
   - Never include Linux-only headers (`<SDL...>`, `<X11/...>`, `<linux/...>`) in `src/` — everything must compile on Android too.
3. **Never guess coordinates or build blind.** Always use `tools/gridlock_kit.py`:
   ```sh
   python3 tools/gridlock_kit.py map --free-only
   python3 tools/gridlock_kit.py check-block <AV> <ST>
   python3 tools/gridlock_kit.py scaffold landmark|vehicle|vignette|shop ...
   python3 tools/gridlock_kit.py verify --landmark <slug>   # or --vehicle <slug> --asan
   ```
4. **Never add non-static member variables to `Kit`.**
   - In `lm_*.inl` and `vig_*.inl`, any texture atlas UV handles MUST be `inline static vec4`.
5. **Respect Android mobile GPU budgets & verification.**
   - Landmarks: near ≤ 45k tris, far ≤ 6k tris, solids ≤ 250, lights ≤ 24, zero solids spilling onto roads.
   - Vehicles: LOD0 ≤ 40k tris, finite physics over 120 ticks, clean wheel-arch clearance.
   - Your task is **not done** until `python3 tools/gridlock_kit.py verify ...` exits `0` AND you inspect the generated `/tmp/gridlock-inspect/<slug>/contact_sheet.png` (if you can view images).
6. **Keep existing game saves working (backwards compatibility).**
   - `save.txt` holds player progress and options (`src/ui/saves.inl`). Never rename, remove, or change the meaning of existing keys, and never reorder or change the enum values or bitmask indices stored in saves (built-in `VK_*`/`BK_*`, jobs, guns, tapes, jumps, races, spots, wanted vehicles, lessons, rides, etc.).
   - Add new fields with safe defaults so old saves load; missing keys fall back to defaults and unknown keys are skipped. Any unavoidable format change needs a `Saves::VERSION` bump plus migration of older saves, not invalidation.

7. **No z-fighting, no missing or inside-out faces, no holes.**
   - `verify` runs the geometry gate (`tools/gridlock_kit.py geometry`); a new or grown finding fails it. It names the source line and prints a camera for it.
   - Two faces must not share a plane: keep them ≥ 4 mm apart, or drop the hidden one (`bbox` skip bits).
   - Brick, stone, window, facade, curtain, asphalt, sidewalk, paver and paint faces are one-sided. Use `MB::quadFacing(a, b, c, d, toward)` when the winding is not obvious, and give a wall its other side if it can be seen from behind (rooms behind glass, door recesses).
   - `tools/geometry_baseline.json` holds what was there when the gate arrived. Fix new findings; only add to the baseline when the person agrees, with a reason on each entry.

## Fast Commands & Efficiency Rules

- **Test narrowly while fixing, fully once at the end**: rerun only the failing scene, suite (`verify --only <suite>`) or circle (`geometry --at X Z R`), and run the full `verify` / city-wide gate when the fixes are done. Give a long multi-scene test a part-name argument so that one scene can run alone.
- **Permanent tests** are `tools/test_<name>.cpp`; `run_all_tests.sh`, `verify` (`all` or `--only tests`, 9–13 min with the build) and CI pick up a new file by themselves. End `main()` with `return 0;`, and make a test pass on its own: leftovers and random draws of an earlier one change the crowd. Run just yours with `run_all_tests.sh <name>`.
- **This machine has 4 physical cores shared by several sessions**: run one build, test suite, gate or screenshot job at a time.
- **Probes** should run in about a minute. Take the scene name as an argument (`-- <scene>`), so one scene can be rerun alone.
- **The full suite takes 9–13 min with its build**: start it with `run_in_background`.
- **A new save field** of a feature goes into its `Saved` struct and `each()`, nothing else. One of the core (cash, jobs, options) goes in four places in the same change: the `SaveData` member, `each()`, `Saves::take()` and `Saves::apply()` (options: `keep()` and `options()`). `run_all_tests.sh saves` names the one that was forgotten.
- **Controls**: what a gamepad button does is decided once, in `src/app/input_map.inl`, for Linux and Android. Only the touch buttons are Android's own (`android/jni/`).
- **Story jobs** are rows of `DEF[]` in `missions.inl` (what happens in them: `story.cpp`), with their police and traffic settings. Add at the end only: saves keep the position.
- **A new gameplay feature** (things to find, buy, beat) is one file, `src/gameplay/ext/ft_<slug>.inl`, and two registry lines: skill `gridlock-add-feature`. Saves, new game, pause statistics and the City Mastery card follow from it. **Convert old ones when you touch them**: races, skate spots, stunt jumps, flights and side jobs are still wired by hand (map, HUD, statistics, saves, replay), and forgotten wiring is one of the most common causes of bugs. Before you add to or change how one of them works, move that one into its own `ft_<slug>.inl`, in a commit of its own that changes no behaviour: same save keys, meanings and order, and `run_all_tests.sh saves` plus its own test pass. Then make the change. Only the one you are working on; for a small fix (a number, a text, a position, a crash) leave it where it is. Take the name off this list once it is converted.
- **Each `.cpp` compiles by itself in a dev build** (`src/ui/`, `src/gameplay/`, `src/world/`, the hosts: 3–10 s to a new APK, a landmark or vignette 7 s, against about 25 s for a header or `.inl`). The class is in the `.h`, long bodies are in the `.cpp`: put new ones there, because an edit of a header or an `.inl` rebuilds everything that shares it. Handling is in `driving.cpp` and `bikes.cpp`, how vehicles are drawn in `vehicle_draw.cpp`, the replay in `replay.cpp`, `cameras.cpp` and `moments.cpp`.
  - The city: members of `Kit` are declared in `kit_*.inl`, long bodies are in `kit_*.cpp` (`void Kit::...`). `lm_*.inl` and `vig_*.inl` keep everything in the one file: they are members of `Landmarks` and `Vignettes`, classes on top of `Kit`, so a landmark cannot call a vignette's functions.
  - An object that changes and that the pieces share is `SHARED Foo foo;` (`src/core/shared.h`), never `static`: each piece would silently get its own copy. A free function in a shared file that keeps a `static` value is `inline`. `audit-static` checks both.
  - A new `.cpp` goes into `tools/build_units.sh` and the list at the end of `src/gridlock.cpp` (city: `src/world/world_kit.cpp`). Release builds and tests still compile the game as one piece, so build both ways after moving code across an `#if`.
- **Orient before searching**: Run `python3 tools/gen_index.py` (`docs/CODE_MAP.md` is generated, not committed), then read `docs/CODE_MAP.md` and `docs/WORLD_COORDS.md` before grepping large `.inl` monoliths. Read targeted 250–400-line slices, never whole 4k–6k files.
- **Canonical Linux & audit commands**:
  ```sh
  ./linux/build.sh --check <tu>                                      # fast -fsyntax-only check of one unit (gridlock, hud, front_end...)
  ./linux/build.sh --dev                                             # incremental -O1 build (or --asan); auto-ccache
  python3 tools/gridlock_kit.py audit-static                         # static header/atlas/save safety audit
  python3 tools/gridlock_kit.py geometry [--at X Z R]                # z-fighting / missing faces / holes (city ~3 min; a circle is quicker)
  python3 tools/gridlock_kit.py verify --no-build --only <suite> --summary
  python3 tools/gridlock_kit.py probe <X> <Z>                        # ground height & district check
  python3 tools/gridlock_kit.py check-blocks A11:41 A9:48 --compact  # batch block check
  python3 tools/shot.py capture --spec shots.json                    # single-startup multi-shot PNG + contact sheet
  python3 tools/shot.py sheet DIR --out sheet.png --crop 0.25 0 0.75 1    # same part of every image (LEFT TOP RIGHT BOTTOM)
  python3 tools/shot.py compare --before A.png --after B.png --out diff.png
  ./tools/run_game_test.sh <test.cpp> [--dev|--asan]                 # standalone #define GAME_TEST probe
  ./tools/run_all_tests.sh [name...]                                 # every tools/test_*.cpp in one program, side by side
  ```
  `<suite>` for `--only`: `landmarks|vehicles|casino|airfields|launcher|south|tunnel|geometry|tests|all`.
- **Android deploy (`PKG=com.gridlock02.app`)**:
  ```sh
  ./android/deploy.sh --tailscale --dev         # or --connect <host:port> --dev (--check-only, --skip-build, --logcat [sec])
  ```
  Preflights ADB before building and fails fast in ≤3s if unreachable — ask the user for the current wireless `host:port` instead of port-scanning.
- **Tune without rebuilding** (dev builds only): put `name value` lines in `tune.txt` and send it with `adb push tune.txt /sdcard/Android/data/com.gridlock02.app/files/save/` (on Linux it goes in the save folder). The running game takes it over within half a second. `tune_keys.txt` in the same folder lists the names: vehicle handling, camera, touch buttons. Make another number tunable with `TUNE("group.name", 3.0f)` (`src/core/tune.h`, main thread only), and put the final value into the code.
- **Speed**: on the phone pixels cost and triangles hardly do. Measure with `tools/benchmark.py` before and after any change to the renderer or its shaders; rules and budgets are in the skill `gridlock-core-and-destruction`, section 2.
- **Search tools**: Prefer `grep -rn` / `git grep -n` (check if `rg` is installed before assuming it), and cap output with `| head -n 60`.
- **Token & time hygiene**: Run builds and tests in the foreground (Bash timeout up to 600000 ms). For anything longer, use `run_in_background` and wait for the completion notice — never `sleep` or loop on a log or output file. Never fork `linux_main.cpp` to `/tmp`, never hand-write PIL PPM→PNG scripts (use `tools/shot.py`), and do not spawn full-context forked subagents on overlapping files.

## Workflows & References

- **Adding a Landmark**: `.agents/skills/gridlock-add-landmark/SKILL.md` (example: `src/world/ext/lm_clinton_firehouse.inl`).
- **Adding a Vehicle**: `.agents/skills/gridlock-add-vehicle/SKILL.md` (example: `src/entities/ext/veh_ambulance.inl`).
- **Adding a Shop or Vignette**: `.agents/skills/gridlock-add-vignette/SKILL.md` (and `src/world/ext/shops_ext.inc`).
- **Adding a Gameplay Feature**: `.agents/skills/gridlock-add-feature/SKILL.md` (example: `src/gameplay/ext/ft_tapes.inl`).
- **Extending Districts / Islands / Tunnels**: `.agents/skills/gridlock-extend-district/SKILL.md` (7-file geography sync checklist).
- **Sound Effects**: `.agents/skills/gridlock-sound-design/SKILL.md` (`tools/sfx_lab.py`: render, measure and check sounds without starting the game).
- **Verify, Screenshots & Android Deploy**: `.agents/skills/gridlock-verify-and-deploy/SKILL.md`.
- **Metro (lines, stations, rooms, entrances)**: [`docs/METRO.md`](docs/METRO.md). Coordinates live in `src/core/metro_map.inl` and `metro_ways.inc` only.
- **Core Engine, Renderer, Destruction & Saves**: `.agents/skills/gridlock-core-and-destruction/SKILL.md`.
- **Maps & Style**: [`docs/CODE_MAP.md`](docs/CODE_MAP.md), [`docs/WORLD_COORDS.md`](docs/WORLD_COORDS.md), [`docs/ATMOSPHERE_AND_STYLE.md`](docs/ATMOSPHERE_AND_STYLE.md), [`docs/CITY_BACKLOG.md`](docs/CITY_BACKLOG.md).
