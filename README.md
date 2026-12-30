# Meowdows_sm8650AB_Display

Windows display-only drivers and panel control for SM8650-AB devices.

## Redmi K80 · zorn

The ZD43 fallback supports screen modes and brightness. The D155 variant includes the scanout bridge. Run `bash build.sh` to test the panel logic and build `display/kmdod43/zdod43.sys` and `gpu155/panel/zdod155.sys`. Add `--legacy` for the original rate control driver and utility. Use a driver only with its matching ACPI resources. The older display-only path includes CPU framebuffer blits. G280 uses the integrated GPU driver linked below.

The Microsoft display sample derivatives retain the MS-PL text in each driver folder. Keep those license files with the corresponding sources.

## Overview

Panel timing, DCS brightness, scanout and ACPI resources depend on the device. Choose the board branch for the display-only sources. The integrated WDDM driver is maintained with the [GPU sources](https://github.com/MeowArch-open/Meowdows_sm8650AB_GPU/tree/zorn).

### Windows cross-build

Use a case-sensitive Linux checkout, Bash, Python 3, Clang with clang-cl, LLD, llvm-dlltool and the Windows SDK/WDK 10.0.26100.0 ARM64. Point `WDK_ROOT` and `ZORN_WDK` at the kit directory containing Include and Lib. The scripts default to `/tmp/zwdk/c`. KMDF targets additionally use the 1.15 headers and ARM64 libraries. The helper applications use MinGW headers from `/usr/x86_64-w64-mingw32/include`. ASL checks require iasl.

This repository distributes source only. The build does not sign, install or flash anything. Hardware testing and signing require a separate deployment environment.
