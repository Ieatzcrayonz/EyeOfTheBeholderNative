#!/bin/sh
# Eye of the Beholder II native port build.
set -e
cd "$(dirname "$0")"
mkdir -p build
CLANG="/c/Program Files/LLVM/bin/clang.exe"
M=ref/musashi
MUSASHI="$M/m68kcpu.c $M/m68kops.c $M/m68kdasm.c $M/softfloat/softfloat.c"
CPU="-DM68K_EMULATE_010=1 -DM68K_EMULATE_EC020=1 -DM68K_EMULATE_020=1"
SRC="src/main.c src/chip.c src/display.c src/audio.c src/cheats.c"
SDLSRC="src/fe_sdl.c src/pausemenu.c src/mapov.c src/menus.c"
"$CLANG" -O2 -w -std=gnu11 $CPU -Isrc -o build/eob2_headless.exe $SRC src/fe_null.c $MUSASHI
echo "built build/eob2_headless.exe"
cp original/EyeOfTheBeholder2.Slave original/kick40068.A1200 build/ 2>/dev/null || echo "note: put the WHDLoad slave and Kickstart ROM in original/ (see README)"
# map overlay data from the map project (levels, notes)
if [ -f "../../EOB2 Map Overlay/tools/gen_mapdata.py" ]; then
( cd "../../EOB2 Map Overlay" && python -I tools/gen_mapdata.py ../EyeOfTheBeholder2/port/build/eobmap.dat ) >/dev/null
fi
[ -d build/Data ] || [ ! -d ../Data ] || cp -r ../Data build/Data
MINGW=/c/msys64/mingw64
if [ "$1" != "headless" ]; then
PATH="$MINGW/bin:$PATH" "$MINGW/bin/gcc" -O2 -w -std=gnu11 $CPU -Isrc -I"$MINGW/include/SDL2" -Dmain=SDL_main \
    -o build/eob2_new.exe $SRC $SDLSRC $MUSASHI \
    -L"$MINGW/lib" -lmingw32 -lSDL2main -lSDL2 -mwindows -static-libgcc
mv -f build/eob2_new.exe build/eyeofthebeholder2.exe 2>/dev/null || echo "game exe in use: new build left as build/eob2_new.exe"
cp "$MINGW/bin/SDL2.dll" build/ 2>/dev/null || true   # in use while the game runs (same file)
echo "built build/eyeofthebeholder2.exe"
fi
