#!/bin/bash
# ChampinAudio Blau — compila el plugin (AU + VST3) i crea el DMG.
# Ús: doble clic a «Compila Blau.command» (fa el Projucer i després crida aquest script)
set -e
cd "$(dirname "$0")"

NAME="Blau"
VER="1.1.0"
PROJ="Builds/MacOSX/${NAME}.xcodeproj"
BUILD="Builds/MacOSX/build/Release"

if [ ! -d "$PROJ" ]; then
  echo "No trobo $PROJ. Obre Blau.jucer amb Projucer i fes File > Save Project."
  exit 1
fi

echo "==> Compilant el plugin (Release, universal)…"
xcodebuild -project "$PROJ" -target "${NAME} - All" -configuration Release build -quiet

AU="$BUILD/${NAME}.component"
VST3="$BUILD/${NAME}.vst3"
[ -d "$AU" ] || { echo "No trobo $AU"; exit 1; }

echo "==> Instal·lant i validant l'AU…"
mkdir -p ~/Library/Audio/Plug-Ins/Components ~/Library/Audio/Plug-Ins/VST3
rm -rf ~/Library/Audio/Plug-Ins/Components/${NAME}.component
cp -R "$AU" ~/Library/Audio/Plug-Ins/Components/
codesign --force --deep --sign - ~/Library/Audio/Plug-Ins/Components/${NAME}.component
if [ -d "$VST3" ]; then
  rm -rf ~/Library/Audio/Plug-Ins/VST3/${NAME}.vst3
  cp -R "$VST3" ~/Library/Audio/Plug-Ins/VST3/
  codesign --force --deep --sign - ~/Library/Audio/Plug-Ins/VST3/${NAME}.vst3
fi
killall -9 AudioComponentRegistrar 2>/dev/null || true
auval -v aufx Blau Chmp | tail -3 || echo "(auval ha donat avís: revisa-ho abans de repartir-lo)"

STAGE="$(mktemp -d)/${NAME}"
mkdir -p "$STAGE"
cp -R "$AU" "$STAGE/"
[ -d "$VST3" ] && cp -R "$VST3" "$STAGE/"
codesign --force --deep --sign - "$STAGE/${NAME}.component"
[ -d "$STAGE/${NAME}.vst3" ] && codesign --force --deep --sign - "$STAGE/${NAME}.vst3"

cat > "$STAGE/Instal·la Blau.command" <<'INSTALL'
#!/bin/bash
cd "$(dirname "$0")"
echo "Instal·lant ChampinAudio Blau…"
mkdir -p ~/Library/Audio/Plug-Ins/Components ~/Library/Audio/Plug-Ins/VST3
rm -rf ~/Library/Audio/Plug-Ins/Components/Blau.component ~/Library/Audio/Plug-Ins/VST3/Blau.vst3
cp -R Blau.component ~/Library/Audio/Plug-Ins/Components/
[ -d Blau.vst3 ] && cp -R Blau.vst3 ~/Library/Audio/Plug-Ins/VST3/
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Blau.component 2>/dev/null
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Blau.vst3 2>/dev/null
killall -9 AudioComponentRegistrar 2>/dev/null
echo ""
echo "Fet! Obre Logic: Audio Units > ChampinAudio > Blau (a la pista de guitarra, en mono o estèreo)."
echo "Ja pots tancar aquesta finestra."
INSTALL
chmod +x "$STAGE/Instal·la Blau.command"
cp "LLEGEIX-ME.txt" "$STAGE/"
cp "Per a beta testers.txt" "$STAGE/"

OUT="${NAME}-${VER}.dmg"
rm -f "$OUT"
hdiutil create -volname "ChampinAudio $NAME" -srcfolder "$STAGE" -ov -format UDZO "$OUT" >/dev/null
echo "==> Fet: $(pwd)/$OUT"
DEST="$HOME/Desktop/ChampinAudio Plugins/${NAME}"
if [ -d "$HOME/Desktop/ChampinAudio Plugins" ]; then
  mkdir -p "$DEST" && cp "$OUT" "Per a beta testers.txt" "$DEST/" && echo "==> Còpia a: $DEST/$OUT"
fi
