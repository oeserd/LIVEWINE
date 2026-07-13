#!/bin/sh

. "$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)/common.sh"

require_command git
[ -f "$WINE_PATCH" ] || die "missing patch: $WINE_PATCH"

if [ ! -e "$WINE_SOURCE" ]; then
    say "Cloning Wine into $WINE_SOURCE"
    git clone --filter=blob:none "$WINE_REMOTE" "$WINE_SOURCE"
fi

[ -d "$WINE_SOURCE/.git" ] || die "$WINE_SOURCE is not a Git checkout"

head=$(git -C "$WINE_SOURCE" rev-parse HEAD)
if [ "$head" != "$WINE_REVISION" ]; then
    if [ -n "$(git -C "$WINE_SOURCE" status --porcelain)" ]; then
        die "Wine is at $head with local changes; expected clean revision $WINE_REVISION"
    fi
    if ! git -C "$WINE_SOURCE" cat-file -e "$WINE_REVISION^{commit}" 2>/dev/null; then
        say "Fetching pinned Wine revision"
        git -C "$WINE_SOURCE" fetch --filter=blob:none origin
    fi
    git -C "$WINE_SOURCE" switch --detach "$WINE_REVISION"
fi

if git -C "$WINE_SOURCE" apply --reverse --check "$WINE_PATCH" >/dev/null 2>&1; then
    say "Wine source is already patched at $WINE_REVISION"
    exit 0
fi

if [ -n "$(git -C "$WINE_SOURCE" status --porcelain)" ]; then
    die "Wine has changes that do not exactly match the LIVEWINE patch"
fi

git -C "$WINE_SOURCE" apply --check "$WINE_PATCH"
git -C "$WINE_SOURCE" apply "$WINE_PATCH"
say "Applied LIVEWINE patch to Wine $WINE_REVISION"
