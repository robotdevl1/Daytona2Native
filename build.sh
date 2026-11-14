#!/usr/bin/env bash
# Builds Sega Rally 2 Native on Linux: extracts the ROM, recompiles it and
# builds with CMake (GCC or clang). The Linux counterpart of build.bat.
# Usage: ./build.sh [path to srally2.zip]   (or set SR2_ROM_ZIP, or put it next
# to this file; only needed the first time)
#
# Needs: Python 3.10+, CMake 3.27+, Ninja (or make), a C++20 compiler, and the
# development headers SDL builds its window and sound with (X11, Wayland,
# xkbcommon, PipeWire / PulseAudio / ALSA; see docs/LINUX.md). SDL3 and miniz
# are downloaded at configure time. The game then needs only glibc and a
# Vulkan 1.3 driver: tools/build_portable_linux.sh builds it in a container
# against an older glibc, to copy to other machines.
set -euo pipefail
cd "$(dirname "$0")"

ZIP="${1:-${SR2_ROM_ZIP:-srally2.zip}}"
BUILD_DIR="${SR2_BUILD_DIR:-build/linux}"

fail() {
    echo
    echo "Build failed: $*"
    exit 1
}

PY=""
for p in python3 python; do
    if command -v "$p" >/dev/null && "$p" -c 'import sys; sys.exit(sys.version_info < (3, 10))' 2>/dev/null; then
        PY="$p"
        break
    fi
done
[ -n "$PY" ] || fail "Python 3.10 or later not found."
command -v cmake >/dev/null || fail "CMake not found (3.27 or newer)."
cmake -P tools/cmake_version.cmake >/dev/null 2>&1 || fail "CMake is too old: this needs 3.27 or newer."
GENERATOR=()
command -v ninja >/dev/null && GENERATOR=(-G Ninja)

# drive_program.bin too: data/ from an older extraction can lack it, and the
# game then stops at FAILED FEEDBACK LEVER INITIALIZE
if [ ! -f data/crom.bin ] || [ ! -f data/drive_program.bin ]; then
    [ -f "$ZIP" ] || fail "ROM not found (\"$ZIP\"): pass the path to srally2.zip as an argument
(./build.sh ~/roms/srally2.zip), in the SR2_ROM_ZIP environment variable, or put it
next to build.sh. Only needed the first time: it is extracted into data/."
    echo "[1/4] Extracting the ROM"
    "$PY" tools/romtool.py "$ZIP" data || fail "see the message above."
fi
echo "[2/4] Recompiling the PowerPC code"
"$PY" tools/recomp.py data/crom.bin build/gen || fail "see the message above."
echo "[3/4] Configuring"
cmake -S . -B "$BUILD_DIR" "${GENERATOR[@]}" -DCMAKE_BUILD_TYPE=Release || fail "see the message above."
echo "[4/4] Building"
cmake --build "$BUILD_DIR" --target SegaRally2 --parallel || fail "see the message above."
cp -f "$BUILD_DIR/SegaRally2" SegaRally2
# The tests after the game: one that does not build or pass is reported but
# does not take SegaRally2 away
TESTS_OK=1
cmake --build "$BUILD_DIR" --parallel && ctest --test-dir "$BUILD_DIR" --output-on-failure || TESTS_OK=
echo
echo "Done: ./SegaRally2 (run it from this folder)"
[ -n "$TESTS_OK" ] || echo "Warning: the tests did not build or did not pass (see above). The game is built and can be played."
