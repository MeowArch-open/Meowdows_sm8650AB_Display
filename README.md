# Meowdows_sm8650AB_Display

Windows display-only drivers and panel control for SM8650-AB devices.

**[Redmi K80 · zorn](https://github.com/MeowArch-open/Meowdows_sm8650AB_Display/tree/zorn)** · [All branches](https://github.com/MeowArch-open/Meowdows_sm8650AB_Display/branches)

Use `git switch zorn` after cloning to get the complete device checkout. The branch includes its shared sources.

## Overview

Panel timing, DCS brightness, scanout and ACPI resources depend on the device. Choose the board branch for the display-only sources. The integrated WDDM driver is maintained with the [GPU sources](https://github.com/MeowArch-open/Meowdows_sm8650AB_GPU/tree/zorn).

This repository distributes source only. The build does not sign, install or flash anything. Hardware testing and signing require a separate deployment environment.
