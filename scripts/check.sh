#!/bin/sh

. "$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)/common.sh"

status=0
pass()
{
    printf 'ok  %s\n' "$1"
}
fail()
{
    printf 'FAIL %s\n' "$1" >&2
    status=1
}

for script in "$PROJECT_ROOT"/*.sh "$SCRIPT_DIR"/*.sh; do
    if sh -n "$script"; then pass "shell syntax: ${script#"$PROJECT_ROOT/"}"; else fail "shell syntax: $script"; fi
done

if [ -d "$WINE_SOURCE/.git" ]; then
    head=$(git -C "$WINE_SOURCE" rev-parse HEAD 2>/dev/null || true)
    [ "$head" = "$WINE_REVISION" ] && pass "Wine revision" || fail "Wine revision is $head"
    if git -C "$WINE_SOURCE" apply --reverse --check "$WINE_PATCH" >/dev/null 2>&1; then
        pass "complete Wine patch is applied"
    else
        fail "Wine tree does not exactly match the complete patch"
    fi
else
    pass "Wine checkout absent (run make bootstrap)"
fi

if ! command -v desktop-file-validate >/dev/null 2>&1; then
    pass "desktop entry validator not installed (skipped)"
else
    rendered=$(mktemp "${TMPDIR:-/tmp}/livewine.XXXXXX.desktop")
    trap 'rm -f "$rendered"' EXIT HUP INT TERM
    "$SCRIPT_DIR/install-desktop.sh" --dry-run >"$rendered"
    if desktop-file-validate "$rendered"; then
        pass "desktop entry template"
    else
        fail "desktop entry template"
    fi
    rm -f "$rendered"
    trap - EXIT HUP INT TERM
fi

for private_path in ableton-prefix build deps logs repro-prefix-before wine; do
    if git -C "$PROJECT_ROOT" check-ignore -q "$private_path"; then
        pass "ignored: $private_path"
    else
        fail "not ignored: $private_path"
    fi
done

exit "$status"
