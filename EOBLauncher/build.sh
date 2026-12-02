#!/bin/sh
# Eye of the Beholder launcher build (MSYS2 MinGW gcc + SDL2); starts the EOB1/EOB2 ports where they are built.
set -e
cd "$(dirname "$0")"
mkdir -p build
python -I tools/gen_assets.py
MINGW=/c/msys64/mingw64
PATH="$MINGW/bin:$PATH" "$MINGW/bin/gcc" -O2 -std=gnu11 -I"$MINGW/include/SDL2" -Dmain=SDL_main \
    -o build/eoblauncher.exe src/launcher.c \
    -L"$MINGW/lib" -lmingw32 -lSDL2main -lSDL2 -mwindows -static-libgcc
cp "$MINGW/bin/SDL2.dll" build/
echo "built build/eoblauncher.exe"
