#!/usr/bin/env bash
# Build FlashPak Mod Manager for Windows.
# Needs an llvm-mingw (or mingw-w64) toolchain in PATH.
set -euo pipefail

CC="${CC:-x86_64-w64-mingw32-clang}"
WINDRES="${WINDRES:-x86_64-w64-mingw32-windres}"
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="$HERE/../FlashPak-Mod-Manager.exe"

cd "$HERE"
python3 make_icon.py
echo '1 ICON "icon.ico"' > icon.rc
"$WINDRES" icon.rc -O coff -o icon.res
"$WINDRES" version.rc -O coff -o version.res

"$CC" -O2 -mwindows main.c icon.res version.res \
  -o "$OUT" \
  -lcomctl32 -lcomdlg32 -lshell32 -luser32 -lgdi32 \
  -static -s

rm -f icon.res icon.rc version.res
echo "Built: $OUT"
