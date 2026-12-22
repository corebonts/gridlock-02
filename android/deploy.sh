#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
APK="$ROOT_DIR/android/build/gridlock-02-arm64.apk"
PKG="com.gridlock02.app"

DEV_MODE=0
for arg in "$@"; do
  if [ "$arg" = "--dev" ]; then
    DEV_MODE=1
  fi
done

"$ROOT_DIR/android/build.sh" "$@"

echo "==> Installing $APK via adb..."
adb install -r "$APK"

if [ "$DEV_MODE" -eq 0 ]; then
  echo "==> Triggering full ART AOT compilation (speed) on device..."
  adb shell cmd package compile -m speed -f "$PKG"
fi

echo "==> Launching Gridlock '02..."
adb shell am start -n "$PKG/.MainActivity"
