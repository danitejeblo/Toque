#!/bin/bash
# Compila Master Check (AU + VST3) y lo instala para Logic.
# Requisitos: Xcode (App Store) y CMake  ->  brew install cmake
set -e
cd "$(dirname "$0")"
B="$HOME/Library/Caches/ChampinAudio/MasterCheck-build"   # fora de la carpeta amb espais i parèntesis
command -v cmake >/dev/null || { echo "Falta CMake. Instálalo con: brew install cmake"; exit 1; }
xcode-select -p >/dev/null 2>&1 || { echo "Falta Xcode / Command Line Tools: xcode-select --install"; exit 1; }

cmake -S . -B "$B" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build "$B" --target MasterCheck_AU MasterCheck_VST3 -j "$(sysctl -n hw.ncpu)"

AU="$B/MasterCheck_artefacts/Release/AU/Master Check.component"
VST="$B/MasterCheck_artefacts/Release/VST3/Master Check.vst3"
mkdir -p ~/Library/Audio/Plug-Ins/Components ~/Library/Audio/Plug-Ins/VST3
rm -rf ~/Library/Audio/Plug-Ins/Components/"Master Check.component" ~/Library/Audio/Plug-Ins/VST3/"Master Check.vst3"
cp -R "$AU" ~/Library/Audio/Plug-Ins/Components/
cp -R "$VST" ~/Library/Audio/Plug-Ins/VST3/
codesign --force --deep -s - ~/Library/Audio/Plug-Ins/Components/"Master Check.component"
killall -9 AudioComponentRegistrar 2>/dev/null || true
auval -v aufx Mchk Dtej | tail -3
echo ""
echo "Listo. Abre Logic: Master Check aparece en Audio Units > ChampinAudio."
