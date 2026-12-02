#!/bin/sh
# Eye of the Beholder native port build.
set -e
cd "$(dirname "$0")"
mkdir -p build
CLANG="/c/Program Files/LLVM/bin/clang.exe"
M=ref/musashi
MUSASHI="$M/m68kcpu.c $M/m68kops.c $M/m68kdasm.c $M/softfloat/softfloat.c"
SRC="src/main.c src/chip.c src/display.c src/audio.c src/cheats.c"
SDLSRC="src/fe_sdl.c src/pausemenu.c src/mapov.c src/menus.c"
"$CLANG" -O2 -w -std=gnu11 -Isrc -o build/eob_headless.exe $SRC src/fe_null.c $MUSASHI
echo "built build/eob_headless.exe"
cp original/EyeOfTheBeholder.Slave original/kick34005.A500 build/ 2>/dev/null || echo "note: put the WHDLoad slave and Kickstart ROM in original/ (see README)"
# map overlay data from the map project (levels, notes)
[ ! -f "../../EOB Map Overlay/tools/gen_mapdata.py" ] || ( cd "../../EOB Map Overlay" && python -I tools/gen_mapdata.py ../EyeOfTheBeholder/port/build/eobmap.dat ) >/dev/null
[ -d build/Data ] || [ ! -d ../Data ] || cp -r ../Data build/Data
MINGW=/c/msys64/mingw64
if [ "$1" != "headless" ]; then
PATH="$MINGW/bin:$PATH" "$MINGW/bin/gcc" -O2 -w -std=gnu11 -Isrc -I"$MINGW/include/SDL2" -Dmain=SDL_main \
    -o build/eob_new.exe $SRC $SDLSRC $MUSASHI \
    -L"$MINGW/lib" -lmingw32 -lSDL2main -lSDL2 -mwindows -static-libgcc
mv -f build/eob_new.exe build/eyeofthebeholder.exe 2>/dev/null || echo "game exe in use: new build left as build/eob_new.exe"
cp "$MINGW/bin/SDL2.dll" build/ 2>/dev/null || true   # in use while the game runs (same file)
echo "built build/eyeofthebeholder.exe"
fi
