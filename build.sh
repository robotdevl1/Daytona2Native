#!/usr/bin/env bash
# Builds Daytona USA 2 Native on Linux: one program per ROM set, both in this
# folder next to the data/, save/ and out/ they use:
#   Daytona2PE    Daytona USA 2 Power Edition (dayto2pe.zip)
#   Daytona2BOTE  Daytona USA 2 Battle on the Edge, the original (daytona2.zip)
# For each: extracts the ROM into data/<set>/, translates its PowerPC code
# (build/gen_<set>), and builds the program with CMake (build/<set>).
#
# Usage: ./build.sh [pe] [bote] [all] [path/to/a.zip ...]
#   ./build.sh                    every game whose ROM is here: data/<set>/, or
#                                 roms/<set>.zip the first time
#   ./build.sh pe | bote | all    only those (re)built
#   ./build.sh ~/roms/daytona2.zip   a zip is recognised by its chips; it is
#                                 extracted (the first time) and its game built
# The zips are only needed the first time: after that, data/<set>/ is used.
# D2_BUILD_DIR: the folder the build folders go in (build): build/<set> and
# build/gen_<set>. D2_INSTALL=0: the programs stay in the build folders, not
# copied here (tools/build_bazzite.sh builds in a container that way).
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

ALL_SETS=(dayto2pe daytona2)
program() { [ "$1" = dayto2pe ] && echo Daytona2PE || echo Daytona2BOTE; }
title() { [ "$1" = dayto2pe ] && echo "Power Edition" || echo "Battle on the Edge"; }

# ---- From the earlier layouts: one game in this folder's data/ and save/,
# the original in daytona2/. Moved, once, where each set's things go now
if [ -f data/crom.bin ]; then
    old=$(cat data/game.txt 2>/dev/null || echo dayto2pe)
    [ -e "data/$old" ] && fail "data/ has both a ROM and data/$old/: keep one"
    echo "Moving the extracted $old ROM from data/ to data/$old/"
    mkdir -p "data/$old"
    find data -maxdepth 1 -type f -exec mv {} "data/$old/" \;
fi
if [ -f save/eeprom.bin ] && [ ! -e save/eeprom_dayto2pe.bin ]; then
    echo "Moving save/eeprom.bin (Power Edition's) to save/eeprom_dayto2pe.bin"
    mv save/eeprom.bin save/eeprom_dayto2pe.bin
fi
[ -f out/missing.txt ] && cat out/missing.txt >> out/missing_dayto2pe.txt && rm out/missing.txt
if [ -d daytona2 ] && [ ! -L daytona2 ]; then
    mkdir -p save out
    if [ -f daytona2/data/crom.bin ] && [ ! -e data/daytona2 ]; then
        echo "Moving daytona2/data/ to data/daytona2/"
        mkdir -p data
        mv daytona2/data data/daytona2
    fi
    [ -f daytona2/save/eeprom.bin ] && [ ! -e save/eeprom_daytona2.bin ] && mv daytona2/save/eeprom.bin save/eeprom_daytona2.bin
    [ -f daytona2/out/missing.txt ] && cat daytona2/out/missing.txt >> out/missing_daytona2.txt && rm daytona2/out/missing.txt
    rm -f daytona2/Daytona2 daytona2/res daytona2/third_party daytona2/textures
    echo "Note: daytona2/ is no longer used (Battle on the Edge now runs from this folder"
    echo "as ./Daytona2BOTE); what is left in it (logs, save/wheel.ini) can be deleted."
fi
rm -f Daytona2   # the earlier program's name

# ---- Which games
SETS=()
add() { [[ " ${SETS[*]-} " == *" $1 "* ]] || SETS+=("$1"); }
for arg in "$@"; do
    case "$arg" in
    pe | dayto2pe) add dayto2pe ;;
    bote | daytona2 | original | --original) add daytona2 ;;
    all) add dayto2pe; add daytona2 ;;
    *.zip | *.ZIP)
        [ -f "$arg" ] || fail "\"$arg\" not found."
        set=$("$PY" tools/romtool.py --which "$arg") || fail "see the message above."
        if [ ! -f "data/$set/crom.bin" ]; then
            echo "Extracting the ROM ($set) into data/$set/"
            "$PY" tools/romtool.py "$arg" "data/$set" || fail "see the message above."
        fi
        add "$set" ;;
    *) fail "\"$arg\": give pe, bote, all or the path to a ROM zip (./build.sh --help is the top of this script)." ;;
    esac
done
if [ ${#SETS[@]} -eq 0 ]; then   # nothing named: every game whose ROM is here
    for set in "${ALL_SETS[@]}"; do
        [ -f "data/$set/crom.bin" ] || [ -f "roms/$set.zip" ] && add "$set"
    done
    [ ${#SETS[@]} -gt 0 ] || fail "no ROM found. Pass the path to dayto2pe.zip (Power Edition) and/or
daytona2.zip (Battle on the Edge) as arguments (./build.sh ~/roms/dayto2pe.zip), or put
them in roms/. Only needed the first time: they are extracted into data/<set>/."
fi

# ---- Each game
BUILD_ROOT="${D2_BUILD_DIR:-build}"
TESTS_OK=1
TESTED=
BUILT=()
build_set() {
    local set=$1
    prog=$(program "$set")
    echo
    echo "==== $prog: Daytona USA 2 $(title "$set") ($set)"
    if [ ! -f "data/$set/crom.bin" ]; then
        [ -f "roms/$set.zip" ] || fail "the $set ROM is not in data/$set/: pass the path to $set.zip as an argument
(./build.sh ~/roms/$set.zip) or put it in roms/."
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
    cmake -S . -B "$BUILD_DIR" "${GENERATOR[@]}" -DCMAKE_BUILD_TYPE=Release -DD2_SET="$set" -DGEN_DIR="$GEN_DIR" || fail "see the message above."
    echo "[4/4] Building"
    cmake --build "$BUILD_DIR" --target Daytona2 --parallel || fail "see the message above."
    if [ "${D2_INSTALL:-1}" = 0 ]; then
        BUILT+=("$BUILD_DIR/$prog")
    else
        cp -f "$BUILD_DIR/$prog" "$prog"
        BUILT+=("./$prog")
    fi
    # The tests (they do not depend on the game: once) after the game: one
    # that does not build or pass is reported but does not take the game away
    if [ -z "$TESTED" ]; then
        TESTED=1
        { cmake --build "$BUILD_DIR" --parallel && ctest --test-dir "$BUILD_DIR" --output-on-failure; } || TESTS_OK=
    fi
}
for set in "${SETS[@]}"; do build_set "$set"; done

# Battle on the Edge's dome inside Power Edition (docs/DOME_PLAN.md): its
# course-object code moved into PE's program, made from both ROMs by
# tools/transplant.py (it reads both translations' function lists), and
# Power Edition translated again when that changed. Without BOTE's ROM,
# Power Edition is built as before (no dome)
if [[ " ${SETS[*]} " == *" dayto2pe "* ]] && [ -f data/daytona2/crom.bin ]; then
    echo
    echo "==== The dome: Battle on the Edge's course objects for Power Edition"
    if [ ! -d "$BUILD_ROOT/gen_daytona2" ]; then
        "$PY" tools/recomp.py data/daytona2/crom.bin "$PWD/$BUILD_ROOT/gen_daytona2" || fail "see the message above."
    fi
    before=$(cksum data/dayto2pe/dome_transplant.bin 2>/dev/null || true)
    TRANSPLANT_BUILD="$BUILD_ROOT" "$PY" tools/transplant.py build || fail "see the message above."
    if [ "$before" != "$(cksum data/dayto2pe/dome_transplant.bin)" ]; then
        echo "(changed: Power Edition again)"
        keep=()
        for b in "${BUILT[@]}"; do [[ $b == *Daytona2PE ]] || keep+=("$b"); done
        BUILT=("${keep[@]+"${keep[@]}"}")
        TESTED=1
        build_set dayto2pe
    fi
fi
echo
for prog in "${BUILT[@]}"; do echo "Done: $prog"; done
echo "(docs/DAYTONA2.md: the keys, the menu, and the options that help on a small GPU.
With both built, the main menu's GAME choice switches between them.)"
[ -n "$TESTS_OK" ] || echo "Warning: the tests did not build or did not pass (see above). The game is built and can be played."
