#!/bin/bash
# ChampinAudio Mascletà — compila (AU + VST3), l'instal·la en aquest Mac i crea el DMG amb l'instal·lador .pkg
set -e
cd "$(dirname "$0")"
NAME="Mascleta"; SHOW="Mascletà"; ID="mascleta"; VER="1.2.0"
PROJ="Builds/MacOSX/${NAME}.xcodeproj"; BUILD="Builds/MacOSX/build/Release"
[ -d "$PROJ" ] || { echo "No trobo $PROJ (cal passar abans pel Projucer)"; exit 1; }

echo "==> Compilant (Release, universal)…"
xcodebuild -project "$PROJ" -target "${NAME} - All" -configuration Release build -quiet
AU="$BUILD/${NAME}.component"; VST3="$BUILD/${NAME}.vst3"
[ -d "$AU" ] || { echo "No trobo $AU"; exit 1; }
codesign --force --deep --sign - "$AU"; [ -d "$VST3" ] && codesign --force --deep --sign - "$VST3"

echo "==> Instal·lant en aquest Mac i validant l'AU…"
mkdir -p ~/Library/Audio/Plug-Ins/Components ~/Library/Audio/Plug-Ins/VST3
rm -rf ~/Library/Audio/Plug-Ins/Components/${NAME}.component ~/Library/Audio/Plug-Ins/VST3/${NAME}.vst3
cp -R "$AU" ~/Library/Audio/Plug-Ins/Components/; [ -d "$VST3" ] && cp -R "$VST3" ~/Library/Audio/Plug-Ins/VST3/
killall -9 AudioComponentRegistrar 2>/dev/null || true
auval -v aufx Masc Chmp | tail -3 || echo "(auval ha donat avís)"

echo "==> Instal·lador .pkg…"
W="$(mktemp -d)"; R="$W/root"; S="$W/scripts"
mkdir -p "$R/Library/Audio/Plug-Ins/Components" "$R/Library/Audio/Plug-Ins/VST3" "$S" "$W/dmg"
cp -R "$AU" "$R/Library/Audio/Plug-Ins/Components/"; [ -d "$VST3" ] && cp -R "$VST3" "$R/Library/Audio/Plug-Ins/VST3/"
cat > "$S/postinstall" <<'POST'
#!/bin/bash
U=$(stat -f%Su /dev/console 2>/dev/null); H=$(dscl . -read /Users/"$U" NFSHomeDirectory 2>/dev/null | awk '{print $2}')
if [ -n "$H" ]; then
  BK="$H/Library/Caches/ChampinAudio/copies-antigues"; mkdir -p "$BK"
  for f in "Components/Mascleta.component" "VST3/Mascleta.vst3"; do
    [ -e "$H/Library/Audio/Plug-Ins/$f" ] && rm -rf "$BK/$(basename "$f")" && mv "$H/Library/Audio/Plug-Ins/$f" "$BK/"
  done
  chown -R "$U" "$H/Library/Caches/ChampinAudio" 2>/dev/null
fi
killall -9 AudioComponentRegistrar 2>/dev/null
exit 0
POST
chmod +x "$S/postinstall"
pkgbuild --analyze --root "$R" "$W/comp.plist" >/dev/null
i=0; while /usr/libexec/PlistBuddy -c "Print :$i" "$W/comp.plist" >/dev/null 2>&1; do
  /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" "$W/comp.plist" 2>/dev/null || /usr/libexec/PlistBuddy -c "Add :$i:BundleIsRelocatable bool false" "$W/comp.plist"; i=$((i+1)); done
pkgbuild --root "$R" --component-plist "$W/comp.plist" --identifier "com.champinaudio.$ID" --version "$VER" --install-location / --scripts "$S" "$W/$ID.pkg" >/dev/null
productbuild --identifier "com.champinaudio.$ID.installer" --version "$VER" --package "$W/$ID.pkg" "$W/dmg/Instal·la $SHOW.pkg" >/dev/null
cp "LLEGEIX-ME.txt" "$W/dmg/" 2>/dev/null || true
[ -f "Para beta testers.txt" ] && cp "Para beta testers.txt" "$W/dmg/"

OUT="${NAME}-${VER}.dmg"; rm -f "$OUT"
hdiutil create -volname "ChampinAudio $SHOW" -srcfolder "$W/dmg" -ov -format UDZO "$OUT" >/dev/null
echo "==> Fet: $(pwd)/$OUT"
D="$HOME/Desktop/ChampinAudio Plugins/$SHOW"
if [ -d "$HOME/Desktop/ChampinAudio Plugins" ]; then
  mkdir -p "$D" && cp -f "$OUT" "$D/ChampinAudio-$SHOW-$VER-Mac.dmg" && [ -f "Para beta testers.txt" ] && cp -f "Para beta testers.txt" "$D/"
  echo "==> Còpia a: $D/$OUT"
fi
