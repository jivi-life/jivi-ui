#!/usr/bin/env bash
# Build script for jivi-ui (LVGL Hello World).
# Configures with CMake and builds. Optionally run with --run.
# For remote D-Bus (SSH): set JIVI_DBUS_USE_SSH=1 and JIVI_DBUS_SSH_TARGET (e.g. jivi@192.168.0.31).
# See README.md for details.

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$REPO_ROOT/build"
RUN_AFTER=

while [[ $# -gt 0 ]]; do
    case "$1" in
        --run) RUN_AFTER=1 ;;
        *) echo "Usage: $0 [--run]" >&2; exit 1 ;;
    esac
    shift
done

cd "$REPO_ROOT"

if [[ ! -f CMakeLists.txt ]]; then
    echo "Error: Not in project root (no CMakeLists.txt). Run from jivi-ui or scripts/." >&2
    exit 1
fi

CMAKE_EXTRA=()
if [[ -n "${JIVI_DBUS_USE_SSH}" ]] && [[ "${JIVI_DBUS_USE_SSH}" != "0" ]]; then
    CMAKE_EXTRA+=(-DJIVI_DBUS_USE_SSH_DEFAULT=ON)
    if [[ -n "${JIVI_DBUS_SSH_TARGET}" ]]; then
        CMAKE_EXTRA+=(-DJIVI_DBUS_SSH_TARGET_DEFAULT="$JIVI_DBUS_SSH_TARGET")
    fi
fi

echo "==> Configuring..."
cmake -S . -B build "${CMAKE_EXTRA[@]}"

echo "==> Building..."
cmake --build build -j

if [[ -n "$RUN_AFTER" ]]; then
    echo "==> Running..."
    exec ./build/lvgl_hello_world
fi

echo "==> Build done. Run: ./build/lvgl_hello_world"
