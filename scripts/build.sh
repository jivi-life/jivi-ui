#!/usr/bin/env bash
# Build script for jivi-ui (LVGL Hello World).
# Script entry point for app configure/build. Optionally run with --run.
# For remote D-Bus (SSH): set JIVI_DBUS_USE_SSH=1 and JIVI_DBUS_SSH_TARGET (e.g. jivi@192.168.0.31).
# See README.md for details.

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$REPO_ROOT/build"
LVGL_SOURCE_DIR="$REPO_ROOT/third_party/lvgl"
LVGL_BUILD_DIR="$LVGL_SOURCE_DIR/build"
LVGL_LIB_PATH="$LVGL_BUILD_DIR/lib/liblvgl.a"
RUN_AFTER=

lvgl_cmake_args=(
    -DLV_BUILD_CONF_PATH="$REPO_ROOT/lv_conf.h"
    -DCONFIG_LV_BUILD_EXAMPLES=OFF
    -DCONFIG_LV_BUILD_DEMOS=OFF
    -DCONFIG_LV_USE_THORVG_INTERNAL=OFF
)

ensure_lvgl_built() {
    if [[ ! -d "$LVGL_SOURCE_DIR" ]]; then
        echo "Error: LVGL source not found at $LVGL_SOURCE_DIR" >&2
        exit 1
    fi

    if [[ ! -f "$REPO_ROOT/lv_conf.h" ]]; then
        echo "Error: lv_conf.h not found at $REPO_ROOT/lv_conf.h" >&2
        exit 1
    fi

    echo "==> Configuring LVGL prebuilt library..."
    cmake -S "$LVGL_SOURCE_DIR" -B "$LVGL_BUILD_DIR" "${lvgl_cmake_args[@]}"

    if [[ -f "$LVGL_LIB_PATH" ]]; then
        echo "==> Reusing LVGL static library: $LVGL_LIB_PATH"
        return
    fi

    echo "==> Building LVGL static library..."
    cmake --build "$LVGL_BUILD_DIR" -j
}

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

if ! command -v cmake &>/dev/null; then
    echo "Error: cmake not found. Run scripts/setup.sh first." >&2
    exit 1
fi

ensure_lvgl_built

CMAKE_EXTRA=()
if [[ -n "${JIVI_DBUS_USE_SSH}" ]] && [[ "${JIVI_DBUS_USE_SSH}" != "0" ]]; then
    CMAKE_EXTRA+=(-DJIVI_DBUS_USE_SSH_DEFAULT=ON)
    if [[ -n "${JIVI_DBUS_SSH_TARGET}" ]]; then
        CMAKE_EXTRA+=(-DJIVI_DBUS_SSH_TARGET_DEFAULT="$JIVI_DBUS_SSH_TARGET")
    fi
fi

echo "==> Configuring..."
cmake -S . -B "$BUILD_DIR" "${CMAKE_EXTRA[@]}"

echo "==> Building..."
cmake --build "$BUILD_DIR" -j

if [[ -n "$RUN_AFTER" ]]; then
    echo "==> Running..."
    exec "$BUILD_DIR/lvgl_hello_world"
fi

echo "==> Build done. Run: $BUILD_DIR/lvgl_hello_world"
