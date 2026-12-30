#!/usr/bin/env bash
# ============================================================================
#  Compile and run a standalone C++ test against GRIDLOCK '02 precompiled objects.
#
#  Usage:
#    ./tools/run_game_test.sh <test.cpp> [--dev|--asan] [-- args...]
#
#  GAME_TEST_BIN=<path> names the compiled program (default /tmp/gridlock-game-test), so that parallel sessions do not overwrite each other's.
#
#  Minimal #define GAME_TEST template:
#    #define GAME_TEST
#    #include "gridlock.cpp"
#    #include <cassert>
#    int main() {
#      assert(fabsf(avX(A6) - (AV_X0 + AV_P * A6)) < 1e-3f);
#      return 0;
#    }
# ============================================================================
set -euo pipefail

if [ "$#" -lt 1 ] || [ "$1" = "-h" ] || [ "$1" = "--help" ]; then
  echo "Usage: $0 <test.cpp> [--dev|--asan] [-- args...]"
  exit 0
fi

TEST_SRC="$1"
shift

MODE="dev"
TEST_ARGS=()
while [ "$#" -gt 0 ]; do
  case "$1" in
    --dev) MODE="dev" ;;
    --asan) MODE="asan" ;;
    --)
      shift
      TEST_ARGS=("$@")
      break
      ;;
    *)
      echo "Unknown option: $1 (usage: $0 <test.cpp> [--dev|--asan] [-- args...])" >&2
      exit 1
      ;;
  esac
  shift
done

if [ ! -f "$TEST_SRC" ]; then
  echo "ERROR: test source not found: $TEST_SRC" >&2
  exit 1
fi

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
LINUX_DIR="$ROOT_DIR/linux"
OBJ_DIR="$LINUX_DIR/build/obj/$MODE"
OUT_BIN="${GAME_TEST_BIN:-/tmp/gridlock-game-test}"
CXX="${CXX:-g++}"

if ! command -v "$CXX" >/dev/null 2>&1; then
  echo "ERROR: compiler '$CXX' not found in PATH" >&2
  exit 1
fi

CC_PREFIX=()
if command -v ccache >/dev/null 2>&1; then
  CC_PREFIX=(ccache)
fi

# Ensure precompiled objects exist for the requested mode.
if [ ! -f "$OBJ_DIR/core.o" ] || [ ! -f "$OBJ_DIR/audio_dsp.o" ] || [ ! -f "$OBJ_DIR/world_kit.o" ] || [ ! -f "$OBJ_DIR/embedded_fonts.o" ] || [ ! -f "$OBJ_DIR/voices.o" ]; then
  echo "==> Building missing Linux objects ($MODE)..."
  "$LINUX_DIR/build.sh" "--$MODE"
fi

COMMON_CXXFLAGS=(
  -std=c++17
  -fno-math-errno
  -fno-trapping-math
  -fPIC
  -pthread
  -DGAME_TEST
  -I"$ROOT_DIR"
  -I"$ROOT_DIR/src"
  -I"$LINUX_DIR"
)

if [ "$MODE" = "asan" ]; then
  OPT_FLAGS=(-O1 -g1 -fsanitize=address,undefined -fno-omit-frame-pointer)
  LINK_FLAGS=(-fsanitize=address,undefined)
else
  OPT_FLAGS=(-O1 -g0)
  LINK_FLAGS=()
fi

OBJS=()
for obj in "$OBJ_DIR"/*.o; do
  [ -e "$obj" ] || continue
  [ "$(basename "$obj")" = "gridlock.o" ] && continue
  OBJS+=("$obj")
done

if [ "${#OBJS[@]}" -eq 0 ]; then
  echo "ERROR: no precompiled objects found in $OBJ_DIR" >&2
  exit 1
fi

echo "==> Compiling game test [$MODE]: $TEST_SRC -> $OUT_BIN"
"${CC_PREFIX[@]}" "$CXX" \
  "${OPT_FLAGS[@]}" \
  "${COMMON_CXXFLAGS[@]}" \
  "${LINK_FLAGS[@]}" \
  "$TEST_SRC" \
  "${OBJS[@]}" \
  -o "$OUT_BIN" \
  -ldl -lpthread -lm

echo "==> Running $OUT_BIN ${TEST_ARGS[*]:+${TEST_ARGS[*]}}"
exec "$OUT_BIN" "${TEST_ARGS[@]}"
