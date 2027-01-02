# The metro

How the metro is put together and how to extend it. State: **line A is in the game from the yard to Battery Point, line B from 12 Av to 1 Av.** Line C is a plan that nobody can see yet.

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

These answer for the whole plan. The engine asks only about what is **built**, and for that there are other functions, below.

## What is built

`builtDefs()` in `metro_map.inl` lists the finished stretches: `{line, from s, to s}`. A stretch in the list changes the game by itself:
- the pavement gets a hole over each of its stairs, in the picture and in what one stands on, and bins, trees and paper boxes make room (`src/world/openings.inl`);
- the land stops being solid in its rooms, and there is no river water in them;
- street and metro become two layers that hide each other, except near the stairs;
- it gets its tiles (`TK_METRO`, one for every 48 m or so), with walls, floors, tracks, rooms and lamps;
- people on the pavement walk round the openings (`WalkNet::aroundStairs`), and the painted stairs at the corners close by disappear.

Let a stretch end about 60 m beyond its last platform. A wall closes the tunnel there by itself.

| Question | Call |
| --- | --- |
| Below ground, in the metro or the Palisade Tunnel? | `underground(p)`. Ask this wherever the land is not the floor, not `inUnderRiverTunnel` |
| A hole in the land here? | `openCut(x, z)` |
| How high is the ceiling? | `ceilingY(p)`, 1e9 under the sky |
| In a metro room? Which? | `metro::inside(p)`, `metro::room(p)` |
| Which layers can this eye see? | `metro::layers(eye)`: `.street`, `.under` |

What the layers do: `World::draw` leaves out the tiles of a hidden layer, `R.dropUnseen` its people, cars and lamps, the sound muffles it, and the crowd and the traffic above grow thin while the player is below (`life.below`). `SEE_DOWN` says from how far the stairs are looked into. From below the street is only drawn for who can look up a flight; `HEAR_UP` says how far it is heard.

**Both layers at once** never cost double: one shows the other only through the opening of a flight (`metro::holes`, 2 x 4.4 m), and the renderer draws of the other layer (`R.beyond`) what lies behind such a hole. The metro throws no shadows on the street; the street does on the stairs (`R.beyondShades`). Lamps of the metro (`Light::deep`) light nothing above the pavement: the grid of lamps has a second half for what lies below. So stairs may face any way, and a new station needs nothing of its own for this.

`tools/test_metro_layers.cpp` checks all this with the stretch from 59 St to 50 St taken as built.

## How it is drawn

`src/world/kit_metro.cpp` builds everything from the rooms of the map. Three layers, and only the last one knows one station from another:

1. **`MetroDig::shell`**: walls, floor and ceiling of any `Space`, left open wherever another room or a flight of stairs touches it. Solid at the same time.
2. **What belongs in each kind of room**: `tunnel`, `platform`, `hall`, `stair`, `entrance`, `gallery`, `plant`. They share parts: `column`, `lamp`, `railing`, `fence`, `turnstiles`, `booth`, `steps`, `bay` (things along a wall), `piece` (things in the middle of a hall).
3. **How a station looks**: one row of `metroStyle()` in `src/world/metro_style.inl`, for each `Look`.

**A new look** is a name at the end of `enum Look` and a row at the end of that table: tiles of wall, dado and floor, border and steel colours, mosaic pattern and emblem, column, ceiling, lamps, fence, dirt, and three strings of letters that say what comes one after the other on the platform walls, on the hall walls and in the middle of the hall. The letters are explained there. Two stations should differ in column or ceiling, in both main colours, and in what stands in the hall.

**A new part** (another stall, another kind of column) is one more case in the function of its family, and from then on any row can use it. Keep faces 4 mm apart, thin strips side by side at heights of their own, and give everything one can bump into a `lump` or `block`.

**The maps** are painted in one place, `src/core/metro_diagram.inl`, from `lineDefs()`, `stopDefs()` and `builtDefs()`: `metroMaps.net` (the map of the network) and `metroMaps.strip[line]` (the diagram of one line). Stations (bays `M` and `Z`, stand `I`) and trains all show these two pictures, so a new stop or line appears everywhere by itself: full colour once trains run, pale and dashed before. The pin "YOU ARE HERE" and the ring on the diagram are laid on top by the station (`netMap`, `lineMap`).

**What can be broken**: a `Wreckable w(*this, FIT_STAND, colour);` at the top of the code that builds a thing makes everything built until the end of that scope one `Fitting`: mesh, glass, solids, lamps and edges. That is all a new part needs; `w.keep = true` takes it back. What is left of it comes from `MetroDig::wreck`, one case for each `FitKind`; what it stands is `FIT_HP`; the pieces, noise and dust are in `src/world/fittings.cpp`. Whole and wreck both lie in the mesh of the tile, one of them shrunk to a point, so breaking something costs no new tile. It stays broken for four minutes (`WRECK_STAYS`), also if the tile was away in between. Tiles come off walls and columns in the shader, from the list of blasts and bullet marks.

```sh
./tools/run_game_test.sh tools/test_metro_wrecks.cpp --dev -- shots    # or blast, maps, train
```

Cost: a tile with half a station has about 60,000 triangles and 25 to 43 lamps, one of tunnel 6,000 and 10. That is more than a landmark may have, but below ground the street is not drawn. Lamps are what is scarce: each 7 m patch of ground takes 16. `W.draw` leaves out those of the other storey.

## The trains

`Metro` (`src/gameplay/metro.inl`, `metro.cpp`) runs them, `train_art.cpp` draws them. Nobody steers a train, so it is not a `Vehicle`.

- **A built stretch with two open stops gets its trains by itself.** In a box (lines A, C) they run a loop: down one track, over the switches behind the last stop, back on the other, one every `HEADWAY` seconds. In tubes (line B) each track has a shuttle that goes back and forth. Nothing has to be entered for a new station.
- **Switches** lie `SWITCH_0` to `SWITCH_1` metres inside of the first and last open stop (`metro::switches(line, s)`): no columns and no third rail there. `metro::trackAt(line, side, s)` says where a train runs, also while it changes over; never use `trackO()` for a train.
- **Trains keep apart**: one waits with open doors until the next stretch is free (`Metro::clear`), so holding a door holds up the trains behind, and nothing collides.
- **The place of a train follows from its own clock** (`Metro::Run::at(t)`). Speeds, stops and waiting times are the constants at the top of `Metro`. The clock stands still while somebody blocks a door.
- **The measures of a car are in `TrainPlan`**: what is drawn and what is solid both come from it. Change a bench or a pole there and nowhere else.
- **Whoever is aboard is moved along first in every tick** (`Metro::carry`), then physics runs as on solid ground. Anything new that can be inside a car and keeps a place in the world from one tick to the next must be moved in `carry()`; a camera does it with a `RideAlong`.
- **What breaks** (`train_wreck.cpp`): `TrainPlan::parts()` lists the panes, door leaves, panels under the windows, lamps, benches and ventilators of a car; `CAR_HP` says what each stands. A bullet goes through glass and, with less force, through steel (`Metro::path` finds what it meets, `Metro::pierce` marks it), so people behind are hit. A car that has lost something gets a mesh of its own (`tornCar`); all others share one. `CarHurt` keeps it by train and car, and the workshop mends it after four minutes out of sight. For a new part: a `Kind`, a place in `parts()` (add at the end), an `Of` round the code that draws it, and what is left of it in `carMesh`.
- **`TrainS` in the `Snap`** is what pictures, sounds and replays use. `Metro::carAt(snap, p)` says which car a point is in.
- **Sounds**: `TrainVoice` in `audio_dsp.cpp` (rolling, joints, motors, brakes), fed by `Ears::trains`; doors, chime and horn are in `foley.inl`.

```sh
./tools/run_game_test.sh tools/test_metro_trains.cpp --dev -- ride     # or clock, doors, board, hit, replay; long: ten minutes aboard
python3 tools/sfx_lab.py render --set a1 --only train_
```

## The yard and the closed station

- **Northwood Yard** is the stretch before the first platform of line A: four tracks (`YARD_TRACK`, `yardO()`), an inspection pit (`PIT_*`), the repair shop and the crew room (rows in `roomDefs()`). `MetroDig::yard` builds it.
- **Cars that are parked** are rows of `metro::parked()`: `Metro::draw` shows them, the yard makes them solid. The work train is `MetroDig::workTrain`.
- **A closed station** (`ST_CLOSED`) has no modern signs, few lamps and no yellow edge. Wall letters for it: X adverts of the forties, K bricked-up stairs, L boards and rubble.

## Lost property, map, transit police

- **Lost property** (`src/gameplay/ext/ft_relics.inl`): rows of `RELICS`, placed from the middle of a stop like a room. Saved by number, so add at the end.
- **The map** draws every built line and its open stations by itself (`Chart::metroLines`); the radar shows the line only below ground.
- **Transit police** (`src/gameplay/transit.cpp`): officers (`Actor`) with a `stop`. They walk a round in the hall or on a platform, see who jumps the turnstile, and come after a wanted player. `Police::metroWay` leads them over the stairs. In the tubes `tubeWay` does the same round the wells of the escalators (`roundThem`: the shortest way round the things on a floor). They do not board trains or go up to the street.

```sh
./tools/run_game_test.sh tools/test_metro_police.cpp --dev -- duty     # or fare, chase, relics
```

## Passengers, fares, seats

**Passengers** (`MetroPeople`, `src/gameplay/metro_people.inl`, `metro_people.cpp`): a fixed number for each side of each station and for each train goes round and round: street, hall, platform, car, platform, hall, street. Far from the player they are only a few numbers. Those closest to him (`SHOW`) get a body, a puppet of `Life`.
- A new station has passengers by itself, in a box or in tubes: their ways come from the rooms of `metro::map()` (`flightsOf`, and `floorOf` for where one walks on that kind of platform).
- Where one can sit or stand in a car is `TrainPlan::spots()`. Player and passengers use the same list.
- They come from the street and go back to it, by the stairs (`wayDefs()`) and the turnstiles (`metro::gates(hall)`, which the picture uses too). Up there whoever the player can see becomes an ordinary pedestrian. Headhouses (`WAY_HOUSE`) are not used yet.

**The rider** (`MetroRider`, `src/gameplay/ext/ft_metro.inl`) is a feature, with its own save keys:
- the fare is due at `metro::FARE_O`, the fence of the hall, and only on the way in: a card for 2 rides costs $3. Who jumps the turnstile or has no money is sometimes reported (one star);
- `E` sits down on a bench of a car or a platform (`Player::sit`), any movement gets up again;
- `T` goes on to 6 seconds before the next stop (`Metro::skip`) with everybody aboard.

```sh
./tools/run_game_test.sh tools/test_metro_people.cpp --dev -- crowd    # or fare, sit, skip, hurt
```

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
| `WAY_HOUSE` | the same stairs inside a small headhouse (`MetroDig::headhouse`, its pad: `HOUSE_0`, `HOUSE_1`, `HOUSE_HW`) | level park ground off the paths, where there is no pavement (Battery Point) |
| `WAY_HATCH` | emergency exit, a lid in the pavement | over the service gallery, about every 280 m |

Stairs need pavement under them, no kerb cut, shop stall, job marker or wall in the way, and 1.5 m to walk past.

**A room or a passage**: one row in `roomDefs()`, placed from the middle of a stop. Rooms beside a box line lie at `o` -11.3..-5.6; the gallery has 8.9..11.3. A new kind goes at the end of `SpaceKind`, before `SPACE_N`, with its name in `SP_NAME`. A passage is lit and hung with pictures by itself (`MetroDig::passage`, the style's `side` row), with its name over the way in. As long as nothing is built at its other end, a plywood hoarding closes it there.

**A line**: an id before `LN_N` and a row in `lineDefs()`, both at the **end**. Corners take a radius of 120 m or more, slopes 4 % or less. Each corner has its own rail height, so a line can climb.

**Then** run the test. `-- map` checks the map alone: about a minute to compile, a second to run. Without an argument it also checks the street:
```sh
./tools/run_game_test.sh tools/test_metro_map.cpp --dev -- map
./tools/run_all_tests.sh metro_map
```
It reports rooms that cut into each other, rooms nobody can reach, platforms without a way from the street, anything above ground, in the river or in the Palisade Tunnel, and blocked stairs.

**Walk through it**: `tools/test_metro_walk.cpp` floods everything that is built from one flight of stairs and names rooms nobody gets into, sends the player to all the other stairs, looks for people on the openings and prints what each tile costs. It also fails when something drawn runs through a body at a place one can stand: that piece needs a `lump()`. Leave 0.6 m beside anything solid on the narrow walks of the tunnels. `-- open` fails when a lawn, a street or the sheet of river water lies over stairs.
```sh
./tools/run_game_test.sh tools/test_metro_walk.cpp --dev -- south      # or north, people, cost
python3 tools/gridlock_kit.py geometry --at X Z R
```

**Look at it** as a picture (SVG, north up): the whole network, or the rooms within R metres of a point. The program is there after the first test run.
```sh
linux/build/tests/test_metro_map-dev draw > net.svg
linux/build/tests/test_metro_map-dev draw 470 320 130 > times_sq.svg    # X Z R
linux/build/tests/test_metro_map-dev ground 616 1985                    # heights of the solid ground there
```

## Rules
- No station gets code of its own: a part that only one of them uses is still a part.
- Lines, stops and hubs will be saved by number: add at the end, never reorder or remove.
- No coordinates outside `metro_map.inl` and `metro_ways.inc`.
- Invented names and signs only.

## Deep stations and escalators (line B)

- **A platform between the tubes** (`MetroDig::island`), a hall above it, and two escalator wells on the middle line between them (`SP_ESCALATOR`, made by `metro::map()` for every stop of a `TUBES` line). The look comes from the same `MetroStyle` as in the boxes.
- **The belts**: constants `BELT_*` and `WELL_HW` in `metro_map.inl`. `beltWay(space, o)` tells which one runs up (+1), `metro::escalator(p, s, o)` which one is under somebody's feet. Platform and hall reach into the well's room, so `metro::room()` does not tell.
- What stands still is `MetroDig::escalator`; the steps are one mesh (`art.stairs` in `train_art.cpp`) drawn by `Metro::draw`. Nothing in the collision moves: `Metro::step` (player), `MetroPeople` and `Police::go` carry those who stand on a belt.
- **Between the tubes** a gallery with rooms leads on from each platform end (`GAL_*`), with doors to both tracks.
- **Passages between two lines**: one `SP_PASSAGE` row of each line in `roomDefs()`, long enough that one ends inside the other. Walls, end walls and furniture leave the opening free by themselves (`MetroDig::other`, `meets`).
- A passage whose other end is not built yet ends at a hoarding ("OPENING SOON"). It goes away when that line gets its row in `builtDefs()`.
- Test: `./tools/run_game_test.sh tools/test_metro_tubes.cpp --dev -- belts` (or `people`).
