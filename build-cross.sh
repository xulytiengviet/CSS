#!/usr/bin/env bash
# Cross-compile both portable Windows builds. No runtime SDK is bundled.
set -euo pipefail
cd "$(dirname "$0")"
: "${NET48_REFS:?Set NET48_REFS to the .NET Framework v4.8 reference assembly directory}"
: "${CSC_DLL:?Set CSC_DLL to the full path of Roslyn/bincore/csc.dll}"
for platform in x86 x64; do
  case "$platform" in
    x86) target=x86-windows-gnu ;;
    x64) target=x86_64-windows-gnu ;;
  esac
  out=bin/$platform
  mkdir -p "$out"
  zig c++ -target "$target" -Oz -fno-exceptions -fno-rtti -nostdlib++ -std=c++17 \
    -s -Wall -Wextra -shared keyboard.cpp -o "$out/CvnssCore.dll" -luser32
  dotnet "$CSC_DLL" -nologo -nostdlib -target:winexe -optimize+ -platform:"$platform" \
    -deterministic -out:"$out/CVNSS4.exe" -r:"$NET48_REFS/mscorlib.dll" \
    -r:"$NET48_REFS/System.dll" -r:"$NET48_REFS/System.Windows.Forms.dll" \
    -r:"$NET48_REFS/System.Drawing.dll" -win32icon:on.ico -win32manifest:app.manifest \
    -resource:on.ico,on.ico -resource:off.ico,off.ico \
    -resource:"$out/CvnssCore.dll",CvnssCore.dll Tray.cs EmbeddedCore.cs
done
