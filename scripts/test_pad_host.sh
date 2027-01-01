#!/usr/bin/env bash
# Offline checks for Android, the GPU and the PadDesk release process.
# No Android runtime or Windows files are required.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/pad-host
mkdir -p "$out"
tests=(DisplayProfile ImeHistory ImeText TrayClick IncomingFile FrameRows FramePatch GpuProbeLog SessionCallbacks ExternalFrame UserFiles SetupFiles MenuInstall ProgramTools)
sources=()
for test in "${tests[@]}"; do
    sources+=("app/src/com/pocketnt/app/$test.java" "tests/android/${test}Test.java")
done
javac --release 17 -Xlint:all -Werror -d "$out" "${sources[@]}"
for test in "${tests[@]}"; do
    java -ea -cp "$out" "com.pocketnt.app.${test}Test"
    echo "ok  ${test}Test"
done
for test in taskbar_layout tray_layout sm9_links gpu_transfers gpu_cache gpu_limits gpu_direct vk_mapping translation_cache sound_buffer media_paths video_layout video_packets video_sps; do
    "${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Werror -pedantic "tests/android/$test.cpp" -o "$out/$test"
    "$out/$test"
    echo "ok  $test"
done
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Werror -pedantic tests/android/gpu_bc1.cpp driver/gpu/bptc.cpp -o "$out/gpu_bc1"
"$out/gpu_bc1"
echo "ok  gpu_bc1"
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Werror -pedantic \
    tests/android/gpu_bc1_astc.cpp driver/gpu/{astc,bptc}.cpp -o "$out/gpu_bc1_astc"
"$out/gpu_bc1_astc"
echo "ok  gpu_bc1_astc"
"${CXX:-c++}" -std=c++20 -O0 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers \
    tests/android/glsl.cpp driver/glicd/{glsl,preprocess}.cpp -o "$out/glsl"
"$out/glsl"
echo "ok  glsl"
"${CXX:-c++}" -std=c++20 -O0 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers \
    tests/android/gpu_cull.cpp driver/gpu/dxbc.cpp -o "$out/gpu_cull"
"$out/gpu_cull"
echo "ok  gpu_cull"
python3 -B tests/android/test_paddesk_release.py
python3 -B tests/android/test_measure_surface.py
if command -v node >/dev/null; then
    node tests/android/omta_snippet_test.js
    echo "ok  omta_snippet_test"
else
    echo "skip  omta_snippet_test (requires Node.js)" >&2
fi
