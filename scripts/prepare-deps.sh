#!/bin/sh

. "$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)/common.sh"

DBUS_ROOT="$PROJECT_ROOT/deps/dbus-sysroot"
PULSE_ROOT="$PROJECT_ROOT/deps/pulse-sysroot"
PACKAGE_DIR="$PROJECT_ROOT/deps/packages"

dbus_header="$DBUS_ROOT/usr/include/dbus-1.0/dbus/dbus.h"
pulse_header="$PULSE_ROOT/usr/include/pulse/pulseaudio.h"

mkdir -p "$PACKAGE_DIR" "$DBUS_ROOT" "$PULSE_ROOT"

download_and_extract()
{
    package=$1
    pattern=$2
    destination=$3

    (
        cd "$PACKAGE_DIR"
        apt-get download "$package"
    )

    archive=
    for candidate in "$PACKAGE_DIR"/$pattern; do
        [ -f "$candidate" ] || continue
        archive=$candidate
    done
    [ -n "$archive" ] || die "apt-get did not download $package"
    dpkg-deb -x "$archive" "$destination"
}

if [ ! -f "$dbus_header" ] || [ ! -f "$pulse_header" ]; then
    require_command apt-get
    require_command dpkg-deb
    [ -f "$dbus_header" ] || download_and_extract libdbus-1-dev 'libdbus-1-dev_*_*.deb' "$DBUS_ROOT"
    [ -f "$pulse_header" ] || download_and_extract libpulse-dev 'libpulse-dev_*_*.deb' "$PULSE_ROOT"
fi

[ -f "$dbus_header" ] || die "DBus headers were not staged correctly"
[ -f "$pulse_header" ] || die "PulseAudio headers were not staged correctly"

require_command gcc
require_command readlink
multiarch=$(gcc -print-multiarch)
dbus_runtime=$(readlink -f "$(gcc -print-file-name=libdbus-1.so.3)")
pulse_runtime=$(readlink -f "$(gcc -print-file-name=libpulse.so.0)")
[ -f "$dbus_runtime" ] || die "host runtime library libdbus-1.so.3 is missing"
[ -f "$pulse_runtime" ] || die "host runtime library libpulse.so.0 is missing"

mkdir -p "$DBUS_ROOT/usr/lib/$multiarch" "$PULSE_ROOT/usr/lib/$multiarch"
ln -sfn "$dbus_runtime" "$DBUS_ROOT/usr/lib/$multiarch/libdbus-1.so.3"
ln -sfn "$pulse_runtime" "$PULSE_ROOT/usr/lib/$multiarch/libpulse.so.0"

say "Local DBus and PulseAudio development files are ready"
