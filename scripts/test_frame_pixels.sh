#!/usr/bin/env bash
# Compare native pixel uploads and partial desktop updates on a real ARM64 device.
# Build libpntframe.so with scripts/build_kernel.sh first. Use one USB device or
# set ANDROID_SERIAL explicitly. No APK installation or app data is needed.
set -euo pipefail
cd "$(dirname "$0")/.."
lib=build/android/libpntframe.so
[[ -s $lib ]] || { echo "Missing $lib. Run scripts/build_kernel.sh first." >&2; exit 1; }

sdk=${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Android/Sdk}}
android_jar=${ANDROID_JAR:-"$sdk/platforms/android-37.0/android.jar"}
if [[ ! -f $android_jar ]]; then
    android_jar=$(ls -d "$sdk"/platforms/android-*/android.jar | sort -V | tail -1)
fi
bt=$(ls -d "$sdk"/build-tools/* | sort -V | tail -1)
d8="$bt/d8"
if [[ ! -f $d8 && -f $d8.bat ]]; then
    d8="$bt/d8.bat"
    # MSYS paths sent to adb must stay Android paths.
    export MSYS2_ARG_CONV_EXCL=/data/
fi
[[ -f $android_jar && -f $d8 ]] || { echo "Check ANDROID_HOME and ANDROID_JAR." >&2; exit 1; }
jdk=${JAVA_HOME:+$JAVA_HOME/bin/}

# Pin every command, including cleanup, to the same device.
serial=${ANDROID_SERIAL:-$(adb -d get-serialno)}
serial=${serial%$'\r'}
case $serial in
    ''|unknown|emulator-*) echo "Select a connected physical device." >&2; exit 1 ;;
esac
device=(adb -s "$serial")
for prop in ro.kernel.qemu ro.boot.qemu; do
    value=$("${device[@]}" shell getprop "$prop")
    case ${value%$'\r'} in
        ''|0) ;;
        *) echo "Refusing emulator $serial." >&2; exit 1 ;;
    esac
done

tmp=$(mktemp -d "${TMPDIR:-/tmp}/pnt_frame_test_XXXXXXXXXX")
target=/data/local/tmp/${tmp##*/}
created=false
cleanup() {
    local rc=$?
    if [[ $created == true ]]; then
        "${device[@]}" shell "rm -f '$target/classes.dex' '$target/libpntframe.so' && rmdir '$target'" || rc=1
    fi
    rm -rf -- "$tmp" || rc=1
    exit "$rc"
}
trap cleanup EXIT

mkdir "$tmp/classes" "$tmp/dex"
"${jdk}javac" --release 17 -classpath "$android_jar" -d "$tmp/classes" \
    app/src/com/pocketnt/app/{FramePixels,FrameRows,FramePatch,DesktopFrame}.java tests/android/{FramePixelsTest,FrameHwTest}.java
"${jdk}jar" cf "$tmp/test.jar" -C "$tmp/classes" .
"$d8" --release --lib "$android_jar" --min-api 29 --output "$tmp/dex" "$tmp/test.jar"

echo "Running FramePixelsTest on $serial"
"${device[@]}" shell "mkdir -m 700 '$target'"
created=true
"${device[@]}" push "$tmp/dex/classes.dex" "$lib" "$target/"
"${device[@]}" shell "chmod 444 '$target/classes.dex' && chmod 555 '$target/libpntframe.so' &&
    LD_LIBRARY_PATH='$target' CLASSPATH='$target/classes.dex' \
    app_process -Djava.library.path='$target' /system/bin com.pocketnt.app.FramePixelsTest &&
    LD_LIBRARY_PATH='$target' CLASSPATH='$target/classes.dex' \
    app_process -Djava.library.path='$target' /system/bin com.pocketnt.app.FrameHwTest"
