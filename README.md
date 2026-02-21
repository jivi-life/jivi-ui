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

## Get LVGL

```bash
git clone https://github.com/lvgl/lvgl.git third_party/lvgl
```

## Build and run

```bash
cmake -S . -B build
cmake --build build -j
./build/lvgl_hello_world
```

You should see a window with `Hello World` centered.
