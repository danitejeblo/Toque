# ChampinAudio Toque · v2.0

Canal todo en uno para guitarra flamenca (VST3 para Cakewalk / Windows; AU y VST3 en Mac).

## Cadena

1. **Envolvente** – *Ataque* y *Sostén* de cada nota.
2. **Uña** – sube o suaviza sólo el chasquido agudo del ataque, sin tocar el cuerpo.
3. **Compresión** – *Apretar*. El detector ignora los graves (pulgar y golpe no la hacen bombear), deja pasar la uña con ataque lento y suelta rápido tras notas sueltas y despacio en rasgueos sostenidos.
4. **Saturación por épocas** – *Pizarra 1930* (banda estrecha de disco antiguo), *Cinta 1975* (graves con cuerpo, agudos redondos), *Válvula* (armónicos pares). *Calor* a 0 = limpio.
5. **Excitador** – *Brillo*: armónicos nuevos sólo por encima de ~3 kHz.
6. **Cuerdas simpáticas** – seis cuerdas virtuales que vibran por simpatía, afinadas al toque: por arriba (Mi), por medio (La), taranta, granaína, minera y rondeña. Cuando tocas una nota del acorde, resuenan.
7. **Espacio** – dos salas a elegir (*Tablao, Patio andaluz, Cueva del Sacromonte, Placa 70s, Teatro, Mezquita*) y el deslizador **Viaje** para mezclarlas o pasar de una a otra.
   - **Respiro**: la sala se aparta mientras tocas y florece en los silencios (picados claros, finales con aire).
8. **Duende** – un solo mando que empuja a la vez el sostén, la uña, la compresión, el calor, el brillo, las simpáticas y la sala.

Presets: Neutro, Natural, Bulerías al frente, Picado cristalino, Concierto, Sacromonte, Disco antiguo, Granaína nocturna y Mucho duende.

Sin latencia: se puede monitorizar grabando. Interfaz en castellano, català e inglés.

## Versiones anteriores (incluidas para comparar)

El instalador pone también dos plugins aparte, para probarlos al lado de Toque:

- **Toque Tecnica** (v1.0): reconoce la técnica nota a nota (golpe, rasgueo, picado, alzapúa, trémolo, arpegio) y procesa cada una con 6 controles propios. ~23 ms de latencia.
- **Toque Rueda** (v1.1): la misma detección, pero con una sola rueda por técnica.

La detección sólo está ajustada con guitarras sintéticas: con guitarra real puede fallar, sobre todo en rasgueo y trémolo.

## Compilar para Windows (Cakewalk)

1. Sube esta carpeta a un repositorio de GitHub (rama `main`).
2. GitHub Actions compila solo (pestaña *Actions* → "Toque Windows").
3. Descarga **Toque-Instalador-Windows**, instálalo y en Cakewalk ve a *Edit → Preferences → File → VST Settings* y pulsa **Scan**.

## Compilar en Mac (AU + VST3)

```bash
cd ~/JUCE/Toque
cmake -B build -G Xcode -DJUCE_DIR=~/JUCE/JUCE
cmake --build build --config Release
```
