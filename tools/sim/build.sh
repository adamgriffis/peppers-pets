#!/bin/sh
# Build the PC frame renderer (needs g++, SDL2 dev headers and the LovyanGFX
# copy that PlatformIO downloads into firmware/.pio).
set -e
cd "$(dirname "$0")/../.."
L=firmware/.pio/libdeps/es3c28p/LovyanGFX/src
g++ -std=gnu++17 -O1 -g -w -Itools/sim -I$L -DLGFX_USE_V1 \
  tools/sim/host.cpp firmware/src/gfx.cpp firmware/src/light.cpp firmware/src/toon.cpp firmware/src/world.cpp firmware/src/draw.cpp firmware/src/ui.cpp \
  $L/lgfx/v1/*.cpp $L/lgfx/utility/*.c $(find $L/lgfx/Fonts -name "*.c") \
  $(sdl2-config --cflags --libs) -o tools/sim/render
echo built tools/sim/render
