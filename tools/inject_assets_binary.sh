#!/usr/bin/env bash
# inject_assets_binary.sh -- add game files to an existing APK as STORED
# assets/binary and re-sign it with the repo's unified key.
#
# Usage:
#   tools/inject_assets_binary.sh input.apk game-dir [output.apk]
#
#   game-dir holds either IMG_BD.BIN + ZERO3.FHD + SLPS_255.44 (all in that one
#   directory), or a single *.iso.  Files are written under assets/binary/.
#
# Needs: zip, zipalign, apksigner (Android build-tools 35), java.
# Override tool paths with ZIP / ZIPALIGN / APKSIGNER env vars, and the keystore
# with REIPAN_ANDROID_KEYSTORE.  The unified key's password is "android".
#
# Why stored, never compressed: at runtime the engine opens each asset by its
# byte range inside the APK (AAsset_openFileDescriptor), which only works for
# uncompressed entries.  A deflated entry is unreadable and the log will say
# "asset binary/<name> is compressed; it must be stored uncompressed".
set -euo pipefail

IN_APK="${1:?usage: $0 input.apk game-dir [output.apk]}"
GAME_DIR="${2:?usage: $0 input.apk game-dir [output.apk]}"
OUT_APK="${3:-${IN_APK%.apk}-game.apk}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
KEYSTORE="${REIPAN_ANDROID_KEYSTORE:-$REPO_DIR/android/reipan-debug.keystore}"

ZIP="${ZIP:-zip}"
ZIPALIGN="${ZIPALIGN:-zipalign}"
APKSIGNER="${APKSIGNER:-apksigner}"

[ -f "$IN_APK" ]   || { echo "no such apk: $IN_APK" >&2; exit 1; }
[ -d "$GAME_DIR" ] || { echo "no such game dir: $GAME_DIR" >&2; exit 1; }
[ -f "$KEYSTORE" ] || { echo "no keystore: $KEYSTORE" >&2; exit 1; }
command -v "$ZIP" >/dev/null 2>&1 || { echo "need: zip" >&2; exit 1; }
command -v "$APKSIGNER" >/dev/null 2>&1 || { echo "need: apksigner" >&2; exit 1; }

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

cp "$IN_APK" "$WORK/game.apk"
mkdir -p "$WORK/assets/binary"
cp -a "$GAME_DIR"/. "$WORK/assets/binary/"

# -0 = store, not compress.
( cd "$WORK" && "$ZIP" -0 -u -r -q game.apk assets/binary )

ALIGNED="$WORK/game-aligned.apk"
if command -v "$ZIPALIGN" >/dev/null 2>&1; then
  "$ZIPALIGN" -f -p 4 "$WORK/game.apk" "$ALIGNED"
else
  echo "warning: zipalign not found; continuing without alignment" >&2
  cp "$WORK/game.apk" "$ALIGNED"
fi

"$APKSIGNER" sign \
  --ks "$KEYSTORE" --ks-key-alias androiddebugkey \
  --ks-pass pass:android --key-pass pass:android \
  --out "$OUT_APK" "$ALIGNED"

echo "wrote $OUT_APK"
"$APKSIGNER" verify --print-certs "$OUT_APK" | head -n 5
