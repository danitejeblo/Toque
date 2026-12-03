#pragma once
#include "Lang.h"

// ============================================================================
//  Presets de fábrica. Cada preset parte de los valores por defecto
//  ("Punto de partida") y cambia sólo lo necesario.
//  Están pensados para una entrada ajustada con «Aprender nivel» (≈ −18 dBFS RMS).
// ============================================================================
namespace veu
{
enum Cat { C_START = 0, C_POP, C_SONG, C_ROCK, C_URBAN, C_FLAMENCO, C_JAZZ, C_ELECTRO, C_BACKING, C_SPEECH, C_FX, C_NUM };

inline juce::String categoryName (int c, int lang)
{
    static const char* t[C_NUM][3] = {
        { "Inicio", "Inici", "Start" },
        { "Pop", "Pop", "Pop" },
        { "Cantautor", "Cantautor", "Singer-songwriter" },
        { "Rock", "Rock", "Rock" },
        { "Urbano / Rap", "Urbà / Rap", "Urban / Rap" },
        { "Flamenco / Copla", "Flamenc / Copla", "Flamenco / Copla" },
        { "Jazz / Soul", "Jazz / Soul", "Jazz / Soul" },
        { "Electrónica", "Electrònica", "Electronic" },
        { "Coros", "Cors", "Backing vocals" },
        { "Palabra", "Paraula", "Spoken word" },
        { "Efectos", "Efectes", "Effects" } };
    return u8 (t[juce::jlimit (0, C_NUM - 1, c)][juce::jlimit (0, 2, lang)]);
}

struct Preset
{
    int cat;
    const char* name[3];
    std::vector<std::pair<const char*, float>> v;
};

inline const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> p = {
        // ------------------------------------------------------------ Inicio
        { C_START, { "Punto de partida", "Punt de partida", "Starting point" }, {} },
        { C_START, { "Limpio y natural", "Net i natural", "Clean & natural" },
          { { "su_depth", 25 }, { "fet_thr", -14 }, { "fet_ratio", 3 }, { "fet_color", 15 }, { "opto_amt", 25 },
            { "sat_mode", 2 }, { "sat_drive", 3 }, { "eq_ag", 1.5f } } },
        { C_START, { "Sólo limpieza", "Només neteja", "Cleanup only" },
          { { "su_depth", 35 }, { "fet_on", 0 }, { "opto_on", 0 }, { "sat_on", 0 }, { "eq_on", 0 } } },
        { C_START, { "Doble compresión clásica", "Doble compressió clàssica", "Classic double compression" },
          { { "fet_thr", -22 }, { "fet_ratio", 6 }, { "fet_att", 0.3f }, { "fet_rel", 80 }, { "fet_color", 40 },
            { "opto_amt", 50 }, { "sat_drive", 5 }, { "eq_pg", 1.5f }, { "eq_ag", 2.5f } } },

        // ------------------------------------------------------------ Pop
        { C_POP, { "Pop brillante", "Pop brillant", "Bright pop" },
          { { "cl_hpf", 100 }, { "cl_c1f", 300 }, { "cl_c1g", -2.5f }, { "ds_thr", -32 }, { "ds_range", 10 },
            { "su_depth", 45 }, { "su_sharp", 5 }, { "fet_thr", -22 }, { "fet_ratio", 6 }, { "fet_att", 0.3f }, { "fet_rel", 80 },
            { "fet_color", 35 }, { "opto_amt", 45 }, { "sat_drive", 8 }, { "eq_pf", 3500 }, { "eq_pg", 2 }, { "eq_pq", 0.8f },
            { "eq_af", 12000 }, { "eq_ag", 4 },
            { "dly_on", 1 }, { "dly_mode", 1 }, { "dly_sync", 3 }, { "dly_fb", 18 }, { "dly_level", -22 }, { "dly_duck", 70 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_size", 45 }, { "rv_decay", 1.6f }, { "rv_pre", 40 }, { "rv_level", -18 },
            { "rv_lowcut", 300 }, { "rv_damp", 8000 }, { "rv_duck", 40 } } },
        { C_POP, { "Pop moderno de radio", "Pop modern de ràdio", "Modern radio pop" },
          { { "cl_hpf", 110 }, { "cl_c1g", -3 }, { "ds_thr", -34 }, { "ds_range", 12 }, { "su_depth", 50 }, { "su_sharp", 5 },
            { "fet_thr", -26 }, { "fet_ratio", 8 }, { "fet_att", 0.2f }, { "fet_rel", 70 }, { "fet_color", 40 },
            { "opto_amt", 55 }, { "sat_mode", 2 }, { "sat_drive", 9 }, { "eq_bg", -1.5f }, { "eq_bf", 320 },
            { "eq_pf", 3800 }, { "eq_pg", 2.5f }, { "eq_ag", 5 }, { "eq_af", 12000 },
            { "dly_on", 1 }, { "dly_sync", 6 }, { "dly_fb", 22 }, { "dly_level", -24 }, { "dly_duck", 80 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_size", 40 }, { "rv_decay", 1.4f }, { "rv_level", -20 }, { "rv_lowcut", 350 }, { "rv_duck", 50 } } },
        { C_POP, { "Pop íntimo", "Pop íntim", "Intimate pop" },
          { { "fet_thr", -16 }, { "fet_ratio", 3 }, { "fet_att", 2 }, { "fet_rel", 150 }, { "opto_amt", 40 },
            { "sat_mode", 1 }, { "sat_drive", 5 }, { "eq_bf", 200 }, { "eq_bg", 1 }, { "eq_ag", 2.5f },
            { "rv_on", 1 }, { "rv_type", 1 }, { "rv_size", 30 }, { "rv_decay", 0.9f }, { "rv_level", -20 } } },
        { C_POP, { "Balada con aire", "Balada amb aire", "Airy ballad" },
          { { "cl_hpf", 90 }, { "su_depth", 35 }, { "fet_thr", -16 }, { "fet_ratio", 3 }, { "fet_att", 1.5f }, { "fet_rel", 200 },
            { "opto_amt", 45 }, { "sat_drive", 5 }, { "eq_pg", 1 }, { "eq_ag", 3.5f }, { "eq_af", 14000 },
            { "dly_on", 1 }, { "dly_sync", 6 }, { "dly_fb", 25 }, { "dly_level", -24 }, { "dly_rev", 40 },
            { "rv_on", 1 }, { "rv_type", 2 }, { "rv_size", 60 }, { "rv_decay", 2.8f }, { "rv_pre", 60 }, { "rv_level", -14 }, { "rv_duck", 35 } } },
        { C_POP, { "Voz femenina pop", "Veu femenina pop", "Female pop vocal" },
          { { "cl_hpf", 120 }, { "cl_c2f", 2500 }, { "cl_c2g", -2 }, { "cl_c2q", 3 }, { "ds_freq", 7500 }, { "ds_range", 10 },
            { "su_depth", 45 }, { "su_low", 1500 }, { "fet_thr", -20 }, { "fet_ratio", 5 }, { "opto_amt", 40 },
            { "sat_drive", 6 }, { "eq_bf", 350 }, { "eq_bg", -1 }, { "eq_pf", 4500 }, { "eq_pg", 1.5f }, { "eq_ag", 3 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_level", -18 }, { "rv_lowcut", 300 } } },
        { C_POP, { "Voz masculina pop", "Veu masculina pop", "Male pop vocal" },
          { { "cl_hpf", 85 }, { "cl_c1f", 280 }, { "cl_c1g", -3 }, { "ds_freq", 5500 }, { "su_depth", 40 },
            { "fet_thr", -20 }, { "fet_ratio", 5 }, { "opto_amt", 40 }, { "sat_drive", 7 },
            { "eq_lf", 120 }, { "eq_lg", 1.5f }, { "eq_pg", 2 }, { "eq_ag", 3 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_level", -18 } } },

        // ------------------------------------------------------------ Cantautor
        { C_SONG, { "Cantautor cálido", "Cantautor càlid", "Warm singer-songwriter" },
          { { "cl_hpf", 75 }, { "cl_slope", 0 }, { "su_depth", 25 }, { "fet_thr", -15 }, { "fet_ratio", 3 }, { "fet_att", 3 },
            { "fet_rel", 150 }, { "fet_color", 40 }, { "opto_amt", 40 }, { "sat_mode", 1 }, { "sat_drive", 7 },
            { "eq_lf", 110 }, { "eq_lg", 2 }, { "eq_bf", 220 }, { "eq_bg", 1 }, { "eq_bq", 0.8f }, { "eq_pf", 2500 }, { "eq_pg", 1 },
            { "eq_af", 10000 }, { "eq_ag", 2 }, { "eq_lpf", 18000 },
            { "rv_on", 1 }, { "rv_type", 3 }, { "rv_size", 45 }, { "rv_decay", 1.3f }, { "rv_pre", 25 }, { "rv_level", -18 } } },
        { C_SONG, { "Cantautor desnudo", "Cantautor nu", "Bare singer-songwriter" },
          { { "fet_on", 0 }, { "opto_amt", 30 }, { "sat_drive", 3 }, { "eq_ag", 1.5f },
            { "rv_on", 1 }, { "rv_type", 1 }, { "rv_size", 25 }, { "rv_decay", 0.7f }, { "rv_level", -22 } } },
        { C_SONG, { "Voz y guitarra en directo", "Veu i guitarra en directe", "Live voice & guitar" },
          { { "cl_hpf", 110 }, { "cl_gthr", -55 }, { "cl_grange", 10 }, { "cl_grel", 200 }, { "su_depth", 30 },
            { "sat_mode", 2 }, { "sat_drive", 4 }, { "eq_pg", 1.5f },
            { "rv_on", 1 }, { "rv_type", 1 }, { "rv_size", 40 }, { "rv_decay", 1.0f }, { "rv_level", -20 } } },
        { C_SONG, { "Susurro", "Xiuxiueig", "Whisper" },
          { { "cl_hpf", 100 }, { "ds_freq", 6500 }, { "ds_thr", -38 }, { "ds_range", 12 }, { "su_depth", 50 }, { "su_sharp", 6 },
            { "fet_thr", -28 }, { "fet_ratio", 6 }, { "fet_att", 0.3f }, { "opto_amt", 60 }, { "sat_drive", 4 }, { "sat_mix", 70 },
            { "eq_bf", 300 }, { "eq_bg", -2 }, { "eq_af", 12000 }, { "eq_ag", 4 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_size", 35 }, { "rv_decay", 1.2f }, { "rv_level", -20 } } },
        { C_SONG, { "Noche en el Maestrat", "Nit al Maestrat", "Night in the Maestrat" },
          { { "fet_thr", -16 }, { "fet_ratio", 3 }, { "fet_att", 2 }, { "opto_amt", 45 }, { "sat_mode", 1 }, { "sat_drive", 9 },
            { "sat_tone", -25 }, { "eq_bf", 240 }, { "eq_bg", 1.5f }, { "eq_lpf", 12000 },
            { "dly_on", 1 }, { "dly_mode", 0 }, { "dly_sync", 0 }, { "dly_time", 110 }, { "dly_level", -24 }, { "dly_hp", 400 }, { "dly_lp", 3500 },
            { "rv_on", 1 }, { "rv_type", 3 }, { "rv_size", 60 }, { "rv_decay", 1.8f }, { "rv_damp", 4500 }, { "rv_level", -16 } } },

        // ------------------------------------------------------------ Rock
        { C_ROCK, { "Rock al frente", "Rock al davant", "Upfront rock" },
          { { "cl_hpf", 110 }, { "cl_c1f", 400 }, { "cl_c1g", -3 }, { "cl_c1q", 1.2f }, { "ds_thr", -28 }, { "su_depth", 40 },
            { "fet_thr", -26 }, { "fet_ratio", 12 }, { "fet_att", 0.1f }, { "fet_rel", 60 }, { "fet_color", 60 },
            { "opto_amt", 50 }, { "sat_mode", 1 }, { "sat_drive", 14 }, { "sat_mix", 80 },
            { "eq_pf", 2500 }, { "eq_pg", 3 }, { "eq_ag", 2 },
            { "dly_on", 1 }, { "dly_mode", 0 }, { "dly_sync", 0 }, { "dly_time", 95 }, { "dly_fb", 10 }, { "dly_level", -20 },
            { "rv_on", 1 }, { "rv_type", 1 }, { "rv_size", 40 }, { "rv_decay", 1.0f }, { "rv_level", -22 } } },
        { C_ROCK, { "Rock a gritos", "Rock a crits", "Screamed rock" },
          { { "cl_hpf", 120 }, { "cl_c2f", 2200 }, { "cl_c2g", -3 }, { "cl_c2q", 2.5f }, { "su_depth", 55 }, { "su_sharp", 3 },
            { "fet_thr", -30 }, { "fet_ratio", 20 }, { "fet_att", 0.05f }, { "fet_rel", 50 }, { "fet_color", 80 },
            { "opto_amt", 55 }, { "sat_mode", 3 }, { "sat_drive", 16 }, { "sat_mix", 45 },
            { "eq_pf", 1800 }, { "eq_pg", 2 }, { "eq_lpf", 14000 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_level", -20 } } },
        { C_ROCK, { "Indie lo-fi", "Indie lo-fi", "Lo-fi indie" },
          { { "cl_hpf", 200 }, { "sat_mode", 3 }, { "sat_drive", 10 }, { "sat_mix", 50 },
            { "eq_lf", 200 }, { "eq_lg", -4 }, { "eq_pf", 1500 }, { "eq_pg", 4 }, { "eq_pq", 0.7f }, { "eq_lpf", 7000 },
            { "dbl_on", 1 }, { "dbl_amt", 40 },
            { "dly_on", 1 }, { "dly_mode", 0 }, { "dly_sync", 0 }, { "dly_time", 120 }, { "dly_level", -18 },
            { "rv_on", 1 }, { "rv_type", 1 }, { "rv_level", -18 } } },
        { C_ROCK, { "Grunge doblado", "Grunge doblat", "Doubled grunge" },
          { { "cl_hpf", 120 }, { "fet_thr", -24 }, { "fet_ratio", 8 }, { "fet_color", 60 }, { "sat_mode", 1 }, { "sat_drive", 12 },
            { "eq_pg", 2 }, { "dbl_on", 1 }, { "dbl_amt", 50 }, { "dbl_det", 12 },
            { "rv_on", 1 }, { "rv_type", 1 }, { "rv_size", 45 }, { "rv_level", -20 } } },

        // ------------------------------------------------------------ Urbano
        { C_URBAN, { "Rap seco y en la cara", "Rap sec i a la cara", "Dry in-your-face rap" },
          { { "cl_hpf", 90 }, { "cl_c1g", -2 }, { "ds_range", 10 }, { "su_depth", 40 },
            { "fet_thr", -26 }, { "fet_ratio", 8 }, { "fet_att", 0.2f }, { "fet_rel", 60 }, { "fet_color", 50 },
            { "opto_amt", 55 }, { "sat_mode", 2 }, { "sat_drive", 10 },
            { "eq_lf", 100 }, { "eq_lg", 2 }, { "eq_pf", 4000 }, { "eq_pg", 3 }, { "eq_ag", 2 } } },
        { C_URBAN, { "Trap con eco", "Trap amb eco", "Trap with echo" },
          { { "cl_hpf", 90 }, { "ds_range", 10 }, { "su_depth", 40 }, { "fet_thr", -24 }, { "fet_ratio", 8 }, { "fet_att", 0.2f },
            { "opto_amt", 50 }, { "sat_mode", 2 }, { "sat_drive", 9 }, { "eq_pg", 2.5f }, { "eq_pf", 4500 }, { "eq_ag", 4 },
            { "dly_on", 1 }, { "dly_mode", 2 }, { "dly_sync", 4 }, { "dly_fb", 25 }, { "dly_level", -20 }, { "dly_duck", 80 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_size", 30 }, { "rv_decay", 1.0f }, { "rv_level", -24 } } },
        { C_URBAN, { "Urbano brillante", "Urbà brillant", "Shiny urban" },
          { { "cl_hpf", 100 }, { "fet_thr", -24 }, { "fet_ratio", 6 }, { "opto_amt", 50 }, { "sat_drive", 9 },
            { "eq_pf", 5000 }, { "eq_pg", 2.5f }, { "eq_ag", 5 }, { "dbl_on", 1 }, { "dbl_amt", 25 },
            { "dly_on", 1 }, { "dly_sync", 6 }, { "dly_level", -22 }, { "dly_duck", 70 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_level", -20 } } },
        { C_URBAN, { "Ad-libs", "Ad-libs", "Ad-libs" },
          { { "cl_hpf", 200 }, { "eq_lf", 250 }, { "eq_lg", -4 }, { "eq_pg", 3 }, { "fet_thr", -24 }, { "fet_ratio", 6 },
            { "dbl_on", 1 }, { "dbl_amt", 60 }, { "dbl_width", 100 },
            { "dly_on", 1 }, { "dly_mode", 2 }, { "dly_sync", 3 }, { "dly_fb", 35 }, { "dly_level", -16 },
            { "rv_on", 1 }, { "rv_type", 2 }, { "rv_level", -16 } } },

        // ------------------------------------------------------------ Flamenco
        { C_FLAMENCO, { "Cante jondo", "Cante jondo", "Cante jondo" },
          { { "cl_hpf", 90 }, { "ds_freq", 5000 }, { "ds_thr", -28 }, { "su_depth", 35 }, { "su_sharp", 6 }, { "su_low", 1500 }, { "su_high", 6000 },
            { "fet_thr", -16 }, { "fet_ratio", 3 }, { "fet_att", 3 }, { "fet_rel", 250 }, { "opto_amt", 45 },
            { "sat_mode", 1 }, { "sat_drive", 6 }, { "eq_bf", 250 }, { "eq_bg", 1.5f }, { "eq_bq", 0.8f }, { "eq_pf", 2000 }, { "eq_pg", 1 },
            { "eq_ag", 1.5f },
            { "rv_on", 1 }, { "rv_type", 3 }, { "rv_size", 55 }, { "rv_decay", 1.6f }, { "rv_pre", 30 }, { "rv_level", -17 }, { "rv_duck", 30 } } },
        { C_FLAMENCO, { "Copla con orquesta", "Copla amb orquestra", "Copla with orchestra" },
          { { "cl_hpf", 100 }, { "fet_thr", -18 }, { "opto_amt", 50 }, { "sat_drive", 8 }, { "eq_pg", 2 }, { "eq_ag", 3 },
            { "dly_on", 1 }, { "dly_sync", 6 }, { "dly_level", -26 },
            { "rv_on", 1 }, { "rv_type", 2 }, { "rv_size", 70 }, { "rv_decay", 2.6f }, { "rv_pre", 50 }, { "rv_level", -14 } } },
        { C_FLAMENCO, { "Electro-copla", "Electro-copla", "Electro-copla" },
          { { "cl_hpf", 110 }, { "su_depth", 45 }, { "fet_thr", -24 }, { "fet_ratio", 8 }, { "fet_att", 0.3f }, { "opto_amt", 55 },
            { "sat_mode", 2 }, { "sat_drive", 10 }, { "eq_pg", 2.5f }, { "eq_ag", 4 }, { "dbl_on", 1 }, { "dbl_amt", 20 },
            { "dly_on", 1 }, { "dly_mode", 2 }, { "dly_sync", 4 }, { "dly_fb", 30 }, { "dly_level", -18 }, { "dly_duck", 80 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_size", 55 }, { "rv_decay", 2.0f }, { "rv_level", -16 } } },
        { C_FLAMENCO, { "Bulería en el tablao", "Bulería al tablao", "Bulería at the tablao" },
          { { "cl_c1f", 400 }, { "cl_c1g", -2 }, { "fet_thr", -20 }, { "fet_ratio", 5 }, { "fet_att", 1 },
            { "sat_mode", 1 }, { "sat_drive", 8 }, { "eq_pg", 1.5f },
            { "rv_on", 1 }, { "rv_type", 1 }, { "rv_size", 35 }, { "rv_decay", 0.8f }, { "rv_level", -16 } } },

        // ------------------------------------------------------------ Jazz / Soul
        { C_JAZZ, { "Club de jazz", "Club de jazz", "Jazz club" },
          { { "cl_hpf", 70 }, { "cl_slope", 0 }, { "su_depth", 20 }, { "fet_thr", -14 }, { "fet_ratio", 2.5f }, { "fet_att", 5 },
            { "fet_rel", 300 }, { "fet_color", 20 }, { "opto_amt", 35 }, { "sat_mode", 1 }, { "sat_drive", 6 },
            { "eq_lf", 120 }, { "eq_lg", 1.5f }, { "eq_ag", 1 }, { "eq_lpf", 16000 },
            { "rv_on", 1 }, { "rv_type", 1 }, { "rv_size", 50 }, { "rv_decay", 1.2f }, { "rv_level", -18 } } },
        { C_JAZZ, { "Soul vintage", "Soul vintage", "Vintage soul" },
          { { "fet_thr", -20 }, { "fet_ratio", 4 }, { "fet_att", 1 }, { "fet_color", 60 }, { "opto_amt", 55 },
            { "sat_drive", 12 }, { "eq_bf", 250 }, { "eq_bg", 2 }, { "eq_pf", 2500 }, { "eq_pg", 2 }, { "eq_pq", 0.9f }, { "eq_lpf", 12000 },
            { "dly_on", 1 }, { "dly_mode", 0 }, { "dly_sync", 0 }, { "dly_time", 130 }, { "dly_level", -22 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_decay", 2.0f }, { "rv_damp", 5000 }, { "rv_level", -16 } } },
        { C_JAZZ, { "Gospel / R&B con fuerza", "Gospel / R&B amb força", "Powerful gospel / R&B" },
          { { "fet_thr", -22 }, { "fet_ratio", 6 }, { "opto_amt", 50 }, { "sat_mode", 1 }, { "sat_drive", 8 },
            { "eq_pf", 4000 }, { "eq_pg", 2 }, { "eq_ag", 3.5f },
            { "dly_on", 1 }, { "dly_sync", 6 }, { "dly_level", -26 },
            { "rv_on", 1 }, { "rv_type", 2 }, { "rv_decay", 2.4f }, { "rv_level", -16 } } },

        // ------------------------------------------------------------ Electrónica
        { C_ELECTRO, { "Electro-pop", "Electro-pop", "Electro-pop" },
          { { "cl_hpf", 120 }, { "su_depth", 45 }, { "fet_thr", -24 }, { "fet_ratio", 8 }, { "fet_att", 0.2f }, { "opto_amt", 50 },
            { "sat_mode", 2 }, { "sat_drive", 8 }, { "eq_bf", 350 }, { "eq_bg", -2 }, { "eq_ag", 5 },
            { "dbl_on", 1 }, { "dbl_amt", 30 },
            { "dly_on", 1 }, { "dly_mode", 2 }, { "dly_sync", 3 }, { "dly_fb", 35 }, { "dly_level", -18 }, { "dly_duck", 80 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_size", 60 }, { "rv_decay", 2.2f }, { "rv_level", -16 }, { "rv_duck", 60 } } },
        { C_ELECTRO, { "Techno-pop", "Techno-pop", "Techno-pop" },
          { { "cl_hpf", 130 }, { "fet_thr", -26 }, { "fet_ratio", 10 }, { "fet_att", 0.1f }, { "opto_amt", 55 },
            { "sat_mode", 3 }, { "sat_drive", 6 }, { "sat_mix", 30 }, { "eq_pg", 2 }, { "eq_ag", 4 },
            { "dly_on", 1 }, { "dly_mode", 2 }, { "dly_sync", 1 }, { "dly_fb", 40 }, { "dly_level", -20 }, { "dly_duck", 85 },
            { "rv_on", 1 }, { "rv_type", 2 }, { "rv_level", -18 }, { "rv_duck", 60 } } },
        { C_ELECTRO, { "Voz etérea", "Veu etèria", "Ethereal voice" },
          { { "cl_hpf", 140 }, { "su_depth", 50 }, { "fet_thr", -20 }, { "opto_amt", 40 }, { "eq_af", 14000 }, { "eq_ag", 6 },
            { "dbl_on", 1 }, { "dbl_amt", 40 }, { "dbl_det", 14 },
            { "dly_on", 1 }, { "dly_mode", 2 }, { "dly_sync", 7 }, { "dly_fb", 50 }, { "dly_level", -14 }, { "dly_rev", 70 }, { "dly_duck", 60 },
            { "rv_on", 1 }, { "rv_type", 2 }, { "rv_size", 90 }, { "rv_decay", 6 }, { "rv_pre", 80 }, { "rv_mod", 70 },
            { "rv_level", -10 }, { "rv_duck", 50 } } },
        { C_ELECTRO, { "Ambient infinito", "Ambient infinit", "Endless ambient" },
          { { "cl_hpf", 150 }, { "opto_amt", 40 }, { "eq_ag", 4 },
            { "dly_on", 1 }, { "dly_mode", 2 }, { "dly_sync", 8 }, { "dly_fb", 60 }, { "dly_level", -14 }, { "dly_rev", 90 }, { "dly_lp", 3500 },
            { "rv_on", 1 }, { "rv_type", 2 }, { "rv_size", 100 }, { "rv_decay", 10 }, { "rv_pre", 60 }, { "rv_mod", 80 },
            { "rv_level", -8 }, { "rv_duck", 20 } } },

        // ------------------------------------------------------------ Coros
        { C_BACKING, { "Coros pop", "Cors pop", "Pop backing vocals" },
          { { "cl_hpf", 180 }, { "ds_thr", -36 }, { "ds_range", 12 }, { "su_depth", 45 }, { "fet_thr", -24 }, { "fet_ratio", 6 },
            { "opto_amt", 50 }, { "eq_lf", 200 }, { "eq_lg", -3 }, { "eq_bf", 400 }, { "eq_bg", -2 }, { "eq_ag", 4 },
            { "dbl_on", 1 }, { "dbl_amt", 45 }, { "dbl_width", 100 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_level", -14 } } },
        { C_BACKING, { "Coros lejanos", "Cors llunyans", "Distant backing vocals" },
          { { "cl_hpf", 250 }, { "fet_thr", -20 }, { "eq_pg", -3 }, { "eq_lpf", 8000 },
            { "dbl_on", 1 }, { "dbl_amt", 30 },
            { "rv_on", 1 }, { "rv_type", 2 }, { "rv_size", 70 }, { "rv_decay", 3 }, { "rv_pre", 20 }, { "rv_level", -8 }, { "rv_duck", 0 } } },
        { C_BACKING, { "Pared de voces", "Paret de veus", "Wall of voices" },
          { { "cl_hpf", 160 }, { "opto_amt", 60 }, { "sat_drive", 8 }, { "eq_lf", 180 }, { "eq_lg", -3 }, { "eq_ag", 3 },
            { "dbl_on", 1 }, { "dbl_amt", 70 }, { "dbl_det", 18 }, { "dbl_width", 100 },
            { "rv_on", 1 }, { "rv_type", 0 }, { "rv_level", -14 } } },
        { C_BACKING, { "Unísono doblado", "Unísono doblat", "Doubled unison" },
          { { "dbl_on", 1 }, { "dbl_amt", 50 }, { "dbl_det", 6 }, { "dbl_dly", 22 } } },

        // ------------------------------------------------------------ Palabra
        { C_SPEECH, { "Locución de radio", "Locució de ràdio", "Radio voice-over" },
          { { "cl_hpf", 70 }, { "cl_gthr", -50 }, { "cl_grange", 15 }, { "su_depth", 35 }, { "fet_thr", -22 }, { "fet_ratio", 5 },
            { "fet_att", 0.5f }, { "opto_amt", 50 }, { "sat_mode", 2 }, { "sat_drive", 4 },
            { "eq_lf", 110 }, { "eq_lg", 3 }, { "eq_pg", 2 }, { "eq_ag", 1.5f } } },
        { C_SPEECH, { "Podcast", "Podcast", "Podcast" },
          { { "cl_hpf", 90 }, { "cl_gthr", -55 }, { "cl_grange", 12 }, { "su_depth", 40 }, { "fet_thr", -20 },
            { "opto_amt", 50 }, { "eq_bf", 300 }, { "eq_bg", -2 }, { "eq_bq", 1.2f }, { "eq_pf", 4000 }, { "eq_pg", 2 }, { "eq_ag", 1 } } },
        { C_SPEECH, { "Teatro / voz en off", "Teatre / veu en off", "Theatre / voice-off" },
          { { "fet_thr", -18 }, { "fet_ratio", 3 }, { "opto_amt", 40 }, { "eq_lg", 2 }, { "eq_bg", 1 },
            { "rv_on", 1 }, { "rv_type", 3 }, { "rv_size", 70 }, { "rv_decay", 1.8f }, { "rv_level", -18 } } },
        { C_SPEECH, { "Audiolibro", "Audiollibre", "Audiobook" },
          { { "cl_gthr", -60 }, { "cl_grange", 10 }, { "su_depth", 30 }, { "fet_thr", -16 }, { "fet_ratio", 3 },
            { "opto_amt", 35 }, { "sat_drive", 3 }, { "eq_ag", 1 } } },

        // ------------------------------------------------------------ Efectos
        { C_FX, { "Teléfono", "Telèfon", "Telephone" },
          { { "cl_hpf", 400 }, { "fet_thr", -26 }, { "fet_ratio", 10 }, { "opto_on", 0 },
            { "sat_mode", 3 }, { "sat_drive", 12 }, { "sat_mix", 60 }, { "eq_pf", 1500 }, { "eq_pg", 6 }, { "eq_lpf", 3400 } } },
        { C_FX, { "Radio antigua", "Ràdio antiga", "Old radio" },
          { { "cl_hpf", 300 }, { "sat_mode", 1 }, { "sat_drive", 18 }, { "sat_mix", 70 }, { "eq_pf", 2000 }, { "eq_pg", 4 },
            { "eq_lpf", 5000 }, { "rv_on", 1 }, { "rv_type", 1 }, { "rv_size", 15 }, { "rv_level", -26 } } },
        { C_FX, { "Megáfono", "Megàfon", "Megaphone" },
          { { "cl_hpf", 600 }, { "sat_mode", 3 }, { "sat_drive", 22 }, { "sat_mix", 80 }, { "eq_pf", 2000 }, { "eq_pg", 8 }, { "eq_pq", 2 },
            { "eq_lpf", 4000 }, { "dly_on", 1 }, { "dly_mode", 0 }, { "dly_sync", 0 }, { "dly_time", 180 }, { "dly_fb", 30 }, { "dly_level", -16 } } },
        { C_FX, { "Distorsión total", "Distorsió total", "Total distortion" },
          { { "fet_thr", -30 }, { "fet_ratio", 20 }, { "sat_mode", 3 }, { "sat_drive", 30 }, { "eq_pg", 4 } } },
        { C_FX, { "Catedral", "Catedral", "Cathedral" },
          { { "rv_on", 1 }, { "rv_type", 2 }, { "rv_size", 100 }, { "rv_decay", 8 }, { "rv_pre", 90 }, { "rv_lowcut", 150 },
            { "rv_damp", 5000 }, { "rv_mod", 40 }, { "rv_level", -8 }, { "rv_duck", 10 } } },
        { C_FX, { "Cueva", "Cova", "Cave" },
          { { "dly_on", 1 }, { "dly_mode", 0 }, { "dly_sync", 0 }, { "dly_time", 160 }, { "dly_fb", 20 }, { "dly_level", -18 },
            { "rv_on", 1 }, { "rv_type", 3 }, { "rv_size", 85 }, { "rv_decay", 3.5f }, { "rv_pre", 20 }, { "rv_damp", 3500 }, { "rv_level", -10 } } },
    };
    return p;
}
} // namespace veu
