# The metro

How the metro is put together and how to extend it. State: **step 0 of the plan, the map and its test**. Nothing is drawn, solid or rideable yet.

## The idea

`src/core/metro_map.inl` holds lines, stops, rooms and entrances as data. Everything else is to read from `metro::map()` and keep no coordinates of its own: drawing, collision, trains, the big map, tests. So a new station is a few rows in a table.

- **A place on a line is `(s, o)`**: `s` metres along it, `o` metres to the right of its middle, looking the way `s` grows. Heights are absolute, street = 0.
- **Every room is a `Space`**: a box in `(s, o)` with a floor that may slope. It follows curves by itself.
- **You write** `lineDefs`, `stopDefs`, `roomDefs` and `metro_ways.inc`. **The map works out** tunnels, platforms, stairs, mezzanines, the service gallery with its doors, and fan, pump and power rooms between stations.

## Lines

| | Line | Form | Rails |
| --- | --- | --- | --- |
| A | Broadway Local | `BOX`: two tracks in one shallow box, platforms outside | -11.5 |
| B | 42 St Crosstown | `TUBES`: two deep tubes, platform between them | -19 |
| C | Lexington | `BOX` | -11.5 |
| | Herald Passage | `WALK`: for people only | -6.4 (floor) |

Every mezzanine floor is at -6.4, so passages between stations need no steps. Trains keep to the right. The river bed is at -9 and piles reach -11.9: a line under the river needs its tube tops below -13.5.

## Asking the map

| Question | Call |
| --- | --- |
| Which room is this point in? (null: rock, street, sky) | `map().at(p)` |
| Is the pavement open here? | `map().openCut(x, z)` |
| World point of `(s, o)` | `map().world(line, s, o, y)`, and `frame(line, s)` for directions |
| `(s, o)` of a world point | `map().locate(line, x, z, s, o)` |
| All rooms, stops, lines | `map().space`, `.stop`, `.line` |

`at()` and `openCut()` look only at a 32 m cell, and `at()` returns at once above ground.

## Extending it

**A stop**: one row at the **end** of `stopDefs()`. The track must be straight and level for 40 m both ways. Stops with the same `hub` are one station. Then give it at least two ways in.

**Ways in**: never guess them. Run
```sh
./tools/run_game_test.sh tools/test_metro_map.cpp --dev -- suggest
```
It searches the real pavement and prints rows for `src/core/metro_ways.inc`, or why nothing is free (about 2 minutes with the build). The three kinds:

| Kind | What | Where |
| --- | --- | --- |
| `WAY_STAIRS` | open stairs with a railing | pavement over a mezzanine |
| `WAY_HOUSE` | the same stairs inside a small headhouse | level park ground off the paths, where there is no pavement (Battery Point) |
| `WAY_HATCH` | emergency exit, a lid in the pavement | over the service gallery, about every 280 m |

Stairs need pavement under them, no kerb cut, shop stall, job marker or wall in the way, and 1.5 m to walk past.

**A room or a passage**: one row in `roomDefs()`, placed from the middle of a stop. Rooms beside a box line lie at `o` -11.3..-5.6; the gallery has 8.9..11.3. A new kind goes at the end of `SpaceKind`, before `SPACE_N`, with its name in `SP_NAME`.

**A line**: an id before `LN_N` and a row in `lineDefs()`, both at the **end**. Corners take a radius of 120 m or more, slopes 4 % or less. Each corner has its own rail height, so a line can climb.

**Then** run the test. `-- map` checks the map alone: about a minute to compile, a second to run. Without an argument it also checks the street:
```sh
./tools/run_game_test.sh tools/test_metro_map.cpp --dev -- map
./tools/run_all_tests.sh metro_map
```
It reports rooms that cut into each other, rooms nobody can reach, platforms without a way from the street, anything above ground, in the river or in the Palisade Tunnel, and blocked stairs.

**Look at it** as a picture (SVG, north up): the whole network, or the rooms within R metres of a point. The program is there after the first test run.
```sh
linux/build/tests/test_metro_map-dev draw > net.svg
linux/build/tests/test_metro_map-dev draw 470 320 130 > times_sq.svg    # X Z R
linux/build/tests/test_metro_map-dev ground 616 1985                    # heights of the solid ground there
```

## Rules
- Lines, stops and hubs will be saved by number: add at the end, never reorder or remove.
- No coordinates outside `metro_map.inl` and `metro_ways.inc`.
- Invented names and signs only.
