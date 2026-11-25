#!/usr/bin/env bash
# CMAKE_CROSSCOMPILING_EMULATOR of the Windows cross build: a build-time tool
# (X.exe) run as the native build's own (HOST_BUILD, build/dayto2pe by default)
exe=$(basename "$1" .exe); shift
host="${HOST_BUILD:-$(dirname "$0")/../../build/dayto2pe}"
case "$exe" in
glslang | glslang-standalone) tool="$host/third_party/glslang/StandAlone/glslang" ;;
m68kmake) tool="$host/m68kmake" ;;
*) echo "host_tool.sh: no Linux build of $exe (a test? run it on Windows)" >&2; exit 1 ;;
esac
[ -x "$tool" ] || { echo "host_tool.sh: $tool not built: run ./build.sh first" >&2; exit 1; }
exec "$tool" "$@"
