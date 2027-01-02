# Shared by linux/build.sh and android/build.sh (sourced, not run).
#
# A development build compiles the menus, the gameplay, the host and the pieces of the city apart, so that an edit there takes seconds.
# The game's pieces share one precompiled src/game.h, those of the city one precompiled src/world/kit.h. Every other build compiles
# src/gridlock.cpp and src/world/world_kit.cpp as one piece each.
# A new unit goes here and into the list at the end of src/gridlock.cpp or src/world/world_kit.cpp.
GAME_UNITS=(
  "driving:$ROOT_DIR/src/gameplay/driving.cpp"
  "bikes:$ROOT_DIR/src/gameplay/bikes.cpp"
  "vehicle_draw:$ROOT_DIR/src/gameplay/vehicle_draw.cpp"
  "ai_drivers:$ROOT_DIR/src/gameplay/ai_drivers.cpp"
  "replay:$ROOT_DIR/src/gameplay/replay.cpp"
  "cameras:$ROOT_DIR/src/gameplay/cameras.cpp"
  "moments:$ROOT_DIR/src/gameplay/moments.cpp"
  "places:$ROOT_DIR/src/gameplay/places.cpp"
  "golf_game:$ROOT_DIR/src/gameplay/golf_game.cpp"
  "destruction:$ROOT_DIR/src/world/destruction.cpp"
  "fittings:$ROOT_DIR/src/world/fittings.cpp"
  "fracture_runtime:$ROOT_DIR/src/world/fracture_runtime.cpp"
  "structure:$ROOT_DIR/src/world/structure.cpp"
  "world_stream:$ROOT_DIR/src/world/world_stream.cpp"
  "vehicles:$ROOT_DIR/src/entities/vehicles.cpp"
  "police:$ROOT_DIR/src/gameplay/police.cpp"
  "occupants:$ROOT_DIR/src/gameplay/occupants.cpp"
  "metro:$ROOT_DIR/src/gameplay/metro.cpp"
  "metro_people:$ROOT_DIR/src/gameplay/metro_people.cpp"
  "transit:$ROOT_DIR/src/gameplay/transit.cpp"
  "train_art:$ROOT_DIR/src/gameplay/train_art.cpp"
  "train_wreck:$ROOT_DIR/src/gameplay/train_wreck.cpp"
  "traffic:$ROOT_DIR/src/gameplay/traffic.cpp"
  "player:$ROOT_DIR/src/gameplay/player.cpp"
  "skating:$ROOT_DIR/src/gameplay/skating.cpp"
  "street_life:$ROOT_DIR/src/gameplay/street_life.cpp"
  "reactions:$ROOT_DIR/src/gameplay/life/reactions.cpp"
  "pastimes:$ROOT_DIR/src/gameplay/life/pastimes.cpp"
  "skaters:$ROOT_DIR/src/gameplay/life/skaters.cpp"
  "golfers:$ROOT_DIR/src/gameplay/life/golfers.cpp"
  "missions:$ROOT_DIR/src/gameplay/missions.cpp"
  "story:$ROOT_DIR/src/gameplay/story.cpp"
  "cold_front:$ROOT_DIR/src/gameplay/cold_front.cpp"
  "side_jobs:$ROOT_DIR/src/gameplay/side_jobs.cpp"
  "ink:$ROOT_DIR/src/ui/ink.cpp"
  "hud:$ROOT_DIR/src/ui/hud.cpp"
  "city_plan:$ROOT_DIR/src/ui/city_plan.cpp"
  "compass3d:$ROOT_DIR/src/ui/compass3d.cpp"
  "saves:$ROOT_DIR/src/ui/saves.cpp"
  "front_end:$ROOT_DIR/src/ui/front_end.cpp"
  "wardrobe:$ROOT_DIR/src/ui/wardrobe.cpp"
  "selector:$ROOT_DIR/src/ui/selector.cpp"
)

KIT_UNITS=(  # their objects lie beside world_kit.o, because the tests link against them too
  "kit_props:$ROOT_DIR/src/world/kit_props.cpp"
  "kit_blocks:$ROOT_DIR/src/world/kit_blocks.cpp"
  "kit_west:$ROOT_DIR/src/world/kit_west.cpp"
  "kit_east:$ROOT_DIR/src/world/kit_east.cpp"
  "kit_river_nj:$ROOT_DIR/src/world/kit_river_nj.cpp"
  "kit_north:$ROOT_DIR/src/world/kit_north.cpp"
  "kit_tunnel:$ROOT_DIR/src/world/kit_tunnel.cpp"
  "kit_metro:$ROOT_DIR/src/world/kit_metro.cpp"
  "land_kit:$ROOT_DIR/src/world/ext/land_kit.cpp"
  "industrial_kit:$ROOT_DIR/src/world/ext/industrial_kit.cpp"
  "airfield:$ROOT_DIR/src/world/ext/airfield.cpp"
  "casino_blocks:$ROOT_DIR/src/world/ext/casino_blocks.cpp"
  "golf_blocks:$ROOT_DIR/src/world/ext/golf_blocks.cpp"
  "landmarks:$ROOT_DIR/src/world/landmarks.cpp"
  "vignettes:$ROOT_DIR/src/world/vignettes.cpp"
)

# needs_compile <source> <object> <depfile>: true if the object is missing or older than anything it was made from.
needs_compile() {
  python3 - "$1" "$2" "$3" <<'PY'
import os, sys

src, obj, dep = sys.argv[1], sys.argv[2], sys.argv[3]
if not os.path.exists(obj) or not os.path.exists(dep):
    sys.exit(0)
obj_m = os.path.getmtime(obj)
if os.path.getmtime(src) > obj_m:
    sys.exit(0)
with open(dep, 'r', encoding='utf-8', errors='replace') as f:
    text = f.read().replace('\\\n', ' ')
colon = text.find(':')
if colon == -1:
    sys.exit(0)
deps = []
buf = []
it = iter(text[colon + 1:])
for ch in it:
    if ch == '\\':
        nxt = next(it, '')
        if nxt == ' ':
            buf.append(' ')
        else:
            buf.append('\\')
            buf.append(nxt)
    elif ch.isspace():
        if buf:
            deps.append(''.join(buf))
            buf = []
    else:
        buf.append(ch)
if buf:
    deps.append(''.join(buf))
for p in deps:
    if not os.path.exists(p) or os.path.getmtime(p) > obj_m:
        sys.exit(0)
sys.exit(1)
PY
}

# compile_units <all|kit> <compiler> <flags...>: starts the units that are out of date and adds them to PIDS, NAMES and REBUILT.
# Expects OBJ_DIR. The precompiled headers come first, and everything that includes one follows when it changes.
compile_units() {
  local which="$1" dir="$OBJ_DIR/split" clang=0 failed=0 pid pids=()  # split/: apart from the objects that the tests link against
  shift
  mkdir -p "$dir"
  if "$1" --version | grep -q clang; then clang=1; fi
  compile_header world/kit.h "$@" &
  pids+=($!)
  if [ "$which" = all ]; then
    compile_header game.h "$@" &
    pids+=($!)
  fi
  for pid in "${pids[@]}"; do wait "$pid" || failed=1; done
  [ "$failed" -eq 0 ] || return 1
  compile_group world/kit.h "$OBJ_DIR" KIT_UNITS "$@"
  if [ "$which" = all ]; then compile_group game.h "$dir" GAME_UNITS "$@"; fi
}

# pch_of <header>: sets pch, and use, the flags that make a unit take it
pch_of() {
  local base="$OBJ_DIR/split/$(basename "$1")"
  if [ "$clang" -eq 1 ]; then
    pch="${base%.h}.pch"
    use=(-include-pch "$pch")
  else
    pch="$base.gch"
    use=(-include "$base")
  fi
}

compile_header() {
  local header="$1" pch use extra=()
  shift
  pch_of "$header"
  if [ "$clang" -eq 1 ]; then extra=(-fpch-instantiate-templates); fi
  if needs_compile "$ROOT_DIR/src/$header" "$pch" "$pch.d"; then
    echo "    [pch] $(basename "$header")"
    rm -f "$pch"
    "$@" "${extra[@]}" -x c++-header -MMD -MF "$pch.d" "$ROOT_DIR/src/$header" -o "$pch"
  fi
}

compile_group() {
  local header="$1" out="$2" entry name src obj pch use
  local -n units="$3"
  shift 3
  pch_of "$header"
  for entry in "${units[@]}"; do
    name="${entry%%:*}"
    src="${entry#*:}"
    obj="$out/$name.o"
    if [ "$pch" -nt "$obj" ] || needs_compile "$src" "$obj" "$out/$name.d"; then
      echo "    [cc] $name.o"
      while [ "$(jobs -rp | wc -l)" -ge "$(nproc)" ]; do wait -n || true; done  # its result is asked for later, by PID
      "$@" "${use[@]}" -MMD -MF "$out/$name.d" -c "$src" -o "$obj" &
      PIDS+=($!)
      NAMES+=("$name")
      REBUILT=1
    elif [ "${PARTS_ONLY:-0}" -eq 0 ]; then
      echo "    [up-to-date] $name.o"
    fi
  done
}
