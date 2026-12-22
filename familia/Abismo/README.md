# ABISMO — reverb de espacios imposibles

Plugin AU / VST3 / Standalone (JUCE 8) para Logic Pro. Algoritmo propio inspirado en el
carácter de las reverbs "infinitas" tipo Blackhole: espacios enormes, gravedad invertida,
modulación espesa y congelación.

## Compilar en el Mac (M3 Pro)

Necesitas Xcode y CMake (`brew install cmake`).

```bash
cd Abismo
cmake -B build -G Xcode                      # descarga JUCE 8.0.4 automáticamente
# o, si ya tienes JUCE:  cmake -B build -G Xcode -DJUCE_PATH=~/JUCE
cmake --build build --config Release
```

Al terminar, el AU se copia solo a `~/Library/Audio/Plug-Ins/Components/Abismo.component`.

Validar el AU (Logic lo hace también al abrirse):

```bash
auval -v aufx Absm Dtej
```

Si Logic no lo ve: Logic Pro > Ajustes > Plug-in Manager > "Restablecer y volver a escanear".

## Controles

| Control | Qué hace |
|---|---|
| **Gravedad** (-100…+100) | Positiva: más difusión y densidad. Negativa: la reverb entra en crescendo (swell invertido) y la cola se acorta para que se oiga la subida. |
| **Tamaño** | Escala todas las líneas del tanque (×0,25 a ×4,5). Moverlo en directo produce glides de afinación, como en las grandes reverbs algorítmicas. |
| **Cola** | Tiempo de decaimiento: de 0,3 s a 60 s. |
| **Mezcla** | Seco / húmedo. |
| **Pre-delay** | Hasta 2 s. |
| **Mod prof. / Mod vel.** | Modulación de las 8 líneas (chorus interno). |
| **Graves / Agudos** | Filtros dentro del lazo: recortan graves y agudos de la cola en cada vuelta. |
| **Anchura** | Mid/side de la señal húmeda (0–150 %). |
| **Salida** | Ganancia final. |
| **∞ Infinito** | Congela la cola: realimentación 1, entrada cerrada, sin pérdidas. |

Doble clic en cualquier knob = valor por defecto. Todo es automatizable en Logic.

## Arquitectura (Source/AbismoReverb.h)

Pre-delay → swell de 24 taps (gravedad negativa) → 4 allpass de difusión →
FDN de 8 líneas con matriz Hadamard, modulación, allpass interno y filtros en el lazo →
salida estéreo con anchura. El DSP está en un solo archivo sin dependencias de JUCE.

## Recetas para empezar

- **Pad infinito**: Tamaño 90, Cola 95, Mod prof. 50, Mezcla 100, Infinito al final de la frase.
- **Swell al revés**: Gravedad −80, Tamaño 70, Cola 50, Pre-delay 0.
- **Catedral oscura**: Tamaño 100, Cola 85, Agudos 3 kHz, Graves 150 Hz, Anchura 130.
