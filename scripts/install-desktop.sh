#!/bin/sh

. "$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)/common.sh"

require_command sed

template="$PROJECT_ROOT/packaging/ableton-live-wine.desktop.in"
applications_dir=${XDG_DATA_HOME:-"$HOME/.local/share"}/applications
destination="$applications_dir/ableton-live-wine.desktop"
[ -f "$template" ] || die "missing desktop template: $template"

escape_sed()
{
    printf '%s' "$1" | sed 's/[&|\\]/\\&/g'
}

root_escaped=$(escape_sed "$PROJECT_ROOT")

if [ "${1:-}" = --dry-run ]; then
    sed "s|@PROJECT_ROOT@|$root_escaped|g" "$template"
    exit 0
fi
[ "$#" -eq 0 ] || die "usage: $0 [--dry-run]"

mkdir -p "$applications_dir"
temporary=$(mktemp "$applications_dir/.ableton-live-wine.XXXXXX.desktop")
trap 'rm -f "$temporary"' EXIT HUP INT TERM
sed "s|@PROJECT_ROOT@|$root_escaped|g" "$template" >"$temporary"

if command -v desktop-file-validate >/dev/null 2>&1; then
    desktop-file-validate "$temporary"
fi
chmod 0644 "$temporary"
mv "$temporary" "$destination"
trap - EXIT HUP INT TERM

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$applications_dir"
fi
say "Installed $destination"
