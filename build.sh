#!/usr/bin/env bash
# Builds Daytona USA 2 Native on Linux: Daytona2PE, Daytona USA 2 Power
# Edition (dayto2pe.zip), in this folder next to the data/, save/ and out/ it
# uses. Extracts the ROM into data/dayto2pe/, translates its PowerPC code
# (build/gen_dayto2pe), and builds the program with CMake (build/dayto2pe).
# With Battle on the Edge's ROM too (daytona2.zip, extracted into
# data/daytona2/), Power Edition gets its dome as BEGINNER's other scenery
# (docs/DOME_PLAN.md): its code is translated (build/gen_daytona2) for
# tools/transplant.py, and its ROM read by the program. Battle on the Edge's
# own program is no longer built.
#
# Usage: ./build.sh [pe] [path/to/a.zip ...]
#   ./build.sh                    from data/<set>/, or roms/<set>.zip the first time
#   ./build.sh ~/roms/dayto2pe.zip ~/roms/daytona2.zip
#                                 a zip is recognised by its chips and extracted
#                                 (the first time)
# The zips are only needed the first time: after that, data/<set>/ is used.
# D2_BUILD_DIR: the folder the build folders go in (build). D2_INSTALL=0: the
# program stays in the build folder, not copied here (tools/build_ubuntu24.sh
# builds in a container that way).
#
# Needs: Python 3.10+, CMake 3.27+, Ninja (or make), a C++20 compiler, and the
# development headers SDL builds its window and sound with (docs/LINUX.md).
# SDL3 and miniz are downloaded at configure time (or taken from
# third_party/downloads/ when there).
set -euo pipefail
cd "$(dirname "$0")"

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

# ---- The zips given: extracted where they go
for arg in "$@"; do
    case "$arg" in
    pe | dayto2pe | all) ;;
    *.zip | *.ZIP)
        [ -f "$arg" ] || fail "\"$arg\" not found."
        set=$("$PY" tools/romtool.py --which "$arg") || fail "see the message above."
        if [ ! -f "data/$set/crom.bin" ]; then
            echo "Extracting the ROM ($set) into data/$set/"
            "$PY" tools/romtool.py "$arg" "data/$set" || fail "see the message above."
        fi ;;
    *) fail "\"$arg\": give pe or the path to a ROM zip (./build.sh --help is the top of this script)." ;;
    esac
done
if [ ! -f data/daytona2/crom.bin ] && [ -f roms/daytona2.zip ]; then
    echo "Extracting Battle on the Edge's ROM (daytona2, for the dome) into data/daytona2/"
    "$PY" tools/romtool.py roms/daytona2.zip data/daytona2 || fail "see the message above."
fi

# ---- The game
BUILD_ROOT="${D2_BUILD_DIR:-build}"
TESTS_OK=1
TESTED=
BUILT=
build_pe() {
    local set=dayto2pe prog=Daytona2PE
    echo
    echo "==== $prog: Daytona USA 2 Power Edition ($set)"
    if [ ! -f "data/$set/crom.bin" ]; then
        [ -f "roms/$set.zip" ] || fail "the $set ROM is not in data/$set/: pass the path to $set.zip as an argument
(./build.sh ~/roms/$set.zip) or put it in roms/. Only needed the first time."
        echo "[1/4] Extracting the ROM"
        "$PY" tools/romtool.py "roms/$set.zip" "data/$set" || fail "see the message above."
    fi
    grep -qx "$set" "data/$set/game.txt" 2>/dev/null || fail "data/$set/ is not the $set set (its game.txt): delete it and run ./build.sh again with $set.zip"
    BUILD_DIR="$BUILD_ROOT/$set"
    GEN_DIR="$PWD/$BUILD_ROOT/gen_$set"
    echo "[2/4] Recompiling the PowerPC code"
    # (the translation adds what an earlier run logged in out/missing_<set>.txt)
    "$PY" tools/recomp.py "data/$set/crom.bin" "$GEN_DIR" || fail "see the message above."
    echo "[3/4] Configuring"
    cmake -S . -B "$BUILD_DIR" "${GENERATOR[@]}" -DCMAKE_BUILD_TYPE=Release -DGEN_DIR="$GEN_DIR" || fail "see the message above."
    echo "[4/4] Building"
    cmake --build "$BUILD_DIR" --target Daytona2 --parallel || fail "see the message above."
    if [ "${D2_INSTALL:-1}" = 0 ]; then
        BUILT="$BUILD_DIR/$prog"
    else
        cp -f "$BUILD_DIR/$prog" "$prog"
        BUILT="./$prog"
    fi
    # The tests, once: one that does not build or pass is reported but does
    # not take the game away
    if [ -z "$TESTED" ]; then
        TESTED=1
        { cmake --build "$BUILD_DIR" --parallel && ctest --test-dir "$BUILD_DIR" --output-on-failure; } || TESTS_OK=
    fi
}
build_pe

# Battle on the Edge's dome inside Power Edition (docs/DOME_PLAN.md): its
# course-object code moved into PE's program, made from both ROMs by
# tools/transplant.py (it reads both translations' function lists), and
# Power Edition translated again when that changed. Without BOTE's ROM,
# Power Edition is built as before (no dome)
if [ -f data/daytona2/crom.bin ]; then
    echo
    echo "==== The dome: Battle on the Edge's course objects for Power Edition"
    grep -qx daytona2 data/daytona2/game.txt 2>/dev/null || fail "data/daytona2/ is not the daytona2 set (its game.txt): delete it and run ./build.sh again with daytona2.zip"
    if [ ! -d "$BUILD_ROOT/gen_daytona2" ]; then
        "$PY" tools/recomp.py data/daytona2/crom.bin "$PWD/$BUILD_ROOT/gen_daytona2" || fail "see the message above."
    fi
    before=$(cksum data/dayto2pe/dome_transplant.bin 2>/dev/null || true)
    TRANSPLANT_BUILD="$BUILD_ROOT" "$PY" tools/transplant.py build || fail "see the message above."
    if [ "$before" != "$(cksum data/dayto2pe/dome_transplant.bin)" ]; then
        echo "(changed: Power Edition again)"
        build_pe
    fi
fi

# The menu's backdrop photo (Unsplash, free to use: tools/get_background.py),
# unless there is one already
"$PY" tools/get_background.py || true

# The menu's logo, drawn from the attract's title screen (src/runtime/menu_logo.h),
# once: data/dayto2pe/logo.png (delete it to have it made again; made again
# too when LOGO_VERSION changes: 2, the lettering's white outline). Made from
# the ROM, so it stays on this machine like the rest of data/
LOGO_VERSION=2
if [ ! -f data/dayto2pe/logo.png ] || [ "$(cat data/dayto2pe/logo.version 2>/dev/null)" != "$LOGO_VERSION" ]; then
    echo
    echo "==== The menu's logo (the game run without a window to its title screen, about half a minute)"
    mkdir -p out
    if "$BUILT" --make-logo data/dayto2pe/logo.png > out/make_logo.log 2>&1; then
        grep '^\[logo\]' out/make_logo.log
        echo "$LOGO_VERSION" > data/dayto2pe/logo.version
    else
        echo "(The logo could not be made, see out/make_logo.log: the menu shows the title in letters.)"
    fi
fi
echo
echo "Done: $BUILT"
echo "(docs/DAYTONA2.md: the keys, the menu, and the options that help on a small GPU.)"
[ -f data/daytona2/crom.bin ] || echo "(No Battle on the Edge ROM: no dome. ./build.sh ~/roms/daytona2.zip adds it.)"
[ -n "$TESTS_OK" ] || echo "Warning: the tests did not build or did not pass (see above). The game is built and can be played."
