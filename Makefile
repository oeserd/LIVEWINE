.DEFAULT_GOAL := help

.PHONY: help bootstrap deps configure build resize-repro hidpi desktop-install check launch

help:
	@printf '%s\n' \
	  'LIVEWINE targets:' \
	  '  make bootstrap       Clone pinned Wine and apply the complete patch' \
	  '  make deps            Stage DBus/PulseAudio development headers locally' \
	  '  make configure       Configure the 64-bit Wine build' \
	  '  make build           Configure and build Wine (JOBS=2 by default)' \
	  '  make resize-repro    Build the managed-window resize regression helper' \
	  '  make hidpi           Set prefix DPI (DPI=192 by default)' \
	  '  make desktop-install Install/update the per-user desktop entry' \
	  '  make check           Run non-destructive project checks' \
	  '  make launch          Launch Ableton Live'

bootstrap:
	./scripts/bootstrap-wine.sh

deps:
	./scripts/prepare-deps.sh

configure:
	./scripts/build-wine.sh --configure-only

build:
	JOBS="$${JOBS:-2}" ./scripts/build-wine.sh

resize-repro:
	./scripts/build-resize-repro.sh

hidpi:
	./scripts/set-dpi.sh "$${DPI:-192}"

desktop-install:
	./scripts/install-desktop.sh

check:
	./scripts/check.sh

launch:
	./launch-ableton.sh
