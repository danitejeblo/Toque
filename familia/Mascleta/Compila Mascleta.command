#!/bin/bash
cd "$(dirname "$0")"
exec > >(tee build.log) 2>&1
echo "== Projucer: generant el projecte d'Xcode"
../Projucer.app/Contents/MacOS/Projucer --resave Mascleta.jucer || { echo "FAILED: projucer"; exit 1; }
echo "== Compilant i fent el DMG"
bash ./build_dmg.sh
echo "FINISHED: $?"
