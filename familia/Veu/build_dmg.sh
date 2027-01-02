#!/bin/bash
# Compila Veu en Release i crea Veu-<versió>.dmg llest per repartir.
# Ús: obre Veu.jucer amb Projucer, fes "Save Project" una vegada, i després:
#     ./build_dmg.sh
set -e
cd "$(dirname "$0")"

NAME="Veu"
VER="2.3.1"
PROJ="Builds/MacOSX/${NAME}.xcodeproj"
BUILD="Builds/MacOSX/build/Release"

if [ ! -d "$PROJ" ]; then
  echo "No trobe $PROJ. Obre Veu.jucer amb Projucer i fes File > Save Project."
  exit 1
fi

echo "==> Compilant (Release, universal: Apple Silicon + Intel)…"
xcodebuild -project "$PROJ" -target "${NAME} - All" -configuration Release build -quiet

AU="$BUILD/${NAME}.component"
VST3="$BUILD/${NAME}.vst3"
[ -d "$AU" ] || { echo "No trobe $AU"; exit 1; }

echo "==> Validant l'AU…"
cp -R "$AU" ~/Library/Audio/Plug-Ins/Components/ 2>/dev/null || true
killall -9 AudioComponentRegistrar 2>/dev/null || true
auval -v aufx VeuC Chmp | tail -3 || echo "(auval ha donat avís: revisa-ho abans de repartir-lo)"

STAGE="$(mktemp -d)/${NAME}"
mkdir -p "$STAGE"
cp -R "$AU" "$STAGE/"
[ -d "$VST3" ] && cp -R "$VST3" "$STAGE/"

# Signatura ad hoc (sense compte de desenvolupador) perquè funcione en altres Macs
codesign --force --deep --sign - "$STAGE/${NAME}.component"
[ -d "$STAGE/${NAME}.vst3" ] && codesign --force --deep --sign - "$STAGE/${NAME}.vst3"

cat > "$STAGE/Instal·la Veu.command" <<'INSTALL'
#!/bin/bash
cd "$(dirname "$0")"
echo "Instal·lant ChampinAudio Veu…"
mkdir -p ~/Library/Audio/Plug-Ins/Components ~/Library/Audio/Plug-Ins/VST3
rm -rf ~/Library/Audio/Plug-Ins/Components/Veu.component ~/Library/Audio/Plug-Ins/VST3/Veu.vst3
cp -R Veu.component ~/Library/Audio/Plug-Ins/Components/
[ -d Veu.vst3 ] && cp -R Veu.vst3 ~/Library/Audio/Plug-Ins/VST3/
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Veu.component 2>/dev/null
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Veu.vst3 2>/dev/null
killall -9 AudioComponentRegistrar 2>/dev/null
echo ""
echo "Fet! Obre Logic: Audio Units > ChampinAudio > Veu."
echo "Ja pots tancar aquesta finestra."
INSTALL
chmod +x "$STAGE/Instal·la Veu.command"
cp "LLEGEIX-ME.txt" "$STAGE/"

OUT="ChampinAudio-${NAME}-${VER}-Mac.dmg"
rm -f "$OUT"
hdiutil create -volname "$NAME" -srcfolder "$STAGE" -ov -format UDZO "$OUT" >/dev/null
echo "==> Fet: $OUT"
