#!/bin/bash
# Crea un .dmg de Master Check para pasarlo a otros (ejecutar DESPUES de build_mac.sh)
set -e
cd "$(dirname "$0")"

B="$HOME/Library/Caches/ChampinAudio/MasterCheck-build"
AU="$B/MasterCheck_artefacts/Release/AU/Master Check.component"
VST="$B/MasterCheck_artefacts/Release/VST3/Master Check.vst3"
[ -d "$AU" ] || { echo "Primero compila con ./build_mac.sh"; exit 1; }

OUT="dist/Master Check"
rm -rf dist
mkdir -p "$OUT"
cp -R "$AU" "$VST" "$OUT/"
codesign --force --deep -s - "$OUT/Master Check.component"
codesign --force --deep -s - "$OUT/Master Check.vst3"

cat > "$OUT/Instalar Master Check.command" <<'EOS'
#!/bin/bash
cd "$(dirname "$0")"
C=~/Library/Audio/Plug-Ins/Components
V=~/Library/Audio/Plug-Ins/VST3
mkdir -p "$C" "$V"
rm -rf "$C/Master Check.component" "$V/Master Check.vst3"
cp -R "Master Check.component" "$C/"
cp -R "Master Check.vst3" "$V/"
xattr -cr "$C/Master Check.component" "$V/Master Check.vst3"
killall -9 AudioComponentRegistrar 2>/dev/null || true
echo ""
echo "Master Check instalado. Abre (o reinicia) Logic:"
echo "Audio Units > ChampinAudio > Master Check"
echo ""
read -n 1 -s -r -p "Pulsa cualquier tecla para cerrar"
EOS
chmod +x "$OUT/Instalar Master Check.command"

cat > "$OUT/LEEME.txt" <<'EOS'
MASTER CHECK - analizador de master (Dani Tejedor)

INSTALAR
1. Doble clic en "Instalar Master Check.command".
2. Si el Mac dice que no puede verificar al desarrollador:
   Ajustes del Sistema > Privacidad y seguridad > baja hasta el aviso
   de "Instalar Master Check" y pulsa "Abrir igualmente".
   (o clic derecho sobre el archivo > Abrir)
3. Abre Logic: Audio Units > ChampinAudio > Master Check.

SI NO FUNCIONA, a mano:
- Copia "Master Check.component" en
  ~/Library/Audio/Plug-Ins/Components/   (Finder: Ir > Ir a la carpeta)
- En Terminal pega:
  xattr -cr ~/Library/Audio/Plug-Ins/Components/"Master Check.component"
- En Logic: Ajustes > Plug-in Manager > Restablecer y volver a analizar.

USO
Ponlo el ultimo en el Stereo Out, elige objetivo de LUFS y dale al Play
desde el principio del tema. "Cargar ref..." para comparar con un tema
de referencia. Funciona en Mac Apple Silicon e Intel (macOS 11 o superior).
EOS

hdiutil create -volname "Master Check" -srcfolder "$OUT" -ov -format UDZO "dist/MasterCheck.dmg" >/dev/null
echo ""
echo "Hecho: dist/MasterCheck.dmg"
open dist
