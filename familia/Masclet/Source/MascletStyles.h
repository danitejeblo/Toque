// ChampinAudio Masclet — estils: cada fila és una veu, i qualsevol veu es pot agafar de qualsevol estil
#pragma once
#include "MascletDsp.h"

namespace masclet
{
struct T3 { const char* ca; const char* es; const char* en; };
inline constexpr std::array<T3, numVoices> kVoiceNames {{ { "Bombo", "Bombo", "Kick" }, { "Caixa", "Caja", "Snare" }, { "Toms", "Toms", "Toms" }, { "Clap", "Clap", "Clap" },
                                                          { "Xarles", "Charles", "Hi-hat" }, { "Plats", "Platos", "Cymbals" }, { "Barregeta", "Barregeta", "Barregeta" } }};
inline constexpr std::array<const char*, numVoices> kVoiceIds { "bombo", "caixa", "toms", "clap", "xarles", "plats", "barregeta" };

inline constexpr std::array<T3, numInvents> kInventNames {{ { "\xe2\x80\x94", "\xe2\x80\x94", "\xe2\x80\x94" }, { "Rebot", "Rebote", "Bounce" }, { "Redoble", "Redoble", "Roll" }, { "Gola", "Garganta", "Throat" }, { "Trenca", "Rompe", "Crush" },
    { "Anell", "Anillo", "Ring" }, { "Boomerang", "Bumer\xc3\xa1n", "Boomerang" }, { "Mareig", "Mareo", "Seasick" }, { "Arcade", "Arcade", "Arcade" }, { "Escala", "Escala", "Scale" }, { "Corda", "Cuerda", "String" }, { "Gir", "Giro", "Spin" }, { "Atzar", "Azar", "Chance" } }};
inline constexpr std::array<T3, numInvents> kInventWhat {{ { "", "", "" },
    { "Rebota com una pilota, cada cop m\xc3\xa9s de pressa", "Rebota como una pelota, cada vez m\xc3\xa1s r\xc3\xa1pido", "Bounces like a ball, faster and faster" },
    { "El cop es converteix en un redoble", "El golpe se convierte en un redoble", "The hit becomes a roll" },
    { "Una veu a dins: u, a, i", "Una voz dentro: u, a, i", "A voice inside: oo, ah, ee" },
    { "Consola vella: menys bits i menys mostres", "Consola vieja: menos bits y menos muestras", "Old console: fewer bits and samples" },
    { "Modulaci\xc3\xb3 en anell: robot i metall", "Modulaci\xc3\xb3n en anillo: robot y metal", "Ring modulation: robot and metal" },
    { "A mig cam\xc3\xad, el so torna enrere", "A medio camino, el sonido vuelve atr\xc3\xa1s", "Halfway through, the sound comes back" },
    { "El to puja i baixa com una barca", "El tono sube y baja como una barca", "Pitch sways like a boat" },
    { "Arpegi de videojoc dins del cop", "Arpegio de videojuego dentro del golpe", "Video-game arpeggio inside the hit" },
    { "Cada cop toca la nota seg\xc3\xbc" "ent", "Cada golpe toca la nota siguiente", "Each hit plays the next note" },
    { "El cop fa vibrar una corda afinada", "El golpe hace vibrar una cuerda afinada", "The hit rings a tuned string" },
    { "El so fa voltes d'orella a orella", "El sonido da vueltas de oreja a oreja", "Sound spins from ear to ear" },
    { "Cap cop \xc3\xa9s igual que l'anterior", "Ning\xc3\xban golpe es igual al anterior", "No two hits are the same" } }};
struct Inv { int t = iRes; float a = 0; };
// els quatre invents de sortida de cada instrument
inline constexpr int kHomeInvents[numVoices][kSlots] { { iRebot, iGola, iTrenca, iAtzar }, { iRedoble, iCorda, iBoomerang, iAtzar }, { iEscala, iMareig, iRebot, iAtzar }, { iBoomerang, iGola, iGir, iAtzar },
                                                       { iRedoble, iTrenca, iArcade, iAtzar }, { iBoomerang, iAnell, iGir, iAtzar }, { iEscala, iArcade, iCorda, iAtzar } };

struct Sty
{
    int model; float f0, f1, pitchMs;             // to: de f0 a f1 en pitchMs
    float len, hold, att;                         // volum: llargada (ms), cos (0 sec..1 ple), atac (ms)
    float bomb, clickMs; int click;               // cop: quantitat, llargada i tipus (a la caixa, els bordons)
    float fum, cos, brill, sala, lvl;             // lvl: dB respecte de l'equilibri del kit
    Inv i0 {}, i1 {}, i2 {};                      // invents (si no n'hi ha, els de sortida, a zero)
};
struct Style { T3 name; Sty v[numVoices]; };

inline const std::vector<Style>& styles()
{
    static const std::vector<Style> s {
    { { "Neutre", "Neutro", "Neutral" }, {
        { 0, 210, 50, 60,   420, .45f, 0,   .45f, 8, 0,   .12f, .20f, 1.0f, 0, 0 },
        { 0, 260, 185, 30,  260, .20f, 0,   .60f, 190, 1, .10f, .45f, 1.0f, .08f, 0 },
        { 0, 230, 110, 90,  420, .35f, 0,   .30f, 7, 2,   .08f, .15f, 1.0f, .08f, 0 },
        { 0, 1250, 1100, 60, 240, .15f, 0,  .20f, 6, 1,   .08f, .30f, 1.0f, .15f, 0 },
        { 0, 520, 520, 10,  90, .20f, 0,    .20f, 4, 3,   .00f, .35f, 1.0f, 0, 0 },
        { 0, 430, 430, 10,  1900, .25f, 0,  .30f, 12, 1,  .00f, .55f, .97f, .08f, 0 },
        { 1, 6200, 6200, 10, 130, .40f, 12, .00f, 5, 1,   .00f, .30f, 1.0f, .05f, 0 } } },
    { { "Techno", "Techno", "Techno" }, {
        { 0, 420, 46, 75,   480, .60f, 0,   .55f, 7, 1,   .45f, .30f, .92f, .05f, 1 },
        { 0, 330, 205, 22,  170, .15f, 0,   .75f, 130, 1, .30f, .25f, 1.0f, .12f, -1 },
        { 0, 320, 82, 130,  380, .40f, 0,   .25f, 6, 1,   .35f, .35f, .85f, .18f, -1 },
        { 0, 1500, 1350, 40, 190, .12f, 0,  .35f, 5, 1,   .25f, .45f, 1.0f, .18f, 0 },
        { 0, 610, 610, 10,  65, .15f, 0,    .35f, 3, 1,   .20f, .30f, 1.0f, 0, 0 },
        { 1, 560, 560, 10,  900, .30f, 0,   .35f, 8, 3,   .15f, .30f, 1.0f, .10f, -1 },
        { 0, 380, 9000, 1700, 1900, .90f, 1500, 0, 5, 1,  .10f, .35f, 1.0f, .25f, -3 } } },
    { { "Rave dur", "Rave duro", "Hard rave" }, {
        { 2, 900, 49, 95,   520, .85f, 0,   .70f, 9, 4,   .95f, .75f, .90f, 0, 1 },
        { 2, 420, 230, 30,  210, .30f, 0,   .90f, 170, 1, .70f, .50f, 1.0f, .10f, 0 },
        { 0, 700, 95, 150,  360, .60f, 0,   .45f, 8, 4,   .75f, .60f, .90f, .08f, -1 },
        { 2, 1700, 1500, 40, 260, .25f, 0,  .50f, 7, 1,   .60f, .35f, 1.0f, .15f, 0 },
        { 0, 700, 700, 10,  80, .30f, 0,    .40f, 4, 1,   .55f, .40f, 1.0f, 0, 0 },
        { 0, 520, 520, 10,  1500, .40f, 0,  .50f, 12, 1,  .50f, .60f, 1.0f, .05f, -1 },
        { 4, 500, 3400, 900, 1100, .90f, 60, 0, 5, 4,     .35f, .35f, 1.0f, .20f, -3 } } },
    { { "House", "House", "House" }, {
        { 0, 300, 52, 48,   330, .40f, 0,   .55f, 6, 2,   .20f, .25f, 1.0f, 0, 0 },
        { 0, 290, 200, 25,  170, .15f, 0,   .60f, 150, 1, .12f, .40f, 1.0f, .12f, -1 },
        { 3, 340, 215, 25,  230, .25f, 0,   .30f, 5, 2,   .08f, .20f, 1.0f, .12f, -1 },
        { 0, 1150, 1000, 50, 270, .18f, 0,  .25f, 6, 1,   .10f, .25f, 1.0f, .22f, 1 },
        { 0, 560, 560, 10,  75, .18f, 0,    .25f, 3, 3,   .05f, .45f, 1.0f, .02f, 0 },
        { 0, 470, 470, 10,  1500, .20f, 0,  .25f, 10, 1,  .00f, .60f, 1.0f, .08f, -1 },
        { 1, 7000, 7000, 10, 95, .35f, 14,  .00f, 5, 1,   .00f, .25f, 1.0f, .06f, 0 } } },
    { { "Electro", "Electro", "Electro" }, {
        { 0, 130, 47, 55,   750, .50f, 0,   .35f, 5, 0,   .15f, .12f, 1.0f, 0, 0 },
        { 0, 240, 176, 25,  210, .18f, 0,   .70f, 170, 1, .15f, .55f, 1.0f, .06f, 0 },
        { 0, 190, 92, 140,  520, .35f, 0,   .15f, 5, 0,   .05f, .08f, 1.0f, .08f, 0 },
        { 0, 1080, 1000, 30, 330, .22f, 0,  .10f, 5, 1,   .05f, .40f, 1.0f, .15f, 0 },
        { 0, 540, 540, 10,  60, .15f, 0,    .15f, 3, 3,   .00f, .05f, 1.0f, 0, 0 },
        { 0, 540, 540, 10,  1400, .20f, 0,  .10f, 8, 3,   .00f, .15f, 1.0f, .06f, -1 },
        { 5, 830, 810, 10,  130, .20f, 0,   .30f, 4, 3,   .15f, .60f, 1.0f, .08f, -2 } } },
    { { "Bakalao", "Bakalao", "Bakalao" }, {
        { 1, 520, 55, 60,   300, .65f, 0,   .80f, 8, 1,   .60f, .45f, 1.0f, .04f, 1 },
        { 0, 380, 215, 28,  260, .30f, 0,   .90f, 230, 1, .35f, .35f, 1.0f, .30f, 0 },
        { 2, 520, 120, 150, 420, .45f, 0,   .40f, 8, 1,   .30f, .30f, 1.0f, .20f, 0 },
        { 2, 1300, 1100, 60, 330, .25f, 0,  .40f, 7, 1,   .30f, .30f, 1.0f, .35f, 1 },
        { 0, 600, 600, 10,  85, .25f, 0,    .45f, 4, 1,   .25f, .50f, 1.0f, .04f, 1 },
        { 3, 480, 480, 10,  1800, .35f, 0,  .50f, 14, 1,  .20f, .60f, 1.0f, .15f, 0 },
        { 4, 700, 2600, 500, 800, .85f, 25, .10f, 6, 4,   .25f, .25f, 1.0f, .35f, -3 } } },
    { { "Trap", "Trap", "Trap" }, {
        { 0, 190, 41, 50,   1500, .75f, 0,  .45f, 5, 0,   .40f, .18f, .92f, 0, 1 },
        { 0, 310, 215, 18,  190, .15f, 0,   .80f, 160, 1, .25f, .30f, 1.0f, .12f, 0 },
        { 0, 210, 78, 160,  650, .45f, 0,   .20f, 5, 0,   .25f, .15f, .95f, .08f, -1 },
        { 1, 1650, 1500, 30, 170, .15f, 0,  .50f, 5, 1,   .20f, .40f, 1.0f, .18f, 1 },
        { 0, 680, 680, 10,  38, .12f, 0,    .30f, 2, 3,   .10f, .20f, 1.0f, 0, 0 },
        { 0, 500, 500, 10,  1700, .22f, 0,  .25f, 8, 1,   .05f, .45f, 1.0f, .10f, -2 },
        { 5, 1650, 1600, 8, 70, .15f, 0,    .35f, 3, 2,   .10f, .30f, 1.0f, .12f, -2 } } },
    { { "Hip-hop", "Hip-hop", "Hip-hop" }, {
        { 1, 170, 56, 40,   310, .45f, 0,   .60f, 9, 2,   .40f, .35f, .78f, .06f, 1 },
        { 1, 270, 190, 22,  230, .22f, 0,   .75f, 190, 2, .40f, .60f, .86f, .12f, 1 },
        { 1, 210, 100, 80,  360, .30f, 0,   .40f, 8, 2,   .30f, .30f, .80f, .12f, -1 },
        { 1, 1000, 900, 40, 180, .15f, 0,   .55f, 7, 2,   .30f, .25f, .86f, .18f, 0 },
        { 2, 430, 430, 10,  70, .20f, 0,    .30f, 4, 1,   .30f, .55f, .82f, .03f, 0 },
        { 1, 410, 410, 10,  1300, .20f, 0,  .30f, 9, 2,   .20f, .55f, .82f, .08f, -2 },
        { 2, 5200, 5200, 10, 210, .30f, 0,  .10f, 4, 3,   .15f, .35f, .88f, .10f, -1 } } },
    { { "Drum'n'bass", "Drum'n'bass", "Drum'n'bass" }, {
        { 1, 330, 58, 35,   210, .35f, 0,   .70f, 7, 2,   .35f, .35f, 1.0f, .04f, 0 },
        { 1, 360, 212, 20,  180, .22f, 0,   .85f, 140, 1, .45f, .70f, 1.0f, .10f, 1 },
        { 0, 380, 120, 70,  260, .30f, 0,   .35f, 6, 1,   .30f, .30f, 1.0f, .12f, -1 },
        { 1, 1600, 1450, 25, 140, .10f, 0,  .50f, 5, 1,   .25f, .35f, 1.0f, .15f, -1 },
        { 0, 590, 590, 10,  55, .18f, 0,    .40f, 3, 1,   .20f, .55f, 1.0f, .03f, 0 },
        { 1, 520, 520, 10,  1200, .25f, 0,  .45f, 9, 3,   .15f, .45f, 1.0f, .08f, -1 },
        { 0, 12000, 260, 1300, 1500, .70f, 0, .20f, 9, 1, .15f, .30f, 1.0f, .30f, -3 } } },
    { { "Pop", "Pop", "Pop" }, {
        { 0, 260, 58, 42,   280, .35f, 0,   .70f, 6, 2,   .18f, .30f, 1.0f, .05f, 0 },
        { 1, 280, 198, 25,  290, .28f, 0,   .70f, 240, 1, .18f, .60f, 1.0f, .22f, 1 },
        { 1, 240, 118, 80,  480, .40f, 0,   .45f, 8, 2,   .10f, .25f, 1.0f, .20f, 0 },
        { 2, 1200, 1080, 50, 260, .18f, 0,  .30f, 6, 1,   .10f, .20f, 1.0f, .28f, 0 },
        { 2, 480, 480, 10,  80, .20f, 0,    .30f, 4, 3,   .00f, .60f, .96f, .04f, 0 },
        { 0, 400, 400, 10,  2300, .28f, 0,  .35f, 14, 1,  .00f, .65f, .96f, .15f, 0 },
        { 2, 6100, 6100, 10, 260, .30f, 0,  .10f, 4, 3,   .00f, .35f, 1.0f, .12f, -1 } } },
    { { "Lo-fi", "Lo-fi", "Lo-fi" }, {
        { 1, 140, 54, 45,   260, .35f, 0,   .35f, 12, 4,  .55f, .30f, .55f, .10f, 1 },
        { 1, 230, 172, 25,  210, .18f, 0,   .60f, 170, 4, .50f, .50f, .62f, .15f, 0 },
        { 1, 180, 92, 80,   330, .30f, 0,   .30f, 12, 4,  .40f, .25f, .58f, .18f, -1 },
        { 1, 900, 820, 40,  170, .15f, 0,   .40f, 9, 4,   .40f, .20f, .64f, .22f, -1 },
        { 2, 380, 380, 10,  75, .20f, 0,    .20f, 5, 4,   .35f, .60f, .66f, .06f, 0 },
        { 1, 360, 360, 10,  1100, .20f, 0,  .20f, 12, 4,  .30f, .60f, .64f, .12f, -2 },
        { 3, 2600, 2600, 10, 900, .80f, 30, .00f, 5, 4,   .20f, .30f, .72f, .10f, -4 } } },
    { { "Minimal", "Minimal", "Minimal" }, {
        { 0, 230, 48, 35,   260, .35f, 0,   .30f, 4, 0,   .10f, .10f, .95f, 0, 0 },
        { 3, 420, 390, 10,  60, .15f, 0,    .20f, 40, 2,  .10f, .60f, 1.0f, .15f, -3 },
        { 3, 420, 300, 14,  140, .18f, 0,   .20f, 3, 2,   .05f, .15f, 1.0f, .15f, -2 },
        { 3, 2100, 1900, 15, 85, .10f, 0,   .45f, 3, 0,   .10f, .60f, 1.0f, .22f, -2 },
        { 3, 780, 780, 10,  32, .10f, 0,    .20f, 2, 0,   .00f, .20f, 1.0f, .03f, -1 },
        { 1, 720, 720, 10,  600, .15f, 0,   .20f, 4, 3,   .00f, .15f, 1.0f, .20f, -4 },
        { 3, 4800, 3800, 200, 420, .60f, 8, .00f, 5, 0,   .00f, .35f, 1.0f, .30f, -3 } } },
    { { "Electro-copla", "Electro-copla", "Electro-copla" }, {
        { 1, 240, 57, 45,   340, .45f, 0,   .60f, 7, 2,   .22f, .30f, 1.0f, .08f, 0 },
        { 1, 310, 220, 20,  200, .20f, 0,   .80f, 170, 2, .20f, .45f, 1.0f, .22f, 0 },
        { 3, 300, 180, 22,  240, .25f, 0,   .55f, 6, 2,   .12f, .25f, 1.0f, .18f, 0 },
        { 1, 1450, 1250, 25, 130, .10f, 0,  .75f, 6, 2,   .12f, .30f, 1.0f, .25f, 2 },
        { 0, 560, 560, 10,  70, .18f, 0,    .30f, 3, 3,   .05f, .45f, 1.0f, .05f, 0 },
        { 0, 450, 450, 10,  1700, .24f, 0,  .30f, 12, 1,  .00f, .60f, 1.0f, .18f, -1 },
        { 5, 1950, 1850, 10, 75, .12f, 0,   .70f, 5, 2,   .15f, .80f, 1.0f, .25f, 0 } } },
    { { "Festa major", "Fiesta mayor", "Street party" }, {
        { 1, 150, 68, 60,   520, .50f, 0,   .55f, 14, 2,  .20f, .35f, .90f, .22f, 1 },
        { 1, 330, 250, 18,  170, .15f, 0,   .90f, 150, 1, .15f, .35f, 1.0f, .20f, 1 },
        { 1, 330, 210, 40,  280, .28f, 0,   .55f, 7, 2,   .10f, .30f, 1.0f, .18f, 0 },
        { 0, 1350, 1200, 40, 160, .12f, 0,  .40f, 6, 2,   .08f, .25f, 1.0f, .25f, 0 },
        { 2, 460, 460, 10,  90, .22f, 0,    .30f, 5, 3,   .00f, .55f, 1.0f, .08f, 0 },
        { 0, 380, 380, 10,  1500, .30f, 0,  .55f, 20, 3,  .05f, .50f, 1.0f, .20f, 0 },
        { 2, 5600, 5600, 10, 320, .35f, 0,  .20f, 5, 3,   .00f, .30f, 1.0f, .18f, 0 } } },
    { { "Mascletà", "Mascletà", "Mascletà" }, {
        { 0, 340, 38, 160,  1300, .35f, 0,  1.0f, 70, 4,  .80f, .35f, .95f, .30f, 2 },
        { 0, 520, 190, 60,  420, .20f, 0,   1.0f, 300, 4, .65f, .30f, 1.0f, .32f, 1 },
        { 2, 420, 62, 200,  800, .35f, 0,   .90f, 45, 4,  .65f, .35f, .95f, .32f, 1 },
        { 2, 900, 700, 80,  420, .22f, 0,   .90f, 25, 4,  .60f, .15f, 1.0f, .38f, 1 },
        { 2, 420, 420, 10,  120, .20f, 0,   .80f, 16, 4,  .40f, .80f, 1.0f, .15f, 0 },
        { 2, 210, 210, 10,  2800, .35f, 0,  .70f, 60, 4,  .40f, .85f, .92f, .35f, 0 },
        { 4, 650, 3900, 1000, 1200, .90f, 40, .20f, 9, 4, .20f, .45f, 1.0f, .35f, -2 } } },
    { { "Trance", "Trance", "Trance" }, {
        { 0, 650, 50, 55,   310, .50f, 0,   .65f, 5, 0,   .30f, .28f, 1.0f, 0, 1 },
        { 0, 320, 210, 25,  280, .25f, 0,   .80f, 260, 1, .20f, .25f, 1.0f, .28f, 0 },
        { 0, 420, 105, 120, 420, .45f, 0,   .25f, 5, 0,   .20f, .25f, 1.0f, .22f, -1 },
        { 2, 1400, 1250, 50, 340, .25f, 0,  .30f, 6, 1,   .15f, .25f, 1.0f, .35f, 1 },
        { 0, 640, 640, 10,  70, .22f, 0,    .30f, 3, 1,   .10f, .50f, 1.0f, .03f, 0 },
        { 0, 500, 500, 10,  2400, .32f, 0,  .30f, 12, 1,  .05f, .65f, 1.0f, .22f, 0 },
        { 0, 250, 12000, 3300, 3600, .95f, 3000, 0, 5, 1, .05f, .40f, 1.0f, .35f, -3 } } },
    // ---- els creatius: aquí els invents ja vénen posats
    { { "Arcade", "Arcade", "Arcade" }, {
        { 1, 380, 62, 90,   340, .55f, 0,   .30f, 5, 0,   .20f, .30f, 1.0f, 0, 1, { iTrenca, .45f }, { iArcade, .0f } },
        { 0, 520, 240, 40,  190, .25f, 0,   .70f, 150, 1, .20f, .30f, 1.0f, 0, 0, { iTrenca, .62f } },
        { 1, 420, 260, 80,  360, .55f, 0,   .10f, 5, 0,   .10f, .40f, 1.0f, .05f, 0, { iArcade, .65f }, { iTrenca, .35f }, { iEscala, .4f } },
        { 1, 1800, 1500, 30, 150, .15f, 0,  .30f, 5, 1,   .10f, .30f, 1.0f, .05f, 0, { iTrenca, .7f }, { iGir, .5f } },
        { 3, 700, 700, 10,  45, .15f, 0,    .20f, 3, 0,   .00f, .30f, 1.0f, 0, -1, { iTrenca, .5f } },
        { 0, 620, 620, 10,  800, .35f, 0,   .20f, 6, 1,   .10f, .50f, 1.0f, 0, -1, { iTrenca, .72f }, { iGir, .4f } },
        { 5, 880, 880, 10,  420, .60f, 0,   .10f, 4, 0,   .10f, .20f, 1.0f, .08f, -1, { iArcade, 1.0f }, { iEscala, .8f }, { iTrenca, .3f } } } },
    { { "Robots", "Robots", "Robots" }, {
        { 3, 260, 55, 60,   420, .50f, 0,   .60f, 8, 3,   .35f, .35f, 1.0f, .05f, 1, { iAnell, .35f } },
        { 2, 420, 260, 30,  260, .30f, 0,   .60f, 130, 3, .30f, .60f, 1.0f, .10f, 0, { iAnell, .7f }, { iCorda, .35f } },
        { 3, 300, 160, 60,  420, .40f, 0,   .40f, 8, 3,   .20f, .50f, 1.0f, .12f, 0, { iAnell, .55f }, { iEscala, .55f } },
        { 3, 1500, 900, 80, 220, .20f, 0,   .60f, 6, 3,   .30f, .70f, 1.0f, .15f, 0, { iAnell, .8f }, { iRedoble, .25f } },
        { 3, 620, 620, 10,  60, .18f, 0,    .40f, 3, 3,   .10f, .20f, 1.0f, 0, 0, { iAnell, .5f }, { iAtzar, .25f } },
        { 2, 330, 330, 10,  1600, .35f, 0,  .50f, 10, 3,  .10f, .20f, 1.0f, .15f, -1, { iAnell, .85f }, { iMareig, .2f } },
        { 0, 900, 2400, 260, 420, .70f, 8,  .10f, 4, 3,   .20f, .90f, 1.0f, .15f, -1, { iGola, .8f }, { iAnell, .5f }, { iAtzar, .5f } } } },
    { { "Boca", "Boca", "Mouth" }, {
        { 0, 260, 58, 70,   300, .45f, 0,   .55f, 12, 4,  .30f, .35f, .90f, .04f, 1, { iGola, .55f } },
        { 1, 330, 230, 40,  200, .20f, 0,   .80f, 150, 4, .20f, .35f, .95f, .08f, 0, { iGola, .60f }, { iAtzar, .15f } },
        { 1, 300, 150, 120, 380, .45f, 0,   .30f, 10, 4,  .20f, .40f, .95f, .10f, 0, { iGola, .85f }, { iEscala, .4f } },
        { 3, 1700, 1300, 30, 110, .12f, 0,  .60f, 8, 4,   .15f, .30f, 1.0f, .10f, 0, { iGola, .45f } },
        { 1, 560, 560, 10,  60, .20f, 0,    .20f, 4, 1,   .00f, .90f, .96f, 0, 0, { iAtzar, .35f } },
        { 0, 420, 420, 10,  900, .30f, 60,  .00f, 9, 1,   .00f, 1.0f, .90f, .10f, -1, { iGola, .35f }, { iBoomerang, .6f } },
        { 4, 420, 700, 260, 480, .80f, 30,  .00f, 5, 4,   .30f, .25f, .95f, .12f, 0, { iGola, .95f }, { iMareig, .35f }, { iAtzar, .5f } } } },
    { { "Sota l'aigua", "Bajo el agua", "Underwater" }, {
        { 0, 150, 48, 90,   600, .55f, 0,   .20f, 10, 4,  .10f, .15f, .70f, .15f, 1, { iMareig, .25f } },
        { 0, 200, 320, 140, 300, .35f, 6,   .30f, 120, 4, .10f, .60f, .74f, .30f, 0, { iMareig, .4f }, { iAtzar, .3f } },
        { 0, 180, 420, 160, 240, .45f, 4,   .10f, 6, 0,   .05f, .10f, .95f, .35f, 0, { iEscala, .7f }, { iAtzar, .35f }, { iRebot, .2f } },
        { 2, 700, 520, 90,  320, .30f, 0,   .20f, 8, 4,   .10f, .55f, .76f, .40f, 0, { iBoomerang, .7f }, { iGir, .6f } },
        { 2, 330, 330, 10,  80, .25f, 3,    .10f, 5, 4,   .00f, .40f, .78f, .15f, 0, { iGir, .5f }, { iAtzar, .3f } },
        { 2, 260, 260, 10,  2600, .45f, 90, .00f, 9, 4,   .00f, .50f, .72f, .40f, -1, { iMareig, .5f }, { iBoomerang, .8f } },
        { 5, 500, 1500, 70, 110, .45f, 3,   .00f, 5, 0,   .00f, .10f, 1.0f, .40f, 0, { iRebot, .5f }, { iAtzar, .8f }, { iGir, .6f } } } },
    { { "Cuina", "Cocina", "Kitchen" }, {
        { 3, 190, 92, 25,   260, .30f, 0,   .70f, 10, 3,  .10f, .25f, .90f, .06f, 1, { iCorda, .12f } },
        { 2, 620, 560, 15,  260, .20f, 0,   .60f, 60, 3,  .05f, .70f, 1.0f, .10f, 0, { iAtzar, .25f } },
        { 3, 520, 470, 15,  420, .25f, 0,   .60f, 6, 3,   .05f, .50f, 1.0f, .12f, 0, { iEscala, .75f }, { iCorda, .25f } },
        { 3, 1900, 1800, 15, 90, .10f, 0,   .90f, 8, 2,   .05f, .60f, 1.0f, .15f, 0, { iRedoble, .15f }, { iAtzar, .3f } },
        { 0, 820, 820, 10,  50, .15f, 0,    .70f, 5, 3,   .00f, .05f, 1.0f, .02f, 0, { iAtzar, .4f } },
        { 2, 610, 610, 10,  1400, .25f, 0,  .80f, 8, 3,   .00f, .05f, 1.0f, .12f, -1, { iMareig, .06f }, { iRebot, .3f } },
        { 5, 1250, 1230, 8, 170, .20f, 0,   .60f, 5, 2,   .05f, .90f, 1.0f, .12f, 0, { iEscala, .6f }, { iAtzar, .35f }, { iRebot, .25f } } } },
    { { "Insectes", "Insectos", "Insects" }, {
        { 1, 700, 60, 30,   200, .40f, 0,   .60f, 5, 2,   .20f, .30f, 1.0f, .03f, 1, { iRedoble, .25f } },
        { 3, 1500, 1200, 20, 150, .30f, 0,  .50f, 60, 1,  .10f, .60f, 1.0f, .08f, 0, { iRedoble, .8f }, { iGir, .5f } },
        { 3, 900, 500, 60,  260, .35f, 0,   .20f, 4, 2,   .05f, .50f, 1.0f, .10f, 0, { iRebot, .55f }, { iEscala, .5f } },
        { 3, 3200, 2800, 20, 70, .15f, 0,   .60f, 4, 0,   .05f, .90f, 1.0f, .12f, 0, { iRedoble, .5f }, { iGir, .8f } },
        { 3, 1050, 1050, 10, 30, .15f, 0,   .20f, 2, 0,   .00f, .05f, 1.0f, .02f, 0, { iRedoble, .35f }, { iAtzar, .45f } },
        { 3, 900, 900, 10,  1300, .70f, 200, .00f, 6, 0,  .00f, .20f, 1.0f, .15f, -2, { iMareig, .3f }, { iAnell, .6f }, { iGir, .8f } },
        { 4, 4300, 4700, 60, 380, .80f, 10, .00f, 4, 0,   .05f, .15f, 1.0f, .15f, -2, { iRedoble, .95f }, { iAtzar, .5f }, { iGir, .7f } } } },
    { { "Joguines", "Juguetes", "Toys" }, {
        { 1, 230, 98, 60,   230, .35f, 0,   .50f, 6, 2,   .10f, .35f, .92f, .06f, 1, { iAtzar, .12f } },
        { 1, 460, 380, 20,  150, .15f, 0,   .70f, 90, 2,  .10f, .50f, 1.0f, .08f, 0, { iRedoble, .12f } },
        { 1, 620, 520, 20,  420, .30f, 0,   .40f, 5, 2,   .00f, .20f, 1.0f, .15f, 0, { iEscala, 1.0f }, { iCorda, .2f } },
        { 1, 1500, 1300, 30, 120, .12f, 0,  .50f, 6, 2,   .05f, .30f, 1.0f, .10f, 0, { iAtzar, .3f } },
        { 0, 760, 760, 10,  70, .20f, 0,    .30f, 4, 3,   .00f, .10f, 1.0f, .05f, 0, { iAtzar, .3f } },
        { 1, 900, 900, 10,  900, .25f, 0,   .60f, 7, 3,   .00f, .05f, 1.0f, .15f, -1, { iEscala, .4f } },
        { 0, 700, 380, 160, 260, .75f, 6,   .00f, 4, 0,   .10f, 1.0f, 1.0f, .08f, -1, { iMareig, .8f }, { iRebot, .15f }, { iAtzar, .6f } } } },
    { { "Fantasmes", "Fantasmas", "Ghosts" }, {
        { 0, 180, 44, 90,   900, .55f, 0,   .30f, 14, 4,  .25f, .30f, .85f, .25f, 1, { iBoomerang, .45f } },
        { 0, 300, 180, 60,  600, .30f, 0,   .60f, 420, 1, .10f, .25f, .90f, .45f, 0, { iBoomerang, .85f } },
        { 0, 260, 110, 300, 900, .50f, 0,   .20f, 10, 4,  .15f, .25f, .85f, .40f, 0, { iMareig, .45f }, { iBoomerang, .6f } },
        { 0, 950, 700, 200, 600, .30f, 0,   .20f, 9, 1,   .10f, .40f, .90f, .50f, 0, { iBoomerang, .95f }, { iGir, .7f } },
        { 2, 440, 440, 10,  160, .35f, 8,   .10f, 5, 4,   .00f, .50f, .90f, .25f, 0, { iBoomerang, .8f }, { iAtzar, .3f } },
        { 2, 280, 280, 10,  3200, .60f, 700, .00f, 9, 1,  .00f, .45f, .88f, .50f, -1, { iMareig, .3f }, { iBoomerang, .9f }, { iGir, .5f } },
        { 4, 620, 480, 1500, 1700, .90f, 350, .00f, 5, 1, .05f, .45f, .90f, .55f, -2, { iMareig, .55f }, { iGola, .5f }, { iGir, .4f } } } },
    };
    return s;
}

// De la fila de l'estil a les tres corbes
inline std::array<Nodes, numCurves> makeCurves (const Sty& s)
{
    std::array<Nodes, numCurves> c;
    const float y0 = yOfHz (s.f0), y1 = yOfHz (s.f1);
    if (std::abs (y1 - y0) < 0.004f) c[cFoc] = { { 0, y0, 0 } };
    else if (y1 < y0) c[cFoc] = { { 0, y0, .15f }, { xOfMs (s.pitchMs * 0.3f, kAbsMs), y1 + (y0 - y1) * 0.35f, .15f }, { xOfMs (s.pitchMs, kAbsMs), y1, 0 } };
    else c[cFoc] = { { 0, y0, -.1f }, { xOfMs (s.pitchMs, kAbsMs), y1, 0 } };
    const float k = 6.0f - 5.2f * s.hold;
    if (s.att > 0) { const float xa = xOfMs (s.att, s.len); c[cMetxa] = { { 0, 0, 0 }, { xa, 1, 0 }, { xa + (1 - xa) * 0.5f, std::exp (-0.25f * k), 0 }, { 1, 0, 0 } }; }
    else c[cMetxa] = { { 0, 1, 0 }, { 0.35f, std::exp (-0.1225f * k), 0 }, { 0.65f, std::exp (-0.4225f * k), 0 }, { 1, 0, 0 } };
    c[cBombeta] = { { 0, 1, 0 }, { xOfMs (s.clickMs * 0.35f, kAbsMs), 0.6f, 0 }, { xOfMs (s.clickMs, kAbsMs), 0, 0 } };
    return c;
}

// Equilibri del kit: nivell desitjat de cada veu (dB) i correcció mesurada de cada estil (la fa Test/Mesura)
inline constexpr std::array<float, numVoices> kMixDb { 0, -3, -4, -5, -13, -13, -11 };
// Presència d'un cop sol (dB): meitat pic, meitat energia de 50 ms. e ha de portar les corbes i els paràmetres, amb guany 1
inline float loudnessOf (Engine& e, int v, float sr, float* peak = nullptr, bool* sane = nullptr)
{
    constexpr int B = 256; float L[B], R[B], a[B], b[B]; const int w = (int) (sr * 0.05f); std::vector<float> q ((size_t) w, 0.0f);
    float pk = 0, best = 0; double acc = 0; int k = 0; bool ok = true; e.trigger (v, 1.0f);
    for (int n = 0; n < (int) (sr * 12.0f) && ! e.silent(); n += B)
    {
        for (auto* x : { L, R, a, b }) std::fill_n (x, B, 0.0f);
        e.render (L, R, a, b, B);
        for (int i = 0; i < B; ++i) { const float p = 0.5f * (L[i] * L[i] + R[i] * R[i]); ok &= std::isfinite (p); pk = std::max (pk, std::max (std::abs (L[i]), std::abs (R[i]))); acc += p - q[(size_t) k]; q[(size_t) k] = p; k = (k + 1) % w; best = std::max (best, (float) acc / (float) w); }
    }
    if (peak != nullptr) *peak = pk;
    if (sane != nullptr) *sane = ok && e.silent();
    return 10 * std::log10 (pk + 1.0e-9f) + 10 * std::log10 (std::sqrt (best) * 2 + 1.0e-9f);
}
#include "MascletTrims.h"
inline float styleGainDb (int st, int v) { return kTrim[st][v]; }

// ------------------------------------------------------------------ ritmes: vuit files de setze passos. X accent, x normal, o fantasma
enum Lane { lBombo, lCaixa, lClap, lXarles, lObert, lToms, lPlats, lBarregeta, numLanes };
inline constexpr int kLaneVoice[numLanes] { bombo, caixa, clap, xarles, xarles, toms, plats, barregeta };
inline constexpr int kLaneNote[numLanes] { 36, 38, 39, 42, 46, 45, 49, 54 };
using Groove = std::array<const char*, numLanes>;
struct KitExtra { int groove; float bpm, swing, cola, flama, bombeig; };
inline const std::vector<Groove>& grooves()
{
    static const std::vector<Groove> g {
        { "X...x...X...x...", "....X.......X..o", "............x...", "x.o.x.o.x.o.x.o.", "..............x.", "................", "................", "................" },   // 0 bàsic
        { "X...X...X...X...", "................", "....X.......X...", "x.ox..ox..oxx.ox", "..x...x...x...x.", "..........x..x..", "................", "...x......x....." },   // 1 techno
        { "X...X...X...X..x", "....X.......X.o.", "....x.......x...", "x.xxx.xxx.xxx.xx", "..X...X...X...X.", "..............xx", "X...............", "........X......." },   // 2 rave
        { "X...X...X...X...", "............o...", "....X.......X..o", "x..xx..xx..xx.ox", "..X...X...X...X.", ".......x..x.....", "................", "x.xox.xox.xox.xo" },   // 3 house
        { "X..x..X...x.x...", "....X.......X...", "............x...", "x.xxx.x.x.xxx.x.", "......x.......x.", "...........x.x.x", "................", "..x..x....x..x.." },   // 4 electro
        { "X.....x...X.....", "........X.......", "........X.....o.", "x.x.xxx.x.x.xoxo", "..........x.....", "................", "................", "...x.........x.." },   // 5 trap
        { "X..x...o..X..x..", "....X..o.o..X..o", "................", "x.xox.xox.xox.x.", "..............x.", "................", "................", "......x.......x." },   // 6 hip-hop
        { "X.........X.....", "....X..o.o..X..o", "................", "x.x.x.x.x.x.x.x.", "......x.........", "..............x.", "................", "................" },   // 7 drum'n'bass
        { "X.....x.X.......", "....X.......X...", "............x...", "x.x.x.x.x.x.x.x.", "..............x.", "................", "X...............", "x.o.x.o.x.o.x.o." },   // 8 pop
        { "X.....X...X.....", "....o..o....o...", "..X..X..X.X..X..", "x.xxx.xxx.xxx.xx", "................", "........x..x.x..", "................", "x..x..x...x.x..." },   // 9 copla i festa
        { "X..X..X.X..X..X.", "..o.X.o.o.X.X.oX", "...x...x...x...x", "xoxoxoxoxoxoxoxo", "................", "x.xx.xx.x.xxXXXX", "X.......X.......", "X......x......x." },   // 10 mascletà
        { "X......x..X.....", "....X.......X...", "..........x.....", "x.ox.o.xx.ox.o..", "......x.......x.", "..x..x..x..x..x.", "................", "x...x.x....x..x." },   // 11 juganer
    };
    return g;
}
inline KitExtra kitExtra (int st)
{
    static constexpr KitExtra k[] {
        { 0, 118, 0, .20f, 0, 0 }, { 1, 134, 0, .40f, .25f, .35f }, { 2, 165, 0, .45f, .45f, .30f }, { 3, 124, .25f, .35f, .10f, .40f }, { 4, 122, 0, .30f, .10f, .10f }, { 2, 142, 0, .40f, .30f, .35f },
        { 5, 140, 0, .30f, .20f, .20f }, { 6, 90, .45f, .45f, .25f, .10f }, { 7, 174, .10f, .45f, .20f, .10f }, { 8, 112, 0, .30f, .05f, 0 }, { 6, 82, .50f, .50f, .40f, .30f }, { 3, 126, .20f, .25f, 0, .20f },
        { 9, 108, 0, .30f, .05f, 0 }, { 9, 120, .10f, .30f, .10f, 0 }, { 10, 130, 0, .50f, .50f, .10f }, { 2, 138, 0, .35f, .15f, .60f },
        { 4, 140, 0, .30f, .10f, 0 }, { 4, 118, 0, .35f, .15f, .15f }, { 6, 100, .35f, .35f, .10f, 0 }, { 11, 92, .20f, .30f, 0, .25f }, { 9, 112, .15f, .30f, 0, 0 }, { 11, 128, 0, .25f, 0, 0 }, { 11, 124, .10f, .25f, 0, 0 }, { 0, 84, 0, .30f, .10f, .20f } };
    return k[(size_t) st % (sizeof (k) / sizeof (k[0]))];
}
inline int stepVel (char c) { return c == 'X' ? 122 : c == 'x' ? 92 : c == 'o' ? 46 : 0; }
} // namespace masclet
