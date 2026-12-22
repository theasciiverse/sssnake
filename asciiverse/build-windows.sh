#!/bin/sh
# Windows build (MSYS2, CC set): the game's sources unchanged, compiled in
# build/win-src beside asciiverse/win/termbox.h, our Windows console
# version of the part of termbox2 the game uses (termbox2 is POSIX only).
# The sources are copied because they include "termbox.h" in quotes,
# which finds the file beside them first. Leaves out/sssnake.exe.
set -eu
cd "$(dirname "$0")/.."
rm -rf build/win-src && mkdir -p build/win-src out
for f in *.c *.h; do
  [ "$f" = termbox.h ] || cp "$f" build/win-src/
done
cp asciiverse/win/termbox.h build/win-src/
(cd build/win-src && "${CC:-cc}" -std=gnu11 -O2 -w -static $SOURCES -o ../../out/sssnake.exe)
strip out/sssnake.exe
echo "built out/sssnake.exe"
