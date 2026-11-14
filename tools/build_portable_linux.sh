#!/usr/bin/env bash
# A Linux build to copy to other machines: build.sh inside an Ubuntu 24.04
# container (Docker or Podman), so the game asks for glibc 2.39 at most
# instead of the build machine's own (a rolling distribution's is often too
# new for others), then packaged with the files it reads next to it:
#   dist/SegaRally2Native-linux/        the folder to copy
#   dist/SegaRally2Native-linux.tar.gz  the same, in one file
# Usage: tools/build_portable_linux.sh [path to srally2.zip]
#
# The package holds the ROM's data and the program recompiled from it: it is
# for your own use, not for sharing.
set -euo pipefail
cd "$(dirname "$0")/.."

ENGINE="${CONTAINER_ENGINE:-}"
if [ -z "$ENGINE" ]; then
    for e in podman docker; do
        if command -v "$e" >/dev/null; then ENGINE="$e"; break; fi
    done
fi
[ -n "$ENGINE" ] || { echo "Docker or Podman is needed (or run ./build.sh for this machine only)."; exit 1; }

# The ROM, extracted on this side first (the container only sees the project folder)
if [ ! -f data/crom.bin ] || [ ! -f data/drive_program.bin ]; then
    ZIP="${1:-${SR2_ROM_ZIP:-srally2.zip}}"
    [ -f "$ZIP" ] || { echo "ROM not found (\"$ZIP\"): pass the path to srally2.zip."; exit 1; }
    python3 tools/romtool.py "$ZIP" data
fi

IMAGE=sr2native-build:ubuntu24.04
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

# A build folder of its own: build/linux is the host's (other compiler, other paths)
echo "[container] building"
"$ENGINE" run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp -e SR2_BUILD_DIR=build/portable \
    -v "$PWD:/src:z" -w /src "$IMAGE" ./build.sh

echo "[package] dist/SegaRally2Native-linux"
OUT=dist/SegaRally2Native-linux
rm -rf "$OUT"
mkdir -p "$OUT/third_party"
cp build/portable/SegaRally2 "$OUT/"
strip "$OUT/SegaRally2" 2>/dev/null || true
cp -r res textures data news.txt README.md LICENSE "$OUT/"
cp -r third_party/fonts "$OUT/third_party/"
[ -d third_party/menu ] && cp -r third_party/menu "$OUT/third_party/"
cat > "$OUT/sega-rally-2.sh" <<'EOF'
#!/bin/sh
# Starts the game from its own folder (it reads res/, textures/, data/ and
# writes save/ next to itself). Arguments go to the game: --help lists them
cd "$(dirname "$(readlink -f "$0")")" && exec ./SegaRally2 "$@"
EOF
chmod +x "$OUT/sega-rally-2.sh"
tar -C dist -czf dist/SegaRally2Native-linux.tar.gz SegaRally2Native-linux
echo
echo "Done: $OUT (and dist/SegaRally2Native-linux.tar.gz). Copy the folder over and run sega-rally-2.sh."
echo "It needs glibc $(objdump -T "$OUT/SegaRally2" | grep -oE 'GLIBC_[0-9.]+' | sort -t. -k2,2n -k3,3n -u | tail -1 | cut -d_ -f2) or newer and a Vulkan 1.3 driver."
