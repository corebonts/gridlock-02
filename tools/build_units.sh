# Shared by linux/build.sh and android/build.sh (sourced, not run).
#
# A development build compiles the menus, most of the gameplay and the host apart from the rest of the game, so that an edit there takes
# seconds. They share one precompiled src/game.h. Every other build compiles src/gridlock.cpp as one piece.
# A new unit goes here and into the list at the end of src/gridlock.cpp.
GAME_UNITS=(
  "police:$ROOT_DIR/src/gameplay/police.cpp"
  "traffic:$ROOT_DIR/src/gameplay/traffic.cpp"
  "player:$ROOT_DIR/src/gameplay/player.cpp"
  "skating:$ROOT_DIR/src/gameplay/skating.cpp"
  "street_life:$ROOT_DIR/src/gameplay/street_life.cpp"
  "reactions:$ROOT_DIR/src/gameplay/life/reactions.cpp"
  "pastimes:$ROOT_DIR/src/gameplay/life/pastimes.cpp"
  "skaters:$ROOT_DIR/src/gameplay/life/skaters.cpp"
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

# compile_units <compiler> <flags...>: starts the units that are out of date and adds them to PIDS, NAMES and REBUILT.
# Expects OBJ_DIR. The precompiled header comes first, and everything that includes it follows when it changes.
compile_units() {
  local dir="$OBJ_DIR/split"  # apart from the objects that the tests link against
  local pch="$dir/game.h.gch" use=(-include "$dir/game.h") extra=() entry name src obj
  mkdir -p "$dir"
  if "$1" --version | grep -q clang; then
    pch="$dir/game.pch"
    use=(-include-pch "$pch")
    extra=(-fpch-instantiate-templates)
  fi
  if needs_compile "$ROOT_DIR/src/game.h" "$pch" "$pch.d"; then
    echo "    [pch] game.h"
    rm -f "$pch"
    "$@" "${extra[@]}" -x c++-header -MMD -MF "$pch.d" "$ROOT_DIR/src/game.h" -o "$pch" || return 1
  fi
  for entry in "${GAME_UNITS[@]}"; do
    name="${entry%%:*}"
    src="${entry#*:}"
    obj="$dir/$name.o"
    if [ "$pch" -nt "$obj" ] || needs_compile "$src" "$obj" "$dir/$name.d"; then
      echo "    [cc] $name.o"
      while [ "$(jobs -rp | wc -l)" -ge "$(nproc)" ]; do wait -n || true; done  # its result is asked for later, by PID
      "$@" "${use[@]}" -MMD -MF "$dir/$name.d" -c "$src" -o "$obj" &
      PIDS+=($!)
      NAMES+=("$name")
      REBUILT=1
    else
      echo "    [up-to-date] $name.o"
    fi
  done
}
