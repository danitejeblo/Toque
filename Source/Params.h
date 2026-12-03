#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Tabla única de parámetros: la usan el procesador (para crearlos),
// los presets (para aplicarlos) y la interfaz (para dibujar cada módulo).
namespace veu
{
enum Module
{
    M_IN = 0, M_CLEAN, M_DEESS, M_SUAU, M_FET, M_OPTO, M_SAT, M_EQ, M_DBL, M_ECO, M_SPACE, M_OUT, M_NUM
};

enum Kind { K_FLOAT = 0, K_BOOL, K_CHOICE };
enum Unit { U_NONE = 0, U_DB, U_HZ, U_MS, U_PCT, U_S, U_RATIO, U_CENTS, U_Q, U_BIPCT };

struct PSpec
{
    const char* id;
    int module;
    int kind;
    float min, max, def, centre;
    int unit;
    int numChoices;
};

// Orden = orden de los mandos dentro de cada módulo
inline const std::vector<PSpec>& paramSpecs()
{
    static const std::vector<PSpec> s = {
        // ---- Entrada
        { "in_gain",   M_IN,    K_FLOAT, -24, 24, 0, 0, U_DB, 0 },
        { "in_phase",  M_IN,    K_BOOL,  0, 1, 0, 0, U_NONE, 0 },

        // ---- Neteja: filtro, puerta y dos cortes
        { "cl_on",     M_CLEAN, K_BOOL,  0, 1, 1, 0, U_NONE, 0 },
        { "cl_hpf",    M_CLEAN, K_FLOAT, 20, 600, 80, 110, U_HZ, 0 },
        { "cl_slope",  M_CLEAN, K_CHOICE, 0, 1, 1, 0, U_NONE, 2 },
        { "cl_gthr",   M_CLEAN, K_FLOAT, -90, -20, -90, 0, U_DB, 0 },
        { "cl_grange", M_CLEAN, K_FLOAT, 0, 40, 12, 0, U_DB, 0 },
        { "cl_grel",   M_CLEAN, K_FLOAT, 20, 1000, 150, 150, U_MS, 0 },
        { "cl_c1f",    M_CLEAN, K_FLOAT, 80, 1200, 300, 300, U_HZ, 0 },
        { "cl_c1g",    M_CLEAN, K_FLOAT, -18, 0, 0, 0, U_DB, 0 },
        { "cl_c1q",    M_CLEAN, K_FLOAT, 0.3f, 8, 1.4f, 1.5f, U_Q, 0 },
        { "cl_c2f",    M_CLEAN, K_FLOAT, 400, 6000, 1000, 1500, U_HZ, 0 },
        { "cl_c2g",    M_CLEAN, K_FLOAT, -18, 0, 0, 0, U_DB, 0 },
        { "cl_c2q",    M_CLEAN, K_FLOAT, 0.3f, 10, 2, 2, U_Q, 0 },

        // ---- De-esser
        { "ds_on",     M_DEESS, K_BOOL,  0, 1, 1, 0, U_NONE, 0 },
        { "ds_freq",   M_DEESS, K_FLOAT, 2000, 12000, 6000, 6000, U_HZ, 0 },
        { "ds_thr",    M_DEESS, K_FLOAT, -60, 0, -30, 0, U_DB, 0 },
        { "ds_range",  M_DEESS, K_FLOAT, 0, 24, 8, 0, U_DB, 0 },
        { "ds_mode",   M_DEESS, K_CHOICE, 0, 1, 0, 0, U_NONE, 2 },
        { "ds_listen", M_DEESS, K_BOOL,  0, 1, 0, 0, U_NONE, 0 },

        // ---- Suau (supresor de resonancias)
        { "su_on",     M_SUAU,  K_BOOL,  0, 1, 1, 0, U_NONE, 0 },
        { "su_depth",  M_SUAU,  K_FLOAT, 0, 100, 30, 0, U_PCT, 0 },
        { "su_sharp",  M_SUAU,  K_FLOAT, 1, 10, 4, 0, U_NONE, 0 },
        { "su_sel",    M_SUAU,  K_FLOAT, 0, 10, 4, 0, U_NONE, 0 },
        { "su_low",    M_SUAU,  K_FLOAT, 100, 8000, 800, 1000, U_HZ, 0 },
        { "su_high",   M_SUAU,  K_FLOAT, 2000, 20000, 14000, 8000, U_HZ, 0 },
        { "su_att",    M_SUAU,  K_FLOAT, 1, 50, 5, 10, U_MS, 0 },
        { "su_rel",    M_SUAU,  K_FLOAT, 10, 500, 80, 100, U_MS, 0 },
        { "su_mix",    M_SUAU,  K_FLOAT, 0, 100, 100, 0, U_PCT, 0 },
        { "su_delta",  M_SUAU,  K_BOOL,  0, 1, 0, 0, U_NONE, 0 },

        // ---- Compresor 1: FET (rápido, picos)
        { "fet_on",    M_FET,   K_BOOL,  0, 1, 1, 0, U_NONE, 0 },
        { "fet_thr",   M_FET,   K_FLOAT, -50, 0, -18, 0, U_DB, 0 },
        { "fet_ratio", M_FET,   K_FLOAT, 1.5f, 20, 4, 5, U_RATIO, 0 },
        { "fet_att",   M_FET,   K_FLOAT, 0.05f, 10, 0.8f, 1, U_MS, 0 },
        { "fet_rel",   M_FET,   K_FLOAT, 20, 1200, 120, 150, U_MS, 0 },
        { "fet_makeup",M_FET,   K_FLOAT, 0, 24, 0, 0, U_DB, 0 },
        { "fet_auto",  M_FET,   K_BOOL,  0, 1, 1, 0, U_NONE, 0 },
        { "fet_color", M_FET,   K_FLOAT, 0, 100, 30, 0, U_PCT, 0 },
        { "fet_mix",   M_FET,   K_FLOAT, 0, 100, 100, 0, U_PCT, 0 },
        { "comp_order",M_FET,   K_CHOICE, 0, 1, 0, 0, U_NONE, 2 },

        // ---- Compresor 2: óptico (nivelador)
        { "opto_on",   M_OPTO,  K_BOOL,  0, 1, 1, 0, U_NONE, 0 },
        { "opto_amt",  M_OPTO,  K_FLOAT, 0, 100, 35, 0, U_PCT, 0 },
        { "opto_gain", M_OPTO,  K_FLOAT, 0, 24, 0, 0, U_DB, 0 },
        { "opto_auto", M_OPTO,  K_BOOL,  0, 1, 1, 0, U_NONE, 0 },
        { "opto_limit",M_OPTO,  K_BOOL,  0, 1, 0, 0, U_NONE, 0 },
        { "opto_mix",  M_OPTO,  K_FLOAT, 0, 100, 100, 0, U_PCT, 0 },

        // ---- Saturació
        { "sat_on",    M_SAT,   K_BOOL,  0, 1, 1, 0, U_NONE, 0 },
        { "sat_mode",  M_SAT,   K_CHOICE, 0, 3, 0, 0, U_NONE, 4 },
        { "sat_drive", M_SAT,   K_FLOAT, 0, 30, 6, 0, U_DB, 0 },
        { "sat_tone",  M_SAT,   K_FLOAT, -100, 100, 0, 0, U_BIPCT, 0 },
        { "sat_mix",   M_SAT,   K_FLOAT, 0, 100, 100, 0, U_PCT, 0 },

        // ---- EQ de color
        { "eq_on",     M_EQ,    K_BOOL,  0, 1, 1, 0, U_NONE, 0 },
        { "eq_lf",     M_EQ,    K_FLOAT, 40, 400, 100, 120, U_HZ, 0 },
        { "eq_lg",     M_EQ,    K_FLOAT, -12, 12, 0, 0, U_DB, 0 },
        { "eq_bf",     M_EQ,    K_FLOAT, 120, 1000, 250, 350, U_HZ, 0 },
        { "eq_bg",     M_EQ,    K_FLOAT, -12, 12, 0, 0, U_DB, 0 },
        { "eq_bq",     M_EQ,    K_FLOAT, 0.3f, 6, 1, 1.2f, U_Q, 0 },
        { "eq_pf",     M_EQ,    K_FLOAT, 800, 8000, 3000, 3000, U_HZ, 0 },
        { "eq_pg",     M_EQ,    K_FLOAT, -12, 12, 0, 0, U_DB, 0 },
        { "eq_pq",     M_EQ,    K_FLOAT, 0.3f, 6, 1, 1.2f, U_Q, 0 },
        { "eq_af",     M_EQ,    K_FLOAT, 5000, 20000, 12000, 10000, U_HZ, 0 },
        { "eq_ag",     M_EQ,    K_FLOAT, -12, 12, 0, 0, U_DB, 0 },
        { "eq_lpf",    M_EQ,    K_FLOAT, 2000, 22000, 22000, 9000, U_HZ, 0 },

        // ---- Doblador
        { "dbl_on",    M_DBL,   K_BOOL,  0, 1, 0, 0, U_NONE, 0 },
        { "dbl_amt",   M_DBL,   K_FLOAT, 0, 100, 35, 0, U_PCT, 0 },
        { "dbl_det",   M_DBL,   K_FLOAT, 0, 30, 8, 0, U_CENTS, 0 },
        { "dbl_dly",   M_DBL,   K_FLOAT, 5, 40, 14, 0, U_MS, 0 },
        { "dbl_width", M_DBL,   K_FLOAT, 0, 100, 80, 0, U_PCT, 0 },

        // ---- Eco (delay)
        { "dly_on",    M_ECO,   K_BOOL,  0, 1, 0, 0, U_NONE, 0 },
        { "dly_mode",  M_ECO,   K_CHOICE, 0, 2, 1, 0, U_NONE, 3 },
        { "dly_sync",  M_ECO,   K_CHOICE, 0, 8, 6, 0, U_NONE, 9 },
        { "dly_time",  M_ECO,   K_FLOAT, 20, 1500, 300, 250, U_MS, 0 },
        { "dly_fb",    M_ECO,   K_FLOAT, 0, 95, 25, 0, U_PCT, 0 },
        { "dly_hp",    M_ECO,   K_FLOAT, 20, 2000, 250, 300, U_HZ, 0 },
        { "dly_lp",    M_ECO,   K_FLOAT, 1000, 20000, 5000, 5000, U_HZ, 0 },
        { "dly_duck",  M_ECO,   K_FLOAT, 0, 100, 50, 0, U_PCT, 0 },
        { "dly_rev",   M_ECO,   K_FLOAT, 0, 100, 20, 0, U_PCT, 0 },
        { "dly_level", M_ECO,   K_FLOAT, -48, 6, -16, -12, U_DB, 0 },

        // ---- Espai (reverb)
        { "rv_on",     M_SPACE, K_BOOL,  0, 1, 0, 0, U_NONE, 0 },
        { "rv_type",   M_SPACE, K_CHOICE, 0, 4, 0, 0, U_NONE, 5 },
        { "rv_size",   M_SPACE, K_FLOAT, 0, 100, 50, 0, U_PCT, 0 },
        { "rv_decay",  M_SPACE, K_FLOAT, 0.2f, 10, 1.8f, 2, U_S, 0 },
        { "rv_pre",    M_SPACE, K_FLOAT, 0, 250, 30, 40, U_MS, 0 },
        { "rv_damp",   M_SPACE, K_FLOAT, 1000, 20000, 7000, 6000, U_HZ, 0 },
        { "rv_lowcut", M_SPACE, K_FLOAT, 20, 1000, 250, 200, U_HZ, 0 },
        { "rv_width",  M_SPACE, K_FLOAT, 0, 100, 100, 0, U_PCT, 0 },
        { "rv_mod",    M_SPACE, K_FLOAT, 0, 100, 30, 0, U_PCT, 0 },
        { "rv_duck",   M_SPACE, K_FLOAT, 0, 100, 25, 0, U_PCT, 0 },
        { "rv_level",  M_SPACE, K_FLOAT, -48, 6, -14, -12, U_DB, 0 },

        // ---- Sortida
        { "out_lim",   M_OUT,   K_BOOL,  0, 1, 1, 0, U_NONE, 0 },
        { "out_ceil",  M_OUT,   K_FLOAT, -12, 0, -1, 0, U_DB, 0 },
        { "out_gain",  M_OUT,   K_FLOAT, -24, 24, 0, 0, U_DB, 0 },
        { "out_mix",   M_OUT,   K_FLOAT, 0, 100, 100, 0, U_PCT, 0 },
    };
    return s;
}

inline const PSpec* findSpec (const juce::String& id)
{
    for (auto& p : paramSpecs())
        if (id == p.id) return &p;
    return nullptr;
}

// Nombre del parámetro "encendido" de cada módulo (o nullptr)
inline const char* moduleOnParam (int m)
{
    static const char* ids[M_NUM] = { nullptr, "cl_on", "ds_on", "su_on", "fet_on", "opto_on",
                                      "sat_on", "eq_on", "dbl_on", "dly_on", "rv_on", "out_lim" };
    return ids[m];
}

// Valores de sincronía del eco, en negras
inline float syncBeats (int idx)
{
    static const float b[9] = { 0.0f, 0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 2.0f / 3.0f, 1.0f, 1.5f, 2.0f };
    return b[juce::jlimit (0, 8, idx)];
}

inline juce::String formatValue (const PSpec& s, float v)
{
    switch (s.unit)
    {
        case U_DB:    return (v > 0 ? "+" : "") + juce::String (v, std::abs (v) < 10 ? 1 : 0) + " dB";
        case U_HZ:    return v >= 1000 ? juce::String (v / 1000.0f, v >= 10000 ? 1 : 2) + " kHz"
                                       : juce::String (juce::roundToInt (v)) + " Hz";
        case U_MS:    return v < 10 ? juce::String (v, 2) + " ms" : juce::String (juce::roundToInt (v)) + " ms";
        case U_PCT:   return juce::String (juce::roundToInt (v)) + " %";
        case U_BIPCT: return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v));
        case U_S:     return juce::String (v, 2) + " s";
        case U_RATIO: return juce::String (v, v < 10 ? 1 : 0) + ":1";
        case U_CENTS: return juce::String (v, 1) + " ct";
        case U_Q:     return "Q " + juce::String (v, 2);
        default:      return juce::String (v, 1);
    }
}
} // namespace veu
