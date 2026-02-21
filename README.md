# LVGL Hello World

Minimal LVGL desktop hello world app using SDL2 and CMake.

## Prerequisites

- CMake 3.16+
- C compiler (clang/gcc)
- SDL2 development package
- LVGL source at `third_party/lvgl`
- LVGL config file at project root: `lv_conf.h`

macOS example:

```bash
brew install cmake sdl2
```

Ubuntu example:

```bash
sudo apt-get update
sudo apt-get install -y cmake build-essential libsdl2-dev
```

## Clone

```bash
git clone --recursive https://gitlab.jivi-life.com/jivi/hmi-spike.git
git clone --recursive git@ssh.jivi-life.com:jivi/hmi-spike.git
```

Or, if you already cloned, use this command:
```bash
git submodule update --init --recursive
```

## Build and run

```bash
cmake -S . -B build
cmake --build build -j

./build/lvgl_hello_world
```

You should see a window with `Hello World` centered.

## Local dev with remote D-Bus (SSH)

If your local machine cannot access the target session D-Bus directly, run
`dbus-send` on a remote host via SSH.

```bash
cmake -S . -B build -DJIVI_DBUS_USE_SSH_DEFAULT=ON -DJIVI_DBUS_SSH_TARGET_DEFAULT=jivi@192.168.0.31
cmake --build build -j
./build/lvgl_hello_world
```

## Logging

`src/util/log.h` provides a reusable logging utility with level, tag, and
timestamp output.

Set runtime log level using `LOG_LEVEL`:

```bash
LOG_LEVEL=debug ./build/lvgl_hello_world
```
