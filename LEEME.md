# ChampinAudio Traca · 0.1 (fase 1)

Sinte de frases para Logic Pro (AU, y VST3). Mano izquierda: acordes y carácter. Pads del Launchkey 61 MK4 (modo Drum, canal 10): frases.

- Motores: analógico virtual, cuerda pulsada (Karplus-Strong) y FM.
- 6 estilos con 8 frases cada uno + 4 fills comunes; 12 presets.
- Macros: Cos, Brillo, Moviment, Espai. Interfaz en català, castellano e inglés.

GitHub Actions (rama `traca`) compila el AU universal y deja el DMG en la rama `dist-traca`.

Compilar en el Mac a mano:

```bash
cd ~/JUCE/Traca
cmake -B build -G Xcode -DJUCE_DIR=~/JUCE/JUCE
cmake --build build --config Release --target Traca_AU
```
