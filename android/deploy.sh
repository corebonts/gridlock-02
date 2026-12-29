#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
APK="$ROOT_DIR/android/build/gridlock-02-arm64.apk"
PKG="com.gridlock02.app"
ADB_HOST="${GRIDLOCK_ADB_HOST:-}"

DEV_MODE=0
BUILD_ARGS=()
TARGET_SERIAL=""
CONNECT_ADDR=""
USE_TAILSCALE=0
TAILSCALE_PORT=""
SKIP_BUILD=0
CHECK_ONLY=0
SHOW_LOGCAT=0
LOGCAT_SECONDS=5

usage() {
  cat <<EOF
Usage: $0 [options]
  --dev                 Fast dev build (passes --dev to build.sh; skips ART AOT compile)
  --clean               Clean cached objects before building (passed to build.sh)
  -s, --serial <serial> Target a specific ADB device serial
  --connect <host:port> Try 'adb connect <host:port>' (3s timeout) before preflight
  --tailscale [port]    Wireless ADB helper: with <port>, connects to \$GRIDLOCK_ADB_HOST:<port>;
                        without <port>, prefers an already-connected wireless device or tries mDNS once
  --skip-build          Install and launch existing APK without rebuilding
  --check-only          Run ADB preflight check, print selected serial, and exit
  --logcat [seconds]    After launch, wait [seconds] (default: 5) and dump filtered logcat
  -h, --help            Show this help message

Env:
  GRIDLOCK_ADB_HOST     Optional default wireless/Tailscale host IP for '--tailscale <port>'
EOF
}

while [ $# -gt 0 ]; do
  case "$1" in
    --dev)
      DEV_MODE=1
      BUILD_ARGS+=("--dev")
      shift
      ;;
    --clean)
      BUILD_ARGS+=("--clean")
      shift
      ;;
    -s|--serial)
      if [ $# -lt 2 ] || [ -z "$2" ]; then
        echo "Error: $1 requires a device serial." >&2
        exit 1
      fi
      TARGET_SERIAL="$2"
      shift 2
      ;;
    --serial=*)
      TARGET_SERIAL="${1#*=}"
      if [ -z "$TARGET_SERIAL" ]; then
        echo "Error: --serial requires a non-empty value." >&2
        exit 1
      fi
      shift
      ;;
    --connect)
      if [ $# -lt 2 ] || [ -z "$2" ]; then
        echo "Error: --connect requires <host:port>." >&2
        exit 1
      fi
      CONNECT_ADDR="$2"
      shift 2
      ;;
    --connect=*)
      CONNECT_ADDR="${1#*=}"
      if [ -z "$CONNECT_ADDR" ]; then
        echo "Error: --connect requires <host:port>." >&2
        exit 1
      fi
      shift
      ;;
    --tailscale)
      USE_TAILSCALE=1
      if [ $# -ge 2 ] && [[ "$2" =~ ^[0-9]+$ ]]; then
        TAILSCALE_PORT="$2"
        shift 2
      else
        shift
      fi
      ;;
    --skip-build)
      SKIP_BUILD=1
      shift
      ;;
    --check-only)
      CHECK_ONLY=1
      shift
      ;;
    --logcat)
      SHOW_LOGCAT=1
      if [ $# -ge 2 ] && [[ "$2" =~ ^[0-9]+(\.[0-9]+)?$ ]]; then
        LOGCAT_SECONDS="$2"
        shift 2
      else
        shift
      fi
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "Unknown option: $1 (use -h or --help)" >&2
      exit 1
      ;;
  esac
done

if [ "$USE_TAILSCALE" -eq 1 ] && [ -n "$TAILSCALE_PORT" ] && [ -z "$CONNECT_ADDR" ]; then
  if [ -z "$ADB_HOST" ]; then
    echo "Error: '--tailscale <port>' requires GRIDLOCK_ADB_HOST to be set, or pass '--connect <host:port>'." >&2
    exit 1
  fi
  CONNECT_ADDR="${ADB_HOST}:${TAILSCALE_PORT}"
fi

if ! command -v adb >/dev/null 2>&1; then
  echo "Error: 'adb' not found in PATH." >&2
  exit 1
fi

adb_devices_raw() {
  timeout 3 adb devices 2>&1 || true
}

online_serials() {
  local raw="$1"
  awk 'seen && NF>=2 && $2=="device" {print $1} /^List of devices attached/ {seen=1}' <<<"$raw"
}

try_connect() {
  local addr="$1"
  echo "==> Connecting via adb: $addr"
  local out
  out="$(timeout 3 adb connect "$addr" 2>&1 || true)"
  if [ -n "$out" ]; then
    echo "    $out"
  fi
}

fail_no_device() {
  local raw="$1"
  local reason="${2:-}"
  if [ -n "$reason" ]; then
    echo "Error: $reason" >&2
  fi
  echo "$raw" >&2
  echo "No authorized ADB device reachable. Ask the user for the current Wireless Debugging host:port, then re-run: ./android/deploy.sh --connect <host:port> [--dev]" >&2
  exit 1
}

# --- Fail-fast ADB preflight (runs BEFORE building) ---
if [ -n "$CONNECT_ADDR" ]; then
  try_connect "$CONNECT_ADDR"
fi

DEVICES_OUT="$(adb_devices_raw)"
mapfile -t ONLINE < <(online_serials "$DEVICES_OUT")

# Filter by requested serial if specified
filter_online() {
  local -a filtered=()
  for s in "${ONLINE[@]}"; do
    if [ "$s" = "$TARGET_SERIAL" ]; then
      filtered+=("$s")
    fi
  done
  ONLINE=("${filtered[@]}")
}

if [ -n "$TARGET_SERIAL" ]; then
  filter_online
fi

# If zero matching online devices, try ONE quick mDNS discovery check
if [ "${#ONLINE[@]}" -eq 0 ]; then
  MDNS_OUT="$(timeout 2 adb mdns services 2>/dev/null || true)"
  MDNS_ENDPOINT="$(awk -v ts="$ADB_HOST" -v target="$TARGET_SERIAL" '
    $2 ~ /^_adb-tls-connect\._tcp\.?$/ && $3 ~ /:/ {
      ep = $3
      if (target != "" && ep == target) { print ep; found=1; exit }
      if (target == "") {
        if (ts != "" && index(ep, ts ":") == 1) { print ep; found=1; exit }
        if (first == "") first = ep
      }
    }
    END { if (!found && target == "" && first != "") print first }
  ' <<<"$MDNS_OUT")"

  if [ -n "$MDNS_ENDPOINT" ]; then
    echo "==> Discovered ADB mDNS endpoint: $MDNS_ENDPOINT"
    try_connect "$MDNS_ENDPOINT"
    DEVICES_OUT="$(adb_devices_raw)"
    mapfile -t ONLINE < <(online_serials "$DEVICES_OUT")
    if [ -n "$TARGET_SERIAL" ]; then
      filter_online
    fi
  fi
fi

if [ "${#ONLINE[@]}" -eq 0 ]; then
  if [ -n "$TARGET_SERIAL" ]; then
    fail_no_device "$DEVICES_OUT" "Requested device '$TARGET_SERIAL' is not online/authorized."
  elif grep -qE '[[:space:]]unauthorized$' <<<"$DEVICES_OUT"; then
    fail_no_device "$DEVICES_OUT" "ADB device is unauthorized (accept the debugging prompt on the phone)."
  else
    fail_no_device "$DEVICES_OUT"
  fi
fi

# Select target serial
SERIAL=""
if [ -n "$TARGET_SERIAL" ]; then
  SERIAL="$TARGET_SERIAL"
elif [ "${#ONLINE[@]}" -eq 1 ]; then
  SERIAL="${ONLINE[0]}"
else
  # A phone that is also found over mDNS is listed twice: take the address that was asked for.
  if [ -n "$CONNECT_ADDR" ]; then
    for s in "${ONLINE[@]}"; do
      if [ "$s" = "$CONNECT_ADDR" ]; then
        SERIAL="$s"
      fi
    done
  fi
  if [ -z "$SERIAL" ] && [ "$USE_TAILSCALE" -eq 1 ]; then
    TS_MATCHES=()
    for s in "${ONLINE[@]}"; do
      if [ -n "$ADB_HOST" ] && [[ "$s" == "${ADB_HOST}:"* ]]; then
        TS_MATCHES+=("$s")
      elif [ -z "$ADB_HOST" ] && [[ "$s" == *:* ]]; then
        TS_MATCHES+=("$s")
      fi
    done
    if [ "${#TS_MATCHES[@]}" -eq 1 ]; then
      SERIAL="${TS_MATCHES[0]}"
    fi
  fi
  if [ -z "$SERIAL" ]; then
    echo "Error: Multiple authorized ADB devices are connected; specify one with -s <serial>:" >&2
    for s in "${ONLINE[@]}"; do
      echo "  - $s" >&2
    done
    exit 1
  fi
fi

echo "==> Target ADB device: $SERIAL"

if [ "$CHECK_ONLY" -eq 1 ]; then
  echo "ADB OK: $SERIAL"
  exit 0
fi

# --- Build (or verify existing APK when --skip-build) ---
if [ "$SKIP_BUILD" -eq 1 ]; then
  if [ ! -f "$APK" ]; then
    echo "Error: --skip-build specified, but APK not found: $APK" >&2
    exit 1
  fi
  echo "==> Skipping build; using existing APK: $APK"
else
  "$ROOT_DIR/android/build.sh" "${BUILD_ARGS[@]}"
fi

# --- Install, optional AOT compile, and launch ---
echo "==> Installing $APK on $SERIAL..."
adb -s "$SERIAL" install -r "$APK"

if [ "$DEV_MODE" -eq 0 ]; then
  echo "==> Triggering full ART AOT compilation (speed) on $SERIAL..."
  adb -s "$SERIAL" shell cmd package compile -m speed -f "$PKG"
fi

LOGCAT_SINCE=""
if [ "$SHOW_LOGCAT" -eq 1 ]; then
  LOGCAT_SINCE="$(adb -s "$SERIAL" shell "date '+%m-%d %H:%M:%S.000'" 2>/dev/null | tr -d '\r' || true)"
fi

echo "==> Launching Gridlock '02 on $SERIAL..."
# -S: stop a copy that is still running, or it would go on with the old code. Progress is saved as it happens, the rest once a minute.
adb -s "$SERIAL" shell am start -S -n "$PKG/.MainActivity"

if [ "$SHOW_LOGCAT" -eq 1 ]; then
  echo "==> Waiting ${LOGCAT_SECONDS}s for startup logs..."
  sleep "$LOGCAT_SECONDS"
  echo "==> Filtered logcat (Gridlock02, AndroidRuntime, DEBUG):"
  if [[ "$LOGCAT_SINCE" =~ ^[0-9]{2}-[0-9]{2}\ [0-9]{2}:[0-9]{2}:[0-9]{2}\.[0-9]{3}$ ]]; then
    adb -s "$SERIAL" logcat -d -T "$LOGCAT_SINCE" -s Gridlock02 AndroidRuntime DEBUG | tr -d '\r'
  else
    adb -s "$SERIAL" logcat -d -t 200 -s Gridlock02 AndroidRuntime DEBUG | tr -d '\r'
  fi
fi

echo "DEPLOYED OK: $PKG on $SERIAL"
