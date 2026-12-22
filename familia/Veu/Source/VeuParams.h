// Veu 2.0 — taula de paràmetres: identificador (mateixos que la 1.0), mòdul, noms en tres idiomes, rang i com s'aplica al motor
#pragma once
#include <JuceHeader.h>
#include "VeuDsp.h"
#include "../../ChampinShared/ChampinLook.h"

namespace veu
{
enum Module { mEntrada, mNeteja, mRider, mSuau, mComp, mDeEsser, mSaturacio, mColor, mDoblador, mEco, mEspai, mSortida, kNumModules };
inline const champin::Tr moduleNames[kNumModules] = {
    { "Entrada", "Entrada", "Input" }, { "Neteja", "Limpieza", "Cleanup" }, { "Rider", "Rider", "Rider" }, { "Suau", "Suave", "Smooth" },
    { "Compressió", "Compresión", "Compression" }, { "De-esser", "De-esser", "De-esser" }, { "Saturació", "Saturación", "Saturation" },
    { "Color", "Color", "Colour" }, { "Doblador", "Doblador", "Doubler" }, { "Eco", "Eco", "Echo" }, { "Espai", "Espacio", "Space" }, { "Sortida", "Salida", "Output" } };

enum class Kind { real, toggle, choice };
struct ParamDef
{
    const char* id; Module mod; champin::Tr name; champin::Tr tip; Kind kind; float lo, hi, def, skewCentre; const char* unit;
    std::vector<champin::Tr> choices;
    std::function<void (Params&, float)> apply;
    std::function<float (const Params&)> get;
};

#define F(member) [] (Params& p, float v) { p.member = v; }, [] (const Params& p) { return (float) p.member; }
#define B(member) [] (Params& p, float v) { p.member = v > 0.5f; }, [] (const Params& p) { return p.member ? 1.0f : 0.0f; }
#define I(member) [] (Params& p, float v) { p.member = (int) std::lround (v); }, [] (const Params& p) { return (float) p.member; }

inline const std::vector<ParamDef>& paramDefs()
{
    static const std::vector<ParamDef> d = {
        // Entrada
        { "in_gain", mEntrada, { "Guany", "Ganancia", "Gain" }, { "Guany d'entrada (o fes servir ESCOLTA)", "Ganancia de entrada (o usa ESCUCHA)", "Input gain (or use LISTEN)" }, Kind::real, -24, 24, 0, 0, "dB", {}, F (inGain) },
        { "in_phase", mEntrada, { "Fase", "Fase", "Phase" }, { "Inverteix la polaritat", "Invierte la polaridad", "Invert polarity" }, Kind::toggle, 0, 1, 0, 0, "", {}, B (phase) },
        // Neteja
        { "cl_on", mNeteja, { "Neteja", "Limpieza", "Cleanup" }, { "Engega o para el mòdul", "Activa o desactiva el módulo", "Module on/off" }, Kind::toggle, 0, 1, 1, 0, "", {}, B (clOn) },
        { "cl_hpf", mNeteja, { "Pas alt", "Paso alto", "High-pass" }, { "Talla greus: cops de micro, passos, soroll de sala", "Corta graves: golpes de micro, pasos, ruido de sala", "Cuts lows: mic bumps, footsteps, room rumble" }, Kind::real, 20, 400, 80, 100, "Hz", {}, F (hpf) },
        { "cl_slope", mNeteja, { "Pendent", "Pendiente", "Slope" }, { "Suau (12) o ferm (24 dB/oct)", "Suave (12) o firme (24 dB/oct)", "Gentle (12) or firm (24 dB/oct)" }, Kind::choice, 0, 1, 0, 0, "", { { "12 dB", "12 dB", "12 dB" }, { "24 dB", "24 dB", "24 dB" } }, I (slope) },
        { "cl_gthr", mNeteja, { "Porta", "Puerta", "Gate" }, { "Llindar de la porta. Del tot a l'esquerra = apagada", "Umbral de la puerta. Del todo a la izquierda = apagada", "Gate threshold. Fully left = off" }, Kind::real, -80, -20, -80, -50, "dB", {}, F (gateThr) },
        { "cl_grange", mNeteja, { "Rang", "Rango", "Range" }, { "Quant baixa el soroll entre frases", "Cuánto baja el ruido entre frases", "How much the noise between phrases is lowered" }, Kind::real, 0, 40, 12, 0, "dB", {}, F (gateRange) },
        { "cl_grel", mNeteja, { "Tancament", "Cierre", "Release" }, { "Velocitat de tancament de la porta", "Velocidad de cierre de la puerta", "Gate closing speed" }, Kind::real, 20, 800, 120, 150, "ms", {}, F (gateRel) },
        { "eq_lf", mNeteja, { "Tall 1", "Corte 1", "Cut 1" }, { "Primer tall (fang: 200-500 Hz)", "Primer corte (barro: 200-500 Hz)", "First cut (mud: 200-500 Hz)" }, Kind::real, 100, 1200, 300, 350, "Hz", {}, F (cut1F) },
        { "eq_lg", mNeteja, { "Prof. 1", "Prof. 1", "Depth 1" }, { "Quant es talla", "Cuánto se corta", "How much to cut" }, Kind::real, -12, 0, 0, 0, "dB", {}, F (cut1G) },
        { "eq_bf", mNeteja, { "Tall 2", "Corte 2", "Cut 2" }, { "Segon tall (nasal 800-1500 Hz, duresa 2-4 kHz)", "Segundo corte (nasal 800-1500 Hz, dureza 2-4 kHz)", "Second cut (nasal 800-1500 Hz, harsh 2-4 kHz)" }, Kind::real, 600, 6000, 2500, 2000, "Hz", {}, F (cut2F) },
        { "eq_bg", mNeteja, { "Prof. 2", "Prof. 2", "Depth 2" }, { "Quant es talla", "Cuánto se corta", "How much to cut" }, Kind::real, -12, 0, 0, 0, "dB", {}, F (cut2G) },
        // Rider
        { "ride_on", mRider, { "Rider", "Rider", "Rider" }, { "Porta la veu a un nivell constant abans dels compressors", "Lleva la voz a un nivel constante antes de los compresores", "Rides the vocal to a steady level before the compressors" }, Kind::toggle, 0, 1, 0, 0, "", {}, B (rideOn) },
        { "ride_target", mRider, { "Objectiu", "Objetivo", "Target" }, { "Nivell on vol deixar la veu", "Nivel donde quiere dejar la voz", "Level it aims for" }, Kind::real, -30, -10, -20, 0, "dB", {}, F (rideTarget) },
        { "ride_range", mRider, { "Marge", "Margen", "Range" }, { "Quant pot pujar o baixar com a màxim", "Cuánto puede subir o bajar como máximo", "Maximum boost or cut" }, Kind::real, 1, 12, 6, 0, "dB", {}, F (rideRange) },
        { "ride_speed", mRider, { "Velocitat", "Velocidad", "Speed" }, { "Lent = natural; ràpid = més igualat", "Lento = natural; rápido = más igualado", "Slow = natural; fast = tighter" }, Kind::real, 0, 1, 0.5f, 0, "", {}, F (rideSpeed) },
        // Suau
        { "su_on", mSuau, { "Suau", "Suave", "Smooth" }, { "Atenua ressonàncies que sobresurten, només quan sonen", "Atenúa resonancias que sobresalen, solo cuando suenan", "Tames resonances that stick out, only when they ring" }, Kind::toggle, 0, 1, 0, 0, "", {}, B (suOn) },
        { "su_depth", mSuau, { "Profunditat", "Profundidad", "Depth" }, { "Quant atenua les ressonàncies", "Cuánto atenúa las resonancias", "How much resonances are reduced" }, Kind::real, 0, 1, 0.4f, 0, "", {}, F (suDepth) },
        { "su_sharp", mSuau, { "Afilat", "Afilado", "Sharpness" }, { "Alt = només xiulets estrets; baix = zones amples", "Alto = solo pitidos estrechos; bajo = zonas amplias", "High = narrow whistles only; low = broad areas" }, Kind::real, 0, 1, 0.5f, 0, "", {}, F (suSharp) },
        { "su_sel", mSuau, { "Selectivitat", "Selectividad", "Selectivity" }, { "Alt = només el que sobresurt molt", "Alto = solo lo que sobresale mucho", "High = only what sticks out a lot" }, Kind::real, 0, 1, 0.5f, 0, "", {}, F (suSel) },
        { "su_low", mSuau, { "Des de", "Desde", "From" }, { "Límit inferior", "Límite inferior", "Lower limit" }, Kind::real, 100, 2000, 200, 400, "Hz", {}, F (suLow) },
        { "su_high", mSuau, { "Fins a", "Hasta", "To" }, { "Límit superior", "Límite superior", "Upper limit" }, Kind::real, 1500, 16000, 6000, 5000, "Hz", {}, F (suHigh) },
        { "su_att", mSuau, { "Atac", "Ataque", "Attack" }, { "Rapidesa en atenuar", "Rapidez al atenuar", "How fast it reduces" }, Kind::real, 0.5f, 50, 5, 5, "ms", {}, F (suAtt) },
        { "su_rel", mSuau, { "Relaxació", "Relajación", "Release" }, { "Rapidesa en deixar anar", "Rapidez al soltar", "How fast it lets go" }, Kind::real, 10, 500, 80, 80, "ms", {}, F (suRel) },
        { "su_mix", mSuau, { "Mescla", "Mezcla", "Mix" }, { "Mescla amb el senyal sense tractar", "Mezcla con la señal sin tratar", "Blend with the untreated signal" }, Kind::real, 0, 1, 1, 0, "", {}, F (suMix) },
        { "su_delta", mSuau, { "Delta", "Delta", "Delta" }, { "Escolta només el que es treu", "Escucha solo lo que se quita", "Hear only what is removed" }, Kind::toggle, 0, 1, 0, 0, "", {}, B (suDelta) },
        // Compressió
        { "fet_on", mComp, { "FET", "FET", "FET" }, { "Compressor ràpid per als pics", "Compresor rápido para los picos", "Fast compressor for peaks" }, Kind::toggle, 0, 1, 1, 0, "", {}, B (fetOn) },
        { "fet_thr", mComp, { "Llindar", "Umbral", "Threshold" }, { "Nivell a partir del qual comprimeix", "Nivel a partir del que comprime", "Level where compression starts" }, Kind::real, -40, 0, -12, 0, "dB", {}, F (fetThr) },
        { "fet_ratio", mComp, { "Ràtio", "Ratio", "Ratio" }, { "4:1 controla, 8-20:1 aixafa", "4:1 controla, 8-20:1 aplasta", "4:1 controls, 8-20:1 squashes" }, Kind::real, 1.5f, 20, 4, 5, ":1", {}, F (fetRatio) },
        { "fet_att", mComp, { "Atac", "Ataque", "Attack" }, { "Ràpid = menys pics; lent = més consonants", "Rápido = menos picos; lento = más consonantes", "Fast = fewer peaks; slow = more consonants" }, Kind::real, 0.05f, 20, 0.3f, 2, "ms", {}, F (fetAtt) },
        { "fet_rel", mComp, { "Relaxació", "Relajación", "Release" }, { "Ràpida = més energia; lenta = més suau", "Rápida = más energía; lenta = más suave", "Fast = more energy; slow = smoother" }, Kind::real, 20, 800, 70, 120, "ms", {}, F (fetRel) },
        { "fet_makeup", mComp, { "Guany", "Ganancia", "Makeup" }, { "Guany de compensació extra", "Ganancia de compensación extra", "Extra makeup gain" }, Kind::real, -12, 24, 0, 0, "dB", {}, F (fetMakeup) },
        { "fet_auto", mComp, { "Auto", "Auto", "Auto" }, { "Compensa el nivell automàticament", "Compensa el nivel automáticamente", "Automatic makeup gain" }, Kind::toggle, 0, 1, 1, 0, "", {}, B (fetAuto) },
        { "fet_color", mComp, { "Color", "Color", "Colour" }, { "Harmònics que apareixen en comprimir", "Armónicos que aparecen al comprimir", "Harmonics that appear while compressing" }, Kind::real, 0, 1, 0.2f, 0, "", {}, F (fetColor) },
        { "fet_mix", mComp, { "Paral·lel", "Paralelo", "Parallel" }, { "Compressió en paral·lel (estil Nova York)", "Compresión en paralelo (estilo Nueva York)", "Parallel (New York) compression" }, Kind::real, 0, 1, 1, 0, "", {}, F (fetMix) },
        { "opto_on", mComp, { "Opto", "Opto", "Opto" }, { "Anivellador suau, com un LA-2A", "Nivelador suave, como un LA-2A", "Smooth leveller, like an LA-2A" }, Kind::toggle, 0, 1, 1, 0, "", {}, B (optoOn) },
        { "opto_amt", mComp, { "Reducció", "Reducción", "Peak red." }, { "Quant anivella (com el Peak Reduction d'un LA-2A)", "Cuánto nivela (como el Peak Reduction de un LA-2A)", "How much it levels (like an LA-2A's Peak Reduction)" }, Kind::real, 0, 1, 0.3f, 0, "", {}, F (optoAmt) },
        { "opto_gain", mComp, { "Guany", "Ganancia", "Gain" }, { "Guany de sortida de l'opto", "Ganancia de salida del opto", "Opto output gain" }, Kind::real, -12, 24, 0, 0, "dB", {}, F (optoGain) },
        { "opto_auto", mComp, { "Auto", "Auto", "Auto" }, { "Compensa el nivell automàticament", "Compensa el nivel automáticamente", "Automatic makeup gain" }, Kind::toggle, 0, 1, 1, 0, "", {}, B (optoAuto) },
        { "opto_limit", mComp, { "Limita", "Limita", "Limit" }, { "Mode limitador: més ferm", "Modo limitador: más firme", "Limit mode: firmer" }, Kind::toggle, 0, 1, 0, 0, "", {}, B (optoLimit) },
        { "opto_mix", mComp, { "Paral·lel", "Paralelo", "Parallel" }, { "Compressió en paral·lel", "Compresión en paralelo", "Parallel compression" }, Kind::real, 0, 1, 1, 0, "", {}, F (optoMix) },
        { "comp_order", mComp, { "Ordre", "Orden", "Order" }, { "Quin compressor va primer", "Qué compresor va primero", "Which compressor comes first" }, Kind::choice, 0, 1, 0, 0, "", { { "FET → Opto", "FET → Opto", "FET → Opto" }, { "Opto → FET", "Opto → FET", "Opto → FET" } }, I (compOrder) },
        // De-esser
        { "ds_on", mDeEsser, { "De-esser", "De-esser", "De-esser" }, { "Suavitza les esses", "Suaviza las eses", "Softens the esses" }, Kind::toggle, 0, 1, 1, 0, "", {}, B (dsOn) },
        { "ds_freq", mDeEsser, { "Freqüència", "Frecuencia", "Frequency" }, { "Des d'on actua (veus greus 5 kHz, agudes 7-8 kHz)", "Desde dónde actúa (voces graves 5 kHz, agudas 7-8 kHz)", "Where it starts (low voices 5 kHz, high 7-8 kHz)" }, Kind::real, 2500, 12000, 5500, 6000, "Hz", {}, F (dsFreq) },
        { "ds_thr", mDeEsser, { "Llindar", "Umbral", "Threshold" }, { "Com de fortes poden ser les esses al costat de la veu. Més baix = actua més", "Cuán fuertes pueden ser las eses al lado de la voz. Más bajo = actúa más", "How loud esses may be next to the voice. Lower = acts more" }, Kind::real, -30, 6, -10, 0, "dB", {}, F (dsThr) },
        { "ds_range", mDeEsser, { "Reducció màx.", "Reducción máx.", "Max. reduction" }, { "Com a màxim, quant baixa", "Como máximo, cuánto baja", "Maximum reduction" }, Kind::real, 0, 24, 9, 0, "dB", {}, F (dsRange) },
        { "ds_mode", mDeEsser, { "Mode", "Modo", "Mode" }, { "Banda partida baixa només els aguts; banda ampla baixa tota la veu", "Banda partida baja solo los agudos; banda ancha baja toda la voz", "Split only lowers the highs; wideband lowers the whole voice" }, Kind::choice, 0, 1, 0, 0, "", { { "Partida", "Partida", "Split" }, { "Ampla", "Ancha", "Wide" } }, I (dsMode) },
        { "ds_listen", mDeEsser, { "Escolta", "Escucha", "Listen" }, { "Escolta només el que està tractant", "Escucha solo lo que está tratando", "Hear only what it is treating" }, Kind::toggle, 0, 1, 0, 0, "", {}, B (dsListen) },
        // Saturació
        { "sat_on", mSaturacio, { "Saturació", "Saturación", "Saturation" }, { "Escalfor i harmònics", "Calidez y armónicos", "Warmth and harmonics" }, Kind::toggle, 0, 1, 0, 0, "", {}, B (satOn) },
        { "sat_mode", mSaturacio, { "Model", "Modelo", "Model" }, { "Tipus de saturació", "Tipo de saturación", "Saturation type" }, Kind::choice, 0, 3, 0, 0, "", { { "Cinta", "Cinta", "Tape" }, { "Vàlvula", "Válvula", "Tube" }, { "Transistor", "Transistor", "Transistor" }, { "Ràdio", "Radio", "Radio" } }, I (satMode) },
        { "sat_drive", mSaturacio, { "Drive", "Drive", "Drive" }, { "Quanta saturació", "Cuánta saturación", "How much saturation" }, Kind::real, 0, 24, 4, 0, "dB", {}, F (satDrive) },
        { "sat_tone", mSaturacio, { "To", "Tono", "Tone" }, { "Més fosc o més brillant", "Más oscuro o más brillante", "Darker or brighter" }, Kind::real, -1, 1, 0, 0, "", {}, F (satTone) },
        { "sat_mix", mSaturacio, { "Mescla", "Mezcla", "Mix" }, { "Quanta saturació es barreja", "Cuánta saturación se mezcla", "How much saturation is blended in" }, Kind::real, 0, 1, 1, 0, "", {}, F (satMix) },
        // Color
        { "eq_on", mColor, { "Color", "Color", "Colour" }, { "EQ de color", "EQ de color", "Colour EQ" }, Kind::toggle, 0, 1, 1, 0, "", {}, B (eqOn) },
        { "eq_lsg", mColor, { "Cos", "Cuerpo", "Body" }, { "Greus de la veu (prestatge a 120 Hz)", "Graves de la voz (estante a 120 Hz)", "Vocal lows (120 Hz shelf)" }, Kind::real, -9, 9, 0, 0, "dB", {}, F (eqLg) },
        { "eq_mg", mColor, { "Calidesa", "Calidez", "Warmth" }, { "Mitjos greus (400 Hz)", "Medios graves (400 Hz)", "Low mids (400 Hz)" }, Kind::real, -9, 9, 0, 0, "dB", {}, F (eqBg) },
        { "eq_pf", mColor, { "Presència", "Presencia", "Presence" }, { "Freqüència de presència", "Frecuencia de presencia", "Presence frequency" }, Kind::real, 1500, 8000, 3500, 3500, "Hz", {}, F (eqPf) },
        { "eq_pg", mColor, { "Endavant", "Delante", "Forward" }, { "Porta la veu endavant (presència)", "Lleva la voz adelante (presencia)", "Brings the voice forward (presence)" }, Kind::real, -9, 9, 0, 0, "dB", {}, F (eqPg) },
        { "eq_ag", mColor, { "Aire", "Aire", "Air" }, { "Prestatge d'aguts a 12 kHz", "Estante de agudos a 12 kHz", "High shelf at 12 kHz" }, Kind::real, -9, 9, 0, 0, "dB", {}, F (eqAg) },
        { "eq_lpf", mColor, { "Pas baix", "Paso bajo", "Low-pass" }, { "Talla aguts (per a efectes o veus massa brillants)", "Corta agudos (para efectos o voces demasiado brillantes)", "Cuts highs (for effects or over-bright vocals)" }, Kind::real, 2000, 20000, 20000, 8000, "Hz", {}, F (eqLpf) },
        // Doblador
        { "dbl_on", mDoblador, { "Doblador", "Doblador", "Doubler" }, { "Dues veus fantasma als costats", "Dos voces fantasma a los lados", "Two ghost voices on the sides" }, Kind::toggle, 0, 1, 0, 0, "", {}, B (dblOn) },
        { "dbl_amt", mDoblador, { "Quantitat", "Cantidad", "Amount" }, { "Volum de les veus doblades", "Volumen de las voces dobladas", "Level of the doubled voices" }, Kind::real, 0, 1, 0.3f, 0, "", {}, F (dblAmt) },
        { "dbl_det", mDoblador, { "Afinació", "Afinación", "Detune" }, { "Desafinació de les veus (cents)", "Desafinación de las voces (cents)", "Detune of the voices (cents)" }, Kind::real, 0, 30, 8, 0, "ct", {}, F (dblDet) },
        { "dbl_dly", mDoblador, { "Retard", "Retardo", "Delay" }, { "Separació en el temps", "Separación en el tiempo", "Time offset" }, Kind::real, 5, 40, 18, 0, "ms", {}, F (dblDly) },
        { "dbl_width", mDoblador, { "Amplada", "Anchura", "Width" }, { "Com d'obertes als costats", "Cuán abiertas a los lados", "How wide on the sides" }, Kind::real, 0, 1, 0.8f, 0, "", {}, F (dblWidth) },
        // Eco
        { "dly_on", mEco, { "Eco", "Eco", "Echo" }, { "Repeticions", "Repeticiones", "Repeats" }, Kind::toggle, 0, 1, 0, 0, "", {}, B (dlyOn) },
        { "dly_mode", mEco, { "Mode", "Modo", "Mode" }, { "Com sonen les repeticions", "Cómo suenan las repeticiones", "How repeats sound" }, Kind::choice, 0, 3, 1, 0, "", { { "Mono", "Mono", "Mono" }, { "Estèreo", "Estéreo", "Stereo" }, { "Ping-pong", "Ping-pong", "Ping-pong" }, { "Slap", "Slap", "Slap" } }, I (dlyMode) },
        { "dly_time", mEco, { "Temps", "Tiempo", "Time" }, { "Temps en ms (si no va a tempo)", "Tiempo en ms (si no va a tempo)", "Time in ms (when not synced)" }, Kind::real, 20, 2000, 250, 300, "ms", {}, F (dlyTime) },
        { "dly_sync", mEco, { "Tempo", "Tempo", "Sync" }, { "Repeticions al tempo de la cançó", "Repeticiones al tempo de la canción", "Repeats in time with the song" }, Kind::choice, 0, 7, 0, 0, "",
          { { "Lliure", "Libre", "Free" }, { "1/16", "1/16", "1/16" }, { "1/16·", "1/16·", "1/16·" }, { "1/8", "1/8", "1/8" }, { "1/8·", "1/8·", "1/8·" }, { "1/4", "1/4", "1/4" }, { "1/4·", "1/4·", "1/4·" }, { "1/2", "1/2", "1/2" } }, I (dlySync) },
        { "dly_fb", mEco, { "Repeticions", "Repeticiones", "Feedback" }, { "Quantes repeticions", "Cuántas repeticiones", "How many repeats" }, Kind::real, 0, 0.95f, 0.25f, 0, "", {}, F (dlyFb) },
        { "dly_hp", mEco, { "Greus", "Graves", "Low cut" }, { "Treu greus de les repeticions", "Quita graves de las repeticiones", "Removes lows from repeats" }, Kind::real, 20, 2000, 300, 300, "Hz", {}, F (dlyHp) },
        { "dly_lp", mEco, { "Aguts", "Agudos", "High cut" }, { "Treu aguts de les repeticions", "Quita agudos de las repeticiones", "Removes highs from repeats" }, Kind::real, 1500, 20000, 6000, 5000, "Hz", {}, F (dlyLp) },
        { "dly_duck", mEco, { "Apartar", "Apartar", "Duck" }, { "L'eco s'aparta mentre cantes", "El eco se aparta mientras cantas", "Echo ducks while you sing" }, Kind::real, 0, 1, 0.5f, 0, "", {}, F (dlyDuck) },
        { "dly_rev", mEco, { "A l'espai", "Al espacio", "To space" }, { "Envia l'eco a l'espai", "Envía el eco al espacio", "Sends echo into the space" }, Kind::real, 0, 1, 0.2f, 0, "", {}, F (dlyRev) },
        { "dly_level", mEco, { "Nivell", "Nivel", "Level" }, { "Volum de l'eco", "Volumen del eco", "Echo level" }, Kind::real, 0, 1, 0.2f, 0, "", {}, F (dlyLevel) },
        // Espai
        { "rv_on", mEspai, { "Espai", "Espacio", "Space" }, { "Reverberació", "Reverberación", "Reverb" }, Kind::toggle, 0, 1, 0, 0, "", {}, B (rvOn) },
        { "rv_type", mEspai, { "Tipus", "Tipo", "Type" }, { "Quin espai", "Qué espacio", "Which space" }, Kind::choice, 0, 4, 0, 0, "", { { "Placa", "Placa", "Plate" }, { "Sala", "Sala", "Room" }, { "Hall", "Hall", "Hall" }, { "Cambra", "Cámara", "Chamber" }, { "Ambient", "Ambiente", "Ambience" } }, I (rvType) },
        { "rv_size", mEspai, { "Mida", "Tamaño", "Size" }, { "Mida de l'espai", "Tamaño del espacio", "Space size" }, Kind::real, 0, 1, 0.5f, 0, "", {}, F (rvSize) },
        { "rv_decay", mEspai, { "Cua", "Cola", "Decay" }, { "Durada de la cua", "Duración de la cola", "Tail length" }, Kind::real, 0.2f, 10, 1.6f, 1.5f, "s", {}, F (rvDecay) },
        { "rv_pre", mEspai, { "Predelay", "Predelay", "Pre-delay" }, { "Separa la veu de l'espai", "Separa la voz del espacio", "Separates the voice from the space" }, Kind::real, 0, 200, 20, 40, "ms", {}, F (rvPre) },
        { "rv_damp", mEspai, { "Fosc", "Oscuro", "Damping" }, { "Com de fosca és la cua", "Cuán oscura es la cola", "How dark the tail is" }, Kind::real, 0, 1, 0.5f, 0, "", {}, F (rvDamp) },
        { "rv_lowcut", mEspai, { "Greus", "Graves", "Low cut" }, { "Treu greus de l'espai", "Quita graves del espacio", "Removes lows from the space" }, Kind::real, 20, 1000, 200, 200, "Hz", {}, F (rvLowcut) },
        { "rv_width", mEspai, { "Amplada", "Anchura", "Width" }, { "Amplada estèreo de l'espai", "Anchura estéreo del espacio", "Stereo width of the space" }, Kind::real, 0, 1.5f, 1, 0, "", {}, F (rvWidth) },
        { "rv_mod", mEspai, { "Moviment", "Movimiento", "Motion" }, { "Moviment de la cua", "Movimiento de la cola", "Tail movement" }, Kind::real, 0, 1, 0.3f, 0, "", {}, F (rvMod) },
        { "rv_duck", mEspai, { "Apartar", "Apartar", "Duck" }, { "L'espai s'aparta mentre cantes", "El espacio se aparta mientras cantas", "Space ducks while you sing" }, Kind::real, 0, 1, 0.3f, 0, "", {}, F (rvDuck) },
        { "rv_level", mEspai, { "Nivell", "Nivel", "Level" }, { "Volum de l'espai", "Volumen del espacio", "Space level" }, Kind::real, 0, 1, 0.18f, 0, "", {}, F (rvLevel) },
        // Sortida
        { "out_gain", mSortida, { "Guany", "Ganancia", "Gain" }, { "Guany de sortida", "Ganancia de salida", "Output gain" }, Kind::real, -24, 12, 0, 0, "dB", {}, F (outGain) },
        { "out_mix", mSortida, { "Mescla", "Mezcla", "Mix" }, { "Mescla de tota la cadena amb el senyal original", "Mezcla de toda la cadena con la señal original", "Blend of the whole chain with the original" }, Kind::real, 0, 1, 1, 0, "", {}, F (outMix) },
        { "out_lim", mSortida, { "Límit", "Límite", "Limit" }, { "Limitador de pics al final", "Limitador de picos al final", "Peak limiter at the end" }, Kind::toggle, 0, 1, 1, 0, "", {}, B (outLim) },
        { "out_ceil", mSortida, { "Sostre", "Techo", "Ceiling" }, { "Nivell màxim de sortida", "Nivel máximo de salida", "Maximum output level" }, Kind::real, -12, 0, -1, 0, "dB", {}, F (outCeil) },
    };
    return d;
}
#undef F
#undef B
#undef I

// Els quatre controls grans de la pantalla principal (macros): 0,5 = tal com ho deixa el preset o l'ESCOLTA
struct Macros { float clean = 0.5f, comp = 0.5f, color = 0.5f, space = 0.5f; };
inline Params applyMacros (Params p, const Macros& m)
{
    const float c = (m.clean - 0.5f) * 2, k = (m.comp - 0.5f) * 2, col = (m.color - 0.5f) * 2, s = m.space * 2;   // c,k,col ∈ [-1, 1]; s ∈ [0, 2]
    const float cs = 1 + c;                      // 0..2
    p.suDepth = clampf (p.suDepth * cs, 0, 1); p.cut1G *= cs; p.cut2G *= cs; p.dsRange = clampf (p.dsRange * (0.5f + 0.5f * cs), 0, 24);
    if (c > 0.3f) p.suOn = true;
    p.fetThr += -8 * k; p.optoAmt = clampf (p.optoAmt + 0.2f * k, 0, 1);
    p.eqPg += 4 * col; p.eqAg += 3 * col; if (col > 0.2f) { p.satOn = true; p.satDrive = std::max (p.satDrive, 2 + 8 * col); } if (col < -0.2f) p.eqBg += 2 * -col;
    p.rvLevel = clampf (p.rvLevel * s, 0, 1); p.dlyLevel = clampf (p.dlyLevel * s, 0, 1); p.dblAmt = clampf (p.dblAmt * (0.5f + 0.5f * s), 0, 1);
    return p;
}
} // namespace veu
