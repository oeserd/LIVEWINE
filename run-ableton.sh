#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PREFIX="$ROOT/ableton-prefix"
WINE="$ROOT/build/wine64/wine"
ABLETON="$PREFIX/drive_c/ProgramData/Ableton/Live 12 Suite/Program/Ableton Live 12 Suite.exe"

mkdir -p "$ROOT/.tmp"
export TMPDIR="$ROOT/.tmp"
export WINEPREFIX="$PREFIX"
export WINEDLLOVERRIDES="${WINEDLLOVERRIDES:+$WINEDLLOVERRIDES;}mscoree,mshtml,winemenubuilder.exe,dcomp="
export WINEDEBUG="${WINEDEBUG:--all}"
export LIVEWINE_X11_MIN_VISIBLE_SIZE="${LIVEWINE_X11_MIN_VISIBLE_SIZE-800x643}"
export WINE_CPU_TOPOLOGY="${LIVEWINE_CPU_TOPOLOGY-4s:0,16,1,17,2,18,3,19}"

exec "$WINE" "$ABLETON" "$@"
