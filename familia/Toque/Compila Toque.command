#!/bin/bash
# Compila Toque des d'aquesta carpeta (sense GitHub) i deixa el DMG a l'Escriptori.
cd "$(dirname "$0")"
exec > >(tee build.log) 2>&1
B="$HOME/Library/Caches/ChampinAudio/Toque-local"
STAGE="$B/dmg/Toque"
/opt/homebrew/bin/cmake -S . -B "$B" -G Xcode -DJUCE_DIR="$(cd .. && pwd)" -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" || { echo "FAILED: configure"; exit 1; }
/opt/homebrew/bin/cmake --build "$B" --config Release --target Toque_AU Toque_VST3 -- -quiet || { echo "FAILED: build"; exit 1; }
ART="$B/Toque_artefacts/Release"
rm -rf "$B/dmg"; mkdir -p "$STAGE"
cp -R "$ART/AU/Toque.component" "$ART/VST3/Toque.vst3" "$STAGE/"
codesign --force --deep -s - "$STAGE/Toque.component" "$STAGE/Toque.vst3"
cat > "$STAGE/Instala Toque.command" <<'INST'
#!/bin/bash
cd "$(dirname "$0")"
mkdir -p ~/Library/Audio/Plug-Ins/Components ~/Library/Audio/Plug-Ins/VST3
rm -rf ~/Library/Audio/Plug-Ins/Components/Toque.component ~/Library/Audio/Plug-Ins/VST3/Toque.vst3
cp -R Toque.component ~/Library/Audio/Plug-Ins/Components/
cp -R Toque.vst3 ~/Library/Audio/Plug-Ins/VST3/
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Toque.component ~/Library/Audio/Plug-Ins/VST3/Toque.vst3 2>/dev/null
killall -9 AudioComponentRegistrar 2>/dev/null
echo "Hecho. Abre tu DAW: Audio Units > ChampinAudio > Toque."
INST
chmod +x "$STAGE/Instala Toque.command"
OUT="ChampinAudio-Toque-2.1.0-Mac.dmg"; rm -f "$OUT"
hdiutil create -volname "Toque" -srcfolder "$STAGE" -ov -format UDZO "$OUT" >/dev/null
# instal·la-ho també en aquest Mac i deixa'l a l'Escriptori
rm -rf ~/Library/Audio/Plug-Ins/Components/Toque.component ~/Library/Audio/Plug-Ins/VST3/Toque.vst3
cp -R "$STAGE/Toque.component" ~/Library/Audio/Plug-Ins/Components/; cp -R "$STAGE/Toque.vst3" ~/Library/Audio/Plug-Ins/VST3/
auval -v aufx Toqu Chmp 2>&1 | tail -2
D="$HOME/Desktop/ChampinAudio Plugins"
[ -f "$D/Toque/$OUT" ] && mv -f "$D/Toque/$OUT" "$D/_Versions anteriors/ChampinAudio-Toque-2.1.0-Mac-abans-22dec.dmg"
cp -f "$OUT" "$D/Toque/"; cp -f "Para beta testers.txt" "$D/Toque/"
echo "FINISHED: 0"
