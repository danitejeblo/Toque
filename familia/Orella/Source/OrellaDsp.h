// ChampinAudio Orella — DSP pur (sense JUCE): correcció d'auriculars + crossfeed
// Corbes: AutoEQ (Jaakko Pasanen), objectiu Harman o Harman sense greus. Mesures d'oratory1990 i Rtings.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include <algorithm>

namespace orella
{
constexpr double kPi = 3.14159265358979323846;

enum class FType { Peak, LowShelf, HighShelf };

struct Band { FType type; double fc, gainDb, q; };

constexpr int kMaxBands = 10;

struct Headphone
{
    const char* name;      // nom que es mostra
    const char* source;    // qui l'ha mesurat
    int noteKey;           // índex de la nota (Strings)
    int numBands;
    std::array<Band, kMaxBands> bands;
    bool inEar = false;    // els de botó tenen un altre objectiu (Harman in-ear 2019)
    const char* brand = ""; // marca (per al menú «Més models»); buit = auricular propi
};

// Presets paramètrics d'AutoEQ (10 filtres, objectiu Harman over-ear 2018 / in-ear 2019)
constexpr int kNoneIndex = 3;     // «Cap»
constexpr int kFirstExtra = 4;    // primer dels estàndards d'estudi
inline const std::vector<Headphone>& headphones()
{
    using F = FType;
    static const std::vector<Headphone> list =
    {
        { "Sennheiser HD 280 Pro", "oratory1990", 0, 10, {{
            { F::LowShelf,   105, -4.2, 0.70 },
            { F::Peak,       475, -2.1, 0.42 },
            { F::Peak,      3946,  5.9, 1.82 },
            { F::Peak,        77,  4.7, 2.17 },
            { F::Peak,        41, -3.0, 1.35 },
            { F::HighShelf, 10000,  3.0, 0.70 },
            { F::Peak,       126, -3.7, 3.71 },
            { F::Peak,       178,  2.3, 3.81 },
            { F::Peak,       101,  2.7, 6.00 },
            { F::Peak,      7834,  1.1, 3.95 } }} },
        { "Steven Slate VSX", "oratory1990", 1, 10, {{
            { F::LowShelf,   105,  3.9, 0.70 },
            { F::Peak,       123, -6.1, 1.03 },
            { F::Peak,      7622,  5.7, 1.35 },
            { F::Peak,       965, -2.6, 1.17 },
            { F::Peak,      4109,  5.3, 2.77 },
            { F::HighShelf, 10000, -0.9, 0.70 },
            { F::Peak,       322,  3.0, 2.44 },
            { F::Peak,       201, -1.5, 2.90 },
            { F::Peak,        44, -0.8, 2.67 },
            { F::Peak,       535, -1.1, 2.23 } }} },
        { "Sony WF-C700N", "Rtings", 2, 10, {{
            { F::LowShelf,   105,  7.5, 0.70 },
            { F::Peak,      4513,  2.2, 1.15 },
            { F::Peak,      1318, -2.5, 1.79 },
            { F::Peak,        44, -9.3, 0.49 },
            { F::Peak,       640,  1.2, 1.08 },
            { F::HighShelf, 10000,  6.5, 0.70 },
            { F::Peak,      9238, -4.5, 2.54 },
            { F::Peak,      2641,  0.6, 3.25 },
            { F::Peak,      3992, -0.6, 3.63 },
            { F::Peak,      5588,  0.9, 4.62 } }}, true },
        { "-", "", 3, 0, {} },
        // ---- 1.2: estàndards d'estudi (índex 4 en endavant; «Cap» es queda a l'índex 3
        //      perquè les sessions i presets antics continuïn apuntant al mateix auricular)
        { "Sony MDR-7506", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  10.3, 0.70 },
            { F::Peak,       5435,  -3.8, 0.90 },
            { F::Peak,        847,   1.9, 0.70 },
            { F::Peak,        230,   3.7, 2.08 },
            { F::Peak,         48,  -9.5, 0.52 },
            { F::HighShelf, 10000,   3.8, 0.70 },
            { F::Peak,       7530,  -1.4, 3.26 },
            { F::Peak,       2916,  -1.9, 5.57 },
            { F::Peak,       3748,   2.6, 5.91 },
            { F::Peak,       4456,  -1.6, 6.00 } }}, false, "Sony" },
        { "Sony MDR-MV1", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   9.7, 0.70 },
            { F::Peak,         46,  -9.2, 0.37 },
            { F::Peak,       1722,   2.8, 0.95 },
            { F::Peak,       4643,   9.2, 1.99 },
            { F::Peak,       5779,  -9.2, 1.50 },
            { F::HighShelf, 10000,  -2.2, 0.70 },
            { F::Peak,        705,   0.8, 2.45 },
            { F::Peak,        242,  -0.7, 2.04 },
            { F::Peak,        128,   0.5, 2.09 },
            { F::Peak,       2955,  -0.9, 4.58 } }}, false, "Sony" },
        { "Beyerdynamic DT 770 Pro", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  -3.0, 0.70 },
            { F::Peak,       6430,  -4.2, 0.97 },
            { F::Peak,       3684,   6.8, 2.88 },
            { F::Peak,        213,   3.5, 2.46 },
            { F::Peak,        139,  -3.9, 4.92 },
            { F::HighShelf, 10000,  -5.4, 0.70 },
            { F::Peak,         93,   3.5, 3.00 },
            { F::Peak,       9561,   2.3, 1.86 },
            { F::Peak,         45,  -1.3, 1.74 },
            { F::Peak,        119,  -2.1, 5.83 } }}, false, "Beyerdynamic" },
        { "Beyerdynamic DT 880", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   7.4, 0.70 },
            { F::Peak,        112,  -3.4, 0.30 },
            { F::Peak,       1320,   2.1, 0.54 },
            { F::Peak,       5760,  -6.1, 4.97 },
            { F::Peak,       4480,   3.9, 4.24 },
            { F::HighShelf, 10000,  -3.1, 0.70 },
            { F::Peak,        480,   0.5, 2.40 },
            { F::Peak,        234,  -0.4, 2.41 },
            { F::Peak,        940,  -0.6, 4.04 },
            { F::Peak,       2939,  -0.5, 4.92 } }}, false, "Beyerdynamic" },
        { "Beyerdynamic DT 990 Pro", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  10.1, 0.70 },
            { F::Peak,        541,   3.1, 0.52 },
            { F::Peak,         64,  -7.4, 0.38 },
            { F::Peak,       7731,  -4.6, 1.06 },
            { F::Peak,        640,   0.6, 2.47 },
            { F::HighShelf, 10000,  -9.8, 0.70 },
            { F::Peak,       7136,   3.1, 2.08 },
            { F::Peak,       5897,  -4.8, 5.30 },
            { F::Peak,       4193,   1.1, 1.51 },
            { F::Peak,       9436,   2.7, 3.53 } }}, false, "Beyerdynamic" },
        { "Beyerdynamic DT 700 Pro X", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   1.0, 0.70 },
            { F::Peak,        131,  -4.1, 1.24 },
            { F::Peak,       2692,  -2.6, 0.37 },
            { F::Peak,        265,   4.2, 1.71 },
            { F::Peak,       3557,   6.8, 2.70 },
            { F::HighShelf, 10000,  -0.2, 0.70 },
            { F::Peak,       5709,  -2.0, 3.38 },
            { F::Peak,         62,   1.5, 3.47 },
            { F::Peak,         88,  -0.8, 3.25 },
            { F::Peak,       4028,   1.4, 5.91 } }}, false, "Beyerdynamic" },
        { "Audio-Technica ATH-M50x", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   0.6, 0.70 },
            { F::Peak,        156,  -5.2, 0.73 },
            { F::Peak,        326,   5.3, 1.59 },
            { F::Peak,       7077,   2.8, 2.22 },
            { F::Peak,       3483,   2.1, 5.82 },
            { F::HighShelf, 10000,  -4.1, 0.70 },
            { F::Peak,         45,  -1.1, 1.90 },
            { F::Peak,         66,   1.4, 3.59 },
            { F::Peak,        787,  -0.5, 1.79 },
            { F::Peak,       1640,   0.9, 3.41 } }}, false, "Audio-Technica" },
        { "Sennheiser HD 600", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.5, 0.70 },
            { F::Peak,        125,  -2.7, 0.55 },
            { F::Peak,       8445,   3.3, 1.61 },
            { F::Peak,        522,   0.7, 1.02 },
            { F::Peak,       1298,  -1.2, 2.14 },
            { F::HighShelf, 10000,  -3.1, 0.70 },
            { F::Peak,       3158,  -1.8, 3.67 },
            { F::Peak,       2166,   0.9, 3.32 },
            { F::Peak,       6639,   2.2, 5.82 },
            { F::Peak,       5433,  -1.2, 5.70 } }}, false, "Sennheiser" },
        { "Sennheiser HD 650", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.4, 0.70 },
            { F::Peak,       8800,   5.1, 1.42 },
            { F::Peak,        118,  -3.1, 0.50 },
            { F::Peak,         37,   0.7, 3.96 },
            { F::Peak,       3169,  -1.7, 3.89 },
            { F::HighShelf, 10000,  -2.1, 0.70 },
            { F::Peak,       1227,  -1.2, 2.53 },
            { F::Peak,       2055,   1.2, 3.23 },
            { F::Peak,        587,   0.4, 1.19 },
            { F::Peak,       5332,  -1.1, 5.75 } }}, false, "Sennheiser" },
        { "AKG K240 Studio", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.3, 0.70 },
            { F::Peak,        204,  -3.2, 0.33 },
            { F::Peak,       4207,   5.2, 3.07 },
            { F::Peak,       1585,   5.4, 3.15 },
            { F::Peak,         75,   2.9, 1.48 },
            { F::HighShelf, 10000,   1.8, 0.70 },
            { F::Peak,       6459,  -2.3, 2.56 },
            { F::Peak,       5428,   2.7, 3.81 },
            { F::Peak,       2689,  -1.7, 4.63 },
            { F::Peak,       9322,  -2.0, 2.55 } }}, false, "AKG" },
        { "AKG K271 MKII", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.2, 0.70 },
            { F::Peak,        812,  -3.2, 0.18 },
            { F::Peak,       4439,   8.0, 1.08 },
            { F::Peak,        145,   6.6, 1.69 },
            { F::Peak,       8134,  -4.5, 0.99 },
            { F::HighShelf, 10000,   2.3, 0.70 },
            { F::Peak,       1771,  -3.4, 2.92 },
            { F::Peak,        830,   3.3, 2.86 },
            { F::Peak,       2453,   2.0, 2.96 },
            { F::Peak,        650,  -2.9, 5.06 } }}, false, "AKG" },
        { "AKG K371", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  -2.7, 0.70 },
            { F::Peak,        182,  -2.3, 1.23 },
            { F::Peak,       4038,   5.0, 3.60 },
            { F::Peak,         67,   3.1, 1.41 },
            { F::Peak,       1066,  -0.8, 2.57 },
            { F::HighShelf, 10000,   2.4, 0.70 },
            { F::Peak,       5564,  -1.6, 3.89 },
            { F::Peak,       4232,   0.9, 5.03 },
            { F::Peak,        524,   0.3, 1.66 },
            { F::Peak,       2048,   0.5, 4.67 } }}, false, "AKG" },
        { "AKG K702", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   7.1, 0.70 },
            { F::Peak,        119,  -2.7, 0.23 },
            { F::Peak,       9459,   3.2, 3.19 },
            { F::Peak,        730,   3.2, 1.22 },
            { F::Peak,       2241,  -3.5, 3.80 },
            { F::HighShelf, 10000,  -1.7, 0.70 },
            { F::Peak,       3721,   3.4, 2.02 },
            { F::Peak,       5483,  -4.7, 4.79 },
            { F::Peak,       2633,  -2.0, 5.29 },
            { F::Peak,         56,  -0.6, 2.62 } }}, false, "AKG" },
        { "AKG K712", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.9, 0.70 },
            { F::Peak,        143,  -3.6, 0.23 },
            { F::Peak,       1217,   5.0, 1.43 },
            { F::Peak,       3049,   4.8, 3.18 },
            { F::Peak,       2178,  -3.4, 3.30 },
            { F::HighShelf, 10000,  -0.3, 0.70 },
            { F::Peak,       5868,  -2.6, 5.87 },
            { F::Peak,         67,  -0.6, 1.75 },
            { F::Peak,        157,   0.9, 1.87 },
            { F::Peak,        243,  -0.5, 2.27 } }}, false, "AKG" },
        { "Neumann NDH 20", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  -2.7, 0.70 },
            { F::Peak,        194,  -3.7, 0.86 },
            { F::Peak,       2307,   6.0, 1.68 },
            { F::Peak,       3430,  -4.7, 2.52 },
            { F::Peak,       1753,   2.5, 2.42 },
            { F::HighShelf, 10000,   3.0, 0.70 },
            { F::Peak,        797,  -0.8, 1.69 },
            { F::Peak,         83,   1.2, 3.07 },
            { F::Peak,         40,  -0.6, 1.43 },
            { F::Peak,       7033,   2.7, 5.90 } }}, false, "Neumann" },
        { "Austrian Audio Hi-X55", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   1.6, 0.70 },
            { F::Peak,        138,  -7.0, 1.32 },
            { F::Peak,       2373,   7.7, 1.17 },
            { F::Peak,       1284,  -7.8, 2.01 },
            { F::Peak,         53,   2.7, 0.80 },
            { F::HighShelf, 10000,  -0.9, 0.70 },
            { F::Peak,        472,   2.6, 1.22 },
            { F::Peak,        234,  -1.7, 2.33 },
            { F::Peak,        946,  -1.7, 3.22 },
            { F::Peak,       6612,  -1.8, 6.00 } }}, false, "Austrian Audio" },
        { "Austrian Audio Hi-X65", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   5.4, 0.70 },
            { F::Peak,        236,  -2.4, 0.53 },
            { F::Peak,       1659,   6.9, 1.76 },
            { F::Peak,        592,  -1.5, 1.17 },
            { F::Peak,       5982,  -4.0, 3.16 },
            { F::HighShelf, 10000,  -1.5, 0.70 },
            { F::Peak,       3426,   2.9, 5.91 },
            { F::Peak,       2858,  -1.9, 5.45 },
            { F::Peak,       4145,  -1.5, 6.00 },
            { F::Peak,         54,  -0.2, 1.78 } }}, false, "Austrian Audio" },
        { "Shure SRH840", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.2, 0.70 },
            { F::Peak,        107,  -8.3, 0.80 },
            { F::Peak,        279,   2.9, 0.36 },
            { F::Peak,         58,   2.4, 4.17 },
            { F::Peak,       5991,  -1.8, 2.60 },
            { F::HighShelf, 10000,  -2.0, 0.70 },
            { F::Peak,       1946,  -0.7, 2.63 },
            { F::Peak,         39,  -0.4, 3.26 },
            { F::Peak,        261,   0.6, 3.14 },
            { F::Peak,        332,  -0.8, 4.70 } }}, false, "Shure" },
        // AKG K141 Monitor antic (600 ohm), no el MKII de 55 ohm. Mesura de DIY-Audio-Heaven (Solderdude,
        // coixinets de vellut, corba ja compensada a "pla percebut"), digitalitzada i ajustada a 10 filtres
        // amb el mateix mètode que AutoEQ; realç de greus limitat a +10 dB. Aproximada.
        { "AKG K141 Monitor (600 ohm)", "DIY-Audio-Heaven", 5, 10, {{
            { F::LowShelf,    105,  10.2, 0.70 },
            { F::Peak,         64,   1.8, 2.59 },
            { F::Peak,        135,  -1.6, 1.00 },
            { F::Peak,        450,  -2.8, 0.62 },
            { F::Peak,        778,  -2.3, 1.98 },
            { F::Peak,       1334,   3.3, 0.74 },
            { F::Peak,       2065,   1.7, 3.93 },
            { F::Peak,       5303,   3.4, 2.90 },
            { F::Peak,       7194,  -2.5, 4.00 },
            { F::HighShelf, 10000,   3.8, 0.70 } }}, false, "AKG" },
    };
    return list;
}

// Coeficients biquad (RBJ, igual que EqualizerAPO/AutoEQ), normalitzats a a0 = 1
struct Coefs { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };

inline Coefs makeCoefs (const Band& b, double fs)
{
    Coefs c;
    if (std::abs (b.gainDb) < 1e-6) return c;
    const double A = std::pow (10.0, b.gainDb / 40.0);
    const double w0 = 2.0 * kPi * std::min (b.fc, fs * 0.49) / fs;
    const double cw = std::cos (w0), sw = std::sin (w0);
    const double alpha = sw / (2.0 * b.q);
    double b0, b1, b2, a0, a1, a2;
    switch (b.type)
    {
        case FType::Peak:
            b0 = 1 + alpha * A; b1 = -2 * cw; b2 = 1 - alpha * A;
            a0 = 1 + alpha / A; a1 = -2 * cw; a2 = 1 - alpha / A;
            break;
        case FType::LowShelf:
        {
            const double s = 2 * std::sqrt (A) * alpha;
            b0 = A * ((A + 1) - (A - 1) * cw + s);
            b1 = 2 * A * ((A - 1) - (A + 1) * cw);
            b2 = A * ((A + 1) - (A - 1) * cw - s);
            a0 = (A + 1) + (A - 1) * cw + s;
            a1 = -2 * ((A - 1) + (A + 1) * cw);
            a2 = (A + 1) + (A - 1) * cw - s;
            break;
        }
        case FType::HighShelf:
        default:
        {
            const double s = 2 * std::sqrt (A) * alpha;
            b0 = A * ((A + 1) + (A - 1) * cw + s);
            b1 = -2 * A * ((A - 1) + (A + 1) * cw);
            b2 = A * ((A + 1) + (A - 1) * cw - s);
            a0 = (A + 1) - (A - 1) * cw + s;
            a1 = 2 * ((A - 1) - (A + 1) * cw);
            a2 = (A + 1) - (A - 1) * cw - s;
            break;
        }
    }
    c.b0 = b0 / a0; c.b1 = b1 / a0; c.b2 = b2 / a0; c.a1 = a1 / a0; c.a2 = a2 / a0;
    return c;
}

// Magnitud (dB) d'un biquad a la freqüència f
inline double magDb (const Coefs& c, double f, double fs)
{
    const double w = 2.0 * kPi * f / fs;
    const double cr1 = std::cos (w), ci1 = -std::sin (w), cr2 = std::cos (2 * w), ci2 = -std::sin (2 * w);
    const double nr = c.b0 + c.b1 * cr1 + c.b2 * cr2, ni = c.b1 * ci1 + c.b2 * ci2;
    const double dr = 1 + c.a1 * cr1 + c.a2 * cr2,   di = c.a1 * ci1 + c.a2 * ci2;
    const double num = nr * nr + ni * ni, den = dr * dr + di * di;
    return 10.0 * std::log10 (std::max (num, 1e-30) / std::max (den, 1e-30));
}

// Ajustos que defineixen la corba total
struct Settings
{
    int headphone = 0;
    double amount = 1.0;   // 0..1
    double bassDb = 0.0;   // prestatge a 105 Hz
    double trebleDb = 0.0; // prestatge a 10 kHz
    int target = 0;        // 0 Harman, 1 Estudi (Harman sense el realç de greus, com a AutoEQ)
};

// Objectiu "Estudi": AutoEQ defineix el Harman sense greus com el Harman menys un prestatge
// a 105 Hz (Q 0,7): -6 dB en auriculars de diadema (over-ear 2018) i -9 dB en els de botó (in-ear 2019).
inline double studioShelfDb (const Headphone& h) { return h.inEar ? -9.0 : -6.0; }

constexpr int kNumStages = kMaxBands + 3; // filtres de l'auricular + objectiu + greus + aguts

inline std::array<Band, kNumStages> stagesFor (const Settings& s)
{
    std::array<Band, kNumStages> st {};
    const auto& list = headphones();
    const auto& hp = list[(size_t) std::clamp (s.headphone, 0, (int) list.size() - 1)];
    for (int i = 0; i < kMaxBands; ++i)
    {
        if (i < hp.numBands) { st[(size_t) i] = hp.bands[(size_t) i]; st[(size_t) i].gainDb *= s.amount; }
        else st[(size_t) i] = { FType::Peak, 1000, 0, 1 };
    }
    st[kMaxBands]     = { FType::LowShelf, 105, s.bassDb, 0.70 };
    st[kMaxBands + 1] = { FType::HighShelf, 10000, s.trebleDb, 0.70 };
    st[kMaxBands + 2] = { FType::LowShelf, 105, (s.target == 1 && hp.numBands > 0) ? studioShelfDb (hp) * s.amount : 0.0, 0.70 };
    return st;
}

// Resposta total (dB) a la freqüència f
inline double responseDb (const Settings& s, double f, double fs = 48000.0)
{
    double db = 0;
    for (const auto& b : stagesFor (s)) db += magDb (makeCoefs (b, fs), f, fs);
    return db;
}

// Guany de sortida: amb "iguala volum", compensa la mitjana 100 Hz–8 kHz (la zona que
// determina la sonoritat); sense, deixa marge perquè el pic de la corba no satura.
inline double outputGainDb (const Settings& s, bool levelMatch)
{
    double sum = 0, peak = -100; int n = 0;
    for (int i = 0; i <= 120; ++i)
    {
        const double f = 20.0 * std::pow (1000.0, i / 120.0); // 20 Hz – 20 kHz
        const double d = responseDb (s, f);
        peak = std::max (peak, d);
        if (f >= 100.0 && f <= 8000.0) { sum += d; ++n; }
    }
    if (levelMatch) return -(sum / std::max (n, 1));
    return -std::max (0.0, peak);
}

// Biquad TDF-II per a un canal
struct Biquad
{
    Coefs c; double z1 = 0, z2 = 0;
    inline float process (float xin)
    {
        const double x = xin;
        const double y = c.b0 * x + z1;
        z1 = c.b1 * x - c.a1 * y + z2;
        z2 = c.b2 * x - c.a2 * y;
        return (float) y;
    }
    void reset() { z1 = z2 = 0; }
};

// Crossfeed que no toca el mono: cada canal rep la part greu de l'altre (retardada ~0,3 ms)
// i perd la mateixa quantitat de la seua. Un senyal centrat surt idèntic.
struct Crossfeed
{
    void prepare (double fs)
    {
        sampleRate = fs;
        const double fc = 700.0;
        lpA = std::exp (-2.0 * kPi * fc / fs);
        delaySamples = std::max (1, (int) std::lround (0.0003 * fs));
        bufL.assign ((size_t) delaySamples + 1, 0.f);
        bufR.assign ((size_t) delaySamples + 1, 0.f);
        reset();
    }
    void reset()
    {
        std::fill (bufL.begin(), bufL.end(), 0.f);
        std::fill (bufR.begin(), bufR.end(), 0.f);
        pos = 0; lpL = lpR = 0;
    }
    // amount 0..1 → guany creuat 0..0,5 (−6 dB)
    inline void process (float& l, float& r, float amount)
    {
        const size_t len = bufL.size();
        bufL[pos] = l; bufR[pos] = r;
        const size_t rd = (pos + 1) % len; // la mostra més antiga = retard de delaySamples
        const float dl = bufL[rd], dr = bufR[rd];
        pos = rd;
        lpL = (1.0 - lpA) * dl + lpA * lpL;
        lpR = (1.0 - lpA) * dr + lpA * lpR;
        const float g = 0.5f * amount;
        const float d = (float) (lpR - lpL);
        l += g * d;
        r -= g * d;
    }
    double sampleRate = 48000, lpA = 0, lpL = 0, lpR = 0;
    int delaySamples = 14;
    std::vector<float> bufL, bufR;
    size_t pos = 0;
};

// Motor estèreo complet
class Engine
{
public:
    void prepare (double fs)
    {
        sampleRate = fs;
        gainCoef = 1.0 - std::exp (-1.0 / (0.010 * fs));
        relCoef  = 1.0 - std::exp (-1.0 / (0.150 * fs));
        xfeed.prepare (fs);
        reset();
        dirty = true;
    }
    void reset()
    {
        for (auto& ch : filters) for (auto& b : ch) b.reset();
        xfeed.reset();
        limGain = 1; gain = targetGain;
    }
    void setSettings (const Settings& s, bool levelMatch)
    {
        if (! dirty && s.headphone == cur.headphone && s.amount == cur.amount
            && s.bassDb == cur.bassDb && s.trebleDb == cur.trebleDb && s.target == cur.target
            && levelMatch == curMatch)
            return;
        cur = s; curMatch = levelMatch; dirty = false;
        const auto st = stagesFor (s);
        for (int i = 0; i < kNumStages; ++i)
        {
            const auto c = makeCoefs (st[(size_t) i], sampleRate);
            filters[0][(size_t) i].c = c;
            filters[1][(size_t) i].c = c;
        }
        targetGain = std::pow (10.0, outputGainDb (s, levelMatch) / 20.0);
    }
    double getTargetGain() const { return targetGain; }

    // Processa en lloc. Retorna true si ha calgut limitar (pic > 0 dBFS).
    bool process (float* l, float* r, int n, float xfeedAmount, bool mono)
    {
        bool clipped = false;
        for (int i = 0; i < n; ++i)
        {
            float a = l[i], b = r ? r[i] : l[i];
            if (mono) { const float m = 0.5f * (a + b); a = b = m; }
            for (auto& f : filters[0]) a = f.process (a);
            for (auto& f : filters[1]) b = f.process (b);
            if (xfeedAmount > 0.001f) xfeed.process (a, b, xfeedAmount);
            gain += (targetGain - gain) * gainCoef; // suavitzat (~10 ms)
            a *= (float) gain; b *= (float) gain;
            // Limitador de seguretat (sostre −0,3 dBFS): només actua si la correcció
            // empenta un pic per damunt de 0 dBFS. Atac instantani, alliberament ~150 ms.
            const double p = std::max (std::abs (a), std::abs (b)) * limGain;
            if (p > kCeiling) { limGain *= kCeiling / p; clipped = true; }
            else limGain += (1.0 - limGain) * relCoef;
            a *= (float) limGain; b *= (float) limGain;
            l[i] = std::clamp (a, -1.f, 1.f);
            if (r) r[i] = std::clamp (b, -1.f, 1.f);
        }
        return clipped;
    }
private:
    static constexpr double kCeiling = 0.966; // −0,3 dBFS
    double sampleRate = 48000, targetGain = 1, gain = 1, limGain = 1;
    double gainCoef = 0.002, relCoef = 0.0001;
    Settings cur; bool curMatch = true, dirty = true;
    std::array<std::array<Biquad, kNumStages>, 2> filters {};
    Crossfeed xfeed;
};
} // namespace orella
