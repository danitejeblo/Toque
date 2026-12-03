# ChampinAudio Veu

Cadena de voz completa para Logic Pro (AU) y VST3.

```
Entrada → Neteja → De-esser → Suau → Comp FET ⇄ Comp òptic → Saturació → Color → Doblador → Eco → Espai → Límit
```

| Módulo | Qué hace |
|---|---|
| **Neteja** | Paso alto 12/24 dB, puerta/expansor, dos cortes quirúrgicos (barro, nasalidad, dureza) |
| **De-esser** | Banda partida (Linkwitz-Riley) o banda ancha, con escucha |
| **Suau** | Supresor dinámico de resonancias por STFT (estilo soothe): profundidad, afilado, selectividad, rango, ataque/relajación, mezcla y delta |
| **Comp FET** | Rápido, agarra picos, color armónico que crece con la reducción, paralelo |
| **Comp òptic** | Nivelador con relajación dependiente del programa (modo compresión/limitación) |
| | El orden FET → Òptic se puede invertir |
| **Saturació** | Cinta, Vàlvula, Consola, Crunch; sobremuestreo x2 y nivel autocompensado; tono y mezcla |
| **Color** | Estante grave, cuerpo, presencia, aire y techo |
| **Doblador** | Dos copias desafinadas, retardo y anchura |
| **Eco** | Slap / estéreo / ping-pong, sincronizado a Logic, filtrado, ducking y envío a la reverb |
| **Espai** | Reverb FDN propia: Placa, Sala, Hall, Cambra, Ambient; pre-delay, amortiguación, corte grave, modulación, ducking |
| **Límit** | Limitador con anticipación, techo, ganancia y mezcla global (paralelo de toda la cadena) |

Extras: 50 presets en 11 categorías, presets propios (`~/Music/ChampinAudio/Veu/Presets`),
comparación A/B, **Aprender nivel** (ajusta la entrada a −18 dBFS RMS para que los presets
respondan igual), medidores, curvas y visualizaciones por módulo, interfaz en castellano, català e inglés.

Latencia fija ≈ 45 ms a 48 kHz (la compensa Logic). Para grabar a través del plugin, apágalo o usa
el modo de baja latencia de Logic.

## Compilar

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Veu_AU Veu_VST3
```

Pruebas offline: `cmake -B build -DVEU_TESTS=ON && cmake --build build --target VeuTest`.
El DMG para Mac lo genera GitHub Actions (`.github/workflows/build-veu.yml`) y lo publica en la rama `dist-veu`.
