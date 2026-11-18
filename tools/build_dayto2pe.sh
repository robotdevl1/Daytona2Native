#!/usr/bin/env bash
# Builds the Daytona USA 2 Power Edition experiment (docs/DAYTONA2.md) on
# Linux: the same recompiler and runtime as Sega Rally 2, in a folder of its
# own (dayto2pe/: its data, save and out, so nothing mixes with Sega Rally 2's).
# Usage: tools/build_dayto2pe.sh [path to dayto2pe.zip]   (the zip only the first time)
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"
ZIP="${1:-roms/dayto2pe.zip}"
RUN="$ROOT/dayto2pe"
BUILD="$ROOT/build/dayto2pe"
GEN="$ROOT/build/gen_dayto2pe"

mkdir -p "$RUN"
if [ ! -f "$RUN/data/crom.bin" ]; then
    [ -f "$ZIP" ] || { echo "ROM not found: $ZIP"; exit 1; }
    echo "[1/4] Extracting the ROM"
    python3 tools/romtool.py "$ZIP" "$RUN/data"
fi
grep -qx dayto2pe "$RUN/data/game.txt" || { echo "$RUN/data is not Daytona USA 2 Power Edition"; exit 1; }
# What the game reads from the project's folder
ln -sfn ../res "$RUN/res"
ln -sfn ../third_party "$RUN/third_party"

echo "[2/4] Recompiling the PowerPC code"
(cd "$RUN" && python3 ../tools/recomp.py data/crom.bin "$GEN")
echo "[3/4] Configuring"
GENERATOR=()
command -v ninja >/dev/null && GENERATOR=(-G Ninja)
DEPS=()
# The SDL3 and miniz already downloaded for Sega Rally 2's build, if any
[ -d build/linux/_deps/sdl3-src ] && DEPS+=(-DFETCHCONTENT_SOURCE_DIR_SDL3="$ROOT/build/linux/_deps/sdl3-src")
[ -d build/linux/_deps/miniz-src ] && DEPS+=(-DFETCHCONTENT_SOURCE_DIR_MINIZ="$ROOT/build/linux/_deps/miniz-src")
cmake -S . -B "$BUILD" "${GENERATOR[@]}" -DCMAKE_BUILD_TYPE=Release -DGEN_DIR="$GEN" "${DEPS[@]}"
echo "[4/4] Building"
cmake --build "$BUILD" --target SegaRally2 --parallel
cp -f "$BUILD/SegaRally2" "$RUN/Daytona2"
echo
echo "Done: cd dayto2pe && ./Daytona2   (see docs/DAYTONA2.md for the options that help on a small GPU)"
