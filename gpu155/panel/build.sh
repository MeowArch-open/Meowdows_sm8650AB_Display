#!/bin/bash
set -eu
cd "$(dirname "$0")"
k=${WDK_ROOT:-/tmp/zwdk/c}
i=$k/Include/10.0.26100.0
l=$k/Lib/10.0.26100.0/km/ARM64
python ../../display/runtime/overlay15.py "$k" >overlay.json
ln -sf bdd.hxx BDD.hxx
ln -sf bdd_errorlog.hxx BDD_ErrorLog.hxx
clang-cl /clang:-ivfsoverlay /clang:overlay.json /clang:-Wno-nonportable-include-path /clang:-Wno-invalid-token-paste --target=aarch64-pc-windows-msvc /c /O2 /Zl /kernel /GR- /GS /D_ARM64_ /DARM64 /D_KERNEL_MODE /DNTDDI_VERSION=0x0A00000C /D_WIN32_WINNT=0x0A00 /I"$i/km" /I"$i/shared" /I"$i/km/crt" /I"$i/um" *.cxx
lld-link /tsaware:no /driver /release /subsystem:native,10.00 /machine:arm64 /entry:GsDriverEntry /nodefaultlib /out:zdod155.sys *.obj /libpath:"$l" displib.lib ntoskrnl.lib libcntpr.lib hal.lib ntstrsafe.lib bufferoverflowfastfailk.lib
