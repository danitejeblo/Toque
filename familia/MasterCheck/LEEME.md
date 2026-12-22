# Master Check — analizador de máster para Logic Pro

Plugin AU (y VST3) que **no toca el audio**: mide y te dice si el tema está listo para entregar.

## Qué mide
- **Loudness EBU R128 / BS.1770-4**: integrada, short-term, momentánea, máximos y LRA
- **True peak** con sobremuestreo 4x, sample peak, **PLR** (pico/loudness)
- **Recortes**: muestras > 0 dBFS, overs intersample y tramos planos (clip duro a cualquier nivel, aunque estés en -1 dBTP)
- **Balance tonal** en tercios de octava (promedio del tema + vista en vivo), agrupado en 7 bandas
- **Referencia**: carga un WAV/AIFF/MP3/FLAC de un tema que te guste y compara balance, loudness, PLR, LRA y anchura. Se guarda dentro del proyecto de Logic
- **Estéreo**: goniómetro, correlación (en vivo, media y mínima), anchura por banda, graves en mono (<150 Hz), pérdida de nivel al sumar a mono
- **DC offset**
- **Normalización**: cuánto te bajarán Spotify, YouTube, Apple Music, Tidal, Amazon y Deezer
- **Eses / platos**: detecta picos de 5-9 kHz a lo largo del tema y te dice en qué minuto
- **Inicio y final**: silencio inicial, cortes o clics (también en medio del tema) y finales en seco
- **Línea de tiempo** con carriles de eventos (Clip, Picos, Fase, Eses, Cortes); pasa el ratón para ver los valores de cada momento
- **Escucha Mono / Side / Graves**: botones en el panel de estéreo (solo cambian lo que oyes, nunca la medición; se apagan solos en el bounce)
- **Biblioteca de referencias** común a todos tus proyectos. Si cargas varios temas a la vez se crea un **perfil de estilo** promediado
- **Checklist + veredicto**: LISTO PARA ENTREGAR / CASI LISTO / REVISAR. Toca el veredicto o cualquier fila para ver qué corregir y cómo

## Uso en Logic
1. Insértalo **el último** en el Stereo Out (después del Pro-L 2).
2. Elige el objetivo (preset o tus valores de LUFS y techo).
3. Dale al Play desde el principio y deja sonar el tema entero (con «Reset al dar Play» activado, cada Play empieza una medición nueva). Solo mide mientras el transporte está en marcha.
4. También mide durante un **bounce offline**: haz el bounce y abre el plugin al terminar.
5. «Cargar ref…» para comparar con un tema de referencia. «Capturar» guarda lo medido ahora mismo como referencia (útil para comparar dos versiones de tu máster).

La curva «guía genérica» (sin referencia) es orientativa: una caída de unos 4,5 dB/oct en vista FFT. Con una referencia real del estilo, la comparación vale mucho más.

## Instalar (opción A: en tu Mac)
1. Instala Xcode desde el App Store y ábrelo una vez.
2. En Terminal: `brew install cmake` (si no tienes Homebrew: https://brew.sh)
3. Arrastra la carpeta a Terminal tras `cd ` y ejecuta: `./build_mac.sh`
   Compila AU + VST3 universal (Apple Silicon e Intel), lo instala y lo valida con auval.

## Instalar (opción B: sin Xcode, con GitHub)
Sube la carpeta a un repositorio de GitHub. La acción `.github/workflows/build.yml` compila en un Mac de GitHub; descarga el zip en la pestaña *Actions* → *Artifacts*, descomprímelo en `~/Library/Audio/Plug-Ins/Components/` y ejecuta en Terminal:
`xattr -cr ~/Library/Audio/Plug-Ins/Components/"Master Check.component"`

En Logic: Ajustes → Plug-in Manager → «Restablecer y volver a analizar» si no aparece.
