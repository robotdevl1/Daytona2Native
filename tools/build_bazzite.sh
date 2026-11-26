#!/usr/bin/env bash
# A build for Bazzite (or any other Linux with glibc 2.39 or newer), kept
# apart from ./build.sh: run it only for a release to copy over.
#
# Why a container: a program asks for the glibc version it was built
# against, and a rolling distribution's (Arch: 2.43 and up) is newer than
# Bazzite's (Fedora's), which then refuses to start it ("GLIBC_2.43 not
# found"). So build.sh runs inside an Ubuntu 24.04 container (Docker or
# Podman), whose glibc is 2.39; the C++ runtime and SDL are inside the
# program, and Vulkan, the window and the sound are found on the machine at
# run time. Then it is packaged with the files the game reads next to it:
#   dist/Daytona2Native-bazzite/         the folder to copy
#   dist/Daytona2Native-bazzite.tar.gz   the same, in one file
#
# Usage: tools/build_bazzite.sh [path/to/a.zip ...]
#   as ./build.sh: Daytona2PE, with the dome when data/daytona2/ (Battle on
#   the Edge's ROM) is there (a zip given is extracted here first: the
#   container sees only this folder)
# CONTAINER_ENGINE=docker or podman to pick one (podman first when both).
#
# The package holds the ROMs' data and the program recompiled from them: it
# is for your own use, not for sharing.
set -euo pipefail
cd "$(dirname "$0")/.."

ENGINE="${CONTAINER_ENGINE:-}"
if [ -z "$ENGINE" ]; then
    for e in podman docker; do
        if command -v "$e" >/dev/null; then ENGINE="$e"; break; fi
    done
fi
[ -n "$ENGINE" ] || { echo "Docker or Podman is needed (or run ./build.sh for this machine only)."; exit 1; }

# Zips extracted on this side (build.sh finds them in data/); the rest of
# the arguments go to build.sh
ARGS=()
for arg in "$@"; do
    case "$arg" in
    *.zip | *.ZIP)
        [ -f "$arg" ] || { echo "\"$arg\" not found."; exit 1; }
        set=$(python3 tools/romtool.py --which "$arg")
        [ -f "data/$set/crom.bin" ] || python3 tools/romtool.py "$arg" "data/$set" ;;
    *) ARGS+=("$arg") ;;
    esac
done

IMAGE=daytona2native-build:ubuntu24.04
echo "[container] preparing the build image ($ENGINE, $IMAGE)"
"$ENGINE" build -t "$IMAGE" - <<'EOF'
FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    g++ cmake ninja-build python3 ca-certificates git pkg-config \
    libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxtst-dev \
    libwayland-dev wayland-protocols libxkbcommon-dev libdecor-0-dev libegl-dev \
    libpipewire-0.3-dev libpulse-dev libasound2-dev libudev-dev libdbus-1-dev libusb-1.0-0-dev \
    && rm -rf /var/lib/apt/lists/*
EOF

# Build folders of its own (build/bazzite/<set>, build/bazzite/gen_<set>):
# build/ is this machine's (another compiler, other paths); the program stays
# there (D2_INSTALL=0), so ./Daytona2PE is not replaced
echo "[container] building"
"$ENGINE" run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp -e D2_BUILD_DIR=build/bazzite -e D2_INSTALL=0 \
    -v "$PWD:/src:z" -w /src "$IMAGE" ./build.sh "${ARGS[@]+"${ARGS[@]}"}"

OUT=dist/Daytona2Native-bazzite
echo "[package] $OUT"
rm -rf "$OUT"
mkdir -p "$OUT/third_party" "$OUT/data"
PROG=Daytona2PE
[ -f "build/bazzite/dayto2pe/$PROG" ] || { echo "Nothing was built."; exit 1; }
cp "build/bazzite/dayto2pe/$PROG" "$OUT/"
strip "$OUT/$PROG" 2>/dev/null || true
mkdir -p "$OUT/data/dayto2pe"
cp data/dayto2pe/*.bin data/dayto2pe/game.txt "$OUT/data/dayto2pe/"
for f in logo.png logo.version; do   # the menu's logo (build.sh) and which drawing it is
    [ -f "data/dayto2pe/$f" ] && cp "data/dayto2pe/$f" "$OUT/data/dayto2pe/"
done
cp data/menu_music_*.wav "$OUT/data/" 2>/dev/null || true   # the menu music (decoded at launch otherwise)
rm -f "$OUT/data/dayto2pe/ram_boot.bin"   # (analyze.py's, not the game's)
# The dome (src/runtime/dome.cpp): only the three ROM files it reads
DOME=no
if [ -f data/daytona2/crom.bin ] && [ -f data/dayto2pe/dome_transplant.bin ]; then
    mkdir -p "$OUT/data/daytona2"
    cp data/daytona2/crom.bin data/daytona2/banked_crom.bin data/daytona2/vrom.bin data/daytona2/game.txt "$OUT/data/daytona2/"
    DOME=yes
fi
cp -r res README.md LICENSE "$OUT/"
[ -d textures ] && cp -r textures "$OUT/"   # (replacement pictures: none since Sega Rally 2's were removed)
cp -r third_party/fonts "$OUT/third_party/"
[ -d third_party/menu ] && cp -r third_party/menu "$OUT/third_party/"
cat > "$OUT/daytona-usa-2.sh" <<'EOF'
#!/bin/sh
# Starts Daytona USA 2 Power Edition from its own folder (it reads res/,
# textures/, data/ and writes save/ next to itself); arguments go to the
# game, --help lists them.
# For Steam's Game Mode: Add a Non-Steam Game, and pick this file.
cd "$(dirname "$(readlink -f "$0")")" || exit 1
[ -x ./Daytona2PE ] && exec ./Daytona2PE "$@"
echo "No Daytona2PE next to this script." >&2
exit 1
EOF
chmod +x "$OUT/daytona-usa-2.sh"
tar -C dist -czf dist/Daytona2Native-bazzite.tar.gz Daytona2Native-bazzite
echo
echo "Done: $OUT ($PROG; the dome: $DOME), and dist/Daytona2Native-bazzite.tar.gz."
echo "Copy the folder to the Bazzite machine and run daytona-usa-2.sh (or add it to Steam)."
echo "$PROG needs glibc $(objdump -T "$OUT/$PROG" | grep -oE 'GLIBC_[0-9.]+' | sort -t. -k2,2n -k3,3n -u | tail -1 | cut -d_ -f2) or newer and a Vulkan 1.3 driver."
