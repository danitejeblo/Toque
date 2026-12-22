#!/bin/bash
# ─────────────────────────────────────────────────────────────────────────────
#  Volta · compila AU + VST3 + Standalone (universal: Apple Silicon i Intel)
#  i fa el DMG, tot d'una tirada. Cal Xcode i CMake (brew install cmake).
#  Ús:  ./scripts/compila_mac.sh
# ─────────────────────────────────────────────────────────────────────────────
set -euo pipefail
cd "$(dirname "$0")/.."
command -v cmake >/dev/null || { echo "Falta CMake: brew install cmake"; exit 1; }

JUCE_ARG=""
for d in "$HOME/JUCE" "/Applications/JUCE" "$HOME/Documents/JUCE"; do
    [ -f "$d/CMakeLists.txt" ] && { JUCE_ARG="-DJUCE_DIR=$d"; echo "Faig servir JUCE de $d"; break; }
done

cmake -B build -G Xcode $JUCE_ARG
cmake --build build --config Release --target Volta_AU Volta_VST3 Volta_Standalone -- -quiet
./scripts/fer_dmg.sh "${1:-1.2.0}"
