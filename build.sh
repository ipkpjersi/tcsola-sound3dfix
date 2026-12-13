#!/bin/sh
# Builds Sound3DFix.asi (32-bit, like the game) with MinGW-w64. Needs gcc-mingw-w64-i686 (Ubuntu/Debian package).
#
#   ./build.sh                builds it, and installs it too if this folder sits in the game folder
#   ./build.sh /path/to/game  builds it and installs it into that game folder
#
# Installing copies it to the game's scripts/ folder, where the Fusion Fix's ASI loader loads it, with
# Sound3DFix.ini if there is none there yet.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-gcc -O2 -Wall -Wextra -shared -s -static-libgcc -o Sound3DFix.asi sound3dfix.c -lkernel32
sha256sum Sound3DFix.asi

GAME=${1:-}
if [ -z "$GAME" ] && [ -f ../TrueCrime.exe ]; then
    GAME=..
fi
[ -n "$GAME" ] || exit 0
[ -f "$GAME/TrueCrime.exe" ] || { echo "error: no TrueCrime.exe in $GAME" >&2; exit 1; }
mkdir -p "$GAME/scripts"
cp Sound3DFix.asi "$GAME/scripts/Sound3DFix.asi"
[ -e "$GAME/scripts/Sound3DFix.ini" ] || cp Sound3DFix.ini "$GAME/scripts/Sound3DFix.ini"
echo "installed in $GAME/scripts"
