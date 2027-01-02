#!/bin/bash
# Compila Abismo y crea Abisme-1.1.0.dmg en esta misma carpeta.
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
cp -R "$ART/AU/Abisme.component"  "$STAGE/"
cp -R "$ART/VST3/Abisme.vst3"     "$STAGE/"
cp -R "$ART/Standalone/Abisme.app" "$STAGE/"

# fins a la 1.0 es deia Abismo: el mateix codi amb dos noms confondria Logic, així que l'antic s'aparta
OLD="$HOME/Library/Caches/ChampinAudio/copies-antigues"; mkdir -p "$OLD"
for f in Components/Abismo.component VST3/Abismo.vst3; do
  [ -e "$HOME/Library/Audio/Plug-Ins/$f" ] && mv "$HOME/Library/Audio/Plug-Ins/$f" "$OLD/$(date +%H%M%S)-$(basename "$f")"
  [ -e "/Library/Audio/Plug-Ins/$f" ] && echo "AVIS: hi ha un Abismo antic a /Library/Audio/Plug-Ins/$f: treu-lo a ma"
done
killall -9 AudioComponentRegistrar 2>/dev/null || true

# firma local (necesaria en Apple Silicon)
codesign --force --deep -s - "$STAGE/Abisme.component" "$STAGE/Abisme.vst3" "$STAGE/Abisme.app"

# accesos directos para instalar arrastrando
ln -s /Library/Audio/Plug-Ins/Components "$STAGE/Components (arrastra aqui el AU)"
ln -s /Library/Audio/Plug-Ins/VST3       "$STAGE/VST3 (arrastra aqui el VST3)"
ln -s /Applications                      "$STAGE/Aplicaciones"

cat > "$STAGE/LEEME.txt" <<'EOF'
ABISME - reverb de espacios imposibles (Dani Tejedor)

Instalar:
1. Arrastra Abisme.component a la carpeta "Components".
2. (Opcional) Arrastra Abisme.vst3 a "VST3" y Abisme.app a "Aplicaciones".
   Si tenias Abismo (el nombre antiguo), borra Abismo.component y Abismo.vst3.
3. Abre Logic. Si no aparece: Logic Pro > Ajustes > Plug-in Manager >
   "Restablecer y volver a escanear".

Si lo instalas en otro Mac y macOS lo bloquea, abre la Terminal y escribe:
   xattr -cr /Library/Audio/Plug-Ins/Components/Abisme.component
EOF

echo ""
echo "=== 3/3  Creando el DMG ==="
rm -f "Abisme-1.1.0.dmg"
hdiutil create -volname "Abisme" -srcfolder "$STAGE" -ov -format UDZO "Abisme-1.1.0.dmg"

echo ""
echo "LISTO: $(pwd)/Abisme-1.1.0.dmg"
open .
