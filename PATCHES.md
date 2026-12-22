# Changes from upstream

This is the Asciiverse packaging of [sssnake](https://github.com/AngelJumbo/sssnake)
by AngelJumbo (MIT), built from upstream's master as of `cc172ea` (25
October 2026): release 0.4.0 plus dajiaohuang's fix for a stack inversion
that lost its count. Upstream is the `upstream` remote; the `asciiverse`
branch carries the changes below.

## Code

- **Refuses terminals too small for a 5 by 5 board.** The `-x` and `-y`
  options already refuse less than 5, but a board sized from the terminal
  had no floor: in a terminal of 4x2 or 1x1 the game died of SIGFPE
  (`rand() % 0` placing the food), and at 2x1 it looped forever looking
  for a free cell. It now says how big the terminal must be (10 columns
  by 5 rows, 7 with `-z`). Worth offering upstream.

## Packaging (new files)

- `.github/workflows/release.yml`: av archives for Linux (static, x86-64
  and ARM64), macOS (x86-64 and ARM64, both built on the Intel runner)
  and Windows (x64 and ARM64, since v0.4.0+20261025-av.2), plus
  SHA256SUMS, and .deb, .rpm, .apk and Arch packages with the man page.
- `asciiverse/win/termbox.h`, `asciiverse/build-windows.sh`: termbox2 is
  POSIX only, so the Windows build compiles the game's unchanged sources
  beside our own Windows console version of the part of termbox2's API
  the game uses (start and stop, size, a cell buffer, print, keys with a
  timeout), with termbox2's names and values. It draws with VT sequences
  on the alternate screen and reads keys with `ReadConsoleInputW`;
  colours, bold and the block characters are drawn as on Unix. Built in
  MSYS2 with clang, linked statically: `sssnake.exe`.
- `asciiverse/nfpm.yaml`: the system packages.
- `asciiverse/record-preview.py`: records the catalog preview (the
  autopilot on a walled 30 by 24 board).

## Ours

- **How to play it, at the top of README.md.** A short note on installing
  and starting it with av; the original text follows unchanged.

Upstream commits a built `sssnake` binary to its repository; our builds
replace it and do not use it.
