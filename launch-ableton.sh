#!/bin/sh
set -u

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PREFIX="$ROOT/ableton-prefix"
LOG="$ROOT/logs/ableton-dock.log"
PROCESS_PATTERN="$PREFIX/drive_c/ProgramData/Ableton/Live 12 Suite/Program/Ableton Live 12 Suite.exe"

mkdir -p "$ROOT/logs"

if pgrep -f -x "$PROCESS_PATTERN" >/dev/null 2>&1; then
    exit 0
fi

exec "$ROOT/run-ableton.sh" >>"$LOG" 2>&1
