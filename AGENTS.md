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

## Workflows & References

- **Adding a Landmark**: Read `.agents/skills/gridlock-add-landmark/SKILL.md` (and reference example `src/world/ext/lm_clinton_firehouse.inl`).
- **Adding a Vehicle**: Read `.agents/skills/gridlock-add-vehicle/SKILL.md` (and reference example `src/entities/ext/veh_ambulance.inl`).
- **Adding a Shop or Vignette**: Read `.agents/skills/gridlock-add-vignette/SKILL.md` (and `src/world/ext/shops_ext.inc`).
- **Art, Colors, Materials & Scale**: Read [`docs/ATMOSPHERE_AND_STYLE.md`](docs/ATMOSPHERE_AND_STYLE.md).
- **Pre-vetted Ideas to Build**: Read [`docs/CITY_BACKLOG.md`](docs/CITY_BACKLOG.md).
