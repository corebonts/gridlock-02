#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
APK="$ROOT_DIR/android/build/gridlock-02-arm64.apk"
PKG="com.gridlock02.app"

if [ ! -f "$APK" ]; then
  echo "APK not found; building first..."
  "$ROOT_DIR/android/build.sh"
fi

echo "==> Installing $APK via adb..."
adb install -r "$APK"

echo "==> Triggering full ART AOT compilation (speed) on device..."
adb shell cmd package compile -m speed -f "$PKG"

echo "==> Launching Gridlock '02..."
adb shell am start -n "$PKG/.MainActivity"
