#!/bin/bash
# Compila Abismo y crea Abismo-1.0.dmg en esta misma carpeta.
# Uso:  bash crear_dmg.sh
set -e
cd "$(dirname "$0")"
B="$HOME/Library/Caches/ChampinAudio/Abismo-build"   # fora de la carpeta amb espais i parèntesis

echo ""
echo "=== 1/3  Compilando Abismo (tarda unos minutos) ==="
cmake -B "$B" -G Xcode
cmake --build "$B" --config Release

ART="$B/Abismo_artefacts/Release"
STAGE="$B/dmg"

echo ""
echo "=== 2/3  Preparando el contenido del DMG ==="
rm -rf "$STAGE"
mkdir -p "$STAGE"
cp -R "$ART/AU/Abismo.component"  "$STAGE/"
cp -R "$ART/VST3/Abismo.vst3"     "$STAGE/"
cp -R "$ART/Standalone/Abismo.app" "$STAGE/"

# firma local (necesaria en Apple Silicon)
codesign --force --deep -s - "$STAGE/Abismo.component" "$STAGE/Abismo.vst3" "$STAGE/Abismo.app"

# accesos directos para instalar arrastrando
ln -s /Library/Audio/Plug-Ins/Components "$STAGE/Components (arrastra aqui el AU)"
ln -s /Library/Audio/Plug-Ins/VST3       "$STAGE/VST3 (arrastra aqui el VST3)"
ln -s /Applications                      "$STAGE/Aplicaciones"

cat > "$STAGE/LEEME.txt" <<'EOF'
ABISMO - reverb de espacios imposibles (Dani Tejedor)

Instalar:
1. Arrastra Abismo.component a la carpeta "Components".
2. (Opcional) Arrastra Abismo.vst3 a "VST3" y Abismo.app a "Aplicaciones".
3. Abre Logic. Si no aparece: Logic Pro > Ajustes > Plug-in Manager >
   "Restablecer y volver a escanear".

Si lo instalas en otro Mac y macOS lo bloquea, abre la Terminal y escribe:
   xattr -cr /Library/Audio/Plug-Ins/Components/Abismo.component
EOF

echo ""
echo "=== 3/3  Creando el DMG ==="
rm -f "Abismo-1.0.dmg"
hdiutil create -volname "Abismo" -srcfolder "$STAGE" -ov -format UDZO "Abismo-1.0.dmg"

echo ""
echo "LISTO: $(pwd)/Abismo-1.0.dmg"
open .
