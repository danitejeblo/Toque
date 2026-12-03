#pragma once
#include <juce_core/juce_core.h>
#include "Params.h"

// Textos de la interfaz: castellano (0), català (1), English (2)
namespace veu
{
inline juce::String u8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

enum Ui
{
    UI_Tagline, UI_Save, UI_Learn, UI_Learning, UI_LearnTip, UI_NoSignal, UI_UserCat, UI_PresetName,
    UI_Ok, UI_Cancel, UI_GR, UI_Lang, UI_AB, UI_ABTip, UI_Prev, UI_Next, UI_Input, UI_Output,
    UI_Activity, UI_Response, UI_Transfer, UI_Stereo, UI_Taps, UI_Decay, UI_Latency, UI_ClickToToggle,
    UI_SaveTip, UI_LearnDone, UI_Num
};

inline juce::String ui (int id, int lang)
{
    static const char* t[UI_Num][3] = {
        { "cadena de voz", "cadena de veu", "vocal chain" },
        { "Guardar", "Desa", "Save" },
        { "Aprender nivel", "Aprèn nivell", "Learn level" },
        { "Escuchando…", "Escoltant…", "Listening…" },
        { "Canta (o reproduce la toma) 5 segundos: Veu ajusta la ganancia de entrada para que todos los presets respondan igual.",
          "Canta (o reprodueix la presa) 5 segons: Veu ajusta el guany d'entrada perquè tots els presets responguen igual.",
          "Sing (or play the take) for 5 seconds: Veu sets the input gain so every preset reacts the same way." },
        { "No llega señal", "No arriba senyal", "No signal" },
        { "Mis presets", "Els meus presets", "My presets" },
        { "Nombre del preset", "Nom del preset", "Preset name" },
        { "Guardar", "Desa", "Save" },
        { "Cancelar", "Cancel·la", "Cancel" },
        { "reducción", "reducció", "reduction" },
        { "Idioma", "Idioma", "Language" },
        { "A/B", "A/B", "A/B" },
        { "Compara dos ajustes: cambia entre A y B sin perder ninguno.",
          "Compara dos ajustos: canvia entre A i B sense perdre'n cap.",
          "Compare two settings: switch between A and B without losing either." },
        { "Preset anterior", "Preset anterior", "Previous preset" },
        { "Preset siguiente", "Preset següent", "Next preset" },
        { "ENTRADA", "ENTRADA", "INPUT" },
        { "SALIDA", "EIXIDA", "OUTPUT" },
        { "Lo que Suau está quitando, por frecuencia", "El que Suau està llevant, per freqüència", "What Suau is removing, by frequency" },
        { "Respuesta de limpieza + color", "Resposta de neteja + color", "Cleanup + colour response" },
        { "Curva de transferencia", "Corba de transferència", "Transfer curve" },
        { "Campo estéreo", "Camp estèreo", "Stereo field" },
        { "Repeticiones", "Repeticions", "Repeats" },
        { "Caída de la reverb", "Caiguda de la reverb", "Reverb decay" },
        { "latencia", "latència", "latency" },
        { "Clic para encender o apagar el módulo", "Clic per a encendre o apagar el mòdul", "Click to switch the module on or off" },
        { "Guarda el ajuste actual como preset propio", "Desa l'ajust actual com a preset propi", "Save the current settings as your own preset" },
        { "Entrada ajustada", "Entrada ajustada", "Input set" },
    };
    return u8 (t[juce::jlimit (0, UI_Num - 1, id)][juce::jlimit (0, 2, lang)]);
}

inline juce::String moduleName (int m, int lang)
{
    static const char* t[M_NUM][3] = {
        { "Entrada", "Entrada", "Input" },
        { "Limpieza", "Neteja", "Cleanup" },
        { "De-esser", "De-esser", "De-esser" },
        { "Suau", "Suau", "Suau" },
        { "Comp FET", "Comp FET", "FET comp" },
        { "Comp óptico", "Comp òptic", "Opto comp" },
        { "Saturación", "Saturació", "Saturation" },
        { "Color", "Color", "Colour" },
        { "Doblador", "Doblador", "Doubler" },
        { "Eco", "Eco", "Echo" },
        { "Espacio", "Espai", "Space" },
        { "Límite", "Límit", "Limit" } };
    return u8 (t[m][juce::jlimit (0, 2, lang)]);
}

inline juce::String moduleHelp (int m, int lang)
{
    static const char* t[M_NUM][3] = {
        { "Ganancia y fase de entrada", "Guany i fase d'entrada", "Input gain and polarity" },
        { "Quita graves sobrantes, ruido entre frases y las frecuencias que molestan (barro, nasalidad)",
          "Lleva greus sobrers, soroll entre frases i les freqüències que molesten (fang, nasalitat)",
          "Removes excess lows, noise between phrases and the frequencies that get in the way (mud, nasality)" },
        { "Domestica las eses y las efes sin apagar la voz",
          "Domestica les esses i les efes sense apagar la veu",
          "Tames esses and effs without dulling the voice" },
        { "Supresor dinámico de resonancias: sólo baja lo que pita o raspa, cuando pita o raspa",
          "Supressor dinàmic de ressonàncies: només abaixa el que xiula o rasca, quan xiula o rasca",
          "Dynamic resonance suppressor: only pulls down what rings or rasps, when it rings or rasps" },
        { "Compresor rápido: agarra los picos y da pegada. Primera etapa de la doble compresión",
          "Compressor ràpid: agafa els pics i dona pegada. Primera etapa de la doble compressió",
          "Fast compressor: catches peaks and adds bite. First stage of the double compression" },
        { "Nivelador óptico: suaviza y mantiene la voz delante, con relajación que se adapta a la frase",
          "Anivellador òptic: suavitza i manté la veu davant, amb relaxació que s'adapta a la frase",
          "Optical leveller: smooths and keeps the voice upfront, with release that follows the phrase" },
        { "Armónicos y calor. El nivel se compensa solo: el «Drive» cambia el color, no el volumen",
          "Harmònics i calor. El nivell es compensa sol: el «Drive» canvia el color, no el volum",
          "Harmonics and warmth. Level is auto-compensated: «Drive» changes colour, not loudness" },
        { "EQ musical: cuerpo, presencia y aire", "EQ musical: cos, presència i aire", "Musical EQ: body, presence and air" },
        { "Engorda y abre la voz con dos copias ligeramente desafinadas",
          "Engreixa i obri la veu amb dues còpies lleugerament desafinades",
          "Thickens and widens the voice with two slightly detuned copies" },
        { "Delay sincronizado al tempo que se aparta mientras cantas",
          "Delay sincronitzat al tempo que s'aparta mentre cantes",
          "Tempo-synced delay that ducks while you sing" },
        { "Reverb propia (placa, sala, hall, cámara, ambiente) con ducking",
          "Reverb pròpia (placa, sala, hall, cambra, ambient) amb ducking",
          "Built-in reverb (plate, room, hall, chamber, ambience) with ducking" },
        { "Limitador final con techo, ganancia de salida y mezcla global (paralelo de toda la cadena)",
          "Limitador final amb sostre, guany d'eixida i mescla global (paral·lel de tota la cadena)",
          "Final limiter with ceiling, output gain and global mix (parallel of the whole chain)" } };
    return u8 (t[m][juce::jlimit (0, 2, lang)]);
}

struct ParamText { const char* id; const char* l[3]; const char* tip[3]; };

inline const ParamText* paramText (const juce::String& id)
{
    static const ParamText t[] = {
        { "in_gain",   { "Ganancia", "Guany", "Gain" }, { "Ganancia de entrada (o usa «Aprender nivel»)", "Guany d'entrada (o usa «Aprèn nivell»)", "Input gain (or use «Learn level»)" } },
        { "in_phase",  { "Fase Ø", "Fase Ø", "Phase Ø" }, { "Invierte la polaridad", "Inverteix la polaritat", "Invert polarity" } },
        { "cl_on",     { "On", "On", "On" }, { "", "", "" } },
        { "cl_hpf",    { "Paso alto", "Pas alt", "High-pass" }, { "Corta graves: golpes de micro, pasos, ruido de sala", "Talla greus: colps de micro, passos, soroll de sala", "Cuts lows: mic bumps, footsteps, room rumble" } },
        { "cl_slope",  { "Pendiente", "Pendent", "Slope" }, { "Suave (12) o firme (24 dB/oct)", "Suau (12) o ferm (24 dB/oct)", "Gentle (12) or firm (24 dB/oct)" } },
        { "cl_gthr",   { "Puerta", "Porta", "Gate" }, { "Umbral del expansor. Del todo a la izquierda = apagado", "Llindar de l'expansor. Del tot a l'esquerra = apagat", "Expander threshold. Fully left = off" } },
        { "cl_grange", { "Rango", "Rang", "Range" }, { "Cuánto baja el ruido entre frases", "Quant abaixa el soroll entre frases", "How much the noise between phrases is lowered" } },
        { "cl_grel",   { "Cierre", "Tancament", "Release" }, { "Velocidad de cierre de la puerta", "Velocitat de tancament de la porta", "Gate closing speed" } },
        { "cl_c1f",    { "Corte 1", "Tall 1", "Cut 1" }, { "Frecuencia del primer corte (barro: 200–500 Hz)", "Freqüència del primer tall (fang: 200–500 Hz)", "First cut frequency (mud: 200–500 Hz)" } },
        { "cl_c1g",    { "Prof. 1", "Prof. 1", "Depth 1" }, { "Cuánto se corta", "Quant es talla", "How much to cut" } },
        { "cl_c1q",    { "Q 1", "Q 1", "Q 1" }, { "Anchura del corte", "Amplada del tall", "Cut width" } },
        { "cl_c2f",    { "Corte 2", "Tall 2", "Cut 2" }, { "Segundo corte (nasal 800–1500 Hz, dureza 2–4 kHz)", "Segon tall (nasal 800–1500 Hz, duresa 2–4 kHz)", "Second cut (nasal 800–1500 Hz, harsh 2–4 kHz)" } },
        { "cl_c2g",    { "Prof. 2", "Prof. 2", "Depth 2" }, { "Cuánto se corta", "Quant es talla", "How much to cut" } },
        { "cl_c2q",    { "Q 2", "Q 2", "Q 2" }, { "Anchura del corte", "Amplada del tall", "Cut width" } },
        { "ds_on",     { "On", "On", "On" }, { "", "", "" } },
        { "ds_freq",   { "Frecuencia", "Freqüència", "Frequency" }, { "Desde dónde actúa (voces graves 5 kHz, agudas 7–8 kHz)", "Des d'on actua (veus greus 5 kHz, agudes 7–8 kHz)", "Where it starts (low voices 5 kHz, high 7–8 kHz)" } },
        { "ds_thr",    { "Umbral", "Llindar", "Threshold" }, { "Más bajo = actúa sobre más eses", "Més baix = actua sobre més esses", "Lower = acts on more esses" } },
        { "ds_range",  { "Rango", "Rang", "Range" }, { "Reducción máxima", "Reducció màxima", "Maximum reduction" } },
        { "ds_mode",   { "Modo", "Mode", "Mode" }, { "Banda partida baja sólo los agudos; banda ancha baja toda la voz", "Banda partida abaixa només els aguts; banda ampla abaixa tota la veu", "Split only lowers the highs; wideband lowers the whole voice" } },
        { "ds_listen", { "Escuchar", "Escolta", "Listen" }, { "Oye sólo lo que está tratando", "Escolta només el que està tractant", "Hear only what it is treating" } },
        { "su_on",     { "On", "On", "On" }, { "", "", "" } },
        { "su_depth",  { "Profundidad", "Profunditat", "Depth" }, { "Cuánto atenúa las resonancias", "Quant atenua les ressonàncies", "How much resonances are reduced" } },
        { "su_sharp",  { "Afilado", "Afilat", "Sharpness" }, { "Alto = sólo resonancias estrechas (pitidos); bajo = zonas amplias (dureza)", "Alt = només ressonàncies estretes (xiulets); baix = zones amples (duresa)", "High = only narrow resonances (whistles); low = broad areas (harshness)" } },
        { "su_sel",    { "Selectividad", "Selectivitat", "Selectivity" }, { "Alto = sólo actúa en lo que sobresale mucho", "Alt = només actua en el que sobreïx molt", "High = only acts on what sticks out a lot" } },
        { "su_low",    { "Desde", "Des de", "From" }, { "Límite inferior de actuación", "Límit inferior d'actuació", "Lower limit" } },
        { "su_high",   { "Hasta", "Fins a", "To" }, { "Límite superior de actuación", "Límit superior d'actuació", "Upper limit" } },
        { "su_att",    { "Ataque", "Atac", "Attack" }, { "Rapidez al atenuar", "Rapidesa en atenuar", "How fast it reduces" } },
        { "su_rel",    { "Relajación", "Relaxació", "Release" }, { "Rapidez al soltar", "Rapidesa en deixar anar", "How fast it lets go" } },
        { "su_mix",    { "Mezcla", "Mescla", "Mix" }, { "Mezcla con la señal sin tratar", "Mescla amb el senyal sense tractar", "Blend with the untreated signal" } },
        { "su_delta",  { "Delta", "Delta", "Delta" }, { "Escucha sólo lo que se quita", "Escolta només el que es lleva", "Hear only what is removed" } },
        { "fet_on",    { "On", "On", "On" }, { "", "", "" } },
        { "fet_thr",   { "Umbral", "Llindar", "Threshold" }, { "Nivel a partir del que comprime", "Nivell a partir del qual comprimeix", "Level where compression starts" } },
        { "fet_ratio", { "Ratio", "Ràtio", "Ratio" }, { "4:1 controla, 8–20:1 aplasta", "4:1 controla, 8–20:1 aixafa", "4:1 controls, 8–20:1 squashes" } },
        { "fet_att",   { "Ataque", "Atac", "Attack" }, { "Rápido = menos picos; lento = más consonantes", "Ràpid = menys pics; lent = més consonants", "Fast = fewer peaks; slow = more consonants" } },
        { "fet_rel",   { "Relajación", "Relaxació", "Release" }, { "Rápida = más energía; lenta = más suave", "Ràpida = més energia; lenta = més suau", "Fast = more energy; slow = smoother" } },
        { "fet_makeup",{ "Ganancia", "Guany", "Makeup" }, { "Ganancia de compensación extra", "Guany de compensació extra", "Extra makeup gain" } },
        { "fet_auto",  { "Auto", "Auto", "Auto" }, { "Compensa el nivel automáticamente", "Compensa el nivell automàticament", "Automatic makeup gain" } },
        { "fet_color", { "Color", "Color", "Colour" }, { "Armónicos que aparecen al comprimir", "Harmònics que apareixen en comprimir", "Harmonics that appear while compressing" } },
        { "fet_mix",   { "Mezcla", "Mescla", "Mix" }, { "Compresión en paralelo (estilo Nueva York)", "Compressió en paral·lel (estil Nova York)", "Parallel (New York) compression" } },
        { "comp_order",{ "Orden", "Ordre", "Order" }, { "Qué compresor va primero", "Quin compressor va primer", "Which compressor comes first" } },
        { "opto_on",   { "On", "On", "On" }, { "", "", "" } },
        { "opto_amt",  { "Reducción", "Reducció", "Peak red." }, { "Cuánto nivela (como el «Peak Reduction» de un LA-2A)", "Quant anivella (com el «Peak Reduction» d'un LA-2A)", "How much it levels (like an LA-2A's Peak Reduction)" } },
        { "opto_gain", { "Ganancia", "Guany", "Gain" }, { "Ganancia de compensación extra", "Guany de compensació extra", "Extra makeup gain" } },
        { "opto_auto", { "Auto", "Auto", "Auto" }, { "Compensa el nivel automáticamente", "Compensa el nivell automàticament", "Automatic makeup gain" } },
        { "opto_limit",{ "Limitar", "Limita", "Limit" }, { "Modo limitador: más firme", "Mode limitador: més ferm", "Limit mode: firmer" } },
        { "opto_mix",  { "Mezcla", "Mescla", "Mix" }, { "Compresión en paralelo", "Compressió en paral·lel", "Parallel compression" } },
        { "sat_on",    { "On", "On", "On" }, { "", "", "" } },
        { "sat_mode",  { "Modelo", "Model", "Model" }, { "Cinta: redonda. Válvula: cálida. Consola: densa. Crunch: rota", "Cinta: rodona. Vàlvula: càlida. Consola: densa. Crunch: trencada", "Tape: round. Tube: warm. Console: dense. Crunch: broken" } },
        { "sat_drive", { "Drive", "Drive", "Drive" }, { "Cuánto se empuja (el volumen se compensa solo)", "Quant s'empeny (el volum es compensa sol)", "How hard it is pushed (level is auto-matched)" } },
        { "sat_tone",  { "Tono", "To", "Tone" }, { "Inclina hacia oscuro (−) o brillante (+)", "Inclina cap a fosc (−) o brillant (+)", "Tilt towards dark (−) or bright (+)" } },
        { "sat_mix",   { "Mezcla", "Mescla", "Mix" }, { "Saturación en paralelo", "Saturació en paral·lel", "Parallel saturation" } },
        { "eq_on",     { "On", "On", "On" }, { "", "", "" } },
        { "eq_lf",     { "Grave", "Greu", "Low" }, { "Frecuencia del estante grave", "Freqüència del prestatge greu", "Low shelf frequency" } },
        { "eq_lg",     { "Grave dB", "Greu dB", "Low dB" }, { "Peso / pecho", "Pes / pit", "Weight / chest" } },
        { "eq_bf",     { "Cuerpo", "Cos", "Body" }, { "Frecuencia del cuerpo", "Freqüència del cos", "Body frequency" } },
        { "eq_bg",     { "Cuerpo dB", "Cos dB", "Body dB" }, { "Calidez (+) o limpieza (−)", "Calidesa (+) o netedat (−)", "Warmth (+) or clarity (−)" } },
        { "eq_bq",     { "Cuerpo Q", "Cos Q", "Body Q" }, { "Anchura", "Amplada", "Width" } },
        { "eq_pf",     { "Presencia", "Presència", "Presence" }, { "Frecuencia de presencia", "Freqüència de presència", "Presence frequency" } },
        { "eq_pg",     { "Pres. dB", "Pres. dB", "Pres. dB" }, { "Inteligibilidad y delante", "Intel·ligibilitat i davant", "Intelligibility and upfront" } },
        { "eq_pq",     { "Pres. Q", "Pres. Q", "Pres. Q" }, { "Anchura", "Amplada", "Width" } },
        { "eq_af",     { "Aire", "Aire", "Air" }, { "Frecuencia del aire", "Freqüència de l'aire", "Air frequency" } },
        { "eq_ag",     { "Aire dB", "Aire dB", "Air dB" }, { "Brillo sedoso arriba", "Brillantor sedosa a dalt", "Silky top-end sheen" } },
        { "eq_lpf",    { "Techo", "Sostre", "Low-pass" }, { "Paso bajo (22 kHz = apagado)", "Pas baix (22 kHz = apagat)", "Low-pass (22 kHz = off)" } },
        { "dbl_on",    { "On", "On", "On" }, { "", "", "" } },
        { "dbl_amt",   { "Cantidad", "Quantitat", "Amount" }, { "Nivel de las copias", "Nivell de les còpies", "Level of the copies" } },
        { "dbl_det",   { "Desafinar", "Desafinar", "Detune" }, { "Desafinación en cents", "Desafinació en cents", "Detune in cents" } },
        { "dbl_dly",   { "Retardo", "Retard", "Delay" }, { "Separación en el tiempo", "Separació en el temps", "Time offset" } },
        { "dbl_width", { "Anchura", "Amplada", "Width" }, { "Apertura estéreo", "Obertura estèreo", "Stereo spread" } },
        { "dly_on",    { "On", "On", "On" }, { "", "", "" } },
        { "dly_mode",  { "Tipo", "Tipus", "Type" }, { "Slap: un rebote. Estéreo. Ping-pong", "Slap: un rebot. Estèreo. Ping-pong", "Slap: one bounce. Stereo. Ping-pong" } },
        { "dly_sync",  { "Tempo", "Tempo", "Sync" }, { "Figura sincronizada con Logic (Libre = usa ms)", "Figura sincronitzada amb Logic (Lliure = usa ms)", "Note value synced to Logic (Free = uses ms)" } },
        { "dly_time",  { "Tiempo", "Temps", "Time" }, { "Tiempo en modo libre", "Temps en mode lliure", "Time in free mode" } },
        { "dly_fb",    { "Repetir", "Repetir", "Feedback" }, { "Cuántas repeticiones", "Quantes repeticions", "How many repeats" } },
        { "dly_hp",    { "Paso alto", "Pas alt", "High-pass" }, { "Quita graves a las repeticiones", "Lleva greus a les repeticions", "Removes lows from repeats" } },
        { "dly_lp",    { "Paso bajo", "Pas baix", "Low-pass" }, { "Oscurece las repeticiones", "Enfosqueix les repeticions", "Darkens the repeats" } },
        { "dly_duck",  { "Ducking", "Ducking", "Ducking" }, { "Se aparta mientras cantas y sale en los huecos", "S'aparta mentre cantes i ix als buits", "Steps back while you sing, comes out in the gaps" } },
        { "dly_rev",   { "A espacio", "A espai", "To space" }, { "Cuánto eco se manda a la reverb", "Quant eco s'envia a la reverb", "How much echo feeds the reverb" } },
        { "dly_level", { "Nivel", "Nivell", "Level" }, { "Volumen del eco", "Volum de l'eco", "Echo level" } },
        { "rv_on",     { "On", "On", "On" }, { "", "", "" } },
        { "rv_type",   { "Tipo", "Tipus", "Type" }, { "Carácter del espacio", "Caràcter de l'espai", "Character of the space" } },
        { "rv_size",   { "Tamaño", "Mida", "Size" }, { "Tamaño del espacio", "Mida de l'espai", "Size of the space" } },
        { "rv_decay",  { "Caída", "Caiguda", "Decay" }, { "Tiempo de reverberación (RT60)", "Temps de reverberació (RT60)", "Reverb time (RT60)" } },
        { "rv_pre",    { "Pre-delay", "Pre-delay", "Pre-delay" }, { "Separa la voz de la reverb", "Separa la veu de la reverb", "Separates voice and reverb" } },
        { "rv_damp",   { "Amortiguar", "Esmorteir", "Damping" }, { "Más bajo = cola más oscura", "Més baix = cua més fosca", "Lower = darker tail" } },
        { "rv_lowcut", { "Corte grave", "Tall greu", "Low cut" }, { "Quita graves de la reverb (evita barro)", "Lleva greus de la reverb (evita fang)", "Removes lows from the reverb (avoids mud)" } },
        { "rv_width",  { "Anchura", "Amplada", "Width" }, { "Anchura estéreo de la reverb", "Amplada estèreo de la reverb", "Reverb stereo width" } },
        { "rv_mod",    { "Modulación", "Modulació", "Modulation" }, { "Movimiento en la cola", "Moviment a la cua", "Movement in the tail" } },
        { "rv_duck",   { "Ducking", "Ducking", "Ducking" }, { "La reverb baja mientras cantas", "La reverb abaixa mentre cantes", "Reverb dips while you sing" } },
        { "rv_level",  { "Nivel", "Nivell", "Level" }, { "Volumen de la reverb", "Volum de la reverb", "Reverb level" } },
        { "out_lim",   { "Limitador", "Limitador", "Limiter" }, { "Limitador de picos al final", "Limitador de pics al final", "Peak limiter at the end" } },
        { "out_ceil",  { "Techo", "Sostre", "Ceiling" }, { "Nivel máximo de salida", "Nivell màxim d'eixida", "Maximum output level" } },
        { "out_gain",  { "Salida", "Eixida", "Output" }, { "Ganancia de salida", "Guany d'eixida", "Output gain" } },
        { "out_mix",   { "Mezcla", "Mescla", "Mix" }, { "Mezcla global: todo Veu en paralelo con la voz original", "Mescla global: tot Veu en paral·lel amb la veu original", "Global mix: all of Veu in parallel with the original voice" } },
    };
    for (auto& p : t)
        if (id == p.id) return &p;
    return nullptr;
}

inline juce::String paramLabel (const juce::String& id, int lang)
{
    if (auto* p = paramText (id)) return u8 (p->l[juce::jlimit (0, 2, lang)]);
    return id;
}
inline juce::String paramTip (const juce::String& id, int lang)
{
    if (auto* p = paramText (id)) return u8 (p->tip[juce::jlimit (0, 2, lang)]);
    return {};
}

inline juce::StringArray choiceNames (const juce::String& id, int lang)
{
    lang = juce::jlimit (0, 2, lang);
    auto pick = [lang] (std::initializer_list<std::array<const char*, 3>> items)
    {
        juce::StringArray a;
        for (auto& it : items) a.add (u8 (it[(size_t) lang]));
        return a;
    };
    if (id == "cl_slope")   return pick ({ { "12 dB/oct", "12 dB/oct", "12 dB/oct" }, { "24 dB/oct", "24 dB/oct", "24 dB/oct" } });
    if (id == "ds_mode")    return pick ({ { "Banda partida", "Banda partida", "Split band" }, { "Banda ancha", "Banda ampla", "Wideband" } });
    if (id == "comp_order") return pick ({ { "FET → Óptico", "FET → Òptic", "FET → Opto" }, { "Óptico → FET", "Òptic → FET", "Opto → FET" } });
    if (id == "sat_mode")   return pick ({ { "Cinta", "Cinta", "Tape" }, { "Válvula", "Vàlvula", "Tube" }, { "Consola", "Consola", "Console" }, { "Crunch", "Crunch", "Crunch" } });
    if (id == "dly_mode")   return pick ({ { "Slap", "Slap", "Slap" }, { "Estéreo", "Estèreo", "Stereo" }, { "Ping-pong", "Ping-pong", "Ping-pong" } });
    if (id == "dly_sync")   return pick ({ { "Libre (ms)", "Lliure (ms)", "Free (ms)" }, { "1/16", "1/16", "1/16" }, { "1/8 T", "1/8 T", "1/8 T" },
                                           { "1/8", "1/8", "1/8" }, { "1/8 ·", "1/8 ·", "1/8 D" }, { "1/4 T", "1/4 T", "1/4 T" },
                                           { "1/4", "1/4", "1/4" }, { "1/4 ·", "1/4 ·", "1/4 D" }, { "1/2", "1/2", "1/2" } });
    if (id == "rv_type")    return pick ({ { "Placa", "Placa", "Plate" }, { "Sala", "Sala", "Room" }, { "Hall", "Hall", "Hall" },
                                           { "Cámara", "Cambra", "Chamber" }, { "Ambiente", "Ambient", "Ambience" } });
    return {};
}
} // namespace veu
