# LVGL Hello World

Minimal LVGL desktop hello world app using SDL2 and CMake.

## Prerequisites

- CMake 3.16+
- C compiler (clang/gcc)
- SDL2 development package
- LVGL source at `third_party/lvgl`
- LVGL config file at project root: `lv_conf.h`

## Setup and build

From the project root:

```bash
./scripts/setup.sh    # install deps (apt/brew), init submodules
./scripts/build.sh    # configure + build
./build/lvgl_hello_world
```

Or build and run in one step:

```bash
./scripts/build.sh --run
```

### Manual setup (if not using scripts)

**Install dependencies**

- macOS: `brew install cmake sdl2`
- Ubuntu: `sudo apt-get update && sudo apt-get install -y cmake build-essential libsdl2-dev`

**Build:**

```bash
cmake -S . -B build
cmake --build build -j
./build/lvgl_hello_world
```

## Local dev with remote D-Bus (SSH)

If your local machine cannot access the target session D-Bus directly, run via SSH:

```bash
JIVI_DBUS_USE_SSH=1 JIVI_DBUS_SSH_TARGET=jivi@192.168.0.31 ./scripts/build.sh --run
```

Or manually:

```bash
cmake -S . -B build -DJIVI_DBUS_USE_SSH_DEFAULT=ON -DJIVI_DBUS_SSH_TARGET_DEFAULT=jivi@192.168.0.31
cmake --build build -j
./build/lvgl_hello_world
```

## Logging

`src/util/log.h` is a compatibility wrapper that forwards logs to
`jivi-core/common/util/log.h`.
