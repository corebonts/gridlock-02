#!/usr/bin/env bash
# ============================================================================
#  Compile and run a standalone C++ test against GRIDLOCK '02 precompiled objects (brought up to date first).
#
#  Usage:
#    ./tools/run_game_test.sh <test.cpp> [--dev|--asan] [-- args...]
#
#  The compiled program is linux/build/tests/<test>-<mode>, one per checkout, so that
#  parallel sessions in other worktrees do not overwrite it. GAME_TEST_BIN=<path> names another.
#
#  The test may use GAME_TEST_MEM_MB of memory (default 12288, 0 = no limit), so that a runaway one fails
#  by itself instead of starving the whole computer.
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
OUT_BIN="${GAME_TEST_BIN:-$LINUX_DIR/build/tests/$(basename "${TEST_SRC%.*}")-$MODE}"
mkdir -p "$(dirname "$OUT_BIN")"
CXX="${CXX:-g++}"

if ! command -v "$CXX" >/dev/null 2>&1; then
  echo "ERROR: compiler '$CXX' not found in PATH" >&2
  exit 1
fi

CC_PREFIX=()
if command -v ccache >/dev/null 2>&1; then
  CC_PREFIX=(ccache)
fi

# Bring the objects the test links against up to date, so that it never runs old code.
# The lock keeps two tests started together from writing the same object.
mkdir -p "$LINUX_DIR/build"
flock "$LINUX_DIR/build/.parts-$MODE.lock" "$LINUX_DIR/build.sh" "--$MODE" --parts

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
  OPT_FLAGS=(-O1 -g0 -DGRIDLOCK_TUNE)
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
# Compile and link apart: ccache can reuse a compiled object, but never a command that also links.
"${CC_PREFIX[@]}" "$CXX" "${OPT_FLAGS[@]}" "${COMMON_CXXFLAGS[@]}" -c "$TEST_SRC" -o "$OUT_BIN.o"
"$CXX" \
  "${OPT_FLAGS[@]}" \
  -pthread \
  "${LINK_FLAGS[@]}" \
  "$OUT_BIN.o" \
  "${OBJS[@]}" \
  -o "$OUT_BIN" \
  -ldl -lpthread -lm

echo "==> Running $OUT_BIN ${TEST_ARGS[*]:+${TEST_ARGS[*]}}"
MEM_MB="${GAME_TEST_MEM_MB:-12288}"
if [ "$MEM_MB" -gt 0 ]; then
  if [ "$MODE" = "asan" ]; then
    # ASan reserves terabytes of address space, so it has to watch the memory really in use.
    export ASAN_OPTIONS="hard_rss_limit_mb=$MEM_MB${ASAN_OPTIONS:+:$ASAN_OPTIONS}"
  else
    ulimit -v $((MEM_MB * 1024))
  fi
fi
exec "$OUT_BIN" "${TEST_ARGS[@]}"
