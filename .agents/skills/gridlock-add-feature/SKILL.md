---
name: gridlock-add-feature
description: >-
  Use this skill when adding a gameplay feature to GRIDLOCK '02 that has progress of its own (things to find, collect,
  buy, beat or unlock), or when moving an old one out of places.inl or missions.inl. One file and two registry lines give
  it steps, map markers, saving, a new game, pause statistics and the City Mastery card.
---

# Add a Gameplay Feature to GRIDLOCK '02

Examples: `src/gameplay/ext/ft_tapes.inl` (find and collect), `ft_homes.inl` (buy, takes over keys and camera), `ft_stunts.inl` (own meshes and signs).
A story job is no feature: it is a row of `DEF[]` in `missions.inl`.

## Steps

1. Write `src/gameplay/ext/ft_<slug>.inl`:
   ```cpp
   static const vec3 PIGEONS[] = {{12, 1, 40}, {-60, 1, 22}};
   static const int PIGEON_N = sizeof PIGEONS / sizeof *PIGEONS;
   static_assert(PIGEON_N <= 64, "a set has 64 places");

   struct PigeonsSaved {
     uint64_t fed = 0;
     template <class V>
     void each(V &v) {
       v.set("pigeons", fed, PIGEON_N);  // set: bits; num: a number; row: an array. The range is enforced when loading
     }
     void mend() {}  // what fits by itself but not together
   };
   struct Pigeons : Feature, PigeonsSaved {
     using Saved = PigeonsSaved;
     void step(float dt, bool able, bool roaming) {
       for (int i = 0; i < PIGEON_N; i++) {
         const bool done = fed >> i & 1;
         gDash.blip(PIGEONS[i], 0xc8c2b6, BI_DOT, false, "PIGEONS", done);
         if (done || !able || len2(flat(PIGEONS[i] - hero.p)) > 60 * 60 || !near2(onLand(PIGEONS[i]), hero.p, 1.5f)) continue;
         fed |= 1ull << i;
         places.pay(50, "Pigeons fed");
       }
     }
     std::vector<FeatureStat> stats() const {
       const int n = __builtin_popcountll(fed);
       return {{"Pigeons fed", fmt("%d / %d", n, PIGEON_N), (float)n / PIGEON_N, 0xc8c2b6, "PIGEONS"}};
     }
   };
   SHARED Pigeons pigeons;
   ```
2. Add `GRIDLOCK_FEATURE(Pigeons, pigeons)` at the end of `features_registry.inc` and the `#include` to `features_includes.inc`.
3. `python3 tools/gridlock_kit.py audit-static`, `./linux/build.sh --check gridlock`, `./tools/run_all_tests.sh saves <your test>`.

## Hooks (`src/gameplay/feature.h`, all optional)

`paint` atlas signs, `init` meshes, `early` before others look at the keys, `step`, `draw`, `busy` nobody drives now, `film` holds the camera, `stats`, `loaded` after a load or for a new game: count again and drop what was under way.
A hook with a wrong name is never called, and the compiler does not say so: copy the names.

## Rules

- **Saved fields** go into the `Saved` struct and its `each()`, nothing else: `take`, `apply`, a new game and "save soon after a change" follow. `test_saves` checks them. A new value must mean "nothing yet" when it is 0.
- Keys are for ever: never rename one, change what its bits mean, or reorder the table behind them. Add at the end.
- A key that begins with `seen_` does not cause a save by itself, it waits for the one every minute.
- Derived counts are functions, or are set in `loaded()`.
- In `step`, test the distance to the player before `onLand` or `W.ground`: they are slow for a hundred places a tick.

## Moving an old one

Races, skate spots, stunt jumps, flights and side jobs are moved when they are next worked on (`AGENTS.md`), one at a time.

1. Before moving, keep a `save.txt` with progress in it, and `grep -rn` every use of its fields: map, HUD, pause statistics, City Mastery, new game, replay, tests.
2. Move its table, state and drawing into `ft_<slug>.inl`. Its fields leave `SaveData`, `Saves::take()`, `Saves::apply()` and the core `each()` for the feature's own `each()`, with the same keys, limits and meanings. No `VERSION` bump, and `SAVE_ORDER` stays as it is.
3. Replace the uses by hand with the hooks, and remove them: nothing may be shown, counted or saved twice.
4. Load the kept file and save it again: the result must be byte for byte what the old code writes from it. Run `saves` and the test of the feature; write one if there is none.
5. Commit that by itself, then make the change you came for, and take the name off the list in `AGENTS.md`.

## Still by hand

- **A map icon of its own**: `BlipIcon` in `src/entities/vehicles.inl` (add before `BI_N`), its drawing (`Chart::blip`) and its legend name (`what[]` in `Chart::big`), both in `src/ui/city_plan.cpp`.
- **City completion percent** (`Front::progress`) and the credits: only story, races, spots, flights, cars, tapes and jumps count. Changing that changes the percent of existing players, so ask first.
- **Replays** record people and vehicles, not features: return from `draw` when `replay.on` if it would look wrong.
- **Captions, sounds and a test** `tools/test_<slug>.cpp`.
