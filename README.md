# LIVEWINE

LIVEWINE is the local Wine integration used to run Ableton Live 12 on GNOME/Wayland. It contains the launchers, diagnostic probes, and the complete patch for the custom Wine build.

The Ableton installation, Wine prefix, compiled Wine tree, dependency sysroots, logs, and crash reports are intentionally excluded from Git. They are large, machine-specific, and may contain proprietary or private data.

## Work in progress

This repository is a collaboration snapshot, not a finished compatibility layer. Live launches at 200% scale with working audio and native portal file dialogs on the original Ubuntu/GNOME/Wayland machine. A compositor-managed top-edge resize can still fight the application and grow the window upward. The current patch moves window-manager geometry into the target window's DPI context to remove the lossy 96-to-192 DPI round trip, but that change still needs hands-on north-edge validation.

## Current working configuration

- Wine base revision: `6eb2e4c32cc9e271856146df11ed3a5c2cf29234`
- Full local Wine changes: `patches/livewine-wine.patch`
- Ableton launcher: `launch-ableton.sh`
- Direct runner: `run-ableton.sh`
- HiDPI: `HKCU\Control Panel\Desktop\LogPixels = 192` for GNOME's 200% scale
- Xwayland's integer-scale geometry remains the host truth; the patch contains both a sub-scale rounding guard and a candidate fix for the remaining compositor-managed north-edge resize loop.
- The launcher supplies Live's stable 96-DPI visible minimum (`800x643`) directly to X11; Wine scales it to the configured DPI, so Mutter blocks undersized drag frames without sending extra messages to Live.
- DComp is disabled in the stable launcher because the experimental WebView/DComp path can crash when Live's window is surfaced. Core Live works; the embedded Learn view may not.

## Quick start

The build scripts currently target an Ubuntu/Debian-style x86-64 host with Xwayland, `apt-get`, GCC, Make, Git, and the normal Wine build dependencies installed. They build Wine but do not download or install Ableton. Supply your own licensed Live installation in a Wine prefix at `ableton-prefix`, or override `LIVEWINE_PREFIX` and update the application path in `run-ableton.sh`.

The Makefile keeps network and system-integration steps explicit:

```sh
make bootstrap
make deps
make build JOBS=2
make hidpi DPI=192
make desktop-install
make check
```

`make` by itself prints all available targets. No clean target deletes the Wine source, build tree, prefix, or proprietary application data.

## Recreate the patched Wine source

Clone Wine, detach at the recorded base revision, and apply the full patch:

```sh
git clone --filter=blob:none https://gitlab.winehq.org/wine/wine.git wine
git -C wine switch --detach 6eb2e4c32cc9e271856146df11ed3a5c2cf29234
git -C wine apply ../patches/livewine-wine.patch
```

The existing build uses `build/wine64/wine`. Build outputs are not committed. `scripts/build-wine.sh` reproduces the working 64-bit DBus/PulseAudio configuration and stages the two development packages under `deps/` without requiring root access.

## Launch

Once the custom Wine build and `ableton-prefix` exist:

```sh
./launch-ableton.sh
```

`run-ableton.sh` defaults `LIVEWINE_X11_MIN_VISIBLE_SIZE` to `800x643`, expressed at 96 DPI. Set it to an empty value to disable the X11 minimum or override it for a different Live layout; Wine scales it to the active prefix DPI.

The launcher also defaults `LIVEWINE_CPU_TOPOLOGY` to `4s:0,16,1,17,2,18,3,19`, exposing four SMT core pairs (eight logical processors) on the original Ryzen 9 5950X host. This keeps Live's real-time worker pool bounded. Override it with Proton-compatible `WINE_CPU_TOPOLOGY` syntax through `LIVEWINE_CPU_TOPOLOGY`, for example `LIVEWINE_CPU_TOPOLOGY=8` for automatic selection of eight host CPUs.

Set 200% Wine DPI for the prefix with:

```sh
WINEPREFIX="$PWD/ableton-prefix" WINEDEBUG=-all \
  "$PWD/build/wine64/wine" reg.exe add \
  'HKCU\Control Panel\Desktop' /v LogPixels \
  /t REG_DWORD /d 192 /f
```

Set the value back to `96` to return to 100% scaling.

## Diagnostic sources

The root-level C, Python, and JavaScript files are focused probes used while isolating window mapping, resize behavior, file-dialog portal, GPU adapter, and WebView behavior. Their compiled outputs are ignored. Build the managed-window resize reproducer with:

```sh
make resize-repro
```
