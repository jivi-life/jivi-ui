#!/usr/bin/env bash
# Setup script for jivi-ui (LVGL Hello World).
# Installs prerequisites and initializes git submodules.
# See README.md for details.

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

cd "$REPO_ROOT"

if [[ ! -f CMakeLists.txt ]]; then
    echo "Error: Not in project root (no CMakeLists.txt). Run from jivi-ui or scripts/." >&2
    exit 1
fi

echo "==> Checking prerequisites (CMake 3.16+, C compiler, SDL2)..."

install_deps() {
    if [[ "$OSTYPE" == "darwin"* ]]; then
        if ! command -v brew &>/dev/null; then
            echo "Error: Homebrew not found. Install from https://brew.sh" >&2
            exit 1
        fi
        brew install cmake sdl2
    else
        # Linux (Debian/Ubuntu assumed)
        sudo apt-get update
        sudo apt-get install -y cmake build-essential libsdl2-dev
    fi
}

if ! command -v cmake &>/dev/null; then
    echo "CMake not found. Installing dependencies..."
    install_deps
else
    CMAKE_VER=$(cmake --version | head -1 | sed -n 's/.*version \([0-9.]*\).*/\1/p')
    if [[ -z "$CMAKE_VER" ]] || ! awk -v v="$CMAKE_VER" 'BEGIN { exit (v+0 < 3.16) ? 1 : 0 }'; then
        echo "CMake 3.16+ required (found: $CMAKE_VER). Installing dependencies..."
        install_deps
    fi
fi

if [[ -d .git ]]; then
    echo "==> Initializing git submodules..."
    git submodule update --init --recursive
else
    echo "==> Not a git repo, skipping submodule init."
fi

if [[ ! -d third_party/lvgl ]]; then
    echo "Warning: third_party/lvgl not found. Add LVGL, e.g.:" >&2
    echo "  git clone https://github.com/lvgl/lvgl.git third_party/lvgl" >&2
    exit 1
fi

if [[ ! -f lv_conf.h ]]; then
    echo "Warning: lv_conf.h not found at project root. Copy from LVGL or create as needed." >&2
fi

echo "==> Setup done. Run: scripts/build.sh"
