#!/bin/bash
# ─────────────────────────────────────────────────────────────────────────────
#  Volta · empaqueta el plugin en un DMG amb instal·lador (.pkg) per a Mac
#  Ús:  ./scripts/fer_dmg.sh [versió]
#  Busca Volta.component i Volta.vst3 a la carpeta build/ (CMake) o, si no hi
#  són, als que Projucer/Xcode ja ha copiat a ~/Library/Audio/Plug-Ins.
# ─────────────────────────────────────────────────────────────────────────────
set -euo pipefail
cd "$(dirname "$0")/.."
VERSION="${1:-1.2.0}"

find_bundle () {
    local name="$1"; shift
    for p in "$@"; do [ -d "$p" ] && { echo "$p"; return; }; done
    found=$(find build Builds -type d -name "$name" -path "*Release*" 2>/dev/null | head -1 || true)
    echo "$found"
}

COMP=$(find_bundle "Volta.component" "${COMP:-}" "build/Volta_artefacts/Release/AU/Volta.component" "$HOME/Library/Audio/Plug-Ins/Components/Volta.component")
VST3=$(find_bundle "Volta.vst3"      "${VST3:-}" "build/Volta_artefacts/Release/VST3/Volta.vst3"     "$HOME/Library/Audio/Plug-Ins/VST3/Volta.vst3")

[ -n "$COMP" ] || { echo "No trobo Volta.component. Compila primer el plugin (Release)."; exit 1; }
[ -n "$VST3" ] || { echo "No trobo Volta.vst3. Compila primer el plugin (Release)."; exit 1; }
echo "AU:   $COMP"
echo "VST3: $VST3"

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/au/Library/Audio/Plug-Ins/Components" "$WORK/vst3/Library/Audio/Plug-Ins/VST3" "$WORK/scripts" "$WORK/dmg"
cp -R "$COMP" "$WORK/au/Library/Audio/Plug-Ins/Components/"
cp -R "$VST3" "$WORK/vst3/Library/Audio/Plug-Ins/VST3/"

# signatura ad hoc: imprescindible perquè Logic l'obri a Apple Silicon
codesign --force --deep -s - "$WORK/au/Library/Audio/Plug-Ins/Components/Volta.component"
codesign --force --deep -s - "$WORK/vst3/Library/Audio/Plug-Ins/VST3/Volta.vst3"

# després d'instal·lar, que macOS torne a escanejar els Audio Units
cat > "$WORK/scripts/postinstall" <<'POST'
#!/bin/bash
killall -9 AudioComponentRegistrar 2>/dev/null || true
exit 0
POST
chmod +x "$WORK/scripts/postinstall"

pkgbuild --root "$WORK/au"   --identifier cat.danitejedor.volta.au   --version "$VERSION" --install-location / --scripts "$WORK/scripts" "$WORK/Volta-AU.pkg"
pkgbuild --root "$WORK/vst3" --identifier cat.danitejedor.volta.vst3 --version "$VERSION" --install-location / "$WORK/Volta-VST3.pkg"
productbuild --package "$WORK/Volta-AU.pkg" --package "$WORK/Volta-VST3.pkg" "$WORK/dmg/Instal·la Volta.pkg"

cat > "$WORK/dmg/LLEGEIX-ME.txt" <<'TXT'
VOLTA — Cambres d'eco dels Països Catalans · Dani Tejedor

CA  Fes doble clic a "Instal·la Volta.pkg". Si macOS diu que no pot verificar el
    desenvolupador: clic dret (o Ctrl+clic) > Obre > Obre. Després obre Logic:
    el trobaràs a Audio Units > ChampinAudio > Volta.
ES  Haz doble clic en "Instal·la Volta.pkg". Si macOS dice que no puede verificar al
    desarrollador: clic derecho (o Ctrl+clic) > Abrir > Abrir. Luego abre Logic:
    lo encontrarás en Audio Units > ChampinAudio > Volta.
EN  Double-click "Instal·la Volta.pkg". If macOS can't verify the developer:
    right-click (or Ctrl-click) > Open > Open. Then open Logic:
    Audio Units > ChampinAudio > Volta.
TXT

OUT="Volta-$VERSION-mac.dmg"
rm -f "$OUT"
hdiutil create -volname "Volta $VERSION" -srcfolder "$WORK/dmg" -ov -format UDZO "$OUT"
echo ""
echo "Fet: $(pwd)/$OUT"
