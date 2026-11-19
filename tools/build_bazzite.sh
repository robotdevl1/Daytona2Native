#!/usr/bin/env bash
# A build for Bazzite (or any other Linux with glibc 2.39 or newer), kept
# apart from ./build.sh: run it only for a release to copy over.
#
# Why a container: a program asks for the glibc version it was built
# against, and a rolling distribution's (Arch: 2.43 and up) is newer than
# Bazzite's (Fedora's), which then refuses to start it ("GLIBC_2.43 not
# found"). So build.sh runs inside an Ubuntu 24.04 container (Docker or
# Podman), whose glibc is 2.39; the C++ runtime and SDL are inside the
# programs, and Vulkan, the window and the sound are found on the machine at
# run time. Then it is packaged with the files the games read next to them:
#   dist/Daytona2Native-bazzite/         the folder to copy
#   dist/Daytona2Native-bazzite.tar.gz   the same, in one file
#
# Usage: tools/build_bazzite.sh [pe] [bote] [all] [path/to/a.zip ...]
#   as ./build.sh: with no game named, every game whose ROM is in data/<set>/
#   (a zip given is extracted here first: the container sees only this folder)
# CONTAINER_ENGINE=docker or podman to pick one (podman first when both).
#
# The package holds the ROMs' data and the programs recompiled from them: it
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

# Zips extracted on this side; the rest of the arguments go to build.sh
ARGS=()
for arg in "$@"; do
    case "$arg" in
    *.zip | *.ZIP)
        [ -f "$arg" ] || { echo "\"$arg\" not found."; exit 1; }
        set=$(python3 tools/romtool.py --which "$arg")
        [ -f "data/$set/crom.bin" ] || python3 tools/romtool.py "$arg" "data/$set"
        ARGS+=("$set") ;;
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
# build/ is this machine's (another compiler, other paths); the programs stay
# there (D2_INSTALL=0), so ./Daytona2PE and ./Daytona2BOTE are not replaced
echo "[container] building"
"$ENGINE" run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp -e D2_BUILD_DIR=build/bazzite -e D2_INSTALL=0 \
    -v "$PWD:/src:z" -w /src "$IMAGE" ./build.sh "${ARGS[@]}"

OUT=dist/Daytona2Native-bazzite
echo "[package] $OUT"
rm -rf "$OUT"
mkdir -p "$OUT/third_party" "$OUT/data"
PROGRAMS=()
for s in dayto2pe:Daytona2PE daytona2:Daytona2BOTE; do
    set=${s%%:*} prog=${s##*:}
    [ -f "build/bazzite/$set/$prog" ] && [ -f "data/$set/crom.bin" ] || continue
    cp "build/bazzite/$set/$prog" "$OUT/"
    strip "$OUT/$prog" 2>/dev/null || true
    mkdir -p "$OUT/data/$set"
    cp data/"$set"/*.bin data/"$set"/game.txt "$OUT/data/$set/"
    rm -f "$OUT/data/$set/ram_boot.bin"   # (analyze.py's, not the game's)
    PROGRAMS+=("$prog")
done
[ ${#PROGRAMS[@]} -gt 0 ] || { echo "Nothing was built."; exit 1; }
cp -r res textures README.md LICENSE "$OUT/"
cp -r third_party/fonts "$OUT/third_party/"
[ -d third_party/menu ] && cp -r third_party/menu "$OUT/third_party/"
cat > "$OUT/daytona-usa-2.sh" <<'EOF'
#!/bin/sh
# Starts Daytona USA 2 from its own folder (it reads res/, textures/, data/
# and writes save/ next to itself). It opens the game last played (the main
# menu's GAME choice switches); arguments go to the game, --help lists them.
# For Steam's Game Mode: Add a Non-Steam Game, and pick this file.
cd "$(dirname "$(readlink -f "$0")")" || exit 1
for p in Daytona2PE Daytona2BOTE; do
    [ -x "./$p" ] && exec "./$p" "$@"
done
echo "No Daytona2PE or Daytona2BOTE next to this script." >&2
exit 1
EOF
chmod +x "$OUT/daytona-usa-2.sh"
tar -C dist -czf dist/Daytona2Native-bazzite.tar.gz Daytona2Native-bazzite
echo
echo "Done: $OUT (${PROGRAMS[*]}), and dist/Daytona2Native-bazzite.tar.gz."
echo "Copy the folder to the Bazzite machine and run daytona-usa-2.sh (or add it to Steam)."
for prog in "${PROGRAMS[@]}"; do
    echo "$prog needs glibc $(objdump -T "$OUT/$prog" | grep -oE 'GLIBC_[0-9.]+' | sort -t. -k2,2n -k3,3n -u | tail -1 | cut -d_ -f2) or newer and a Vulkan 1.3 driver."
done
