# Meowdows_sm8650AB_Display

Windows display-only drivers and panel control for SM8650-AB devices.

## Redmi K80 · zorn

D155 is the final standalone display-only driver. It includes the scanout bridge, panel brightness, timing and framebuffer blits. Run `bash build.sh` for the host panel checks and the unsigned `driver/zdod155.sys`. The matching INF and ZRN0155 ACPI fragment are in `driver/`. On a G280 system use the integrated GPU driver instead. The two drivers target different firmware profiles.

The driver retains Microsoft's sample notices and [MS-PL license](driver/LICENSE).

## Overview

Panel timing, DCS brightness, scanout and ACPI resources depend on the device. Choose the board branch for the display-only sources. The integrated WDDM driver is maintained with the [GPU sources](https://github.com/MeowArch-open/Meowdows_sm8650AB_GPU/tree/zorn).

### Windows cross-build

Use a case-sensitive Linux checkout, Bash, Python 3, Clang with clang-cl, LLD, llvm-dlltool and the Windows SDK/WDK 10.0.26100.0 ARM64. Point `WDK_ROOT` and `ZORN_WDK` at the kit directory containing Include and Lib. The scripts default to `/tmp/zwdk/c`. KMDF targets additionally use the 1.15 headers and ARM64 libraries. The helper applications use MinGW headers from `/usr/x86_64-w64-mingw32/include`. ASL checks require iasl.

This repository distributes source only. The build does not sign, install or flash anything. Hardware testing and signing require a separate deployment environment.
