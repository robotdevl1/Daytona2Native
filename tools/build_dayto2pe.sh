#!/usr/bin/env bash
# Builds Daytona USA 2 Power Edition (docs/DAYTONA2.md) on Linux: extracts
# the ROM, translates its code and builds the program into dayto2pe/ (its
# data, save and out). SDL3 and miniz come from third_party/downloads/ when
# there, else they are downloaded at configure time.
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
cmake -S . -B "$BUILD" "${GENERATOR[@]}" -DCMAKE_BUILD_TYPE=Release -DGEN_DIR="$GEN"
echo "[4/4] Building"
cmake --build "$BUILD" --target SegaRally2 --parallel
cp -f "$BUILD/SegaRally2" "$RUN/Daytona2"
echo
echo "Done: cd dayto2pe && ./Daytona2   (see docs/DAYTONA2.md for the options that help on a small GPU)"
