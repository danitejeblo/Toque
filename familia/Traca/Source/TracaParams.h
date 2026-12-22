// Traca 2.0 — paràmetres (mateixos identificadors que la 1.0 on existien) i presets
#pragma once
#include <JuceHeader.h>
#include "TracaEngine.h"
#include "../../ChampinShared/ChampinLook.h"

namespace traca
{
enum Group { gSo, gFiltre, gEnv, gMoviment, gEfectes, kNumGroups };
inline const champin::Tr groupNames[kNumGroups] = { { "So", "Sonido", "Sound" }, { "Filtre", "Filtro", "Filter" }, { "Envolupants", "Envolventes", "Envelopes" },
                                                    { "Moviment", "Movimiento", "Motion" }, { "Efectes", "Efectos", "Effects" } };
enum class Kind { real, toggle, choice };
struct ParamDef { const char* id; Group grp; champin::Tr name; Kind kind; float lo, hi, def, skew; const char* unit; std::vector<champin::Tr> choices;
                  std::function<void (Params&, float)> apply; std::function<float (const Params&)> get; };
#define F(m) [] (Params& p, float v) { p.m = v; }, [] (const Params& p) { return (float) p.m; }
#define I(m) [] (Params& p, float v) { p.m = (int) std::lround (v); }, [] (const Params& p) { return (float) p.m; }

inline const std::vector<champin::Tr>& waves() { static const std::vector<champin::Tr> w = { { "Serra", "Sierra", "Saw" }, { "Quadrada", "Cuadrada", "Square" }, { "Pols", "Pulso", "Pulse" }, { "Triangle", "Triángulo", "Triangle" }, { "Sinus", "Seno", "Sine" } }; return w; }

inline const std::vector<ParamDef>& paramDefs()
{
    static const std::vector<ParamDef> d = {
        { "engine", gSo, { "Motor", "Motor", "Engine" }, Kind::choice, 0, 2, 0, 0, "", { { "Analògic", "Analógico", "Analog" }, { "Corda", "Cuerda", "String" }, { "FM", "FM", "FM" } }, I (engine) },
        { "waveA", gSo, { "Ona A", "Onda A", "Wave A" }, Kind::choice, 0, 4, 0, 0, "", waves(), I (waveA) },
        { "waveB", gSo, { "Ona B", "Onda B", "Wave B" }, Kind::choice, 0, 4, 1, 0, "", waves(), I (waveB) },
        { "mixB", gSo, { "Mescla B", "Mezcla B", "Mix B" }, Kind::real, 0, 1, 0.4f, 0, "", {}, F (mixB) },
        { "detune", gSo, { "Desafinació", "Desafinación", "Detune" }, Kind::real, 0, 1, 0.12f, 0, "", {}, F (detune) },
        { "semiB", gSo, { "Semitons B", "Semitonos B", "Semitones B" }, Kind::real, -12, 12, 0, 0, "st", {}, F (semiB) },
        { "noise", gSo, { "Soroll", "Ruido", "Noise" }, Kind::real, 0, 1, 0, 0, "", {}, F (noise) },
        { "pw", gSo, { "Amplada pols", "Ancho pulso", "Pulse width" }, Kind::real, 0.05f, 0.95f, 0.35f, 0, "", {}, F (pw) },
        { "fmRatio", gSo, { "FM ràtio", "FM ratio", "FM ratio" }, Kind::real, 0.5f, 8, 2, 2, "", {}, F (fmRatio) },
        { "fmIndex", gSo, { "FM índex", "FM índice", "FM index" }, Kind::real, 0, 10, 2.5f, 0, "", {}, F (fmIndex) },
        { "fmDecay", gSo, { "FM caiguda", "FM caída", "FM decay" }, Kind::real, 0, 1, 0.3f, 0, "", {}, F (fmDecay) },
        { "strDecay", gSo, { "Corda: durada", "Cuerda: duración", "String decay" }, Kind::real, 0, 1, 0.6f, 0, "", {}, F (strDecay) },
        { "strBright", gSo, { "Corda: brillo", "Cuerda: brillo", "String bright" }, Kind::real, 0, 1, 0.6f, 0, "", {}, F (strBright) },
        { "octave", gSo, { "Octava", "Octava", "Octave" }, Kind::real, -2, 2, 0, 0, "", {}, I (octave) },
        { "cutoff", gFiltre, { "Tall", "Corte", "Cutoff" }, Kind::real, 0, 1, 0.55f, 0, "", {}, F (cutoff) },
        { "reso", gFiltre, { "Ressonància", "Resonancia", "Resonance" }, Kind::real, 0, 1, 0.25f, 0, "", {}, F (reso) },
        { "envAmt", gFiltre, { "Env filtre", "Env filtro", "Filter env" }, Kind::real, -1, 1, 0.45f, 0, "", {}, F (envAmt) },
        { "drive", gFiltre, { "Drive", "Drive", "Drive" }, Kind::real, 0, 1, 0.15f, 0, "", {}, F (drive) },
        { "attack", gEnv, { "Atac", "Ataque", "Attack" }, Kind::real, 0.001f, 2, 0.003f, 0.1f, "s", {}, F (a) },
        { "decay", gEnv, { "Caiguda", "Caída", "Decay" }, Kind::real, 0.01f, 3, 0.25f, 0.4f, "s", {}, F (d) },
        { "sustain", gEnv, { "Sosteniment", "Sostenido", "Sustain" }, Kind::real, 0, 1, 0.6f, 0, "", {}, F (s) },
        { "release", gEnv, { "Alliberament", "Liberación", "Release" }, Kind::real, 0.01f, 4, 0.25f, 0.5f, "s", {}, F (r) },
        { "fAttack", gEnv, { "F atac", "F ataque", "F attack" }, Kind::real, 0.001f, 2, 0.002f, 0.1f, "s", {}, F (fa) },
        { "fDecay", gEnv, { "F caiguda", "F caída", "F decay" }, Kind::real, 0.01f, 3, 0.22f, 0.4f, "s", {}, F (fd) },
        { "fSustain", gEnv, { "F sosteniment", "F sostenido", "F sustain" }, Kind::real, 0, 1, 0.2f, 0, "", {}, F (fs) },
        { "fRelease", gEnv, { "F alliberament", "F liberación", "F release" }, Kind::real, 0.01f, 4, 0.2f, 0.5f, "s", {}, F (fr) },
        { "lfoRate", gMoviment, { "LFO velocitat", "LFO velocidad", "LFO rate" }, Kind::real, 0.05f, 20, 4, 3, "Hz", {}, F (lfoRate) },
        { "lfoPitch", gMoviment, { "LFO afinació", "LFO afinación", "LFO pitch" }, Kind::real, 0, 1, 0, 0, "", {}, F (lfoPitch) },
        { "lfoFilter", gMoviment, { "LFO filtre", "LFO filtro", "LFO filter" }, Kind::real, 0, 1, 0.1f, 0, "", {}, F (lfoFilter) },
        { "chorus", gEfectes, { "Chorus", "Chorus", "Chorus" }, Kind::real, 0, 1, 0.25f, 0, "", {}, F (chorus) },
        { "delayMix", gEfectes, { "Delay", "Delay", "Delay" }, Kind::real, 0, 1, 0.18f, 0, "", {}, F (delayMix) },
        { "delayTime", gEfectes, { "Temps delay", "Tiempo delay", "Delay time" }, Kind::choice, 0, 5, 3, 0, "", { { "1/16", "1/16", "1/16" }, { "1/16·", "1/16·", "1/16·" }, { "1/8", "1/8", "1/8" }, { "1/8·", "1/8·", "1/8·" }, { "1/4", "1/4", "1/4" }, { "1/4·", "1/4·", "1/4·" } }, I (delaySync) },
        { "delayFb", gEfectes, { "Repeticions", "Repeticiones", "Feedback" }, Kind::real, 0, 0.9f, 0.35f, 0, "", {}, F (delayFb) },
        { "reverbMix", gEfectes, { "Reverb", "Reverb", "Reverb" }, Kind::real, 0, 1, 0.15f, 0, "", {}, F (reverbMix) },
        { "reverbSize", gEfectes, { "Mida sala", "Tamaño sala", "Room size" }, Kind::real, 0, 1, 0.5f, 0, "", {}, F (reverbSize) },
        { "pumpAmt", gEfectes, { "Pump", "Pump", "Pump" }, Kind::real, 0, 1, 0, 0, "", {}, F (pumpAmt) },
        { "pumpRate", gEfectes, { "Pump ritme", "Pump ritmo", "Pump rate" }, Kind::choice, 0, 3, 0, 0, "", { { "1/4", "1/4", "1/4" }, { "1/8", "1/8", "1/8" }, { "1/2", "1/2", "1/2" }, { "Compàs", "Compás", "Bar" } }, I (pumpRate) },
        { "pumpRel", gEfectes, { "Pump recuperació", "Pump recuperación", "Pump release" }, Kind::real, 0.1f, 1, 0.6f, 0, "", {}, F (pumpRel) },
        { "level", gEfectes, { "Volum", "Volumen", "Volume" }, Kind::real, 0, 1, 0.7f, 0, "", {}, F (level) },
    };
    return d;
}
#undef F
#undef I

struct Preset { champin::Tr name; int style; int phrase; std::function<void (Params&)> make; };
inline const std::vector<Preset>& presets()
{
    using P = Params;
    static const std::vector<Preset> list = {
        { { "Nit al Grau", "Noche en el Grau", "Night at the Grau" }, 0, 0, [] (P& p) { p.waveA = 0; p.waveB = 0; p.mixB = 0.5f; p.detune = 0.3f; p.cutoff = 0.4f; p.reso = 0.35f; p.envAmt = 0.5f; p.d = 0.18f; p.s = 0.3f; p.delayMix = 0.22f; p.reverbMix = 0.2f; p.level = 1.00f; } },
        { { "Acid Benicarló", "Acid Benicarló", "Benicarló acid" }, 0, 1, [] (P& p) { p.waveA = 0; p.mixB = 0; p.cutoff = 0.25f; p.reso = 0.82f; p.envAmt = 0.65f; p.fd = 0.15f; p.fs = 0; p.drive = 0.55f; p.octave = -1; p.s = 0.8f; p.delayMix = 0.15f; p.reverbMix = 0.08f; p.level = 0.65f; } },
        { { "Bacallà de matinada", "Bacalao de madrugada", "Dawn bakalao" }, 0, 3, [] (P& p) { p.waveA = 2; p.waveB = 0; p.pw = 0.2f; p.mixB = 0.5f; p.detune = 0.5f; p.cutoff = 0.5f; p.reso = 0.5f; p.envAmt = 0.4f; p.d = 0.12f; p.s = 0.0f; p.r = 0.1f; p.chorus = 0.4f; p.delayMix = 0.3f; p.delaySync = 3; p.reverbMix = 0.25f; p.level = 0.95f; } },
        { { "Cassette 86", "Casete 86", "Cassette 86" }, 1, 0, [] (P& p) { p.waveA = 1; p.waveB = 0; p.mixB = 0.35f; p.detune = 0.2f; p.cutoff = 0.5f; p.reso = 0.2f; p.chorus = 0.55f; p.lfoPitch = 0.02f; p.lfoRate = 0.8f; p.delayMix = 0.2f; p.reverbMix = 0.25f; p.level = 0.31f; } },
        { { "Fogueres", "Hogueras", "Bonfires" }, 1, 4, [] (P& p) { p.engine = 2; p.fmRatio = 3; p.fmIndex = 3; p.fmDecay = 0.5f; p.d = 0.3f; p.s = 0.4f; p.chorus = 0.3f; p.delayMix = 0.2f; p.reverbMix = 0.3f; p.reverbSize = 0.7f; p.level = 0.45f; } },
        { { "Rumba Lavapiés", "Rumba Lavapiés", "Lavapiés rumba" }, 2, 3, [] (P& p) { p.engine = 1; p.strDecay = 0.55f; p.strBright = 0.65f; p.r = 0.15f; p.chorus = 0.1f; p.reverbMix = 0.15f; p.delayMix = 0.05f; p.level = 0.77f; } },
        { { "Paella a la terrassa", "Paella en la terraza", "Paella on the terrace" }, 2, 6, [] (P& p) { p.engine = 1; p.strDecay = 0.4f; p.strBright = 0.8f; p.r = 0.1f; p.reverbMix = 0.12f; p.delayMix = 0.08f; p.chorus = 0.2f; p.level = 0.65f; } },
        { { "Desert Highway", "Desert Highway", "Desert Highway" }, 3, 6, [] (P& p) { p.engine = 1; p.strDecay = 0.8f; p.strBright = 0.45f; p.octave = -1; p.delayMix = 0.25f; p.delaySync = 3; p.delayFb = 0.45f; p.reverbMix = 0.3f; p.reverbSize = 0.8f; p.level = 0.20f; } },
        { { "Terrassa", "Terraza", "Terrace" }, 3, 0, [] (P& p) { p.engine = 1; p.strDecay = 0.6f; p.strBright = 0.55f; p.reverbMix = 0.18f; p.chorus = 0.15f; p.level = 0.55f; } },
        { { "Ocanya", "Ocaña", "Ocaña" }, 4, 3, [] (P& p) { p.engine = 2; p.fmRatio = 1.5f; p.fmIndex = 4; p.fmDecay = 0.4f; p.d = 0.4f; p.s = 0.2f; p.delayMix = 0.25f; p.reverbMix = 0.25f; p.level = 0.53f; } },
        { { "Saeta Digital", "Saeta Digital", "Digital saeta" }, 4, 0, [] (P& p) { p.waveA = 0; p.waveB = 4; p.mixB = 0.4f; p.cutoff = 0.65f; p.envAmt = 0.2f; p.a = 0.08f; p.s = 0.9f; p.r = 1.2f; p.lfoPitch = 0.05f; p.lfoRate = 5.5f; p.reverbMix = 0.4f; p.reverbSize = 0.9f; p.delayMix = 0.2f; p.level = 0.22f; } },
        { { "Camarada", "Camarada", "Comrade" }, 5, 0, [] (P& p) { p.engine = 1; p.strDecay = 0.7f; p.strBright = 0.5f; p.reverbMix = 0.2f; p.chorus = 0.2f; p.level = 1.00f; } },
    };
    return list;
}
} // namespace traca
