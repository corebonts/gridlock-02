#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
ANDROID_DIR="$ROOT_DIR/android"
BUILD_DIR="$ANDROID_DIR/build"
SDK="${ANDROID_HOME:-$HOME/Android/Sdk}"
NDK="$SDK/ndk/28.2.13676358"
BUILD_TOOLS="$SDK/build-tools/36.0.0"
PLATFORM_JAR="$SDK/platforms/android-36/android.jar"
CLANG="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang++"

mkdir -p "$BUILD_DIR/obj" "$BUILD_DIR/classes" "$BUILD_DIR/apk_stage/lib/arm64-v8a"

echo "==> [1/5] Compiling native ARM64-v8.2-A AOT library (libgridlock.so)..."
# Note: -fno-math-errno -fno-trapping-math preserves NaN semantics needed by clampf/fine()
"$CLANG" \
  -std=c++17 \
  -O3 \
  -march=armv8.2-a+fp16+dotprod \
  -flto=thin \
  -fno-math-errno \
  -fno-trapping-math \
  -fvisibility=hidden \
  -static-libstdc++ \
  -fPIC \
  -shared \
  -Wl,--gc-sections \
  -Wl,-z,max-page-size=16384 \
  -I"$ROOT_DIR" \
  "$ROOT_DIR/gridlock.cpp" \
  -o "$BUILD_DIR/apk_stage/lib/arm64-v8a/libgridlock.so" \
  -landroid -lEGL -lGLESv3 -laaudio -llog -lm -latomic

echo "    Built libgridlock.so ($(du -h "$BUILD_DIR/apk_stage/lib/arm64-v8a/libgridlock.so" | cut -f1))"

echo "==> [2/5] Compiling Java Activity..."
javac --release 11 \
  -cp "$PLATFORM_JAR" \
  -d "$BUILD_DIR/classes" \
  "$ANDROID_DIR/app/src/main/java/com/gridlock02/app/MainActivity.java"

echo "==> [3/5] Converting bytecode to DEX..."
"$BUILD_TOOLS/d8" \
  --release \
  --min-api 29 \
  --lib "$PLATFORM_JAR" \
  --output "$BUILD_DIR/apk_stage" \
  "$BUILD_DIR/classes/com/gridlock02/app/"*.class

echo "==> [4/5] Packaging APK with aapt2..."
rm -f "$BUILD_DIR/res.zip"
"$BUILD_TOOLS/aapt2" compile \
  --dir "$ANDROID_DIR/app/src/main/res" \
  -o "$BUILD_DIR/res.zip"

"$BUILD_TOOLS/aapt2" link \
  -o "$BUILD_DIR/gridlock-unaligned.apk" \
  -I "$PLATFORM_JAR" \
  --manifest "$ANDROID_DIR/app/src/main/AndroidManifest.xml" \
  -A "$ANDROID_DIR/app/src/main/assets" \
  -R "$BUILD_DIR/res.zip" \
  --auto-add-overlay \
  --min-sdk-version 29 \
  --target-sdk-version 36

# Add classes.dex and uncompressed 16KB-aligned libgridlock.so into APK
python3 - "$BUILD_DIR/gridlock-unaligned.apk" "$BUILD_DIR/apk_stage" <<'PY'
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
  --out "$BUILD_DIR/gridlock-02-arm64.apk" \
  "$BUILD_DIR/gridlock-aligned.apk"

"$BUILD_TOOLS/apksigner" verify "$BUILD_DIR/gridlock-02-arm64.apk"
echo "==> SUCCESS: $BUILD_DIR/gridlock-02-arm64.apk ($(du -h "$BUILD_DIR/gridlock-02-arm64.apk" | cut -f1))"
