# Volta 1.2 · Com s'han calibrat les cambres

Quatre cambres porten un nom propi en lloc del nom real del lloc perquè el nom real és també una institució o una marca: La Sala Modernista, La Catedral del Vi, Les Golfes Catenàries i El Llac Subterrani. A sota s'indica en quin espai s'inspira cada una.

Cada cambra porta un segell a la interfície que indica d'on surten les seues dades:

| Segell | Què vol dir |
|---|---|
| 🟢 **Mesures acústiques publicades** | El temps de reverberació per bandes s'ha ajustat a mesures reals publicades en estudis acústics. |
| 🟡 **Mides reals + càlcul acústic** | Les mides i els materials són dades publicades del lloc. El temps de reverberació s'ha calculat (Sabine + absorció de l'aire) amb un mètode calibrat amb els espais mesurats. |
| ⚪ **Mides estimades + càlcul** | No hi ha plànols ni mides publicades. Les mides són estimacions raonades i el càlcul és el mateix que als altres casos. |
| ⚪ **Espai obert: ecos del paisatge** | A l'aire lliure no hi ha cua de sala. El que compta són les reflexions del terra, de l'aigua, de les fulles i dels ecos llunyans, situats segons les distàncies del paisatge. |

## El mètode

1. **On hi ha mesures**, s'han fet servir directament: temps de reverberació a 500 Hz–1 kHz (`rt`), relació de greus (125–250 Hz, `lf`) i relació d'aguts (4 kHz, `hf`).
2. **On hi ha mides**, s'ha aplicat la fórmula de Sabine per bandes d'octava, amb coeficients d'absorció de taula per a cada material (pedra, maó, marbre, fang, canyís, aigua, vidre, obertures…) i l'absorció de l'aire. L'script és a `Tests/calcul_sabine.py`.
3. **Calibratge del mètode.** Amb els coeficients de taula, el càlcul allargava massa la reverberació dels tres edificis amb mesures conegudes. Multiplicant l'absorció de la pedra, el maó i el marbre per **2,7**, la mitjana dels tres casos coincideix amb les mesures:

   | Espai | Mesurat | Calculat amb el mètode calibrat |
   |---|---|---|
   | Llotja de la Seda | 3,1 s | 4,5 s |
   | Catedral de València | ≈ 4,7 s | 5,7 s |
   | Santa Maria d'Elx | 6,37 s | 4,5 s |

   L'error individual és d'un ±40 %. És el límit honest d'aquest mètode quan no es pot mesurar el lloc.
4. **Verificació del plugin.** S'ha mesurat el T30 per bandes d'octava de la resposta impulsional que genera Volta (`Tests/t30_bandes.py`, integració de Schroeder segons la ISO 3382) i s'ha corregit el motor perquè coincidisca amb els valors de cada cambra. Resultat amb els tres espais mesurats:

   | Espai | 125 | 250 | 500 | 1k | 2k | 4k Hz |
   |---|---|---|---|---|---|---|
   | **Santa Maria d'Elx, real** | 7,51 | 7,18 | 6,74 | 5,99 | 4,86 | 3,57 s |
   | Santa Maria d'Elx, Volta | 7,38 | 7,11 | 6,60 | 6,00 | 5,08 | 3,76 s |
   | **Palau de la Música, real** (buit, 1990) | 1,54 | 1,68 | 1,76 | 1,64 | 1,45 | 1,45 s |
   | Palau de la Música, Volta | 1,61 | 1,68 | 1,67 | 1,74 | 1,61 | 1,41 s |
   | **Llotja de la Seda, real** (mitjana) | | | 3,1 | 3,1 | | s |
   | Llotja de la Seda, Volta | 3,42 | 3,26 | 3,17 | 3,04 | 2,64 | 2,05 s |

5. **Les ressonàncies** surten de la geometria. Al Bufador, els modes de 43, 57 i 86 Hz corresponen a la secció del túnel. A la Cava de Neu, els de 29, 43 i 57 Hz són els harmònics dels 12 m de fondària. Els ecos d'aleteig (*flutter*) es calculen a partir de la distància entre parets: 14,3 ms entre els 2,45 m de la Naveta i 19 ms entre els 3,3 m interiors de la Torre Badum.

> Encara que les dades siguen reals, Volta continua sent una **evocació**. El motor reprodueix la durada, el color per bandes, la mida i les primeres reflexions de cada espai, però no la resposta exacta d'un punt concret del lloc. Per a això caldria gravar-hi la resposta impulsional.

## Cambra per cambra

RT = temps de reverberació a 500 Hz–1 kHz (amb *Durada* a 1,00x).

### El Baix Maestrat i voltants
| Cambra | Segell | RT | Dades |
|---|---|---|---|
| El Bufador | 🟡 | 1,2 s | Sistema de túnels de 65 m de llarg (real); secció d'uns 3 × 4 m (estimada); boca al mar. |
| El Castell del Papa Luna | ⚪ | 3,0 s | Voltes de canó de pedra calcària extreta del mateix penyal; alçada mitjana dels murs, 20 m. Sala de 25 × 9 × 10 m (estimada). |
| El Campanar de Benicarló | ⚪ | 0,55 s | Campanar octogonal exempt de carreus; el 4t cos té una finestra de mig punt a cada cara. Sala de campanes d'uns 5 m (estimada). Les vuit finestres obertes fan que la sala siga seca. |
| El Port de Benicarló | ⚪ espai obert | — | Aigua, cascos i ecos del moll a 180 i 410 ms. |
| La Torre Badum | 🟡 | 0,8 s | Torre circular troncocònica, 11 m d'alt, Ø 5,75 m a la base; sobre un penya-segat de ~97 m. Interior d'uns 3,3 m. |
| Santa Maria de Morella | ⚪ | 4,3 s | Tres naus i tres absis (1265–1343), cor elevat i orgue monumental. Mides estimades (40 × 22 × 18 m). |
| La Caseta de Pedra Seca | 🟡 | 0,25 s | Tipologia de barraca de secà del Maestrat: Ø ≤ 3,5 m, murs ≤ 1,5 m i falsa cúpula. És la cambra més seca de totes. |
| Les Oliveres Mil·lenàries | ⚪ espai obert | — | Dispersió entre troncs; eco del mas. |
| La Valltorta | ⚪ espai obert | — | Abric de roca (l'Abric II de la Cova dels Cavalls fa uns 10 m); eco de l'altra banda del barranc. |

### País Valencià
| Cambra | Segell | RT | Dades |
|---|---|---|---|
| La Barraca | 🟡 | 0,45 s | Murs d'atovó de 2,5 m, uns 6 m d'ample, coberta alta de canyís. El canyís absorbeix els mitjans i els aguts, però no els greus. |
| El Taronger | ⚪ espai obert | — | Fulles i paret de l'alqueria. |
| L'Albufera | ⚪ espai obert | — | L'aigua fa de mirall; ecos del canyar. |
| El Riurau | 🟡 | 0,77 s | Planta rectangular orientada al sud, amb façana d'arcs oberta (≈ 20 × 5 × 6 m). |
| La Llotja de la Seda | 🟢 | 3,1 s | Sala de Contractació: V = 12.100 m³, RT mitjà mesurat 3,1 s. |
| El Micalet | 🟡 | 1,1 s | Torre octogonal de 50,85 m (perímetre igual a l'alçada); sala de les catorze campanes amb finestrals oberts. La Porta dona a la Catedral (V = 55.924 m³, T30 ≈ 4,7 s mesurat). |
| El Mercat Central | 🟡 | 6,9 s | ~8.160 m², cúpula central de 30 m; ferro, vidre, ceràmica i pedra. Calculat amb el mercat buit. |
| Santa Maria d'Elx | 🟢 | 6,37 s | T30 mesurat per bandes (vegeu la taula de dalt); nau única amb volta de canó, creuer i cúpula. |
| Les Coves de Sant Josep | ⚪ | 1,7 s | Riu subterrani navegable de 2.750 m (800 m en barca); Llac Blau de 12 m de fondària. Secció de galeria estimada. |
| La Cava de Neu | 🟡 | 3,8 s | Cava Gran d'Agres: Ø ~15 m, 12 m de fondària, 1.960 m³, sis portes d'1,5 × 2 m. Modelada amb la cúpula original. |

### Catalunya i Catalunya Nord
| Cambra | Segell | RT | Dades |
|---|---|---|---|
| Santa Maria del Mar | 🟡 | 5,9 s | Nau central de 80 × 12 × 32 m; laterals de 6 m d'ample i 27 d'alt; amplada total de 27 m (33,5 m amb capelles); pilars cada 13 m. Volum estimat ≈ 63.000 m³. |
| Sant Climent de Taüll | ⚪ | 2,5 s | Tres naus separades per columnes, tres absis, sense finestres. Mides estimades. |
| Les Golfes Catenàries *(inspirada en les golfes de la Pedrera)* | ⚪ | 1,4 s | 270 arcs catenaris de maó; espai museïtzat. Mides estimades. |
| La Catedral del Vi *(inspirada en el celler del Pinell de Brai)* | 🟡 | 2,7 s | Quatre naus de 10 × 31,5 m (tres de celler); arcs de maó de rosca i voltes de maó de pla. Alçada estimada. |
| La Sala Modernista *(inspirada en el Palau de la Música Catalana)* | 🟢 | 1,7 s | 2.032 seients, V = 10.350 m³; mesures d'Arau-Puchades (1990, sala buida). |
| El Canigó | ⚪ espai obert | — | Ecos de la vall; la Porta dona a l'església de Sant Martí (2,4 s, mides estimades). |

### Illes Balears i l'Alguer
| Cambra | Segell | RT | Dades |
|---|---|---|---|
| La Seu de Mallorca | 🟡 | 7,8 s | 109,5 m de llarg, 33 m d'ample; nau de 19,5 m d'ample i 44 m d'alt; laterals de 10 × 30 m. Volum estimat ≈ 136.000 m³. |
| El Llac Subterrani *(inspirada en les Coves del Drac)* | 🟡 | 4,0 s | Llac Martel de 115–117 × 30 m. L'alçada de la volta (≈ 12 m) és estimada. |
| La Naveta des Tudons | 🟡 | 0,4 s | Cambra inferior de 7,45 × 2,45 × 2,25 m (eco d'aleteig a 14,3 ms); la Porta dona a la cambra superior de 7,10 × 1,90 × 0,85 m. |
| Coves de Neptú | 🟡 | 3,4 s | Llac Lamarmora d'uns 100 m de llarg i 9 m de fondària; columnes de 9 m; sala de la Reggia amb una columna de 18 m. Cova oberta al mar. |

## Les 22 cambres noves de la 1.2

Totes tenen la durada calculada amb el mateix mètode calibrat (Sabine per bandes amb la correcció de la pedra). A les sales de concert i als teatres, on el càlcul amb butaques i vellut és menys fiable, s'ha triat el valor típic d'una sala d'aquest tipus i volum; per això porten el segell ⚪ tret que les mides siguen publicades. Cap fa servir respostes impulsionals de ningú.

Nou porten un nom propi en lloc del nom de la institució: **L'Òpera Blanca** (inspirada en la Sala Principal del Palau de les Arts), **L'Ull** (la cúpula de l'Hemisfèric), **La Sala del Túria** (la Sala Iturbi del Palau de la Música de València), **El Bosc de Pedra** (la Sagrada Família), **La Caixa de Fusta** (la Sala Pau Casals de L'Auditori), **El Teatre de la Rambla** (el Liceu), **L'Amfiteatre de Montjuïc** (el Teatre Grec), **El Refugi Antiaeri** (el Refugi 307) i **La Cova del Contrabandista** (la Cova de Can Marçà).

| Cambra | Segell | RT | Dades |
|---|---|---|---|
| L'Ermita de Sant Gregori | ⚪ | 1,9 s | Nau única emblanquinada d'uns 18 × 7 × 8 m (estimada). |
| L'Arxiprestal de Vinaròs | ⚪ | 4,3 s | Nau única renaixentista amb capelles, uns 50 × 16 × 18 m (estimada). Campanes per simpatia (Fa). |
| La Pietat d'Ulldecona | ⚪ | 2,6 s | Nau gòtica estreta d'uns 25 × 8 × 10 m (estimada); aleteig a 23 ms. |
| El Monestir de la Valldigna | ⚪ | 4,5 s | Església del monestir, uns 45 × 14 × 18 m (estimada). Càlcul: 4,7 s. |
| L'Aljub del Castell | ⚪ | 3,2 s | Cisterna estucada d'uns 12 × 5 × 6 m (estimada). Càlcul: 3,8 s. Modes de 29, 34 i 57 Hz i aleteig a 29 ms (5 m). |
| L'Òpera Blanca | ⚪ | 1,4 s | Sala d'òpera en ferradura d'uns 11.000 m³ (estimat). Càlcul: 1,4 s. Hi ha estudis publicats dels paràmetres d'escena de la sala (Planells, Girón, Zamarreño et al., 2016). |
| L'Ull | ⚪ | 2,3 s | Evocació de la cúpula de formigó (Ø ~26 m, 16 m d'alt) sense el tractament acústic de la pantalla. Focus a 76 ms. |
| La Sala del Túria | ⚪ | 2,0 s | Sala de 1.781 butaques (real), volum ~15.000 m³ (estimat). Càlcul: 2,2 s. |
| El Teatre Romà de Sagunt | ⚪ espai obert | — | Càvea d'uns 90 m i mur d'escena restituït: reflexió del mur a 58 ms, ecos de la càvea a 175 i 290 ms i difracció a les grades. |
| El Teatre Principal | ⚪ | 1,2 s | Teatre de ferradura de 1832, ~7.000 m³ (estimat). Càlcul: 1,2 s. |
| El Monestir de Poblet | ⚪ | 5,6 s | Església cistercenca de tres naus, uns 85 × 22 × 21 m (estimada). Càlcul: 6,5 s. |
| El Bosc de Pedra | 🟡 | 7,5 s | Nau de 90 m de llarg i 45 m d'alt, creuer de 60 m (reals). Càlcul: 9,9 s buit; s'ha triat 7,5 s per la gent i el mobiliari. L'RWTH Aachen hi ha fet mesures (2024) que encara no són públiques. |
| El Refugi Antiaeri | ⚪ | 0,8 s | Galeries de volta d'uns 1,8 × 2,2 m (estimades); aleteig a 10,5 ms entre parets. |
| L'Amfiteatre de Montjuïc | ⚪ espai obert | — | Teatre a l'aire lliure dins una pedrera: ecos de la paret de roca a 95 i 240 ms. |
| El Claustre d'Elna | ⚪ | 0,9 s | Galeries de marbre d'uns 30 × 30 m al voltant del jardí (estimat), obert al cel. |
| La Caixa de Fusta | 🟡 | 2,1 s | Sala rectangular de 31,1 m d'ample i el doble de llarg (Arau, IOA). 2.200 butaques. Valor típic de sala simfònica d'aquest volum. |
| El Saló de Cent | ⚪ | 3,0 s | Sala de 1372 amb arcs de diafragma i embigat, uns 27 × 13 × 13 m (estimada), aforament de 250 persones. Càlcul: 3,5 s. |
| El Saló del Tinell | 🟡 | 4,2 s | 33,5 × 17 m (Enciclopèdia Catalana), uns 12 m d'alt; sis arcs de diafragma de mig punt i coberta de fusta. Càlcul: 4,2 s. |
| El Teatre de la Rambla | ⚪ | 1,3 s | Teatre d'òpera de ferradura amb cinc pisos de llotges, ~13.000 m³ (estimat). Càlcul: 1,3 s. |
| El Pati de Bellver | ⚪ | 0,9 s | Pati circular d'uns 20 m (estimat) envoltat de dos pisos d'arcs; eco circular a 58 ms. |
| La Cova del Contrabandista | ⚪ | 2,0 s | Cova de penya-segat d'uns 50 × 15 × 8 m (estimada), oberta al mar. |
| La Llotja de Palma | ⚪ | 5,0 s | Sala gòtica de columnes helicoïdals, uns 40 × 28 × 16 m (estimada). Càlcul: 6,0 s. |

Els nivells de les cambres noves s'han igualat amb el mateix soroll de prova que les altres (`Tests/`).

## Fonts

- Cerdá, Querol, Planells, Montell, Giménez et al. (UPV-UV), *Auralization of a heritage (UNESCO) civil gothic building: the Lonja de la Seda*, Forum Acusticum 2014 — https://acusvirt.upv.es/wp-content/uploads/2020/09/Lonja.pdf
- Planells, Segura, Cerdá, Cibrián, Giménez et al., *Acústica virtual patrimonial. Aplicación a la auralización del Misteri d'Elx*, Tecniacústica 2015 — https://acusvirt.upv.es/wp-content/uploads/2020/09/tecniacustica2015-Elx.pdf
- Planells et al., *Analysis of acoustic variations… Basilica de Santa María de Elche*, ICA 2016 — https://acusvirt.upv.es/wp-content/uploads/2021/02/ica2016-Elche.pdf
- Montell, Giménez, Cerdá, Segura, Cibrián, Barba, *Influencia de la localización de la fuente sonora… Catedral Metropolitana de Valencia* — https://acusvirt.upv.es/wp-content/uploads/2020/10/Influencia_Fuente.pdf
- Álvarez, Graus, Martín-Nieva, *Higini Arau-Puchades's career in Architectural Acoustics* (taules de mesures del Palau de la Música Catalana, 1981 i 1990) — https://investigacion.unirioja.es/documentos/686fa48b06ee264191ec4688/f/687f7b2906ee264191ec4f5f.pdf
- Santa Maria del Mar, dimensions — campaners.com (fitxa de la torre) i IAHC-UPC (https://iahc.upc.edu/?p=518)
- La Seu de Mallorca, dimensions — Structurae (https://structurae.net/en/structures/palma-cathedral)
- El Micalet — visitvalencia.com; campaners.com
- Torre Badum — Viquipèdia (es); comunitatvalenciana.com
- Bufador de Peníscola — showcaves.com
- Campanar de Benicarló — turismodecastellon.com
- Naveta des Tudons — Viquipèdia; ancient-history-sites.com
- Cava Gran d'Agres — Mètode; MARQ Alacant
- Coves del Drac — Viquipèdia; illesbalears.travel
- Coves de Neptú — sardegnaturismo.it; Viquipèdia
- Coves de Sant Josep — VilaWeb; comunitatvalenciana.com
- Mercat Central de València — Viquipèdia; elDiario.es
- Celler del Pinell de Brai — arquitecturacatalana.cat
- Barraques valencianes i de secà — core.ac.uk (tipologies de barraques); Rosaleny (UPV)
- Riuraus — MACMA (Marina Alta)
- Cova dels Cavalls — Museu de la Valltorta / cuevascastellon.uji.es
- Saló del Tinell, dimensions — Enciclopèdia Catalana (https://www.enciclopedia.cat/gran-enciclopedia-catalana/el-tinell)
- Saló de Cent — Ajuntament de Barcelona (aforament); Enciclopèdia Catalana, *La casa de la Ciutat de Barcelona*
- L'Auditori de Barcelona — H. Arau, *Barcelona Symphony Hall: L'Auditori*, Proceedings of the IOA
- Palau de les Arts — Planells, Girón, Zamarreño et al., *Análisis de los parámetros de escena en la Sala Principal del Palau de les Arts Reina Sofía* (2016)
- Teatre Principal de València — tesi d'acústica virtual de la UPV (riunet.upv.es)
- Teatres romans — Girón, Álvarez-Corbacho, Zamarreño, *Exploring the Acoustics of Ancient Open-Air Theatres*, Archives of Acoustics (2020)
- Sagrada Família — RWTH Aachen, *Acoustic investigations at Sagrada Familia* (2024)
- Palau de la Música de València — palauvalencia.com (aforament de la Sala Iturbi)

## Com millorar-ho encara més

Allò que de veritat faria fidel una cambra seria una **resposta impulsional gravada al lloc**. Amb un escombrat sinusoïdal, un altaveu i un parell de micros n'hi ha prou: en traiem el T30 per bandes i les primeres reflexions reals i ajustem la cambra. Les candidates més evidents, per proximitat, són el Campanar de Benicarló, el castell de Peníscola, la Torre Badum i Santa Maria de Morella.
