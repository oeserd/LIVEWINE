#!/bin/sh

. "$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)/common.sh"

mode=${1:-build}
case "$mode" in
    build|--configure-only) ;;
    *) die "usage: $0 [--configure-only]" ;;
esac

require_command gcc
require_command grep
require_command make
require_command nice
require_command readlink

"$SCRIPT_DIR/bootstrap-wine.sh"
"$SCRIPT_DIR/prepare-deps.sh"

multiarch=$(gcc -print-multiarch)
[ -n "$multiarch" ] || die "gcc did not report a multiarch directory"

dbus_include="$PROJECT_ROOT/deps/dbus-sysroot/usr/include/dbus-1.0"
dbus_arch_include="$PROJECT_ROOT/deps/dbus-sysroot/usr/lib/$multiarch/dbus-1.0/include"
pulse_include="$PROJECT_ROOT/deps/pulse-sysroot/usr/include"
dbus_libdir="$PROJECT_ROOT/deps/dbus-sysroot/usr/lib/$multiarch"
pulse_libdir="$PROJECT_ROOT/deps/pulse-sysroot/usr/lib/$multiarch"
dbus_library=$(readlink -f "$(gcc -print-file-name=libdbus-1.so.3)")
pulse_library=$(readlink -f "$(gcc -print-file-name=libpulse.so.0)")

[ -d "$dbus_include" ] || die "missing DBus headers; run make deps"
[ -d "$dbus_arch_include" ] || die "missing DBus multiarch headers for $multiarch"
[ -d "$pulse_include" ] || die "missing PulseAudio headers; run make deps"
[ -f "$dbus_libdir/libdbus-1.so" ] || die "missing staged DBus linker library"
[ -f "$pulse_libdir/libpulse.so" ] || die "missing staged PulseAudio linker library"
[ -f "$dbus_library" ] || die "missing host libdbus-1.so.3"
[ -f "$pulse_library" ] || die "missing host libpulse.so.0"

mkdir -p "$WINE_BUILD" "$PROJECT_ROOT/.tmp"
export TMPDIR="$PROJECT_ROOT/.tmp"

say "Configuring Wine $WINE_REVISION in $WINE_BUILD"
(
    cd "$WINE_BUILD"
    LIBRARY_PATH="$dbus_libdir:$pulse_libdir${LIBRARY_PATH:+:$LIBRARY_PATH}" \
    DBUS_CFLAGS="-I$dbus_include -I$dbus_arch_include" \
    DBUS_LIBS="$dbus_library" \
    PULSE_CFLAGS="-I$pulse_include -D_REENTRANT" \
    PULSE_LIBS="$pulse_library -pthread" \
        "$WINE_SOURCE/configure" \
        --enable-win64 \
        --with-dbus \
        --with-pulse
)

[ "$mode" = --configure-only ] && exit 0

jobs=${JOBS:-2}
case "$jobs" in
    ''|*[!0-9]*) die "JOBS must be a positive integer" ;;
esac
[ "$jobs" -gt 0 ] || die "JOBS must be greater than zero"

say "Building Wine with $jobs parallel jobs"
if command -v ionice >/dev/null 2>&1; then
    ionice -c 2 -n 7 nice -n 5 make -C "$WINE_BUILD" -j"$jobs"
else
    nice -n 5 make -C "$WINE_BUILD" -j"$jobs"
fi

[ -x "$WINE_BINARY" ] || die "build completed without $WINE_BINARY"
[ -x "$WINE_BUILD/server/wineserver" ] || die "build completed without wineserver"
version=$("$WINE_BINARY" --version)
[ "$version" = wine-11.13 ] || die "unexpected Wine version: $version"
for artifact in \
    "$WINE_BUILD/dlls/winex11.drv/winex11.so" \
    "$WINE_BUILD/dlls/winepulse.drv/winepulse.so" \
    "$WINE_BUILD/dlls/comdlg32/comdlg32.so"
do
    [ -f "$artifact" ] || die "build completed without $artifact"
done
grep -q '^#define SONAME_LIBDBUS_1 "libdbus-1.so.3"' "$WINE_BUILD/include/config.h" || \
    die "build was configured without DBus support"
say "Wine build complete: $version"
