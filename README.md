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
./scripts/setup.sh    # install deps, init submodules, build LVGL once
./scripts/build.sh    # build app using the prebuilt LVGL library
./build/lvgl_hello_world
```

Or build and run in one step:

```bash
./scripts/build.sh --run
```

## Local dev with remote D-Bus (SSH)

If your local machine cannot access the target session D-Bus directly, run via SSH:

```bash
JIVI_DBUS_USE_SSH=1 JIVI_DBUS_SSH_TARGET=jivi@192.168.0.31 ./scripts/build.sh --run
```

## Logging

`src/util/log.h` is a compatibility wrapper that forwards logs to
`jivi-core/common/util/log.h`.
