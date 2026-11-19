#!/usr/bin/env bash
# Builds Daytona USA 2 Native on Linux: extracts the ROM into data/,
# translates its PowerPC code (build/gen), builds the program with CMake
# (build/) and puts it in this folder as ./Daytona2, next to the data/,
# save/ and out/ it uses.
# Usage: ./build.sh [path to dayto2pe.zip]   (the zip only the first time;
# roms/dayto2pe.zip when not given)
#
# Needs: Python 3.10+, CMake 3.27+, Ninja (or make), a C++20 compiler, and the
# development headers SDL builds its window and sound with (docs/LINUX.md).
# SDL3 and miniz are downloaded at configure time (or taken from
# third_party/downloads/ when there).
set -euo pipefail
cd "$(dirname "$0")"

ZIP="${1:-roms/dayto2pe.zip}"
BUILD_DIR="${D2_BUILD_DIR:-build}"
GEN_DIR="build/gen"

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

if [ ! -f data/crom.bin ]; then
    [ -f "$ZIP" ] || fail "ROM not found (\"$ZIP\"): pass the path to dayto2pe.zip as an argument
(./build.sh ~/roms/dayto2pe.zip) or put it in roms/. Only needed the first time:
it is extracted into data/."
    echo "[1/4] Extracting the ROM"
    "$PY" tools/romtool.py "$ZIP" data || fail "see the message above."
fi
grep -qx dayto2pe data/game.txt 2>/dev/null || fail "data/ is not Daytona USA 2 Power Edition (data/game.txt): delete data/ and run ./build.sh path/to/dayto2pe.zip"

echo "[2/4] Recompiling the PowerPC code"
"$PY" tools/recomp.py data/crom.bin "$GEN_DIR" || fail "see the message above."
echo "[3/4] Configuring"
cmake -S . -B "$BUILD_DIR" "${GENERATOR[@]}" -DCMAKE_BUILD_TYPE=Release -DGEN_DIR="$PWD/$GEN_DIR" || fail "see the message above."
echo "[4/4] Building"
cmake --build "$BUILD_DIR" --target Daytona2 --parallel || fail "see the message above."
cp -f "$BUILD_DIR/Daytona2" Daytona2
# The tests after the game: one that does not build or pass is reported but
# does not take Daytona2 away
TESTS_OK=1
{ cmake --build "$BUILD_DIR" --parallel && ctest --test-dir "$BUILD_DIR" --output-on-failure; } || TESTS_OK=
echo
echo "Done: ./Daytona2   (docs/DAYTONA2.md: the keys, the menu, and the options that help on a small GPU)"
[ -n "$TESTS_OK" ] || echo "Warning: the tests did not build or did not pass (see above). The game is built and can be played."
