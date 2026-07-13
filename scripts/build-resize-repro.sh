#!/bin/sh

. "$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)/common.sh"

source_file="$PROJECT_ROOT/ableton_window_repro.c"
object_file="$PROJECT_ROOT/ableton_window_repro.o"
output_file="$PROJECT_ROOT/ableton_window_repro.exe.so"

require_command gcc

[ -f "$source_file" ] || die "missing resize reproducer source: $source_file"
[ -x "$WINE_BUILD/tools/winegcc/winegcc" ] || die "Wine is not built; run make build"

gcc -m64 -c -o "$object_file" "$source_file" \
    -I"$WINE_BUILD/include" -I"$WINE_SOURCE/include" -I"$WINE_SOURCE/include/msvcrt" \
    -D_MSVCR_VER=0 -D__WINESRC__ -D_WIN32 -fshort-wchar -mabi=ms -fno-builtin \
    -fno-stack-protector -fno-strict-aliasing -Wall -Wextra -O2

"$WINE_BUILD/tools/winegcc/winegcc" -o "$output_file" --wine-objdir "$WINE_BUILD" \
    --cc-cmd='gcc -m64' -m64 -mno-cygwin -fPIC -fasynchronous-unwind-tables \
    "$object_file" "$WINE_BUILD/dlls/user32/libuser32.a" \
    "$WINE_BUILD/libs/winecrt0/libwinecrt0.a" "$WINE_BUILD/dlls/msvcrt/libmsvcrt.a" \
    "$WINE_BUILD/dlls/kernel32/libkernel32.a" "$WINE_BUILD/dlls/ntdll/libntdll.a"

say "Resize reproducer built: $output_file"
