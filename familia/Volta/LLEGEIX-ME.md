# VOLTA — Cambres d'eco dels Països Catalans

Reverb de cambra d'eco amb sabor vintage. Té 51 espais del Baix Maestrat, del País Valencià, de Catalunya i la Catalunya Nord, de les Illes i de l'Alguer, amb la cadena clàssica d'una cambra dels anys 50: cinta, altaveu, sala, micros, vàlvula i EQ de retorn.

AU · VST3 · Standalone · Mac (Apple Silicon i Intel) i Windows · interfície en català, castellà i anglès.

> **Novetats de la 1.2:** hi ha **22 cambres noves** (51 en total), el selector de cambres té dues maneres d'endreçar-les, **per tipus de so** (racons petits, sales i capelles, esglésies i grans naus, coves i aljubs, a l'aire lliure) i **per lloc**, i al costat de cada nom hi ha la durada de la cua. L'**Edat** ja no fa soroll quan no sona res: el soroll de cinta i el brunzit s'esvaeixen amb la cua.

> **Novetat de la 1.1: cambres calibrades amb dades reals.** Cada cambra s'ha ajustat amb la informació publicada del lloc. Tres (la Llotja, Santa Maria d'Elx i la Sala Modernista, inspirada en el Palau de la Música) reprodueixen mesures acústiques reals per bandes. La majoria fan servir mides i materials reals i un càlcul acústic calibrat, i la resta mides estimades. Un segell a la interfície indica el cas de cada cambra. Tots els detalls i les fonts són a **`CALIBRATGE.md`**. Volta no fa servir cap IR de ningú: tot és algorítmic i original.

---

## 1. Compilar-lo

### A) Amb Projucer + Xcode (com el Gesto)
1. Obre `Volta.jucer` amb Projucer.
2. Comprova que el camí global de JUCE és bo (*Projucer > Global Paths*).
3. *Save and Open in IDE* → Xcode.
4. A Xcode, tria l'esquema **Volta - All** i *Product > Scheme > Edit Scheme > Run > Build Configuration: Release*.
5. ⌘B. Xcode copia el plugin a `~/Library/Audio/Plug-Ins/`.
6. DMG: des del Terminal, a la carpeta del projecte, executa `./scripts/fer_dmg.sh`.

### B) D'una tirada (CMake)
Cal CMake (`brew install cmake`). Després, des de la carpeta del projecte:

```
./scripts/compila_mac.sh
```

L'script compila AU, VST3 i Standalone en binari universal i deixa `Volta-1.2.0-mac.dmg` a la carpeta. Si tens JUCE a `~/JUCE`, el fa servir; si no, el baixa automàticament.

### C) Amb GitHub (Mac + Windows sense compilar res)
Puja la carpeta a un repositori de GitHub (el fitxer `.github/workflows/build.yml` ja hi és). A *Actions* tens dues opcions: llançar **"Volta · compilació Mac i Windows"** a mà, o pujar una etiqueta, per exemple `v1.2.0`. En acabar, a *Artifacts* tindràs el DMG de Mac i el ZIP de Windows (VST3 + Standalone).

### Si Logic no el veu
- Executa `killall -9 AudioComponentRegistrar` al Terminal i torna a obrir Logic.
- Logic > Configuració > Plug-in Manager > *Reset & Rescan Selection*.
- El DMG no està signat amb un certificat d'Apple. La primera vegada, fes clic dret > Obre sobre el `.pkg`.

---

## 2. Com funciona

```
entrada → CINTA (predelay amb wow/flutter i saturació) → ALTAVEU → CAMBRA → MICROS → VÀLVULA → EQ → EDAT → sortida
                                                           │
                                                           └─ LA PORTA → segona sala acoblada
```

### La cambra
| Control | Què fa |
|---|---|
| **Cambra** | Tria l'espai. Cada un té una forma, uns materials i un comportament propis. |
| **Plànol** | Arrossega l'**altaveu** i el **micro**. Prop d'una paret tens més primeres reflexions; en un racó, més greu; lluny, més sala. És automatitzable. |
| **Predelay** | Retard de la cinta d'enviament (0–300 ms). |
| **Durada** | Multiplica la durada natural de la cambra (0,2x–3x). |
| **Mida** | Fa l'espai més petit o més gran (0,6x–1,6x). |
| **Porta** | Obre la porta cap a una segona sala (el pati d'armes, la cova endins, el llac Martel…). La cua passa a tenir doble pendent: primer decau la sala petita i després apareix la gran, de lluny. |
| **Ressonància** | Ressonàncies pròpies de la sala (el greu d'onada del Bufador, els modes de la Cava de Neu…) o les **campanes per simpatia** dels campanars. |
| **Nota** | Afinació de les campanes (Campanar de Benicarló i Micalet). |
| **Ambient** | So de fons del lloc: vent, mar o cova. Desconnectat per defecte. |

### La cadena
| Control | Opcions |
|---|---|
| **Altaveu** | **Ràdio** (estret i nasal), **Botzina** (mitjos punyents), **Cinema** (ple). |
| **Micro** | **Cinta** (fosc i rodó), **Vàlvules** (presència i aire), **Dinàmic** (mitjos aguts, ideal per a bateria). |
| **Cinta** | Saturació de la cinta d'enviament. |
| **Wow** | Inestabilitat de la cinta (wow i flutter). |
| **Vàlvula** | Saturació asimètrica del previ de retorn. |

### El retorn
| Control | Què fa |
|---|---|
| **Greus / Aguts** | EQ de prestatge de retorn (120 Hz / 9 kHz). |
| **Edat** | Envelleix l'equip: retalla l'amplada de banda, afegeix soroll de cinta i brunzit de 50 Hz i fa que la sala "respire". |
| **Mescla** | Sec/humit. Si el poses en un bus d'efectes, posa-la al 100 %. |
| **Sortida** | Guany final. |

Doble clic en un control el torna al valor per defecte.

---

## 3. Les 51 cambres

A la 1.2 n'hi ha 22 de noves (sales de concert, teatres, sales gòtiques, monestirs, coves i patis): les trobaràs al selector per tipus de so i per lloc, i el detall a `CALIBRATGE.md`.

**El Baix Maestrat i voltants:** El Bufador (Peníscola) · El Castell del Papa Luna · El Campanar de Benicarló · El Port de Benicarló · La Torre Badum · Santa Maria de Morella · La Caseta de Pedra Seca · Les Oliveres Mil·lenàries · La Valltorta

**País Valencià:** La Barraca · El Taronger · L'Albufera · El Riurau · La Llotja de la Seda · El Micalet · El Mercat Central · Santa Maria d'Elx · Les Coves de Sant Josep · La Cava de Neu

**Catalunya i Catalunya Nord:** Santa Maria del Mar · Sant Climent de Taüll · Les Golfes Catenàries · La Catedral del Vi · La Sala Modernista · El Canigó

**Illes Balears i l'Alguer:** La Seu de Mallorca · El Llac Subterrani · La Naveta des Tudons · Coves de Neptú

## 4. Presets (116)
- **Inici** i **27 destacats** fets a mà, un per cambra: *Llevant al Bufador*, *Papa Luna*, *Repic de Festa*, *Cantautor a la Barraca*, *Caixa a les Golfes*, *Ràdio de 1955*, *Concert al Llac*, *Gòtic Infinit*…
- **87 variants**, tres per cambra: **Veu**, **Percussió** i **Ambient**.

Surten al menú de presets de Volta (amb submenús per regió) i també al menú de presets de fàbrica de Logic. Els teus presets, desa'ls des de Logic com sempre.

---

## 5. Per a qui vulga tocar el codi
- `Source/Spaces.h`: totes les cambres. Per afegir-ne una, copia'n una i canvia mides, materials, RT, ressonàncies i Porta. Si l'afegeixes, recorda pujar `kNumSpaces` i afegir-ne el valor a `kLevelTrim` a `DSP.h`.
- `Source/Presets.h`: els presets.
- `Source/Lang.h`: tots els textos en català, castellà i anglès.
- `Source/DSP.h`: el motor (reflexions per fonts imatge, xarxa de retards de 8 línies, Porta, ressonadors, cadena vintage).
- `Tests/`: proves fora de línia (estabilitat, durades, nivells i ús de CPU). Es compilen amb `cmake -B build -DVOLTA_TESTS=ON`. `VoltaTest ir <núm. de cambra> fitxer.wav` genera la resposta impulsional d'una cambra; `t30_bandes.py` en mesura el T30 per bandes d'octava i `calcul_sabine.py` és el càlcul acústic de les cambres.

Versió 1.2.0 · © Dani Tejedor

---

Tipografies: DM Serif Display i Fira Sans (llicència SIL Open Font License, vegeu `Resources/FONTS-LLICENCIA.txt`).
