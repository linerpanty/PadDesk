#!/usr/bin/env bash
# Builds the PocketNT Android app without Gradle: aapt2, javac, d8, apksigner.
# Packages build/android/pocketnt as lib/arm64-v8a/libpocketnt.so and pntgpu, which draws for it
# with Vulkan, as libpntgpu.so, and pntsound, which has Android's audio, as libpntsound.so,
# pntvideo, the MediaCodec bridge, as libpntvideo.so,
# pntframe, the display pixel converter, as libpntframe.so, and pntsetup,
# which unpacks the Windows image, as libpntsetup.so. The Windows
# programs of our own, the shell, the graphics driver and the audio library, are
# assets: the app puts them into its root, so an update brings them along. They need zig.
# Default to a separate development installation. Use prepare_paddesk.py for signed updates.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SDK="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Library/Android/sdk}}"
RELEASE_ID=dev.linerpanty.paddesk
DEV_ID=$RELEASE_ID.dev
case ${POCKETNT_RELEASE:-0} in
  0) unset POCKETNT_RELEASE; ID=${POCKETNT_APP_ID:-$DEV_ID} ;;
  1) ID=${POCKETNT_APP_ID:-$RELEASE_ID} ;;
  *) echo "POCKETNT_RELEASE must be 0 or 1" >&2; exit 1 ;;
esac
if [[ "$ID" == "$RELEASE_ID" && -z "${POCKETNT_RELEASE:-}" ]]; then
  echo "A debug build cannot use $RELEASE_ID. Use $DEV_ID instead." >&2
  exit 1
fi
if [[ "$ID" == "$DEV_ID" && -n "${POCKETNT_RELEASE:-}" ]]; then
  echo "Use prepare_paddesk.py for a signed PadDesk release." >&2
  exit 1
fi
if [[ "$ID" == "$RELEASE_ID" ]]; then
  : "${POCKETNT_KEYSTORE:?Specify the release keystore}" "${POCKETNT_KS_PASS:?Specify its password}" "${PADDESK_LINEAGE:?Specify the signing lineage}"
elif [[ "$ID" == "$DEV_ID" ]]; then
  # Never use the maintainer's signing credentials for a debuggable build.
  unset POCKETNT_KEYSTORE POCKETNT_KS_PASS PADDESK_LINEAGE
fi
export POCKETNT_APP_ID="$ID"
BT="$SDK/build-tools/36.0.0"
PLATFORM="$SDK/platforms/android-37.0"
export ANDROID_NDK_HOME="${ANDROID_NDK_HOME:-$SDK/ndk/29.0.14206865}"
ANDROID_JAR="$PLATFORM/android.jar"
if [[ -z "${JAVA_HOME:-}" && -d "/Applications/Android Studio.app/Contents/jbr/Contents/Home" ]]; then
  export JAVA_HOME="/Applications/Android Studio.app/Contents/jbr/Contents/Home"
fi
JAVAC="${JAVA_HOME:+$JAVA_HOME/bin/}javac"

OUT="$ROOT/build-apk"
KERNEL="$ROOT/build/android/pocketnt"
command -v zig >/dev/null || { echo "Zig is required for the Windows shell and drivers" >&2; exit 1; }
CPU=arm64 "$ROOT/scripts/build_kernel.sh"
"$ROOT/scripts/build_shell.sh"
"$ROOT/scripts/build_driver.sh"

rm -rf "$OUT"
mkdir -p "$OUT/res" "$OUT/classes" "$OUT/dex" "$OUT/apk/lib/arm64-v8a" "$OUT/apk/assets"

sed -E "s/com\.pocketnt\.app\.(files|documents|apps)\"/$ID.\1\"/" "$ROOT/app/AndroidManifest.xml" > "$OUT/AndroidManifest.xml"
RES="$ROOT/app/res"
version_args=()
if [[ "$ID" == "$RELEASE_ID" || "$ID" == "$DEV_ID" ]]; then
  # APK Signature Scheme v3 is available from API 28.
  sed 's/android:minSdkVersion="26"/android:minSdkVersion="28"/' "$OUT/AndroidManifest.xml" > "$OUT/pad-manifest.xml"
  mv "$OUT/pad-manifest.xml" "$OUT/AndroidManifest.xml"
  # PadDesk versions have their own sequence, independent of upstream releases.
  read -r version code < "$ROOT/app/paddesk/version"
  version_args=(--replace-version --version-name "$version" --version-code "$code")
  # Keep upstream resources and translations intact in the checkout.
  RES="$OUT/pad-res"
  cp -R "$ROOT/app/res" "$RES"
  cp "$ROOT"/app/paddesk/ic_*.xml "$RES/drawable/"
  python3 - "$RES" "$ID" <<'PYRES'
import pathlib, sys
for path in pathlib.Path(sys.argv[1]).glob("values*/*.xml"):
    text = path.read_text(encoding="utf-8")
    if "PocketNT" in text:
        text = text.replace("PocketNT", "PadDesk")
        if sys.argv[2].endswith(".dev"):
            text = text.replace(">PadDesk</string>", ">PadDesk Dev</string>")
        path.write_text(text, encoding="utf-8")
PYRES
elif [ "$ID" != "com.pocketnt.app" ]; then
  # A build beside the usual one says so in its name.
  cp -r "$ROOT/app/res" "$OUT/resrc"
  sed -E "s/(<string name=\"app_name\"[^>]*>)[^<]*/\1PocketNT dev/" "$RES/values/strings.xml" > "$OUT/resrc/values/strings.xml"  # -i differs on a Mac
  RES="$OUT/resrc"
fi
"$BT/aapt2" compile --dir "$RES" -o "$OUT/res/compiled.zip"
"$BT/aapt2" link -o "$OUT/base.apk" -I "$ANDROID_JAR" \
  --manifest "$OUT/AndroidManifest.xml" --rename-manifest-package "$ID" --java "$OUT/gen" \
  "${version_args[@]}" \
  $([[ -n "${POCKETNT_RELEASE:-}" ]] || echo --debug-mode) \
  "$OUT/res/compiled.zip"

"$JAVAC" --release 17 -nowarn -classpath "$ANDROID_JAR" -d "$OUT/classes" \
  $(find "$ROOT/app/src" "$OUT/gen" -name '*.java')
"$BT/d8" --release --min-api 26 --lib "$ANDROID_JAR" --output "$OUT/dex" \
  $(find "$OUT/classes" -name '*.class')
[[ ! -f "$PLATFORM/data/api-versions.xml" ]] ||
  "$ROOT/scripts/check_api.py" "$BT/dexdump" "$PLATFORM/data/api-versions.xml" "$OUT/dex/classes.dex"

cp "$KERNEL" "$OUT/apk/lib/arm64-v8a/libpocketnt.so"
cp "$ROOT/build/android/libpntframe.so" "$OUT/apk/lib/arm64-v8a/libpntframe.so"
cp "$ROOT/build/android/pntgpu" "$OUT/apk/lib/arm64-v8a/libpntgpu.so"
cp "$ROOT/build/android/pntvk" "$OUT/apk/lib/arm64-v8a/libpntvk.so"
cp "$ROOT/build/android/libpntbuf.so" "$OUT/apk/lib/arm64-v8a/libpntbuf.so"
cp "$ROOT/build/android/pntvideo" "$OUT/apk/lib/arm64-v8a/libpntvideo.so"
cp "$ROOT/build/android/pntsound" "$OUT/apk/lib/arm64-v8a/libpntsound.so"
cp "$ROOT/build/android/pntsetup" "$OUT/apk/lib/arm64-v8a/libpntsetup.so"
for f in pntshell.exe pnt{d3d,audio,sxs,ui,gl,vk,video}{,64,32}.dll; do
  [[ -s "$ROOT/build/guest/$f" ]] || { echo "Missing guest binary: $f" >&2; exit 1; }
  cp "$ROOT/build/guest/$f" "$OUT/apk/assets/"
done
if ls "$OUT"/apk/assets/*.dll >/dev/null 2>&1; then python3 -B "$ROOT/scripts/check_files.py" "$OUT"/apk/assets/*.{dll,exe}; fi
cp "$ROOT/driver/vulkan/pntvk.json" "$OUT/apk/assets/"
python3 -B - "$ROOT" "$OUT/apk" <<'PYNOTICES'
from pathlib import Path
import shutil, sys
sys.path.insert(0, str(Path(sys.argv[1]) / "scripts"))
from prepare_paddesk import notice_files
for name, source in notice_files().items():
    dest = Path(sys.argv[2]) / name
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, dest)
PYNOTICES
# Without what only a debugger needs; the files in build/android keep it.
NDK="$ANDROID_NDK_HOME"
STRIP="$(ls "$NDK"/toolchains/llvm/prebuilt/*/bin/llvm-strip 2>/dev/null | head -1 || true)"
if [[ -n "$STRIP" ]]; then
  strip_flag=--strip-debug
  # Only the packaged copies lose local symbols. Keep the originals for llvm-symbolizer.
  if [[ -n "${POCKETNT_RELEASE:-}" ]]; then strip_flag=--strip-unneeded; fi
  "$STRIP" "$strip_flag" "$OUT"/apk/lib/arm64-v8a/*.so
fi
cp "$OUT/base.apk" "$OUT/unsigned.apk"
(cd "$OUT/dex" && zip -q -X "$OUT/unsigned.apk" classes.dex)
(cd "$OUT/apk" && zip -q -X -r "$OUT/unsigned.apk" lib assets)

"$BT/zipalign" -f -p 4 "$OUT/unsigned.apk" "$OUT/aligned.apk"
sign_args=()
if [[ "$ID" == "$RELEASE_ID" ]]; then
  sign_args=(--lineage "$PADDESK_LINEAGE" --rotation-min-sdk-version 28
    --v1-signing-enabled false --v2-signing-enabled false --v3-signing-enabled true --v4-signing-enabled false)
fi
KS="${POCKETNT_KEYSTORE:-$HOME/.android/debug.keystore}"
export POCKETNT_KS_PASS="${POCKETNT_KS_PASS:-android}"
"$BT/apksigner" sign "${sign_args[@]}" --ks "$KS" --ks-pass env:POCKETNT_KS_PASS \
  --out "$OUT/PocketNT.apk" "$OUT/aligned.apk"
echo "[apk] $OUT/PocketNT.apk"
