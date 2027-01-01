#!/usr/bin/env bash
set -euo pipefail

MODE="release"
CLEAN=0
USE_CCACHE=1
LABEL=""
for arg in "$@"; do
  case "$arg" in
    --bench=before|--bench=after|--bench=lab) MODE="bench"; LABEL="${arg#--bench=}" ;;
    --dev) MODE="dev" ;;
    --clean) CLEAN=1 ;;
    --no-ccache) USE_CCACHE=0 ;;
    -h|--help)
      echo "Usage: $0 [--dev | --bench=before | --bench=after | --bench=lab] [--clean] [--no-ccache]"
      echo "  (default)    Release ARM64 AOT build (-O3 -flto=thin)"
      echo "  --dev        Fast incremental dev build (-O1, no LTO)"
      echo "  --bench=...  Release build with the profiler and the benchmark, as an app of its own beside the game (tools/benchmark.py)"
      echo "  --clean      Clean cached object files for the selected mode before building"
      echo "  --no-ccache  Disable auto-detected ccache compiler prefix"
      exit 0
      ;;
    *)
      echo "Unknown option: $arg (use --dev, --clean, --no-ccache, or --help)" >&2
      exit 1
      ;;
  esac
done

CC_PREFIX=()
if [ "$USE_CCACHE" -eq 1 ] && command -v ccache >/dev/null 2>&1; then
  CC_PREFIX=(ccache)
fi

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
ANDROID_DIR="$ROOT_DIR/android"
BUILD_DIR="$ANDROID_DIR/build"
OBJ_DIR="$BUILD_DIR/obj/$MODE"
STAGE_DIR="$BUILD_DIR/apk_stage"
MANIFEST="$ANDROID_DIR/app/src/main/AndroidManifest.xml"
APK="$BUILD_DIR/gridlock-02-arm64.apk"
SO_DIR="$STAGE_DIR/lib/arm64-v8a"
SO_OUT="$SO_DIR/libgridlock.so"

SDK="${ANDROID_HOME:-$HOME/Android/Sdk}"
NDK="$SDK/ndk/28.2.13676358"
BUILD_TOOLS="$SDK/build-tools/36.0.0"
PLATFORM_JAR="$SDK/platforms/android-36/android.jar"
CLANG="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang++"

if [ "$CLEAN" -eq 1 ]; then
  rm -rf "$OBJ_DIR" "$SO_OUT" "$SO_DIR/.mode"
fi

mkdir -p "$OBJ_DIR" "$BUILD_DIR/classes" "$SO_DIR"

COMMON_CXXFLAGS=(
  -std=c++17
  -march=armv8.2-a+fp16+dotprod
  -fno-math-errno
  -fno-trapping-math
  -fvisibility=hidden
  -fPIC
  -I"$ROOT_DIR"
  -I"$ROOT_DIR/src"
)

if [ "$MODE" = "dev" ]; then
  OPT_FLAGS=(-O1 -DGRIDLOCK_TUNE -DGRIDLOCK_SPLIT)  # tune.txt, see src/core/tune.h
  LINK_LTO_FLAGS=()
  MODE_LABEL="DEV (-O1, no LTO)"
elif [ "$MODE" = "bench" ]; then
  OPT_FLAGS=(-O3 -flto=thin -DGRIDLOCK_PROFILE)
  if [ "$LABEL" = "lab" ]; then OPT_FLAGS+=(-DGRIDLOCK_TUNE); fi  # switches of an experiment: tune.txt
  LINK_LTO_FLAGS=(-flto=thin)
  MODE_LABEL="BENCHMARK (-O3 -flto=thin)"
  APK="$BUILD_DIR/gridlock-02-bench-$LABEL.apk"
  sed -e "s/package=\"com.gridlock02.app\"/package=\"com.gridlock02.bench.$LABEL\"/" -e "s/Gridlock '02/Bench $LABEL/" \
    -e 's/android:name=".MainActivity"/android:name="com.gridlock02.app.MainActivity" android:showWhenLocked="true" android:turnScreenOn="true"/' \
    "$MANIFEST" > "$BUILD_DIR/AndroidManifest-bench.xml"
  MANIFEST="$BUILD_DIR/AndroidManifest-bench.xml"
else
  OPT_FLAGS=(-O3 -flto=thin)
  LINK_LTO_FLAGS=(-flto=thin)
  MODE_LABEL="RELEASE (-O3 -flto=thin)"
fi

# Invalidate object cache if compiler flags changed
FLAGS_STAMP="$OBJ_DIR/.flags"
CUR_FLAGS="${OPT_FLAGS[*]} ${COMMON_CXXFLAGS[*]}"
if [ ! -f "$FLAGS_STAMP" ] || [ "$(cat "$FLAGS_STAMP")" != "$CUR_FLAGS" ]; then
  rm -f "$OBJ_DIR"/*.o "$OBJ_DIR"/*.d "$OBJ_DIR"/split/*
  printf '%s' "$CUR_FLAGS" > "$FLAGS_STAMP"
fi

TUS=(
  "core:$ROOT_DIR/src/core/core.cpp"
  "audio_dsp:$ROOT_DIR/src/audio/audio_dsp.cpp"
  "world_kit:$ROOT_DIR/src/world/world_kit.cpp"
  "characters:$ROOT_DIR/src/entities/characters.cpp"
  "vehicle_art:$ROOT_DIR/src/entities/vehicle_art.cpp"
  "gridlock:$ROOT_DIR/src/gridlock.cpp"
  "voices:$ROOT_DIR/src/audio/voices.S"
)
source "$ROOT_DIR/tools/build_units.sh"
GAME_UNITS+=("android_main:$ROOT_DIR/android/jni/android_main.cpp")

echo "==> [1/5] Compiling native ARM64-v8.2-A library [$MODE_LABEL]..."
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
    "${CC_PREFIX[@]}" "$CLANG" "${OPT_FLAGS[@]}" "${COMMON_CXXFLAGS[@]}" -MMD -MF "$dep" -c "$src" -o "$obj" &
    PIDS+=($!)
    NAMES+=("$name")
    REBUILT=1
  else
    echo "    [up-to-date] $name.o"
  fi
done

FAIL=0
if [ "$MODE" = "dev" ]; then
  compile_units all "$CLANG" "${OPT_FLAGS[@]}" "${COMMON_CXXFLAGS[@]}" || FAIL=1
  for entry in "${GAME_UNITS[@]}"; do OBJS+=("$OBJ_DIR/split/${entry%%:*}.o"); done
  for entry in "${KIT_UNITS[@]}"; do OBJS+=("$OBJ_DIR/${entry%%:*}.o"); done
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

PREV_MODE=""
[ -f "$SO_DIR/.mode" ] && PREV_MODE="$(cat "$SO_DIR/.mode")"

if [ "$REBUILT" -eq 1 ] || [ ! -f "$SO_OUT" ] || [ "$PREV_MODE" != "$MODE" ]; then
  echo "    [ld] libgridlock.so"
  "$CLANG" \
    "${OPT_FLAGS[@]}" \
    "${LINK_LTO_FLAGS[@]}" \
    -static-libstdc++ \
    -shared \
    -Wl,--gc-sections \
    -Wl,--no-undefined \
    -Wl,-z,max-page-size=16384 \
    "${OBJS[@]}" \
    -o "$SO_OUT" \
    -landroid -lEGL -lGLESv3 -laaudio -llog -lm -latomic
  printf '%s' "$MODE" > "$SO_DIR/.mode"
  echo "    Built libgridlock.so ($(du -h "$SO_OUT" | cut -f1))"
else
  echo "    [up-to-date] libgridlock.so ($(du -h "$SO_OUT" | cut -f1))"
fi

JAVA_SRC="$ANDROID_DIR/app/src/main/java/com/gridlock02/app/MainActivity.java"
DEX_OUT="$STAGE_DIR/classes.dex"
if [ ! -f "$DEX_OUT" ] || [ "$JAVA_SRC" -nt "$DEX_OUT" ]; then
  echo "==> [2/5] Compiling Java Activity..."
  javac --release 11 \
    -cp "$PLATFORM_JAR" \
    -d "$BUILD_DIR/classes" \
    "$JAVA_SRC"

  echo "==> [3/5] Converting bytecode to DEX..."
  "$BUILD_TOOLS/d8" \
    --release \
    --min-api 29 \
    --lib "$PLATFORM_JAR" \
    --output "$STAGE_DIR" \
    "$BUILD_DIR/classes/com/gridlock02/app/"*.class
else
  echo "==> [2-3/5] Java/DEX up-to-date"
fi

echo "==> [4/5] Packaging APK with aapt2..."
RES_DIR="$ANDROID_DIR/app/src/main/res"
RES_ZIP="$BUILD_DIR/res.zip"
NEED_RES=0
if [ ! -f "$RES_ZIP" ]; then
  NEED_RES=1
elif [ -n "$(find "$RES_DIR" -type f -newer "$RES_ZIP" -print -quit)" ]; then
  NEED_RES=1
fi

if [ "$NEED_RES" -eq 1 ]; then
  rm -f "$RES_ZIP"
  "$BUILD_TOOLS/aapt2" compile \
    --dir "$RES_DIR" \
    -o "$RES_ZIP"
fi

"$BUILD_TOOLS/aapt2" link \
  -o "$BUILD_DIR/gridlock-unaligned.apk" \
  -I "$PLATFORM_JAR" \
  --manifest "$MANIFEST" \
  -A "$ANDROID_DIR/app/src/main/assets" \
  -R "$RES_ZIP" \
  --auto-add-overlay \
  --min-sdk-version 29 \
  --target-sdk-version 36

# Add classes.dex and uncompressed 16KB-aligned libgridlock.so into APK
python3 - "$BUILD_DIR/gridlock-unaligned.apk" "$STAGE_DIR" <<'PY'
import os, sys, zipfile

apk_path, stage_dir = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(apk_path, 'a') as zf:
    dex = os.path.join(stage_dir, 'classes.dex')
    zf.write(dex, 'classes.dex', compress_type=zipfile.ZIP_DEFLATED)
    so = os.path.join(stage_dir, 'lib/arm64-v8a/libgridlock.so')
    # Native libs MUST be STORED (uncompressed) when extractNativeLibs="false"
    zf.write(so, 'lib/arm64-v8a/libgridlock.so', compress_type=zipfile.ZIP_STORED)
PY

echo "==> [5/5] Aligning (16KB page aligned) & signing APK..."
"$BUILD_TOOLS/zipalign" -f -P 16 4 "$BUILD_DIR/gridlock-unaligned.apk" "$BUILD_DIR/gridlock-aligned.apk"

KEYSTORE="${KEYSTORE:-$BUILD_DIR/debug.keystore}"
KEYSTORE_PASS="${KEYSTORE_PASS:-android}"
KEY_PASS="${KEY_PASS:-android}"
KEY_ALIAS="${KEY_ALIAS:-gridlock}"
if [ ! -f "$KEYSTORE" ]; then
  keytool -genkeypair -v \
    -keystore "$KEYSTORE" \
    -storepass "$KEYSTORE_PASS" -keypass "$KEY_PASS" \
    -alias "$KEY_ALIAS" -keyalg RSA -keysize 2048 -validity 10000 \
    -dname "CN=Gridlock02,O=Dev,C=US" >/dev/null 2>&1
fi

"$BUILD_TOOLS/apksigner" sign \
  --ks "$KEYSTORE" \
  --ks-pass "pass:$KEYSTORE_PASS" \
  --key-pass "pass:$KEY_PASS" \
  --ks-key-alias "$KEY_ALIAS" \
  --out "$APK" \
  "$BUILD_DIR/gridlock-aligned.apk"

"$BUILD_TOOLS/apksigner" verify "$APK"
echo "==> SUCCESS [$MODE]: $APK ($(du -h "$APK" | cut -f1))"
