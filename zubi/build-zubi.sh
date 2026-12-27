#!/bin/bash
# Build the ZanOS Zubi Windows programs from zubi/src/zanos-zubi.cpp.
# Needs the MinGW-w64 C++ compiler:
#   Debian/Ubuntu: sudo apt-get install g++-mingw-w64-x86-64
#   Windows MSYS2 / Git Bash: x86_64-w64-mingw32-g++ in PATH
# Output:
#   zubi/Install-ZanOS.exe    (installer)
#   zubi/Uninstall-ZanOS.exe  (uninstaller)
# Both are static: they need only the normal Windows system DLLs.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
SRC="$HERE/src/zanos-zubi.cpp"
CXX="${CXX:-x86_64-w64-mingw32-g++}"

if ! command -v "$CXX" >/dev/null 2>&1; then
  echo "Missing $CXX. Install g++-mingw-w64-x86-64 (Debian/Ubuntu) or use MSYS2 MinGW-w64." >&2
  exit 1
fi

FLAGS=(-std=c++17 -O2 -Wall -Wextra -Wno-unused-function -municode -mwindows -static -s)
LIBS=(-lcomctl32 -lcomdlg32 -ladvapi32)
WINDRES="${WINDRES:-windres}"

echo "Compiler: $($CXX --version | head -n 1)"
echo "Build: $HERE/Install-ZanOS.exe"
"$WINDRES" -I "$HERE" -D INSTALL_ICON -i "$HERE/resource.rc" -o "$HERE/resource-install.o"
"$CXX" "${FLAGS[@]}" -o "$HERE/Install-ZanOS.exe" "$SRC" "$HERE/resource-install.o" "${LIBS[@]}"
echo "Build: $HERE/Uninstall-ZanOS.exe"
"$WINDRES" -I "$HERE" -D UNINSTALL_ICON -i "$HERE/resource.rc" -o "$HERE/resource-uninstall.o"
"$CXX" "${FLAGS[@]}" -o "$HERE/Uninstall-ZanOS.exe" "$SRC" "$HERE/resource-uninstall.o" "${LIBS[@]}"
echo "Build: $HERE/Resize-ZanOS.exe"
"$WINDRES" -I "$HERE" -D INSTALL_ICON -i "$HERE/resource.rc" -o "$HERE/resource-resize.o"
"$CXX" "${FLAGS[@]}" -o "$HERE/Resize-ZanOS.exe" "$SRC" "$HERE/resource-resize.o" "${LIBS[@]}"
rm -f "$HERE/resource-install.o" "$HERE/resource-uninstall.o" "$HERE/resource-resize.o"
echo "Build: done"

ls -l "$HERE/Install-ZanOS.exe" "$HERE/Uninstall-ZanOS.exe" "$HERE/Resize-ZanOS.exe"
