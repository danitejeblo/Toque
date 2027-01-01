// ChampinAudio Orella — DSP pur (sense JUCE): correcció d'auriculars + crossfeed
// Corbes: AutoEQ (Jaakko Pasanen), objectiu Harman o Harman sense greus. Mesures d'oratory1990, Rtings i crinacle (AutoEQ) i DIY-Audio-Heaven.
#pragma once
#include <array>
#include <string_view>
#include <cmath>
#include <vector>
#include <algorithm>

namespace orella
{
constexpr double kPi = 3.14159265358979323846;

enum class FType { Peak, LowShelf, HighShelf, LowPass, HighPass };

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
    int category = 0;       // grup del menú: 0 estudi, 1 casa, 2 sense fil, 3 de botó
    double bassLift = -1;   // realç de greus que ja porta l'objectiu de la corba (dB); -1 = el normal
};

// Presets paramètrics d'AutoEQ (10 filtres, objectiu Harman over-ear 2018 / in-ear 2019)
constexpr int kNoneIndex = 3;     // «Cap»
constexpr int kFirstExtra = 4;    // primer dels models del menú
constexpr int kNumCategories = 4;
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
            { F::HighShelf, 10000,   3.8, 0.70 } }}, false, "AKG", 0, 0.0 }, // ajustat a pla: sense realç de greus
        // Els models nous sempre al final: les sessions guarden el número.
        // ---- 1.3: Estudi
        { "Sennheiser HD 25-1 II", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   4.8, 0.70 },
            { F::Peak,         88,  -5.8, 0.76 },
            { F::Peak,        495,   4.2, 1.19 },
            { F::Peak,       4682,   5.6, 3.25 },
            { F::Peak,        231,  -3.2, 1.56 },
            { F::HighShelf, 10000,   4.1, 0.70 },
            { F::Peak,       9024,  -3.6, 2.61 },
            { F::Peak,       2557,  -1.5, 2.59 },
            { F::Peak,         43,  -1.3, 2.58 },
            { F::Peak,         61,   2.0, 5.37 } }}, false, "Sennheiser", 0 },
        { "Sennheiser HD 490 Pro (mixing pads)", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  10.7, 0.70 },
            { F::Peak,       2012,   3.8, 0.90 },
            { F::Peak,       1331,  -4.4, 1.12 },
            { F::Peak,         47,  -7.0, 0.42 },
            { F::Peak,       9202,   3.5, 2.84 },
            { F::HighShelf, 10000,  -3.3, 0.70 },
            { F::Peak,       3586,   1.0, 6.00 },
            { F::Peak,        261,  -0.3, 2.39 },
            { F::Peak,       8295,   1.7, 5.84 },
            { F::Peak,        150,   0.4, 2.50 } }}, false, "Sennheiser", 0 },
        { "Sennheiser HD 490 Pro (producing pads)", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   3.8, 0.70 },
            { F::Peak,         86,  -3.3, 0.28 },
            { F::Peak,       1932,   4.1, 2.10 },
            { F::Peak,       9128,   4.0, 2.16 },
            { F::Peak,       5888,  -3.0, 5.27 },
            { F::HighShelf, 10000,  -2.8, 0.70 },
            { F::Peak,       4134,  -1.9, 5.67 },
            { F::Peak,         52,  -0.6, 1.76 },
            { F::Peak,         95,   0.4, 1.31 },
            { F::Peak,       7396,   1.5, 5.85 } }}, false, "Sennheiser", 0 },
        { "Sennheiser HD 560S", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   9.0, 0.70 },
            { F::Peak,       8983,   4.4, 2.63 },
            { F::Peak,         54,  -5.4, 0.48 },
            { F::Peak,       1148,  -1.5, 2.38 },
            { F::Peak,        491,   0.6, 1.23 },
            { F::HighShelf, 10000,  -3.9, 0.70 },
            { F::Peak,       7451,   2.0, 3.91 },
            { F::Peak,       4502,  -1.7, 6.00 },
            { F::Peak,       1937,   0.9, 3.93 },
            { F::Peak,       5639,  -0.9, 6.00 } }}, false, "Sennheiser", 0 },
        { "Sennheiser HD 620S", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   0.4, 0.70 },
            { F::Peak,        112,  -5.7, 1.93 },
            { F::Peak,       8995,   3.2, 1.57 },
            { F::Peak,         49,   0.9, 1.25 },
            { F::Peak,       1644,   2.0, 3.09 },
            { F::HighShelf, 10000,  -4.3, 0.70 },
            { F::Peak,        615,  -1.9, 1.75 },
            { F::Peak,        234,   2.0, 3.58 },
            { F::Peak,       2761,  -2.7, 6.00 },
            { F::Peak,        843,   1.6, 4.59 } }}, false, "Sennheiser", 0 },
        { "Sennheiser HD 660S", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.5, 0.70 },
            { F::Peak,       7899,   6.5, 0.68 },
            { F::Peak,        178,  -3.2, 0.49 },
            { F::Peak,       5470,  -7.3, 4.40 },
            { F::Peak,       1222,  -2.3, 2.34 },
            { F::HighShelf, 10000,  -1.1, 0.70 },
            { F::Peak,       2250,   1.3, 3.58 },
            { F::Peak,       3380,  -0.9, 2.84 },
            { F::Peak,       6701,   1.2, 6.00 },
            { F::Peak,        784,  -0.4, 3.52 } }}, false, "Sennheiser", 0 },
        { "Sennheiser HD 660S2", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   7.6, 0.70 },
            { F::Peak,         98,  -3.5, 0.31 },
            { F::Peak,       8089,   4.7, 0.53 },
            { F::Peak,       5567,  -6.6, 3.92 },
            { F::Peak,       1206,  -2.0, 2.46 },
            { F::HighShelf, 10000,  -3.8, 0.70 },
            { F::Peak,       2218,   1.1, 3.75 },
            { F::Peak,       3206,  -1.2, 3.51 },
            { F::Peak,       4367,   1.3, 6.00 },
            { F::Peak,        115,   0.1, 1.26 } }}, false, "Sennheiser", 0 },
        { "Sennheiser HD 800 S", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.6, 0.70 },
            { F::Peak,        142,  -2.3, 0.30 },
            { F::Peak,       1959,   2.5, 0.88 },
            { F::Peak,       5679,  -4.4, 4.36 },
            { F::Peak,        212,  -0.5, 2.36 },
            { F::HighShelf, 10000,  -4.3, 0.70 },
            { F::Peak,       1043,  -1.0, 2.89 },
            { F::Peak,       1445,   1.0, 3.43 },
            { F::Peak,       2640,  -0.9, 4.01 },
            { F::Peak,       3421,   1.3, 5.47 } }}, false, "Sennheiser", 0 },
        { "Beyerdynamic DT 250 (80 ohm)", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   3.9, 0.70 },
            { F::Peak,       1877,  -4.7, 1.24 },
            { F::Peak,       6678,   6.6, 0.56 },
            { F::Peak,        643,  -2.5, 0.67 },
            { F::Peak,       5214,  -3.0, 3.98 },
            { F::HighShelf, 10000,  -0.5, 0.70 },
            { F::Peak,         62,  -1.5, 1.21 },
            { F::Peak,        150,   1.2, 2.81 },
            { F::Peak,         21,   2.1, 5.91 },
            { F::Peak,         26,   1.6, 2.95 } }}, false, "Beyerdynamic", 0 },
        { "Beyerdynamic DT 900 Pro X", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   5.7, 0.70 },
            { F::Peak,         94,  -2.3, 0.22 },
            { F::Peak,       6103,  -5.3, 1.81 },
            { F::Peak,       4103,   3.8, 4.69 },
            { F::Peak,       6339,   1.5, 0.18 },
            { F::HighShelf, 10000,  -1.2, 0.70 },
            { F::Peak,       2503,  -0.8, 3.03 },
            { F::Peak,         59,  -0.3, 1.39 },
            { F::Peak,         82,   0.7, 3.97 },
            { F::Peak,       2966,   1.0, 6.00 } }}, false, "Beyerdynamic", 0 },
        { "Beyerdynamic DT 1770 Pro (velour)", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  -0.3, 0.70 },
            { F::Peak,        134,  -5.3, 1.27 },
            { F::Peak,       4089,   5.7, 1.24 },
            { F::Peak,        242,   3.9, 3.13 },
            { F::Peak,       6971,  -3.0, 0.98 },
            { F::HighShelf, 10000,   1.5, 0.70 },
            { F::Peak,       1975,   2.0, 3.86 },
            { F::Peak,       1053,  -0.9, 2.16 },
            { F::Peak,        525,  -0.8, 1.75 },
            { F::Peak,         66,   0.8, 2.97 } }}, false, "Beyerdynamic", 0 },
        { "Beyerdynamic DT 1990 Pro (analytic pads)", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.3, 0.70 },
            { F::Peak,        148,  -2.1, 0.34 },
            { F::Peak,       4154,   4.2, 4.02 },
            { F::Peak,        857,   1.5, 0.52 },
            { F::Peak,        254,  -0.4, 0.68 },
            { F::HighShelf, 10000,  -7.6, 0.70 },
            { F::Peak,       7370,  -3.1, 3.39 },
            { F::Peak,      10000,  -1.4, 4.81 },
            { F::Peak,       4428,   1.7, 5.06 },
            { F::Peak,        119,   0.2, 1.75 } }}, false, "Beyerdynamic", 0 },
        { "Beyerdynamic DT 1990 Pro (balanced pads)", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   3.3, 0.70 },
            { F::Peak,        206,  -3.8, 0.38 },
            { F::Peak,       2099,   2.5, 2.08 },
            { F::Peak,        787,   3.3, 0.75 },
            { F::Peak,       4397,   4.2, 4.53 },
            { F::HighShelf, 10000,  -5.2, 0.70 },
            { F::Peak,       7240,  -2.1, 3.48 },
            { F::Peak,         54,  -0.4, 1.48 },
            { F::Peak,         85,   0.6, 2.98 },
            { F::Peak,       4716,   1.0, 5.98 } }}, false, "Beyerdynamic", 0 },
        { "AKG K240 MKII", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.2, 0.70 },
            { F::Peak,        180,  -4.0, 0.56 },
            { F::Peak,       4180,   5.6, 3.17 },
            { F::Peak,       1605,   4.7, 3.06 },
            { F::Peak,         56,   1.5, 1.88 },
            { F::HighShelf, 10000,   1.2, 0.70 },
            { F::Peak,       2807,  -2.7, 3.81 },
            { F::Peak,       6678,  -2.4, 6.00 },
            { F::Peak,       3488,   2.5, 6.00 },
            { F::Peak,        558,   1.5, 6.00 } }}, false, "AKG", 0 },
        { "AKG K361", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  -2.3, 0.70 },
            { F::Peak,        149,  -3.3, 1.47 },
            { F::Peak,       4019,   5.9, 2.87 },
            { F::Peak,         75,   1.3, 2.02 },
            { F::Peak,         42,  -1.4, 1.64 },
            { F::HighShelf, 10000,  -1.2, 0.70 },
            { F::Peak,       2560,  -1.0, 2.54 },
            { F::Peak,        378,   0.7, 1.79 },
            { F::Peak,       7330,   2.4, 5.94 },
            { F::Peak,       1338,  -1.0, 2.72 } }}, false, "AKG", 0 },
        { "AKG K612", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.1, 0.70 },
            { F::Peak,        189,  -1.7, 0.52 },
            { F::Peak,        752,   2.6, 1.37 },
            { F::Peak,       2509,  -2.5, 2.16 },
            { F::Peak,       9792,   2.0, 3.44 },
            { F::HighShelf, 10000,  -2.9, 0.70 },
            { F::Peak,       5824,  -3.3, 5.79 },
            { F::Peak,       4131,   1.3, 3.22 },
            { F::Peak,         68,  -0.7, 2.89 },
            { F::Peak,         86,   0.8, 5.22 } }}, false, "AKG", 0 },
        { "AKG K701", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   7.5, 0.70 },
            { F::Peak,        131,  -4.1, 0.21 },
            { F::Peak,        937,   3.7, 0.65 },
            { F::Peak,       2378,  -3.3, 2.56 },
            { F::Peak,       3536,   3.6, 3.04 },
            { F::HighShelf, 10000,  -0.6, 0.70 },
            { F::Peak,       5837,  -2.9, 5.42 },
            { F::Peak,         55,  -0.9, 1.90 },
            { F::Peak,        116,   1.2, 3.55 },
            { F::Peak,         27,   0.7, 3.27 } }}, false, "AKG", 0 },
        { "AKG K812", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.5, 0.70 },
            { F::Peak,         89,  -3.3, 0.25 },
            { F::Peak,       2233,   4.4, 0.94 },
            { F::Peak,       5780,  -6.7, 5.69 },
            { F::Peak,       3821,  -4.5, 5.90 },
            { F::HighShelf, 10000,  -2.5, 0.70 },
            { F::Peak,        118,   0.3, 1.60 },
            { F::Peak,        217,  -0.4, 2.69 },
            { F::Peak,       6875,   1.4, 6.00 },
            { F::Peak,         55,  -0.2, 1.40 } }}, false, "AKG", 0 },
        { "Audio-Technica ATH-M20x", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.8, 0.70 },
            { F::Peak,       1496,  -2.9, 0.94 },
            { F::Peak,       4437,   7.7, 1.40 },
            { F::Peak,         76,  -7.0, 0.88 },
            { F::Peak,       2559,  -3.1, 1.82 },
            { F::HighShelf, 10000,  -0.6, 0.70 },
            { F::Peak,        248,   2.8, 2.38 },
            { F::Peak,        137,  -1.6, 2.05 },
            { F::Peak,         76,   0.9, 2.36 },
            { F::Peak,         49,  -0.7, 2.58 } }}, false, "Audio-Technica", 0 },
        { "Audio-Technica ATH-M30x", "Rtings", 4, 10, {{
            { F::LowShelf,    105,  13.4, 0.70 },
            { F::Peak,       2062,  -4.0, 1.20 },
            { F::Peak,       4872,   7.4, 2.56 },
            { F::Peak,        255,   6.6, 1.72 },
            { F::Peak,         44, -13.9, 0.36 },
            { F::HighShelf, 10000,  -5.4, 0.70 },
            { F::Peak,       9775,  -4.9, 2.11 },
            { F::Peak,       6125,   3.0, 4.59 },
            { F::Peak,       3430,   2.0, 6.00 },
            { F::Peak,       2998,  -1.1, 5.73 } }}, false, "Audio-Technica", 0 },
        { "Audio-Technica ATH-M40x", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  17.6, 0.70 },
            { F::Peak,         48, -16.9, 0.29 },
            { F::Peak,        348,   6.0, 0.87 },
            { F::Peak,       5150,   3.3, 4.10 },
            { F::Peak,       2979,   1.8, 1.99 },
            { F::HighShelf, 10000,  -6.9, 0.70 },
            { F::Peak,       1378,  -1.4, 2.13 },
            { F::Peak,        796,   0.6, 1.67 },
            { F::Peak,       6306,   1.6, 5.10 },
            { F::Peak,       2225,   0.8, 3.70 } }}, false, "Audio-Technica", 0 },
        { "Audio-Technica ATH-M70x", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   3.6, 0.70 },
            { F::Peak,        681,   3.6, 2.12 },
            { F::Peak,       4327,  -3.0, 2.54 },
            { F::Peak,        110,  -2.1, 0.82 },
            { F::Peak,         69,   1.3, 1.64 },
            { F::HighShelf, 10000,  -0.4, 0.70 },
            { F::Peak,       6406,   2.0, 4.92 },
            { F::Peak,       3133,  -0.9, 5.06 },
            { F::Peak,       2230,  -0.9, 3.09 },
            { F::Peak,       1352,   0.4, 2.01 } }}, false, "Audio-Technica", 0 },
        { "Audio-Technica ATH-R70x", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   7.5, 0.70 },
            { F::Peak,       4308,   4.8, 0.51 },
            { F::Peak,         93,  -4.4, 0.43 },
            { F::Peak,       3519,  -3.2, 4.05 },
            { F::Peak,       2149,  -3.1, 0.96 },
            { F::HighShelf, 10000,  -1.5, 0.70 },
            { F::Peak,       4518,   1.3, 6.00 },
            { F::Peak,         58,  -0.6, 2.31 },
            { F::Peak,         34,   0.7, 3.60 },
            { F::Peak,        106,   0.3, 1.84 } }}, false, "Audio-Technica", 0 },
        { "Shure SRH440", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   8.6, 0.70 },
            { F::Peak,         63,  -6.6, 0.43 },
            { F::Peak,       8557,  -2.7, 2.72 },
            { F::Peak,       3464,   2.5, 1.93 },
            { F::Peak,        219,   3.2, 1.93 },
            { F::HighShelf, 10000,  -0.9, 0.70 },
            { F::Peak,        678,   0.8, 1.71 },
            { F::Peak,       1746,  -1.0, 2.28 },
            { F::Peak,       6183,   1.6, 6.00 },
            { F::Peak,       2398,   0.7, 4.15 } }}, false, "Shure", 0 },
        { "Shure SRH840A", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  -1.4, 0.70 },
            { F::Peak,       1254,   2.3, 0.60 },
            { F::Peak,        121,  -3.6, 0.71 },
            { F::Peak,       5403,  -3.1, 2.76 },
            { F::Peak,       4270,   3.9, 4.65 },
            { F::HighShelf, 10000,  -4.6, 0.70 },
            { F::Peak,         46,  -0.4, 1.73 },
            { F::Peak,        251,   1.2, 3.63 },
            { F::Peak,        170,  -0.7, 3.14 },
            { F::Peak,        418,  -0.6, 2.84 } }}, false, "Shure", 0 },
        { "Shure SRH1540", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   1.9, 0.70 },
            { F::Peak,        107,  -5.7, 0.58 },
            { F::Peak,        688,   1.7, 0.62 },
            { F::Peak,       6484,   2.0, 0.31 },
            { F::Peak,       2709,  -2.3, 1.97 },
            { F::HighShelf, 10000,  -0.4, 0.70 },
            { F::Peak,       4812,   2.0, 4.68 },
            { F::Peak,       5940,  -2.4, 6.00 },
            { F::Peak,         40,  -0.6, 2.05 },
            { F::Peak,         60,   0.8, 4.03 } }}, false, "Shure", 0 },
        { "Shure SRH1840", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.2, 0.70 },
            { F::Peak,       3060,  -4.5, 1.40 },
            { F::Peak,        581,   2.0, 0.95 },
            { F::Peak,       4732,   4.2, 3.22 },
            { F::Peak,        180,  -1.2, 0.82 },
            { F::HighShelf, 10000,  -1.1, 0.70 },
            { F::Peak,         59,   0.5, 2.87 },
            { F::Peak,         89,  -0.2, 2.05 },
            { F::Peak,       6333,  -1.0, 6.00 },
            { F::Peak,       7292,   1.3, 5.96 } }}, false, "Shure", 0 },
        { "Sony MDR-CD900ST", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   7.0, 0.70 },
            { F::Peak,         78,  -3.6, 0.76 },
            { F::Peak,       1982,   6.7, 1.54 },
            { F::Peak,        866,  -2.9, 0.18 },
            { F::Peak,       6984,   5.3, 1.05 },
            { F::HighShelf, 10000,   5.4, 0.70 },
            { F::Peak,       3934,  -1.1, 2.86 },
            { F::Peak,       7718,  -2.8, 3.68 },
            { F::Peak,       5807,   1.6, 4.16 },
            { F::Peak,        188,  -0.6, 2.64 } }}, false, "Sony", 0 },
        { "Sony MDR-V6", "crinacle", 4, 10, {{
            { F::LowShelf,    105,   8.9, 0.70 },
            { F::Peak,        207,   4.6, 1.14 },
            { F::Peak,       3513,  -1.8, 0.43 },
            { F::Peak,       8078,  -2.4, 2.95 },
            { F::Peak,         54,  -7.4, 0.66 },
            { F::HighShelf, 10000,   4.6, 0.70 },
            { F::Peak,       9356,  -1.9, 2.49 },
            { F::Peak,        616,   0.9, 2.33 },
            { F::Peak,       1531,  -0.7, 2.53 },
            { F::Peak,       4672,  -1.6, 6.00 } }}, false, "Sony", 0 },
        { "Audeze LCD-X (2021)", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.0, 0.70 },
            { F::Peak,        771,  -2.3, 1.95 },
            { F::Peak,       3763,   6.7, 1.86 },
            { F::Peak,        121,  -3.4, 0.22 },
            { F::Peak,       8942,   2.0, 2.46 },
            { F::HighShelf, 10000,  -4.9, 0.70 },
            { F::Peak,         59,  -0.6, 1.38 },
            { F::Peak,        108,   0.6, 1.44 },
            { F::Peak,       1919,   1.5, 4.66 },
            { F::Peak,       5625,  -1.4, 6.00 } }}, false, "Audeze", 0 },
        { "Audeze MM-100", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   5.6, 0.70 },
            { F::Peak,       4762,   5.8, 2.44 },
            { F::Peak,       8491,   5.9, 1.63 },
            { F::Peak,        323,  -1.8, 0.18 },
            { F::Peak,       2975,  -6.0, 3.54 },
            { F::HighShelf, 10000,  -3.7, 0.70 },
            { F::Peak,       1028,  -1.8, 2.24 },
            { F::Peak,       1883,   2.8, 3.79 },
            { F::Peak,        551,   0.9, 1.17 },
            { F::Peak,       1401,  -0.6, 1.23 } }}, false, "Audeze", 0 },
        { "Audeze MM-500", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   5.6, 0.70 },
            { F::Peak,       8516,   7.3, 1.16 },
            { F::Peak,       2405,  -1.6, 0.21 },
            { F::Peak,        109,  -1.9, 0.31 },
            { F::Peak,       4306,   4.4, 4.44 },
            { F::HighShelf, 10000,  -3.6, 0.70 },
            { F::Peak,       1954,   2.2, 3.28 },
            { F::Peak,       2899,  -2.3, 3.50 },
            { F::Peak,       1242,  -1.1, 2.48 },
            { F::Peak,       2185,   0.7, 2.52 } }}, false, "Audeze", 0 },
        { "Focal Clear Mg", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   5.9, 0.70 },
            { F::Peak,       8641,   6.3, 1.17 },
            { F::Peak,       1198,  -4.0, 1.73 },
            { F::Peak,         94,  -4.2, 0.30 },
            { F::Peak,       4530,   5.5, 3.15 },
            { F::HighShelf, 10000,  -3.4, 0.70 },
            { F::Peak,       2223,   1.7, 4.29 },
            { F::Peak,       3196,  -1.7, 3.02 },
            { F::Peak,       7343,   1.5, 5.95 },
            { F::Peak,       3986,   1.4, 6.00 } }}, false, "Focal", 0 },
        { "Neumann NDH 30", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   3.7, 0.70 },
            { F::Peak,        160,  -2.3, 0.19 },
            { F::Peak,       9234,   6.1, 1.00 },
            { F::Peak,       2262,   3.5, 1.99 },
            { F::Peak,       3647,  -3.9, 3.86 },
            { F::HighShelf, 10000,  -0.0, 0.70 },
            { F::Peak,        504,   0.6, 1.11 },
            { F::Peak,       1033,  -1.2, 2.73 },
            { F::Peak,         53,  -0.8, 1.98 },
            { F::Peak,         66,   0.6, 4.36 } }}, false, "Neumann", 0 },
        { "Austrian Audio Hi-X15", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  -5.0, 0.70 },
            { F::Peak,        378,   5.8, 1.59 },
            { F::Peak,         90,  -6.1, 1.30 },
            { F::Peak,         52,   7.8, 1.18 },
            { F::Peak,       1701,   5.4, 3.59 },
            { F::HighShelf, 10000,  -1.1, 0.70 },
            { F::Peak,       6036,  -6.7, 2.76 },
            { F::Peak,       2825,  -7.1, 2.33 },
            { F::Peak,       2042,   3.5, 1.81 },
            { F::Peak,        953,  -2.0, 3.63 } }}, false, "Austrian Audio", 0 },
        { "Austrian Audio Hi-X60", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  -9.8, 0.70 },
            { F::Peak,        138, -14.9, 0.60 },
            { F::Peak,         81,  18.3, 0.36 },
            { F::Peak,       1919,   4.6, 3.37 },
            { F::Peak,       1025,  -2.1, 2.33 },
            { F::HighShelf, 10000,  -3.2, 0.70 },
            { F::Peak,       9712,   2.5, 2.24 },
            { F::Peak,       3637,   1.6, 1.17 },
            { F::Peak,       2676,  -3.1, 5.21 },
            { F::Peak,       5733,  -3.6, 5.64 } }}, false, "Austrian Audio", 0 },
        { "OLLO S4R", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   2.6, 0.70 },
            { F::Peak,        188,  -5.9, 0.48 },
            { F::Peak,        409,   9.7, 1.70 },
            { F::Peak,       2060,  -3.3, 2.18 },
            { F::Peak,       7656,   4.9, 3.00 },
            { F::HighShelf, 10000,  -0.1, 0.70 },
            { F::Peak,         36,   3.9, 4.97 },
            { F::Peak,         51,  -1.8, 2.71 },
            { F::Peak,       3962,  -2.9, 5.89 },
            { F::Peak,       3178,   2.9, 6.00 } }}, false, "OLLO", 0 },
        { "Adam SP-5", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   7.2, 0.70 },
            { F::Peak,         66,  -7.6, 1.04 },
            { F::Peak,       1923,  -3.3, 2.30 },
            { F::Peak,       5881, -14.1, 2.41 },
            { F::Peak,       4694,   9.2, 2.11 },
            { F::HighShelf, 10000,  -5.2, 0.70 },
            { F::Peak,        558,   2.2, 1.63 },
            { F::Peak,        295,   1.8, 3.50 },
            { F::Peak,        153,  -1.4, 2.84 },
            { F::Peak,       7301,   1.6, 4.14 } }}, false, "Adam", 0 },
        { "Superlux HD 668B", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.2, 0.70 },
            { F::Peak,         84,  -4.5, 0.92 },
            { F::Peak,       4513,   4.9, 2.16 },
            { F::Peak,       5665,  -8.5, 4.02 },
            { F::Peak,         41,   1.4, 1.57 },
            { F::HighShelf, 10000,  -0.3, 0.70 },
            { F::Peak,        573,   1.2, 1.98 },
            { F::Peak,       1417,   1.5, 2.41 },
            { F::Peak,       2114,  -0.9, 2.68 },
            { F::Peak,       7753,  -1.2, 4.40 } }}, false, "Superlux", 0 },
        { "Superlux HD 681", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   5.8, 0.70 },
            { F::Peak,        496,   2.4, 1.05 },
            { F::Peak,       1105,  -1.8, 0.57 },
            { F::Peak,       5194,  -6.1, 4.12 },
            { F::Peak,        174,   1.0, 1.11 },
            { F::HighShelf, 10000,  -3.2, 0.70 },
            { F::Peak,       7758,  -2.3, 3.68 },
            { F::Peak,       3826,   3.2, 5.94 },
            { F::Peak,       2458,  -1.4, 3.46 },
            { F::Peak,         65,  -0.5, 2.20 } }}, false, "Superlux", 0 },
        // ---- 1.3: Casa
        { "HIFIMAN Sundara (2020+)", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   8.9, 0.70 },
            { F::Peak,         56,  -4.5, 0.40 },
            { F::Peak,        971,  -1.8, 1.62 },
            { F::Peak,       2115,   2.1, 2.21 },
            { F::Peak,       8270,   1.4, 0.96 },
            { F::HighShelf, 10000,  -3.1, 0.70 },
            { F::Peak,        246,  -0.6, 1.21 },
            { F::Peak,        128,   0.7, 1.44 },
            { F::Peak,         59,  -0.6, 2.26 },
            { F::Peak,         35,   0.2, 1.56 } }}, false, "HIFIMAN", 1 },
        { "HIFIMAN HE400se", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.7, 0.70 },
            { F::Peak,       1968,   5.1, 2.37 },
            { F::Peak,        861,  -2.3, 1.86 },
            { F::Peak,        101,  -2.4, 0.32 },
            { F::Peak,       1619,   1.1, 3.53 },
            { F::HighShelf, 10000,  -2.6, 0.70 },
            { F::Peak,        138,   0.7, 1.98 },
            { F::Peak,         64,  -0.7, 1.95 },
            { F::Peak,        251,  -0.4, 2.33 },
            { F::Peak,         29,   0.5, 2.63 } }}, false, "HIFIMAN", 1 },
        { "HIFIMAN Edition XS", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   5.8, 0.70 },
            { F::Peak,         87,  -2.8, 0.33 },
            { F::Peak,       1896,   4.0, 1.92 },
            { F::Peak,       2896,  -3.7, 3.11 },
            { F::Peak,       1420,   1.3, 3.89 },
            { F::HighShelf, 10000,  -5.8, 0.70 },
            { F::Peak,       5585,   1.7, 6.00 },
            { F::Peak,         70,  -0.4, 2.12 },
            { F::Peak,        111,   0.4, 1.64 },
            { F::Peak,        927,  -0.9, 6.00 } }}, false, "HIFIMAN", 1 },
        { "Philips SHP9500", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.5, 0.70 },
            { F::Peak,       5734,  -5.7, 2.84 },
            { F::Peak,        110,  -3.0, 0.81 },
            { F::Peak,       2130,   3.7, 2.76 },
            { F::Peak,        412,   1.0, 1.39 },
            { F::HighShelf, 10000,  -2.4, 0.70 },
            { F::Peak,       1113,  -0.6, 2.07 },
            { F::Peak,       7370,   2.1, 5.98 },
            { F::Peak,       4477,  -1.7, 6.00 },
            { F::Peak,       3566,   1.3, 6.00 } }}, false, "Philips", 1 },
        { "Philips Fidelio X2HR", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   7.8, 0.70 },
            { F::Peak,         64,  -7.1, 0.68 },
            { F::Peak,       4982,   4.2, 0.79 },
            { F::Peak,       5096,  -8.2, 2.97 },
            { F::Peak,         29,   1.2, 4.24 },
            { F::HighShelf, 10000,  -1.2, 0.70 },
            { F::Peak,       1660,  -2.7, 4.61 },
            { F::Peak,        261,  -1.0, 5.02 },
            { F::Peak,       2026,   0.9, 4.49 },
            { F::Peak,       2996,   1.2, 6.00 } }}, false, "Philips", 1 },
        { "Meze 99 Classics", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,  -2.2, 0.70 },
            { F::Peak,        232, -20.0, 0.62 },
            { F::Peak,       3754,  11.5, 1.48 },
            { F::Peak,        320,  15.7, 0.55 },
            { F::Peak,       4636, -10.1, 1.53 },
            { F::HighShelf, 10000,  -1.8, 0.70 },
            { F::Peak,       1026,   3.3, 3.11 },
            { F::Peak,        633,  -1.5, 0.74 },
            { F::Peak,       9590,   2.3, 3.00 },
            { F::Peak,        379,   2.1, 3.96 } }}, false, "Meze", 1 },
        { "Koss Porta Pro", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   9.2, 0.70 },
            { F::Peak,         83,  -8.7, 0.47 },
            { F::Peak,       3336,   4.3, 4.55 },
            { F::Peak,       8898,   5.8, 2.75 },
            { F::Peak,       6711,   4.5, 4.32 },
            { F::HighShelf, 10000,   4.5, 0.70 },
            { F::Peak,       4725,  -3.8, 6.00 },
            { F::Peak,       1892,  -1.6, 2.53 },
            { F::Peak,        658,   0.6, 1.45 },
            { F::Peak,       2756,   1.5, 4.62 } }}, false, "Koss", 1 },
        { "Koss KPH30i", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.8, 0.70 },
            { F::Peak,        109,  -4.7, 0.47 },
            { F::Peak,       2979,   1.7, 0.18 },
            { F::Peak,       1956,  -4.1, 2.01 },
            { F::Peak,         49,   2.5, 2.08 },
            { F::HighShelf, 10000,   0.1, 0.70 },
            { F::Peak,       5070,  -5.0, 5.22 },
            { F::Peak,       3844,   2.9, 5.95 },
            { F::Peak,       6348,   2.6, 5.99 },
            { F::Peak,        502,   0.3, 1.44 } }}, false, "Koss", 1 },
        { "Grado SR60x", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   5.8, 0.70 },
            { F::Peak,       2054,  -9.5, 2.80 },
            { F::Peak,       1158,   2.0, 0.31 },
            { F::Peak,       4364,  -5.7, 5.68 },
            { F::Peak,         54,   0.8, 3.97 },
            { F::HighShelf, 10000,  -3.6, 0.70 },
            { F::Peak,        105,  -0.6, 1.63 },
            { F::Peak,       8657,   1.3, 3.48 },
            { F::Peak,        501,   0.4, 1.66 },
            { F::Peak,        939,  -0.4, 2.57 } }}, false, "Grado", 1 },
        { "Sennheiser HD 599", "oratory1990", 4, 10, {{
            { F::LowShelf,    105,   6.1, 0.70 },
            { F::Peak,        152,  -4.3, 0.59 },
            { F::Peak,       1751,   4.4, 1.45 },
            { F::Peak,       4485,  -1.9, 2.72 },
            { F::Peak,         40,   1.0, 3.06 },
            { F::HighShelf, 10000,  -0.7, 0.70 },
            { F::Peak,       9629,   6.0, 1.71 },
            { F::Peak,       5771,  -2.8, 5.56 },
            { F::Peak,       3175,  -2.0, 4.70 },
            { F::Peak,       3690,   0.7, 4.38 } }}, false, "Sennheiser", 1 },
        // ---- 1.3: Sense fil
        { "Apple AirPods Max", "oratory1990", 6, 10, {{
            { F::LowShelf,    105,  -3.0, 0.70 },
            { F::Peak,       7273,   3.6, 2.41 },
            { F::Peak,        218,  -2.9, 1.41 },
            { F::Peak,       1031,  -3.2, 0.99 },
            { F::Peak,       3185,   3.1, 0.56 },
            { F::HighShelf, 10000,  -5.5, 0.70 },
            { F::Peak,       9508,   2.7, 2.20 },
            { F::Peak,         66,   0.6, 1.65 },
            { F::Peak,       4045,   2.1, 5.82 },
            { F::Peak,       4834,  -1.8, 6.00 } }}, false, "Apple", 2 },
        { "Sony WH-1000XM3", "oratory1990", 6, 10, {{
            { F::LowShelf,    105,  -4.1, 0.70 },
            { F::Peak,        143,  -5.9, 1.02 },
            { F::Peak,       1411,   6.2, 1.10 },
            { F::Peak,        697,  -2.8, 0.92 },
            { F::Peak,       4315,   4.4, 1.98 },
            { F::HighShelf, 10000,   1.4, 0.70 },
            { F::Peak,       9032,  -1.5, 2.00 },
            { F::Peak,       6657,   2.1, 6.00 },
            { F::Peak,       5637,  -1.2, 5.83 },
            { F::Peak,         55,   0.3, 2.24 } }}, false, "Sony", 2 },
        { "Sony WH-1000XM4", "oratory1990", 6, 10, {{
            { F::LowShelf,    105,  -4.2, 0.70 },
            { F::Peak,        143,  -5.2, 1.10 },
            { F::Peak,       2289,   6.1, 1.57 },
            { F::Peak,         56,   1.2, 1.19 },
            { F::Peak,       5144,  -3.2, 6.00 },
            { F::HighShelf, 10000,  -1.0, 0.70 },
            { F::Peak,        407,   1.7, 3.14 },
            { F::Peak,       6715,   3.0, 5.99 },
            { F::Peak,       1007,   1.0, 3.41 },
            { F::Peak,        576,  -1.2, 3.55 } }}, false, "Sony", 2 },
        { "Sony WH-1000XM5", "oratory1990", 6, 10, {{
            { F::LowShelf,    105,  -3.2, 0.70 },
            { F::Peak,       2448,   6.9, 2.46 },
            { F::Peak,        173,  -5.6, 0.96 },
            { F::Peak,       3028,  -5.4, 2.03 },
            { F::Peak,       1327,   3.3, 0.58 },
            { F::HighShelf, 10000,   4.9, 0.70 },
            { F::Peak,       6110,  -2.3, 5.81 },
            { F::Peak,        875,  -1.2, 4.07 },
            { F::Peak,       1197,   1.0, 3.28 },
            { F::Peak,         63,   0.4, 2.13 } }}, false, "Sony", 2 },
        { "Sony WH-CH520", "Rtings", 6, 10, {{
            { F::LowShelf,    105,   5.4, 0.70 },
            { F::Peak,       5060,   7.1, 2.23 },
            { F::Peak,         64,  -6.4, 0.83 },
            { F::Peak,       3013,  -3.9, 3.47 },
            { F::Peak,        871,  -0.8, 1.82 },
            { F::HighShelf, 10000,  -3.2, 0.70 },
            { F::Peak,       9568,  -1.7, 1.47 },
            { F::Peak,       6627,   2.9, 5.95 },
            { F::Peak,       1837,   1.5, 4.58 },
            { F::Peak,        386,   0.7, 4.78 } }}, false, "Sony", 2 },
        { "Bose QuietComfort 45", "oratory1990", 6, 10, {{
            { F::LowShelf,    105,  -1.4, 0.70 },
            { F::Peak,        161,  -2.2, 1.15 },
            { F::Peak,       5490,  -7.7, 2.06 },
            { F::Peak,       4242,   3.5, 0.24 },
            { F::Peak,       2328,  -5.2, 2.15 },
            { F::HighShelf, 10000,  -7.0, 0.70 },
            { F::Peak,       8352,   2.9, 1.93 },
            { F::Peak,        390,   0.5, 2.32 },
            { F::Peak,       6508,  -1.0, 5.04 },
            { F::Peak,         70,  -0.1, 1.97 } }}, false, "Bose", 2 },
        { "Bose Headphones 700", "oratory1990", 6, 10, {{
            { F::LowShelf,    105,  -2.5, 0.70 },
            { F::Peak,        180,  -3.8, 0.99 },
            { F::Peak,       1236,   2.7, 4.06 },
            { F::Peak,         27,   3.7, 0.98 },
            { F::Peak,       8335,   6.8, 1.58 },
            { F::HighShelf, 10000,   0.3, 0.70 },
            { F::Peak,       4828,  -4.2, 5.68 },
            { F::Peak,       3430,   1.4, 2.66 },
            { F::Peak,       6625,   1.8, 6.00 },
            { F::Peak,        816,  -0.7, 2.91 } }}, false, "Bose", 2 },
        { "Sennheiser Momentum 4", "oratory1990", 6, 10, {{
            { F::LowShelf,    105,  -7.4, 0.70 },
            { F::Peak,        195,  -3.6, 1.22 },
            { F::Peak,       2393,   6.1, 1.81 },
            { F::Peak,       1726,   1.6, 1.71 },
            { F::Peak,       2893,  -3.2, 5.94 },
            { F::HighShelf, 10000,   0.5, 0.70 },
            { F::Peak,         63,   1.7, 2.86 },
            { F::Peak,        652,   1.2, 2.25 },
            { F::Peak,        952,  -1.0, 3.69 },
            { F::Peak,        316,  -0.9, 3.46 } }}, false, "Sennheiser", 2 },
        { "Bowers & Wilkins Px7 S2", "oratory1990", 6, 10, {{
            { F::LowShelf,    105,  -6.1, 0.70 },
            { F::Peak,        173,  -7.1, 0.55 },
            { F::Peak,       2124,   4.2, 1.71 },
            { F::Peak,        410,   4.7, 0.65 },
            { F::Peak,         50,   5.7, 0.90 },
            { F::HighShelf, 10000,   0.6, 0.70 },
            { F::Peak,       9383,  -2.8, 2.33 },
            { F::Peak,       5503,   5.0, 3.72 },
            { F::Peak,       3218,  -2.1, 5.97 },
            { F::Peak,       6714,  -3.1, 5.99 } }}, false, "Bowers & Wilkins", 2 },
        { "JBL Tune 510BT", "Rtings", 6, 10, {{
            { F::LowShelf,    105,   7.9, 0.70 },
            { F::Peak,         53, -12.2, 0.69 },
            { F::Peak,       1873,   3.3, 0.30 },
            { F::Peak,       6973,  -5.3, 2.35 },
            { F::Peak,       3979,  -4.3, 1.79 },
            { F::HighShelf, 10000,  -3.7, 0.70 },
            { F::Peak,        402,  -1.2, 0.27 },
            { F::Peak,       1875,   2.3, 3.70 },
            { F::Peak,        429,   4.3, 4.17 },
            { F::Peak,        153,   3.0, 3.92 } }}, false, "JBL", 2 },
        // ---- 1.3: De botó
        { "Apple AirPods Pro", "Rtings", 7, 10, {{
            { F::LowShelf,    105,   3.2, 0.70 },
            { F::Peak,        436,  -2.6, 0.90 },
            { F::Peak,       4595,   2.6, 2.54 },
            { F::Peak,        918,   2.4, 2.14 },
            { F::Peak,        142,   0.7, 1.41 },
            { F::HighShelf, 10000,  -7.0, 0.70 },
            { F::Peak,         48,  -0.4, 1.62 },
            { F::Peak,       2445,   0.8, 2.39 },
            { F::Peak,       1548,  -0.5, 3.19 },
            { F::Peak,       5376,   0.8, 6.00 } }}, true, "Apple", 3 },
        { "Apple AirPods Pro 2", "Rtings", 7, 10, {{
            { F::LowShelf,    105,  -1.5, 0.70 },
            { F::Peak,        377,  -2.5, 0.74 },
            { F::Peak,       3442,   3.0, 0.67 },
            { F::Peak,       6303,  -3.4, 4.47 },
            { F::Peak,       1339,   0.5, 2.65 },
            { F::HighShelf, 10000,   3.1, 0.70 },
            { F::Peak,         82,   1.0, 1.92 },
            { F::Peak,        170,  -0.6, 1.86 },
            { F::Peak,       8133,  -1.1, 2.86 },
            { F::Peak,        311,   0.4, 3.57 } }}, true, "Apple", 3, 6.5 },
        { "Apple EarPods", "Rtings", 7, 10, {{
            { F::LowShelf,    105,   6.2, 0.70 },
            { F::Peak,       6106,  -6.5, 1.79 },
            { F::Peak,       4238,   5.1, 1.80 },
            { F::Peak,        912,   2.5, 1.87 },
            { F::Peak,       1739,  -2.1, 1.73 },
            { F::HighShelf, 10000,  -0.8, 0.70 },
            { F::Peak,        147,  -1.1, 1.20 },
            { F::Peak,         78,   1.7, 2.98 },
            { F::Peak,        108,  -0.4, 2.22 },
            { F::Peak,       2657,  -0.4, 5.13 } }}, true, "Apple", 3 },
        { "Sony WF-1000XM4", "oratory1990", 7, 10, {{
            { F::LowShelf,    105,  -0.6, 0.70 },
            { F::Peak,        176,  -4.2, 0.60 },
            { F::Peak,       9973,   3.7, 1.01 },
            { F::Peak,       6316,   4.4, 0.91 },
            { F::Peak,        498,  -1.4, 1.46 },
            { F::HighShelf, 10000,   3.7, 0.70 },
            { F::Peak,       1732,   1.2, 2.28 },
            { F::Peak,       3942,  -0.8, 3.10 },
            { F::Peak,        978,  -0.3, 1.49 },
            { F::Peak,         38,  -0.2, 2.02 } }}, true, "Sony", 3 },
        { "Sony WF-1000XM5", "oratory1990", 7, 10, {{
            { F::LowShelf,    105,   5.4, 0.70 },
            { F::Peak,         68,  -4.8, 0.27 },
            { F::Peak,       1377,   2.6, 0.31 },
            { F::Peak,       1806,  -3.5, 1.16 },
            { F::Peak,       6875,   1.8, 3.49 },
            { F::HighShelf, 10000,   2.3, 0.70 },
            { F::Peak,       3757,   0.3, 2.56 },
            { F::Peak,       5057,  -0.7, 5.70 },
            { F::Peak,        449,   0.3, 4.15 },
            { F::Peak,        677,  -0.2, 2.75 } }}, true, "Sony", 3 },
        { "Samsung Galaxy Buds2 Pro", "oratory1990", 7, 10, {{
            { F::LowShelf,    105,  -2.3, 0.70 },
            { F::Peak,       7526,   2.2, 2.78 },
            { F::Peak,        266,  -0.8, 1.35 },
            { F::Peak,       3426,  -2.3, 3.70 },
            { F::Peak,         64,   2.2, 1.18 },
            { F::HighShelf, 10000,  -3.8, 0.70 },
            { F::Peak,       8817,   1.6, 2.28 },
            { F::Peak,       2283,   1.2, 3.75 },
            { F::Peak,       4955,  -1.2, 5.11 },
            { F::Peak,        977,   1.0, 5.18 } }}, true, "Samsung", 3 },
        { "Shure SE215", "oratory1990", 7, 10, {{
            { F::LowShelf,    105,   0.3, 0.70 },
            { F::Peak,        174,  -4.6, 0.68 },
            { F::Peak,        811,   3.1, 1.42 },
            { F::Peak,       3430,   3.8, 4.37 },
            { F::Peak,       6943,   5.4, 2.76 },
            { F::HighShelf, 10000,   3.8, 0.70 },
            { F::Peak,       5725,   8.1, 1.13 },
            { F::Peak,       5056, -10.9, 2.93 },
            { F::Peak,       7269,  -6.3, 3.47 },
            { F::Peak,       2278,  -2.1, 2.94 } }}, true, "Shure", 3 },
        { "Shure SE535", "oratory1990", 7, 10, {{
            { F::LowShelf,    105,   5.8, 0.70 },
            { F::Peak,        276,  -3.0, 0.18 },
            { F::Peak,       5384,   6.6, 0.84 },
            { F::Peak,       9692,   0.7, 5.96 },
            { F::Peak,         24,  -0.7, 2.86 },
            { F::HighShelf, 10000,   5.5, 0.70 },
            { F::Peak,       9376,  -2.9, 4.07 },
            { F::Peak,        730,   0.7, 1.50 },
            { F::Peak,        223,  -0.3, 1.19 },
            { F::Peak,       1223,  -0.7, 2.44 } }}, true, "Shure", 3 },
        { "Shure SE846", "oratory1990", 7, 10, {{
            { F::LowShelf,    105,   0.8, 0.70 },
            { F::Peak,        172,  -1.8, 0.75 },
            { F::Peak,       6094,   3.8, 1.58 },
            { F::Peak,       2996,   3.2, 3.21 },
            { F::Peak,       1595,  -1.2, 1.17 },
            { F::HighShelf, 10000,   6.2, 0.70 },
            { F::Peak,       7163,  -2.3, 5.89 },
            { F::Peak,       8926,  -1.1, 5.96 },
            { F::Peak,       1846,  -0.1, 4.74 },
            { F::Peak,        871,   0.3, 3.27 } }}, true, "Shure", 3 },
        { "Sennheiser IE 40 Pro", "oratory1990", 7, 10, {{
            { F::LowShelf,    105,   5.6, 0.70 },
            { F::Peak,       2997,   5.7, 1.48 },
            { F::Peak,         75,  -4.1, 0.38 },
            { F::Peak,       1267,  -0.8, 2.09 },
            { F::Peak,        261,  -1.1, 1.70 },
            { F::HighShelf, 10000,  -3.7, 0.70 },
            { F::Peak,       9787,  -3.3, 1.71 },
            { F::Peak,       4341,   1.1, 3.77 },
            { F::Peak,       6644,   2.1, 5.97 },
            { F::Peak,       7958,  -1.2, 5.41 } }}, true, "Sennheiser", 3 },
        { "Etymotic ER2XR", "oratory1990", 7, 10, {{
            { F::LowShelf,    105,   1.1, 0.70 },
            { F::Peak,       8481,   6.0, 0.99 },
            { F::Peak,       2066,  -4.0, 1.19 },
            { F::Peak,        199,  -1.7, 1.31 },
            { F::Peak,       4446,   1.8, 1.46 },
            { F::HighShelf, 10000,  -1.9, 0.70 },
            { F::Peak,        870,   1.4, 1.77 },
            { F::Peak,       1339,  -1.2, 2.97 },
            { F::Peak,         71,   0.6, 1.61 },
            { F::Peak,        131,  -0.4, 2.32 } }}, true, "Etymotic", 3 },
        { "Etymotic ER4SR", "oratory1990", 7, 10, {{
            { F::LowShelf,    105,   6.0, 0.70 },
            { F::Peak,       2470,  -3.7, 0.94 },
            { F::Peak,       7389,   6.4, 1.15 },
            { F::Peak,         77,   1.2, 2.20 },
            { F::Peak,       1450,  -1.8, 2.27 },
            { F::HighShelf, 10000,   2.5, 0.70 },
            { F::Peak,        269,  -0.5, 1.17 },
            { F::Peak,        745,   0.5, 2.09 },
            { F::Peak,       7552,  -0.8, 4.20 },
            { F::Peak,       9634,  -1.0, 5.99 } }}, true, "Etymotic", 3 },
    };
    return list;
}

// Coeficients biquad (RBJ, igual que EqualizerAPO/AutoEQ), normalitzats a a0 = 1
struct Coefs { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };

inline Coefs makeCoefs (const Band& b, double fs)
{
    Coefs c;
    const bool pass = b.type == FType::LowPass || b.type == FType::HighPass;
    if (! pass && std::abs (b.gainDb) < 1e-6) return c;
    const double A = std::pow (10.0, b.gainDb / 40.0);
    const double w0 = 2.0 * kPi * std::min (b.fc, fs * 0.49) / fs;
    const double cw = std::cos (w0), sw = std::sin (w0);
    double q = b.q;
    if (fs > 50000.0 && ! pass && b.fc < 23000.0) // per damunt de 48 kHz: la mateixa amplada que té a 48 kHz, on s'han ajustat les corbes
    {
        const double r = 0.5 * (1.0 / b.q + std::sqrt (1.0 / (b.q * b.q) + 4.0)); // vora de la banda, en proporció
        const double lo = std::atan (std::tan (kPi * b.fc / 48000.0) / r) / kPi * 48000.0;
        const double k = std::tan (kPi * b.fc / fs) / std::tan (kPi * lo / fs);
        q = 1.0 / (k - 1.0 / k);
    }
    const double alpha = sw / (2.0 * q);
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
        case FType::LowPass:
            b0 = b2 = (1 - cw) * 0.5; b1 = 1 - cw;
            a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha;
            break;
        case FType::HighPass:
            b0 = b2 = (1 + cw) * 0.5; b1 = -(1 + cw);
            a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha;
            break;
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
    int listenAs = 0;      // 0 = no; si no, índex de listenTargets()

    bool operator== (const Settings& o) const
    {
        return headphone == o.headphone && amount == o.amount && bassDb == o.bassDb && trebleDb == o.trebleDb
            && target == o.target && listenAs == o.listenAs;
    }
};

// «Escolta com…»: els reals surten de la mesura de l'auricular (la corba al revés);
// els de broma són filtres inventats, sense cap mesura al darrere.
struct ListenTarget
{
    const char* name[3];            // català, castellà, anglès
    const char* model = nullptr;    // nom a headphones(), o nullptr si és de broma
    int numBands = 0;
    std::array<Band, kMaxBands> bands {};
    bool mono = false;
    double drive = 0;               // saturació (0 = gens)
};

inline const std::vector<ListenTarget>& listenTargets()
{
    using F = FType;
    static const std::vector<ListenTarget> t =
    {
        { { "Cap", "Ninguno", "Off" } },
        { { "AirPods Pro", "AirPods Pro", "AirPods Pro" }, "Apple AirPods Pro" },
        { { "EarPods de cable", "EarPods de cable", "Wired EarPods" }, "Apple EarPods" },
        { { "Galaxy Buds2 Pro", "Galaxy Buds2 Pro", "Galaxy Buds2 Pro" }, "Samsung Galaxy Buds2 Pro" },
        { { "Sony WH-1000XM4", "Sony WH-1000XM4", "Sony WH-1000XM4" }, "Sony WH-1000XM4" },
        { { "JBL Tune 510BT", "JBL Tune 510BT", "JBL Tune 510BT" }, "JBL Tune 510BT" },
        { { "La ràdio de la iaia", "La radio de la yaya", "Grandma's radio" }, nullptr, 7, {{
            { F::HighPass, 280, 0, 0.71 }, { F::HighPass, 280, 0, 0.71 }, { F::Peak, 850, 5, 1.6 }, { F::Peak, 1900, 6, 2.2 },
            { F::Peak, 1300, -4, 3.0 }, { F::LowPass, 3600, 0, 0.9 }, { F::LowPass, 4200, 0, 0.71 } }}, true, 2.5 },
        { { "El veí de dalt", "El vecino de arriba", "The upstairs neighbour" }, nullptr, 5, {{
            { F::HighPass, 38, 0, 0.71 }, { F::Peak, 72, 6, 2.0 }, { F::LowPass, 210, 0, 0.71 }, { F::LowPass, 260, 0, 0.6 },
            { F::Peak, 430, 5, 1.5 } }}, true, 0 },
        { { "El mòbil dins d'un got", "El móvil dentro de un vaso", "Phone in a glass" }, nullptr, 7, {{
            { F::HighPass, 420, 0, 0.9 }, { F::HighPass, 380, 0, 0.71 }, { F::Peak, 720, 9, 5.0 }, { F::Peak, 1550, 5, 5.0 },
            { F::Peak, 2600, 4, 4.0 }, { F::Peak, 1050, -5, 3.0 }, { F::LowPass, 8500, 0, 0.71 } }}, true, 1.2 },
    };
    return t;
}
constexpr int kFirstFun = 6; // a partir d'aquí, els de broma
inline const ListenTarget& listenTarget (const Settings& s) { return listenTargets()[(size_t) std::clamp (s.listenAs, 0, (int) listenTargets().size() - 1)]; }

inline int indexOfHeadphone (const char* name)
{
    const auto& l = headphones();
    for (int i = 0; i < (int) l.size(); ++i) if (std::string_view (l[(size_t) i].name) == name) return i;
    return -1;
}

// Objectiu "Estudi" = l'objectiu de cada corba sense el realç de greus que AutoEQ hi va posar
// (prestatge a 105 Hz, Q 0,7): 6 dB en els de diadema i 8 dB en els de botó, llevat que la fitxa digui una altra cosa.
inline double studioShelfDb (const Headphone& h) { return -(h.bassLift >= 0.0 ? h.bassLift : (h.inEar ? 8.0 : 6.0)); }

constexpr int kNumStages = 2 * kMaxBands + 3; // filtres de l'auricular + objectiu + greus + aguts + «Escolta com…»

inline std::array<Band, kNumStages> stagesFor (const Settings& user)
{
    Settings s = user;
    const auto& as = listenTarget (user);
    if (user.listenAs > 0) { s.amount = 1.0; s.bassDb = s.trebleDb = 0; s.target = 0; } // primer neutre del tot, després l'altre aparell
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

    const int dev = as.model != nullptr ? indexOfHeadphone (as.model) : -1;
    for (int i = 0; i < kMaxBands; ++i)
    {
        Band b { FType::Peak, 1000, 0, 1 };
        if (dev >= 0) { b = headphones()[(size_t) dev].bands[(size_t) i]; b.gainDb = -b.gainDb; }
        else if (i < as.numBands) b = as.bands[(size_t) i];
        st[(size_t) (kMaxBands + 3 + i)] = b;
    }
    return st;
}

// Resposta total (dB) a la freqüència f
inline double responseDb (const Settings& s, double f, double fs = 48000.0)
{
    double db = 0;
    for (const auto& b : stagesFor (s)) db += magDb (makeCoefs (b, fs), f, fs);
    return db;
}

// Pesos de sonoritat: ponderació K (BS.1770) sobre l'espectre mitjà d'una mescla
constexpr int kGainPoints = 121; // 20 Hz – 20 kHz, repartits en logaritme
inline double gainFreq (int i) { return 20.0 * std::pow (1000.0, i / (double) (kGainPoints - 1)); }

inline const std::array<double, kGainPoints>& loudnessWeights()
{
    static const auto w = []
    {
        const Coefs k1 { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 };
        const Coefs k2 { 1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621 };
        std::array<double, kGainPoints> a {};
        for (int i = 0; i < kGainPoints; ++i)
        {
            const double f = gainFreq (i);
            double music = f < 50.0 ? -12.0 * std::log2 (50.0 / f) : (f < 100.0 ? 0.0 : -1.5 * std::log2 (f / 100.0));
            if (f > 4000.0) music -= 2.0 * std::log2 (f / 4000.0);
            a[(size_t) i] = std::pow (10.0, 0.1 * (magDb (k1, f, 48000.0) + magDb (k2, f, 48000.0) + music));
        }
        return a;
    }();
    return w;
}

// Guanys de la sortida.
//  - Sense "iguala volum": marge perquè el pic de la corba no passi de 0.
//  - Amb "iguala volum": el mateix marge, i el bypass baixa el que calgui perquè amb i sense
//    Orella soni igual de fort. Així l'A/B és just i el limitador no ha de treballar.
struct Gains { double processedDb = 0, bypassDb = 0; };

inline double heardLoudness (const Settings& s, double& peak) // sonoritat relativa a l'orella, i pic de la corba
{
    Settings ref; ref.headphone = s.headphone;
    std::array<Coefs, kNumStages> cs, cr;
    const auto a = stagesFor (s), b = stagesFor (ref);
    for (size_t i = 0; i < a.size(); ++i) { cs[i] = makeCoefs (a[i], 48000.0); cr[i] = makeCoefs (b[i], 48000.0); }
    const auto& w = loudnessWeights();
    double sum = 0; peak = -100;
    for (int i = 0; i < kGainPoints; ++i)
    {
        const double f = gainFreq (i);
        double r = 0, c = 0;
        for (const auto& x : cs) r += magDb (x, f, 48000.0);
        for (const auto& x : cr) c += magDb (x, f, 48000.0);
        peak = std::max (peak, r);
        sum += w[(size_t) i] * std::pow (10.0, 0.1 * (r - c));
    }
    return 10.0 * std::log10 (sum);
}

inline Gains outputGains (const Settings& s, bool levelMatch)
{
    if (s.listenAs > 0) // el volum de sempre; el que canvia és el to (fins on deixa el marge)
    {
        Settings n = s; n.listenAs = 0;
        const auto g = outputGains (n, levelMatch);
        double pn = 0, pa = 0;
        const double ln = heardLoudness (n, pn), la = heardLoudness (s, pa);
        return { std::min (g.processedDb + ln - la, -std::max (0.0, pa)), g.bypassDb };
    }
    Settings ref;               // l'auricular tal com és = el contrari de la correcció completa
    ref.headphone = s.headphone;
    std::array<Coefs, kNumStages> cs, cr;
    {
        const auto a = stagesFor (s), b = stagesFor (ref);
        for (size_t i = 0; i < a.size(); ++i) { cs[i] = makeCoefs (a[i], 48000.0); cr[i] = makeCoefs (b[i], 48000.0); }
    }
    const auto& w = loudnessWeights();
    double peak = -100, with = 0, without = 0;
    for (int i = 0; i < kGainPoints; ++i)
    {
        const double f = gainFreq (i);
        double r = 0, c = 0;
        for (const auto& x : cs) r += magDb (x, f, 48000.0);
        if (levelMatch) for (const auto& x : cr) c += magDb (x, f, 48000.0);
        peak = std::max (peak, r);
        with    += w[(size_t) i] * std::pow (10.0, 0.1 * (r - c));
        without += w[(size_t) i] * std::pow (10.0, -0.1 * c);
    }
    const double room = -std::max (0.0, peak);
    if (! levelMatch) return { room, 0.0 };
    const double match = 10.0 * std::log10 (without / with); // el que caldria per igualar
    const double out = std::min (match, room);
    return { out, out - match };
}
inline double outputGainDb (const Settings& s, bool levelMatch) { return outputGains (s, levelMatch).processedDb; }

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

// Un joc complet de filtres amb el seu guany. N'hi ha dos per passar d'una corba a l'altra sense clics.
struct Bank
{
    std::array<std::array<Biquad, kNumStages>, 2> f {};
    double gain = 1; bool mono = false; float drive = 0;
    size_t used = 0; // només es processen els filtres que fan alguna cosa
    void set (const Settings& s, double fs, double g)
    {
        const auto st = stagesFor (s);
        used = 0;
        for (const auto& band : st)
        {
            const auto c = makeCoefs (band, fs);
            if (c.b0 == 1.0 && c.b1 == 0.0 && c.b2 == 0.0 && c.a1 == 0.0 && c.a2 == 0.0) continue;
            f[0][used].c = f[1][used].c = c; ++used;
        }
        const auto& as = listenTarget (s);
        mono = as.mono; drive = (float) as.drive; gain = g;
    }
    void reset() { for (auto& ch : f) for (auto& b : ch) b.reset(); }
    inline void process (float& a, float& b)
    {
        if (mono) a = b = 0.5f * (a + b);
        for (size_t i = 0; i < used; ++i) { a = f[0][i].process (a); b = f[1][i].process (b); }
        a *= (float) gain; b *= (float) gain;
        if (drive > 0.f) { a = std::tanh (a * drive) / drive; b = std::tanh (b * drive) / drive; }
    }
};

// Motor estèreo complet
class Engine
{
public:
    void prepare (double fs)
    {
        sampleRate = fs;
        fast = 1.0 - std::exp (-1.0 / (0.010 * fs));
        relCoef = 1.0 - std::exp (-1.0 / (0.150 * fs));
        fadeLen = std::max (1, (int) (0.020 * fs));
        xfeed.prepare (fs);
        ready = false;
    }
    void reset() { ready = false; }

    // Es pot cridar a cada bloc: només calcula si alguna cosa ha canviat i no hi ha cap fosa en marxa.
    void setSettings (const Settings& s, bool levelMatch)
    {
        if (ready && (fade >= 0 || (s == cur && levelMatch == curMatch))) return;
        cur = s; curMatch = levelMatch;
        const auto g = outputGains (s, levelMatch);
        bypassTarget = std::pow (10.0, g.bypassDb / 20.0);
        targetGain = std::pow (10.0, g.processedDb / 20.0);
        if (! ready) // primer cop: directe
        {
            for (auto& b : banks) { b.set (s, sampleRate, targetGain); b.reset(); }
            xfeed.reset(); limGain = 1; bypassGain = bypassTarget; wet = -1; xf = -1; fade = -1; ready = true;
            return;
        }
        auto& next = banks[(size_t) (1 - active)];
        next.set (s, sampleRate, targetGain); next.reset();
        fade = 0; // primer s'escalfa (20 ms) i després es fon (20 ms)
    }
    double getTargetGain() const { return targetGain; }

    // Processa en lloc. Retorna true si ha calgut limitar (pic > 0 dBFS).
    bool process (float* l, float* r, int n, float xfeedAmount, bool mono, bool bypass = false)
    {
        bool clipped = false;
        const double wetTarget = bypass ? 0.0 : 1.0, xfTarget = cur.listenAs > 0 ? 0.0 : (double) xfeedAmount;
        if (wet < 0) wet = wetTarget;
        if (xf < 0) xf = xfTarget;
        for (int i = 0; i < n; ++i)
        {
            const float inL = l[i], inR = r ? r[i] : l[i];
            float a = inL, b = inR;
            if (mono) a = b = 0.5f * (a + b);
            if (fade < 0) banks[(size_t) active].process (a, b);
            else
            {
                float a2 = a, b2 = b;
                banks[(size_t) active].process (a, b);
                banks[(size_t) (1 - active)].process (a2, b2);
                const float t = std::clamp ((float) (fade - fadeLen) / (float) fadeLen, 0.f, 1.f);
                a += (a2 - a) * t; b += (b2 - b) * t;
                if (++fade >= 2 * fadeLen) { active = 1 - active; fade = -1; }
            }
            xf += (xfTarget - xf) * fast;
            if (xf > 0.001) xfeed.process (a, b, (float) xf);
            // Limitador de seguretat (sostre −0,3 dBFS): atac instantani, alliberament ~150 ms.
            const double p = std::max (std::abs (a), std::abs (b)) * limGain;
            if (p > kCeiling) { limGain *= kCeiling / p; clipped = true; }
            else limGain += (1.0 - limGain) * relCoef;
            a *= (float) limGain; b *= (float) limGain;
            // Bypass amb fosa i igualat de volum
            wet += (wetTarget - wet) * fast;
            bypassGain += (bypassTarget - bypassGain) * fast;
            const float w = (float) wet, d = (float) ((1.0 - wet) * bypassGain);
            l[i] = std::clamp (a * w + inL * d, -1.f, 1.f);
            if (r) r[i] = std::clamp (b * w + inR * d, -1.f, 1.f);
        }
        return clipped && ! bypass;
    }
private:
    static constexpr double kCeiling = 0.966; // −0,3 dBFS
    double sampleRate = 48000, targetGain = 1, bypassTarget = 1, bypassGain = 1, limGain = 1, wet = -1, xf = -1;
    double fast = 0.002, relCoef = 0.0001;
    int fade = -1, fadeLen = 960, active = 0;
    Settings cur; bool curMatch = true, ready = false;
    std::array<Bank, 2> banks;
    Crossfeed xfeed;
};
} // namespace orella
