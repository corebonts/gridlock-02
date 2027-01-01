---
name: gridlock-core-and-destruction
description: >-
  Use this skill when editing GRIDLOCK '02 core engine code, renderer/shaders,
  gameplay loops, destruction/fracture physics, replays, save data, or writing
  standalone C++ GAME_TEST probes.
---

# Core Engine, Renderer, Destruction & Save Rules

Use this workflow whenever a task explicitly requires modifying core files outside the 1-file extension registries (`src/core/`, `src/world/*.inl`, `src/gameplay/`, `src/ui/`, `src/app/`).

## 1. Navigate the 6-TU Unity Build via `docs/CODE_MAP.md`

GRIDLOCK '02 compiles 6 translation units:
- `src/core/core.cpp`
- `src/audio/audio_dsp.cpp`
- `src/world/world_kit.cpp` (the city; a dev build compiles `kit_*.cpp`, `landmarks.cpp` and `vignettes.cpp` by themselves)
- `src/entities/characters.cpp`
- `src/entities/vehicle_art.cpp`
- `src/gridlock.cpp` (includes `world.inl`, `vehicles.inl`, `audio.inl`, `destruction.inl`, `gameplay/*.inl` through `src/game.h`, then `app/game_loop.cpp`, `world/*.cpp`, `gameplay/*.cpp`, `ui/*.cpp` and `linux_main.cpp`/`android_main.cpp`; a dev build compiles all after `game_loop.cpp` by themselves, see `tools/build_units.sh` and `src/core/shared.h`)

Always check `docs/CODE_MAP.md` first (or regenerate via `python3 tools/gen_index.py`), then read **targeted 250–400-line slices** — never dump whole 4k–6k `.inl` files. Use `grep -rn` / `git grep -n` capped with `| head -n 60`.

After editing a single TU's headers/includes, typecheck fast before linking:
```sh
./linux/build.sh --check <tu>
```

## 2. Renderer & GLES 3.2 Invariants

- **`M_RIVER` / `M_WATER` checks vs raw `p.y`**: In `src/core/renderer.inl`, env-map baking explicitly tests `mat == M_RIVER || mat == M_WATER` (skipping horizontal water triangles because `initGround` initializes water cleanly), and shader routing groups materials into `FM_GROUND`, `FM_WALL`, `FM_RICH`, `FM_CUT`, `FM_PANE`, `FM_BASE`. Preserve material-tag checks rather than assuming water from world `p.y`.
- **Strict desktop + Android GLES 3.2 compatibility**:
  - Never use desktop-only OpenGL enums (e.g., `GL_RGB8`); use GLES 3.2-safe formats present in `linux/compat_gl.h` (e.g., `GL_RGBA8`).
  - Never include Linux-only headers (`<SDL...>`, `<X11/...>`, `<linux/...>`) anywhere in `src/`.
- **Single-pass visual checks**: Use `tools/shot.py capture` / `compare` for shader or lighting look-dev — do not write ad-hoc PPM→PNG scripts.

### Speed: what costs and how to measure it

Measured on the target phone (Adreno 840, 1699 x 782, whole GPU frame): street by day 7.7 ms, Times Square at night 12.2 ms, high view 13.1 ms. The governor lowers the resolution above 13.5 ms, so aim to keep every scene below that.

- **Pixels cost, triangles hardly do.** 2.4 million triangles with plain colours took about 1 ms of drawing. New geometry is cheap; new work in the scene shader is not.
- **Solid things are drawn twice**: first only their depth (program `solid`), then the picture, so that a hidden pixel is never shaded. A material that discards pixels, or a mesh that fades, must stay out of the depth pass (`FM_CUT`, `fades`, `inThin`), or it leaves holes. Both passes must place a vertex the same way to the last bit: change positions only in `VS_SCENE_TEXT`, outside the `P_...` switches.
- **One `envGloss` a shader family.** It is long, and a family that held it twice was up to 6 ms slower in the high view. Set a direction, a blur and a strength (as `gR`, `gS`, `gK` do for window glass) and let the one call at the end do it. Use `envMatte` for anything rough.
- **One walk over the lamps a pixel**: `lamps()` takes the roughness of a clear coat as well. Do not call it a second time.
- A full-screen pass starts with `pass(name, target, Load::Keep | Load::Drop)`; `Drop` says that the old picture is not needed. Never read a texture that is being drawn to.
- Time a part of the program with `PROFILE("name")` / `PROFILE_NEXT("name")` and a GPU pass with `GPU_PASS("name")` (`src/core/profile.h`, empty in a normal build).
- `tools/benchmark.py` runs fixed scenes (`src/app/bench.inl`): `build <label>`, `try <label> --scenes high` (pictures), `run` / `phone <labels>` (alternating rounds), `show <labels> --on phone`, `night` (waits for an idle PC). The phone uses apps of its own, never the game.
- `tools/benchmark.py lab <folders>` tries other texts of the scene shader (`common.glsl`, `scene.vert`, `scene.frag`) and `tune.txt` on the phone without a new build, about 40 s a variant. Keep a change only if it gains more than runs differ (about 0.3 ms), and compare pictures before and after.

### World queries

Solids and rails enter and leave the collision grid only through `link` / `unlink` / `settle` / `vacate` (`world_stream.cpp`); for a single one use `addDynSolid` and `updateDynSolid`. Never change `cx, cz, hx, hz, cs, sn` of a solid in the grid directly: it is found again by its footprint. `tools/test_world_queries.cpp` compares all queries with a plain search.

## 3. Destruction, Fracture & Replay Testing

When modifying `src/world/destruction.cpp`, `src/world/fracture_geometry.inl`, `src/world/fracture_runtime.cpp`, `src/world/structure.cpp`, or the replay (`src/gameplay/replay_camera.inl`, `replay.cpp`, `cameras.cpp`, `moments.cpp`):

```sh
./linux/build.sh --dev
linux/build/gridlock --headless --no-audio --test-destruction
linux/build/gridlock --headless --no-audio --check-replay
```

- When placing load-bearing solids (e.g., wings + bridging roofs in `industrial_kit.inl`), keep wing solid tops flush with the roof bottom so `Fracture::tag` joins them cleanly, and wrap detached rooftop clutter in `Fracture::Fixture`.
- For Android frame-time impact of fracture/debris changes, use `python3 tools/benchmark_destruction.py` (builds an isolated `com.gridlock02.fracturebench` APK without installing/launching over `com.gridlock02.app`).
- Verify with `./linux/build.sh --asan` when changing pointer/buffer lifetimes in fracture pools.

## 4. Standalone C++ Probes (`tools/run_game_test.sh`)

Permanent tests are `tools/test_<name>.cpp`. `./tools/run_all_tests.sh [name...]` compiles all of them into one program and runs each in its own process; `verify` and CI use it, and a new file is picked up by itself. Its `main()` must end with `return 0;`. `test_saves.cpp` fails by key when a new save field is missing from `Saves::take()` or `apply()`.

Compile and run quick unit/physics probes against cached `linux/build/obj/dev/*.o` (or `--asan`) without modifying `linux_main.cpp`:

```sh
./tools/run_game_test.sh /path/to/probe.cpp --dev
```

Minimal template (`src/gridlock.cpp` omits `linux_main.cpp`/`android_main.cpp` when `GAME_TEST` is defined):

```cpp
#define GAME_TEST
#include "src/gridlock.cpp"

#include <cstdio>

int main() {
  // Call math, roadmap, save, or physics helpers directly.
  printf("probe ok: district=%d\n", districtAt({avX(A6), 0, stZ(46)}));
  return 0;
}
```

## 5. Save Backwards Compatibility (`src/ui/saves.inl`)

- Never rename, remove, or change the meaning of existing `save.txt` keys.
- Never reorder or change enum/bitmask indices stored in saves (built-in `VK_*`, `BK_*`, `DEF_*`, `WP_*`, `TAPE_*`, `SECRET_TAPE_*`, `JUMP_*`, `RACE_*`, `SPOT_*`, `FLIGHT_*`, etc.).
- Add new fields with safe defaults; if a format break is unavoidable, bump `Saves::VERSION` and migrate older saves cleanly.
- Always run the static audit before finishing:
  ```sh
  python3 tools/gridlock_kit.py audit-static
  ```
