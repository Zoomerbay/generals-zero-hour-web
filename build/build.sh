#!/usr/bin/env bash
# Compiles the engine and puts it in play/web/. Linux, macOS or WSL. See build/README.md for the tools.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
: "${EMSDK:?load emsdk first: source /path/to/emsdk/emsdk_env.sh}"
: "${VCPKG_ROOT:?give the folder of vcpkg: export VCPKG_ROOT=/path/to/vcpkg}"
export EMSCRIPTEN_ROOT="$EMSDK/upstream/emscripten" EM_LLVM_ROOT="$EMSDK/upstream/bin" EM_BINARYEN_ROOT="$EMSDK/upstream"
export VCPKG_OVERLAY_PORTS="$here/vcpkg-overlay" VCPKG_DISABLE_METRICS=1
font=${GENERALSX_WEB_FONT_FILE:-/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf}
[ -f "$font" ] || { echo "Font not found: $font. Install Liberation Sans, or set GENERALSX_WEB_FONT_FILE."; exit 1; }

# Without this, the folders of your computer would be written inside the engine.
export CXXFLAGS="${CXXFLAGS:-} -ffile-prefix-map=$root/engine=." CFLAGS="${CFLAGS:-} -ffile-prefix-map=$root/engine=."
cd "$root/engine"
cmake --preset webgpu -DGENERALSX_WEB_FONT_FILE="$font"
cmake --build build/webgpu --target GeneralsXZH.js ${JOBS:+-j "$JOBS"}
python3 "$here/package.py" "$root/engine/build/webgpu/GeneralsMD" "$root/play/web"
