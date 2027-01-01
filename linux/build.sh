#!/usr/bin/env bash
set -euo pipefail

MODE="dev"
CLEAN=0
PARTS_ONLY=0
USE_CCACHE=1
CHECK_TU=""
CXX="${CXX:-g++}"

while [ "$#" -gt 0 ]; do
  case "$1" in
    --dev) MODE="dev" ;;
    --release) MODE="release" ;;
    --asan) MODE="asan" ;;
    --audit) MODE="audit" ;;
    --bench) MODE="bench" ;;
    --clean) CLEAN=1 ;;
    --parts) PARTS_ONLY=1 ;;
    --no-ccache) USE_CCACHE=0 ;;
    --check)
      shift
      if [ "$#" -eq 0 ]; then
        echo "ERROR: --check requires a TU argument (core|audio_dsp|world_kit|characters|vehicle_art|gridlock|linux_main|police|hud|front_end|city_plan|ink|...)" >&2
        exit 1
      fi
      CHECK_TU="$1"
      ;;
    --check=*) CHECK_TU="${1#--check=}" ;;
    --cxx)
      shift
      if [ "$#" -eq 0 ]; then
        echo "ERROR: --cxx requires a compiler argument" >&2
        exit 1
      fi
      CXX="$1"
      ;;
    --cxx=*) CXX="${1#--cxx=}" ;;
    -h|--help)
      echo "Usage: $0 [--dev | --release | --asan | --audit | --bench] [--parts] [--clean] [--no-ccache] [--check <tu>] [--cxx <compiler>]"
      echo "  --dev        Fast incremental dev build (-O1) [default]"
      echo "  --release    Optimized release build (-O3)"
      echo "  --asan       Debug build with AddressSanitizer + UBSan"
      echo "  --audit      Geometry audit build (source lines for tools/geometry_report.py)"
      echo "  --bench      Release build with the profiler and the benchmark (tools/benchmark.py)"
      echo "  --parts      Only the objects a game test links against: no gridlock.o, no game binary"
      echo "  --clean      Clean cached object files for the selected mode before building"
      echo "  --no-ccache  Disable auto-detected ccache compiler prefix"
      echo "  --check TU   Run -fsyntax-only on one TU (core|audio_dsp|world_kit|characters|vehicle_art|gridlock|linux_main|police|hud|front_end|city_plan|ink|...)"
      echo "  --cxx CC     Select C++ compiler (default: g++ or \$CXX)"
      exit 0
      ;;
    *)
      echo "Unknown option: $1 (use --dev, --release, --asan, --clean, --no-ccache, --check, --cxx, or --help)" >&2
      exit 1
      ;;
  esac
  shift
done

if ! command -v "$CXX" >/dev/null 2>&1; then
  echo "ERROR: compiler '$CXX' not found in PATH" >&2
  exit 1
fi

CC_PREFIX=()
if [ "$USE_CCACHE" -eq 1 ] && command -v ccache >/dev/null 2>&1; then
  CC_PREFIX=(ccache)
fi

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
LINUX_DIR="$ROOT_DIR/linux"
BUILD_DIR="$LINUX_DIR/build"
OBJ_DIR="$BUILD_DIR/obj/$MODE"

if [ "$MODE" = "asan" ]; then
  BIN_OUT="$BUILD_DIR/gridlock-asan"
elif [ "$MODE" = "audit" ]; then
  BIN_OUT="$BUILD_DIR/gridlock-audit"
elif [ "$MODE" = "bench" ]; then
  BIN_OUT="$BUILD_DIR/gridlock-bench"
else
  BIN_OUT="$BUILD_DIR/gridlock"
fi

if [ "$CLEAN" -eq 1 ]; then
  rm -rf "$OBJ_DIR" "$BIN_OUT" "$BUILD_DIR/.mode-$(basename "$BIN_OUT")"
fi

mkdir -p "$OBJ_DIR" "$BUILD_DIR"

COMMON_CXXFLAGS=(
  -std=c++17
  -fno-math-errno
  -fno-trapping-math
  -fPIC
  -pthread
  -I"$ROOT_DIR"
  -I"$ROOT_DIR/src"
  -I"$LINUX_DIR"
)

SPLIT=0  # menus, gameplay, host and the pieces of the city apart, see tools/build_units.sh
case "$MODE" in
  dev)
    OPT_FLAGS=(-O1 -g0 -DGRIDLOCK_TUNE -DGRIDLOCK_SPLIT)
    SPLIT=1
    LINK_FLAGS=()
    MODE_LABEL="DEV (-O1)"
    ;;
  release)
    OPT_FLAGS=(-O3 -DNDEBUG)
    LINK_FLAGS=()
    MODE_LABEL="RELEASE (-O3)"
    ;;
  bench)
    OPT_FLAGS=(-O3 -DNDEBUG -DGRIDLOCK_PROFILE)
    LINK_FLAGS=()
    MODE_LABEL="BENCHMARK (-O3)"
    ;;
  audit)
    OPT_FLAGS=(-O1 -g -fno-omit-frame-pointer -DGRIDLOCK_GEOMETRY_AUDIT)
    LINK_FLAGS=()
    MODE_LABEL="GEOMETRY AUDIT (-O1 -g)"
    ;;
  asan)
    OPT_FLAGS=(-O1 -g1 -fsanitize=address,undefined -fno-omit-frame-pointer)
    LINK_FLAGS=(-fsanitize=address,undefined)
    MODE_LABEL="ASAN+UBSAN (-O1 -g1)"
    ;;
esac

# Invalidate object cache if compiler or flags changed
FLAGS_STAMP="$OBJ_DIR/.flags"
CUR_FLAGS="$("$CXX" --version | head -n 1) | ${OPT_FLAGS[*]} ${COMMON_CXXFLAGS[*]}"
if [ ! -f "$FLAGS_STAMP" ] || [ "$(cat "$FLAGS_STAMP")" != "$CUR_FLAGS" ]; then
  rm -f "$OBJ_DIR"/*.o "$OBJ_DIR"/*.d "$OBJ_DIR"/split/*
  printf '%s' "$CUR_FLAGS" > "$FLAGS_STAMP"
fi

# Collect all TUs (core, audio_dsp, world_kit, characters, vehicle_art, gridlock).
# characters.cpp and vehicle_art.cpp are auto-included as soon as they exist in src/.
TUS=(
  "core:$ROOT_DIR/src/core/core.cpp"
  "audio_dsp:$ROOT_DIR/src/audio/audio_dsp.cpp"
  "world_kit:$ROOT_DIR/src/world/world_kit.cpp"
)
for pair in "characters:src/entities/characters.cpp" "vehicle_art:src/entities/vehicle_art.cpp"; do
  name="${pair%%:*}"
  rel="${pair#*:}"
  if [ -f "$ROOT_DIR/$rel" ]; then
    TUS+=("$name:$ROOT_DIR/$rel")
  else
    found="$(find "$ROOT_DIR/src" -maxdepth 3 -name "${name}.cpp" -print -quit)"
    [ -n "$found" ] && TUS+=("$name:$found")
  fi
done
[ "$PARTS_ONLY" -eq 1 ] || TUS+=("gridlock:$ROOT_DIR/src/gridlock.cpp")
TUS+=("voices:$ROOT_DIR/src/audio/voices.S")
source "$ROOT_DIR/tools/build_units.sh"
GAME_UNITS+=("linux_main:$ROOT_DIR/linux/linux_main.cpp")

if [ -n "$CHECK_TU" ]; then
  CHECK_SRC=""
  for entry in "${TUS[@]}" "${KIT_UNITS[@]}" "${GAME_UNITS[@]}"; do
    name="${entry%%:*}"
    src="${entry#*:}"
    if [ "$name" = "$CHECK_TU" ]; then
      CHECK_SRC="$src"
      break
    fi
  done
  if [ -z "$CHECK_SRC" ]; then
    echo "ERROR: unknown TU '$CHECK_TU' (valid: core|audio_dsp|world_kit|characters|vehicle_art|gridlock|linux_main|police|hud|front_end|city_plan|ink|...)" >&2
    exit 1
  fi
  echo "==> Syntax check [$CHECK_TU] with $CXX..."
  "${CC_PREFIX[@]}" "$CXX" "${OPT_FLAGS[@]}" "${COMMON_CXXFLAGS[@]}" -fsyntax-only "$CHECK_SRC"
  echo "==> OK [$CHECK_TU]"
  exit 0
fi

[ "$PARTS_ONLY" -eq 1 ] || echo "==> Compiling Linux host [$MODE_LABEL] with ${CC_PREFIX[*]:+${CC_PREFIX[*]} }$CXX (${#TUS[@]} TUs)..."
PIDS=()
NAMES=()
OBJS=()
REBUILT=0

for entry in "${TUS[@]}"; do
  name="${entry%%:*}"
  src="${entry#*:}"
  obj="$OBJ_DIR/${name}.o"
  dep="$OBJ_DIR/${name}.d"
  OBJS+=("$obj")
  if needs_compile "$src" "$obj" "$dep"; then
    echo "    [cc] $name.o"
    "${CC_PREFIX[@]}" "$CXX" "${OPT_FLAGS[@]}" "${COMMON_CXXFLAGS[@]}" -MMD -MF "$dep" -c "$src" -o "$obj" &
    PIDS+=($!)
    NAMES+=("$name")
    REBUILT=1
  else
    [ "$PARTS_ONLY" -eq 1 ] || echo "    [up-to-date] $name.o"
  fi
done

# Assemble embedded TTF fonts (.incbin) so the Linux binary is a single portable file
FONT_ASM="$LINUX_DIR/embedded_fonts.S"
FONT_OBJ="$OBJ_DIR/embedded_fonts.o"
FONT_DIR="$ROOT_DIR/android/app/src/main/assets/fonts"
OBJS+=("$FONT_OBJ")
NEED_FONTS=0
if [ ! -f "$FONT_OBJ" ] || [ "$FONT_ASM" -nt "$FONT_OBJ" ]; then
  NEED_FONTS=1
else
  for ttf in "$FONT_DIR"/*.ttf; do
    if [ "$ttf" -nt "$FONT_OBJ" ]; then
      NEED_FONTS=1
      break
    fi
  done
fi
if [ "$NEED_FONTS" -eq 1 ]; then
  echo "    [as] embedded_fonts.o"
  "$CXX" -c -Wa,-I"$ROOT_DIR" "$FONT_ASM" -o "$FONT_OBJ" &
  PIDS+=($!)
  NAMES+=("embedded_fonts")
  REBUILT=1
else
  [ "$PARTS_ONLY" -eq 1 ] || echo "    [up-to-date] embedded_fonts.o"
fi

FAIL=0
if [ "$SPLIT" -eq 1 ]; then
  if [ "$PARTS_ONLY" -eq 1 ]; then WHICH=kit; else WHICH=all; fi
  compile_units "$WHICH" "$CXX" "${OPT_FLAGS[@]}" "${COMMON_CXXFLAGS[@]}" || FAIL=1
  for entry in "${KIT_UNITS[@]}"; do OBJS+=("$OBJ_DIR/${entry%%:*}.o"); done
  for entry in "${GAME_UNITS[@]}"; do OBJS+=("$OBJ_DIR/split/${entry%%:*}.o"); done
fi
for idx in "${!PIDS[@]}"; do
  if ! wait "${PIDS[$idx]}"; then
    echo "    ERROR: Failed compiling ${NAMES[$idx]}.o" >&2
    FAIL=1
  fi
done
if [ "$FAIL" -ne 0 ]; then
  exit 1
fi
[ "$PARTS_ONLY" -eq 0 ] || exit 0

# A --parts build may have renewed an object since the game was last linked.
for obj in "${OBJS[@]}"; do
  if [ "$obj" -nt "$BIN_OUT" ]; then REBUILT=1; fi
done

MODE_STAMP="$BUILD_DIR/.mode-$(basename "$BIN_OUT")"
PREV_MODE=""
[ -f "$MODE_STAMP" ] && PREV_MODE="$(cat "$MODE_STAMP")"

if [ "$REBUILT" -eq 1 ] || [ ! -f "$BIN_OUT" ] || [ "$PREV_MODE" != "$MODE" ]; then
  echo "    [ld] $(basename "$BIN_OUT")"
  "$CXX" \
    "${OPT_FLAGS[@]}" \
    "${LINK_FLAGS[@]}" \
    -pthread \
    "${OBJS[@]}" \
    -o "$BIN_OUT" \
    -ldl -lpthread -lm
  printf '%s' "$MODE" > "$MODE_STAMP"
  echo "==> SUCCESS [$MODE]: $BIN_OUT ($(du -h "$BIN_OUT" | cut -f1))"
else
  echo "==> [up-to-date] $BIN_OUT ($(du -h "$BIN_OUT" | cut -f1))"
fi
