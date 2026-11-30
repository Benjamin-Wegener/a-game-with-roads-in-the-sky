#!/bin/sh
# Build and run "A Game With Roads in the Sky" on top of d3d9-hle (macOS, Metal).
#   sh build.sh            clone d3d9-hle next to this script if needed, build, run
#   HLE_DIR=/path sh build.sh   use an existing checkout
set -e
cd "$(dirname "$0")"
HLE=${HLE_DIR:-$PWD/d3d9-hle}
[ -d "$HLE/src" ] || git clone https://github.com/Benjamin-Wegener/d3d9-hle "$HLE"
CC=${CC:-clang}
make -C "$HLE" -j8 CC="$CC" all build/obj/d3d9_metal.o
mkdir -p build
$CC -DRECOMP_MEM_BASE=0x100000000000ull -O2 -w -I"$HLE/src" -Iextra $(pkg-config --cflags sdl2 SDL2_ttf) \
  roads_in_the_sky.c extra/*.c "$HLE"/build/obj/*.o $(pkg-config --libs sdl2 SDL2_ttf) -lpthread -lm \
  -framework Metal -framework Foundation -framework QuartzCore -o build/roads_in_the_sky
[ -n "$NO_RUN" ] || exec build/roads_in_the_sky "$@"
