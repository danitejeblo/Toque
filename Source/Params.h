// ChampinAudio Traca - parámetros y presets
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace traca
{
// Valores efectivos de sonido (ya con macros aplicados), leídos por las voces
struct SoundParams
{
    int engine = 0;           // 0 Analógico, 1 Corda, 2 FM
    int waveA = 0, waveB = 0; // 0 sierra 1 cuadrada 2 pulso 3 triángulo 4 seno
    float mixB = 0.5f, detune = 8.0f, semiB = 0.0f, sub = 0.0f, noise = 0.0f, pw = 0.3f;
    float fmRatio = 2.0f, fmIndex = 2.0f, fmDecay = 0.5f;
    float cordaDecay = 3.0f, cordaBright = 0.6f;
    float cutoff = 3000.0f, reso = 0.2f, fenv = 0.3f, drive = 0.1f, keytrack = 0.5f;
    float aA = 0.005f, aD = 0.3f, aS = 0.8f, aR = 0.3f;
    float fA = 0.005f, fD = 0.4f, fS = 0.3f, fR = 0.4f;
    float lfoRate = 4.0f, lfoPitch = 0.0f, lfoFilter = 0.0f;
    float glideUnused = 0.0f;
};

namespace id
{
    #define TRACA_ID(x) inline constexpr const char* x = #x;
    TRACA_ID(engine) TRACA_ID(waveA) TRACA_ID(waveB) TRACA_ID(mixB) TRACA_ID(detune) TRACA_ID(semiB)
    TRACA_ID(sub) TRACA_ID(noise) TRACA_ID(pw) TRACA_ID(fmRatio) TRACA_ID(fmIndex) TRACA_ID(fmDecay)
    TRACA_ID(cordaDecay) TRACA_ID(cordaBright) TRACA_ID(cutoff) TRACA_ID(reso) TRACA_ID(fenv) TRACA_ID(drive)
    TRACA_ID(aA) TRACA_ID(aD) TRACA_ID(aS) TRACA_ID(aR) TRACA_ID(fA) TRACA_ID(fD) TRACA_ID(fS) TRACA_ID(fR)
    TRACA_ID(lfoRate) TRACA_ID(lfoPitch) TRACA_ID(lfoFilter)
    TRACA_ID(chorus) TRACA_ID(delayMix) TRACA_ID(delayTime) TRACA_ID(delayFb) TRACA_ID(reverbMix) TRACA_ID(reverbSize)
    TRACA_ID(octave) TRACA_ID(swing) TRACA_ID(level)
    TRACA_ID(cos) TRACA_ID(brillo) TRACA_ID(moviment) TRACA_ID(espai)
    TRACA_ID(latch) TRACA_ID(phraseKeys) TRACA_ID(style) TRACA_ID(energy)
    #undef TRACA_ID
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto f = [&] (const char* pid, const char* name, float lo, float hi, float def, float skewCentre = -1.0f)
    {
        NormalisableRange<float> r (lo, hi);
        if (skewCentre > 0) r.setSkewForCentre (skewCentre);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid, 1 }, name, r, def));
    };
    auto c = [&] (const char* pid, const char* name, StringArray items, int def)
    { l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid, 1 }, name, items, def)); };

    const StringArray waves { "Sierra", "Cuadrada", "Pulso", "Triangulo", "Seno" };

    // Macros (los cuatro grandes)
    f (id::cos, "Cos", 0, 1, 0.5f);
    f (id::brillo, "Brillo", 0, 1, 0.5f);
    f (id::moviment, "Moviment", 0, 1, 0.5f);
    f (id::espai, "Espai", 0, 1, 0.5f);

    // Interpretación
    c (id::style, "Estil", StringArray { "Electro", "Synth-pop 80", "Rumba", "Americana", "Copla electronica", "Cantautor" }, 0);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { id::phraseKeys, 1 }, "Frases en teclas", false));
    f (id::swing, "Swing", 0, 1, 0.0f);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { id::octave, 1 }, "Octava", -2, 2, 0));
    f (id::level, "Volum", -24, 6, -6);

    // Motor
    c (id::engine, "Motor", StringArray { "Analogic", "Corda", "FM" }, 0);
    c (id::waveA, "Ona A", waves, 0);
    c (id::waveB, "Ona B", waves, 0);
    f (id::mixB, "Mescla B", 0, 1, 0.5f);
    f (id::detune, "Desafinacio", 0, 50, 8);
    f (id::semiB, "Semitons B", -24, 24, 0);
    f (id::sub, "Sub", 0, 1, 0.2f);
    f (id::noise, "Soroll", 0, 1, 0.0f);
    f (id::pw, "Amplada pols", 0.05f, 0.5f, 0.3f);
    f (id::fmRatio, "FM Ratio", 0.5f, 8.0f, 2.0f);
    f (id::fmIndex, "FM Index", 0.0f, 10.0f, 2.0f);
    f (id::fmDecay, "FM Decay", 0.01f, 3.0f, 0.5f, 0.4f);
    f (id::cordaDecay, "Corda Decay", 0.1f, 10.0f, 3.0f, 2.0f);
    f (id::cordaBright, "Corda Brillo", 0.0f, 1.0f, 0.6f);

    // Filtro
    f (id::cutoff, "Tall", 20.0f, 20000.0f, 3000.0f, 1000.0f);
    f (id::reso, "Ressonancia", 0, 1, 0.2f);
    f (id::fenv, "Env filtre", -1, 1, 0.3f);
    f (id::drive, "Drive", 0, 1, 0.1f);

    // Envolventes
    f (id::aA, "Atac", 0.001f, 4.0f, 0.005f, 0.2f);
    f (id::aD, "Caiguda", 0.005f, 4.0f, 0.3f, 0.5f);
    f (id::aS, "Sosteniment", 0, 1, 0.8f);
    f (id::aR, "Alliberament", 0.005f, 6.0f, 0.3f, 0.6f);
    f (id::fA, "F Atac", 0.001f, 4.0f, 0.005f, 0.2f);
    f (id::fD, "F Caiguda", 0.005f, 4.0f, 0.4f, 0.5f);
    f (id::fS, "F Sosteniment", 0, 1, 0.3f);
    f (id::fR, "F Alliberament", 0.005f, 6.0f, 0.4f, 0.6f);

    // LFO
    f (id::lfoRate, "LFO Velocitat", 0.05f, 20.0f, 4.0f, 3.0f);
    f (id::lfoPitch, "LFO Afinacio", 0, 1, 0.0f);
    f (id::lfoFilter, "LFO Filtre", 0, 1, 0.0f);

    // Efectos
    f (id::chorus, "Chorus", 0, 1, 0.2f);
    f (id::delayMix, "Delay", 0, 1, 0.15f);
    c (id::delayTime, "Temps delay", StringArray { "1/16", "1/8", "1/8 puntillo", "1/4", "1/4 puntillo" }, 2);
    f (id::delayFb, "Delay feedback", 0, 0.9f, 0.35f);
    f (id::reverbMix, "Reverb", 0, 1, 0.2f);
    f (id::reverbSize, "Mida sala", 0, 1, 0.5f);
    return l;
}

// --------------------------------------------------------------------- presets
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values; // valores reales (no normalizados)
};

inline const std::vector<Preset>& presets()
{
    // estilo: 0 Electro 1 Synth-pop 2 Rumba 3 Americana 4 Copla 5 Cantautor
    static const std::vector<Preset> p = {
    { "Nit al Grau",        { {id::style,0},{id::engine,0},{id::waveA,0},{id::waveB,1},{id::mixB,0.4f},{id::detune,12},{id::sub,0.5f},
                              {id::cutoff,900},{id::reso,0.55f},{id::fenv,0.6f},{id::drive,0.35f},{id::aA,0.002f},{id::aD,0.25f},{id::aS,0.4f},{id::aR,0.12f},
                              {id::fA,0.001f},{id::fD,0.22f},{id::fS,0.1f},{id::fR,0.2f},{id::chorus,0.1f},{id::delayMix,0.18f},{id::reverbMix,0.15f},{id::octave,-1},{id::swing,0} } },
    { "Acid Benicarlo",     { {id::style,0},{id::engine,0},{id::waveA,0},{id::waveB,0},{id::mixB,0.0f},{id::detune,0},{id::sub,0.3f},
                              {id::cutoff,500},{id::reso,0.8f},{id::fenv,0.8f},{id::drive,0.55f},{id::aA,0.001f},{id::aD,0.2f},{id::aS,0.6f},{id::aR,0.08f},
                              {id::fA,0.001f},{id::fD,0.18f},{id::fS,0.0f},{id::fR,0.1f},{id::chorus,0.0f},{id::delayMix,0.25f},{id::reverbMix,0.1f},{id::octave,-1} } },
    { "Neo",                { {id::style,1},{id::engine,0},{id::waveA,0},{id::waveB,0},{id::mixB,0.5f},{id::detune,18},{id::sub,0.2f},
                              {id::cutoff,2400},{id::reso,0.25f},{id::fenv,0.35f},{id::drive,0.1f},{id::aA,0.01f},{id::aD,0.6f},{id::aS,0.7f},{id::aR,0.5f},
                              {id::fA,0.01f},{id::fD,0.6f},{id::fS,0.4f},{id::fR,0.5f},{id::lfoRate,0.4f},{id::lfoFilter,0.15f},{id::chorus,0.5f},{id::delayMix,0.2f},{id::reverbMix,0.3f} } },
    { "Cassette 86",        { {id::style,1},{id::engine,2},{id::fmRatio,1.0f},{id::fmIndex,3.0f},{id::fmDecay,0.6f},{id::sub,0.1f},
                              {id::cutoff,6000},{id::reso,0.1f},{id::fenv,0.1f},{id::aA,0.003f},{id::aD,1.2f},{id::aS,0.4f},{id::aR,0.6f},
                              {id::lfoRate,5.0f},{id::lfoPitch,0.05f},{id::chorus,0.55f},{id::delayMix,0.15f},{id::reverbMix,0.25f} } },
    { "Ventilador",         { {id::style,2},{id::engine,1},{id::cordaDecay,1.8f},{id::cordaBright,0.7f},{id::sub,0.0f},{id::noise,0.05f},
                              {id::cutoff,7000},{id::reso,0.1f},{id::fenv,0.1f},{id::aA,0.001f},{id::aD,1.5f},{id::aS,0.0f},{id::aR,0.25f},
                              {id::chorus,0.15f},{id::delayMix,0.05f},{id::reverbMix,0.25f},{id::swing,0.12f} } },
    { "Rumba Lavapies",     { {id::style,2},{id::engine,0},{id::waveA,1},{id::waveB,3},{id::mixB,0.5f},{id::detune,6},{id::sub,0.25f},
                              {id::cutoff,1800},{id::reso,0.2f},{id::fenv,0.4f},{id::drive,0.25f},{id::aA,0.002f},{id::aD,0.35f},{id::aS,0.2f},{id::aR,0.15f},
                              {id::fA,0.001f},{id::fD,0.25f},{id::fS,0.1f},{id::chorus,0.3f},{id::reverbMix,0.2f},{id::swing,0.15f} } },
    { "Porch",              { {id::style,3},{id::engine,1},{id::cordaDecay,4.0f},{id::cordaBright,0.85f},{id::noise,0.0f},
                              {id::cutoff,9000},{id::reso,0.05f},{id::fenv,0.0f},{id::aA,0.001f},{id::aD,3.0f},{id::aS,0.0f},{id::aR,0.4f},
                              {id::chorus,0.05f},{id::delayMix,0.08f},{id::reverbMix,0.2f},{id::swing,0.3f} } },
    { "Desert Highway",     { {id::style,3},{id::engine,0},{id::waveA,3},{id::waveB,0},{id::mixB,0.35f},{id::detune,4},{id::sub,0.3f},
                              {id::cutoff,1400},{id::reso,0.15f},{id::fenv,0.25f},{id::drive,0.3f},{id::aA,0.01f},{id::aD,0.8f},{id::aS,0.6f},{id::aR,0.6f},
                              {id::lfoRate,5.5f},{id::lfoPitch,0.08f},{id::chorus,0.2f},{id::delayMix,0.25f},{id::delayTime,4},{id::reverbMix,0.35f},{id::reverbSize,0.75f},{id::swing,0.35f} } },
    { "Ocanya",             { {id::style,4},{id::engine,0},{id::waveA,2},{id::waveB,0},{id::mixB,0.5f},{id::detune,22},{id::semiB,-12},{id::sub,0.45f},{id::pw,0.15f},
                              {id::cutoff,700},{id::reso,0.35f},{id::fenv,0.3f},{id::drive,0.3f},{id::aA,0.08f},{id::aD,1.0f},{id::aS,0.8f},{id::aR,1.5f},
                              {id::fA,0.3f},{id::fD,1.5f},{id::fS,0.3f},{id::lfoRate,0.2f},{id::lfoFilter,0.3f},{id::chorus,0.35f},{id::delayMix,0.2f},{id::reverbMix,0.45f},{id::reverbSize,0.85f},{id::octave,-1} } },
    { "Saeta Digital",      { {id::style,4},{id::engine,2},{id::fmRatio,3.5f},{id::fmIndex,4.0f},{id::fmDecay,1.5f},{id::sub,0.2f},
                              {id::cutoff,3500},{id::reso,0.2f},{id::fenv,0.2f},{id::aA,0.002f},{id::aD,2.0f},{id::aS,0.3f},{id::aR,1.8f},
                              {id::chorus,0.2f},{id::delayMix,0.3f},{id::delayTime,3},{id::reverbMix,0.5f},{id::reverbSize,0.9f} } },
    { "Terrassa",           { {id::style,5},{id::engine,2},{id::fmRatio,1.0f},{id::fmIndex,1.5f},{id::fmDecay,0.8f},{id::sub,0.05f},
                              {id::cutoff,5000},{id::reso,0.05f},{id::fenv,0.1f},{id::aA,0.002f},{id::aD,1.8f},{id::aS,0.35f},{id::aR,0.7f},
                              {id::lfoRate,4.5f},{id::lfoFilter,0.05f},{id::chorus,0.45f},{id::delayMix,0.05f},{id::reverbMix,0.25f},{id::swing,0.08f} } },
    { "Camarada",           { {id::style,5},{id::engine,1},{id::cordaDecay,5.0f},{id::cordaBright,0.55f},
                              {id::cutoff,6000},{id::reso,0.05f},{id::fenv,0.0f},{id::aA,0.001f},{id::aD,4.0f},{id::aS,0.0f},{id::aR,0.6f},
                              {id::chorus,0.25f},{id::delayMix,0.05f},{id::reverbMix,0.3f},{id::swing,0.08f} } },
    };
    return p;
}
} // namespace traca
