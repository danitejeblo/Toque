// ChampinAudio Bacallà — presets de fàbrica
// Cada preset parteix de "Inici" (els valors per defecte) i en canvia uns quants.
// Valors en unitats reals: Hz, ms, 0–1, i índexs per a les llistes.
#pragma once
#include <JuceHeader.h>
#include <vector>
#include <utility>

namespace bacalla
{
struct Preset
{
    const char* name;
    int category;
    std::vector<std::pair<const char*, float>> values;
};

inline juce::StringArray presetCategories (int lang)
{
    static const char* t[3][8] = {
        { u8"Inici", u8"Aspiradores", u8"Àcids", u8"Estocs i pianos", u8"Orquestra i crits", u8"Sirenes i efectes", u8"Baixos", u8"Ruta (frases i ritme)" },
        { u8"Inicio", u8"Aspiradoras", u8"Ácidos", u8"Stabs y pianos", u8"Orquesta y gritos", u8"Sirenas y efectos", u8"Bajos", u8"Ruta (frases y ritmo)" },
        { u8"Init", u8"Hoovers", u8"Acid", u8"Stabs & pianos", u8"Orchestra & shouts", u8"Sirens & FX", u8"Basses", u8"Route (phrases & drums)" } };
    juce::StringArray a;
    for (auto* s : t[juce::jlimit (0, 2, lang)]) a.add (juce::String::fromUTF8 (s));
    static const char* mon[3] = { u8"Dilluns al matí", u8"Lunes por la mañana", u8"Monday morning" };
    a.add (juce::String::fromUTF8 (mon[juce::jlimit (0, 2, lang)]));
    static const char* rap[3] = { u8"Ràpid", u8"Rápido", u8"Quick" };
    a.add (juce::String::fromUTF8 (rap[juce::jlimit (0, 2, lang)]));
    return a;
}

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p =
    {
        { u8"Inici", 0, {} },

        // ---- Aspiradores
        { u8"Aspiradora de matinada", 1, { { "lvAsp", 1.f }, { "chAsp", 0.6f }, { "cutoff", 3500 }, { "reso", 0.2f }, { "envAmt", 0.25f }, { "chorus", 0.6f }, { "salaMix", 0.22f }, { "release", 400 } } },
        { u8"Pujada a la CV-500", 1, { { "lvAsp", 0.9f }, { "chAsp", 0.9f }, { "cutoff", 5000 }, { "reso", 0.3f }, { "glide", 80 }, { "mono", 1 }, { "chorus", 0.5f }, { "pa", 0.35f }, { "hora", 0.6f } } },
        { u8"Aspiradora amb orquestra", 1, { { "lvAsp", 0.8f }, { "lvOrq", 0.45f }, { "chOrq", 0.4f }, { "chAsp", 0.55f }, { "cutoff", 4500 }, { "chorus", 0.55f } } },
        { u8"Aspiradora fosca", 1, { { "lvAsp", 1.f }, { "chAsp", 0.4f }, { "cutoff", 900 }, { "reso", 0.35f }, { "envAmt", 0.5f }, { "fDecay", 500 }, { "hora", 0.2f }, { "octava", 1 }, { "salaMix", 0.25f } } },
        { u8"Autobús del divendres", 1, { { "lvAsp", 0.9f }, { "lvEstoc", 0.3f }, { "estocTipus", 2 }, { "acord", 5 }, { "chAsp", 0.5f }, { "cutoff", 3000 }, { "bits", 0.3f }, { "chorus", 0.5f } } },

        // ---- Àcids
        { u8"Àcid de sèquia", 2, { { "lvAsp", 0 }, { "lvAcid", 1.f }, { "chAcid", 0.f }, { "mono", 1 }, { "cutoff", 380 }, { "reso", 0.78f }, { "envAmt", 0.6f }, { "fDecay", 220 }, { "accent", 0.8f }, { "decay", 250 }, { "sustain", 0.2f }, { "release", 60 }, { "chorus", 0 }, { "delay", 0.2f }, { "salaMix", 0.1f }, { "pa", 0.35f } } },
        { u8"Àcid de taronger", 2, { { "lvAsp", 0 }, { "lvAcid", 1.f }, { "chAcid", 0.8f }, { "mono", 1 }, { "cutoff", 500 }, { "reso", 0.7f }, { "envAmt", 0.55f }, { "fDecay", 300 }, { "accent", 0.7f }, { "sustain", 0.3f }, { "release", 80 }, { "pa", 0.5f }, { "bits", 0.2f }, { "delay", 0.25f }, { "chorus", 0 } } },
        { u8"Àcid de l'horta", 2, { { "lvAsp", 0 }, { "lvAcid", 1.f }, { "chAcid", 0.3f }, { "mono", 1 }, { "cutoff", 300 }, { "reso", 0.85f }, { "envAmt", 0.7f }, { "fDecay", 180 }, { "accent", 1.f }, { "sustain", 0.1f }, { "release", 50 }, { "pa", 0.85f }, { "hora", 0.7f }, { "chorus", 0 } } },
        { u8"303 de poble", 2, { { "lvAsp", 0 }, { "lvAcid", 1.f }, { "chAcid", 0.f }, { "mono", 1 }, { "cutoff", 650 }, { "reso", 0.6f }, { "envAmt", 0.45f }, { "fDecay", 350 }, { "accent", 0.6f }, { "sustain", 0.4f }, { "release", 90 }, { "glide", 40 }, { "chorus", 0.15f } } },

        // ---- Estocs i pianos
        { u8"Orgue de les 4", 3, { { "lvAsp", 0 }, { "lvEstoc", 1.f }, { "estocTipus", 0 }, { "acord", 2 }, { "chEstoc", 0.3f }, { "cutoff", 6000 }, { "reso", 0.1f }, { "envAmt", 0.1f }, { "attack", 1 }, { "decay", 400 }, { "sustain", 0.6f }, { "release", 180 }, { "chorus", 0.3f }, { "salaMix", 0.25f }, { "delay", 0.2f } } },
        { u8"Piano de matinada", 3, { { "lvAsp", 0 }, { "lvEstoc", 1.f }, { "estocTipus", 1 }, { "acord", 2 }, { "chEstoc", 0.5f }, { "cutoff", 9000 }, { "reso", 0.05f }, { "envAmt", 0 }, { "sustain", 1 }, { "release", 400 }, { "chorus", 0.25f }, { "salaMix", 0.3f }, { "bits", 0.3f } } },
        { u8"Piano rave de la pineda", 3, { { "lvAsp", 0 }, { "lvEstoc", 1.f }, { "estocTipus", 1 }, { "acord", 4 }, { "chEstoc", 0.35f }, { "cutoff", 7000 }, { "reso", 0.1f }, { "envAmt", 0 }, { "sustain", 1 }, { "release", 300 }, { "bits", 0.45f }, { "salaMix", 0.35f }, { "sala", 1 }, { "delay", 0.25f } } },
        { u8"Estoc de nau", 3, { { "lvAsp", 0 }, { "lvEstoc", 1.f }, { "estocTipus", 2 }, { "acord", 7 }, { "chEstoc", 0.2f }, { "cutoff", 3200 }, { "reso", 0.3f }, { "envAmt", 0.4f }, { "fDecay", 180 }, { "attack", 1 }, { "decay", 300 }, { "sustain", 0.2f }, { "release", 200 }, { "chorus", 0.4f }, { "salaMix", 0.3f }, { "pa", 0.3f } } },
        { u8"Serres a l'alba", 3, { { "lvAsp", 0 }, { "lvEstoc", 0.9f }, { "estocTipus", 2 }, { "acord", 6 }, { "chEstoc", 0.9f }, { "cutoff", 2500 }, { "reso", 0.2f }, { "envAmt", 0.3f }, { "fDecay", 900 }, { "attack", 40 }, { "sustain", 0.7f }, { "release", 900 }, { "chorus", 0.7f }, { "salaMix", 0.4f }, { "sala", 2 } } },

        // ---- Orquestra i crits
        { u8"Cop d'orquestra", 4, { { "lvAsp", 0 }, { "lvOrq", 1.f }, { "chOrq", 0.35f }, { "cutoff", 9000 }, { "reso", 0 }, { "envAmt", 0.1f }, { "attack", 1 }, { "sustain", 1 }, { "release", 300 }, { "bits", 0.5f }, { "salaMix", 0.3f }, { "chorus", 0.1f } } },
        { u8"Fanfàrria fosca", 4, { { "lvAsp", 0.3f }, { "lvOrq", 0.9f }, { "chOrq", 0.6f }, { "cutoff", 2500 }, { "reso", 0.15f }, { "envAmt", 0.3f }, { "bits", 0.4f }, { "salaMix", 0.35f }, { "hora", 0.25f } } },
        { u8"Hey! de la pista", 4, { { "lvAsp", 0 }, { "lvCrit", 1.f }, { "chCrit", 0.25f }, { "cutoff", 8000 }, { "envAmt", 0 }, { "attack", 5 }, { "release", 200 }, { "bits", 0.35f }, { "delay", 0.25f }, { "salaMix", 0.3f }, { "chorus", 0.1f } } },
        { u8"Oh-oh de cotxe", 4, { { "lvAsp", 0 }, { "lvCrit", 1.f }, { "chCrit", 0.75f }, { "cutoff", 7000 }, { "envAmt", 0 }, { "glide", 60 }, { "mono", 1 }, { "release", 250 }, { "chorus", 0.3f }, { "delay", 0.3f }, { "salaMix", 0.3f } } },
        { u8"Cor de pàrquing", 4, { { "lvAsp", 0 }, { "lvCrit", 0.8f }, { "lvEstoc", 0.4f }, { "estocTipus", 2 }, { "acord", 2 }, { "chCrit", 0.6f }, { "chEstoc", 0.9f }, { "attack", 60 }, { "release", 900 }, { "chorus", 0.6f }, { "sala", 2 }, { "salaMix", 0.45f } } },

        // ---- Sirenes i efectes
        { u8"Sirena de la nau", 5, { { "lvAsp", 0 }, { "lvSir", 1.f }, { "chSir", 0.3f }, { "cutoff", 9000 }, { "envAmt", 0 }, { "attack", 20 }, { "sustain", 1 }, { "release", 600 }, { "delay", 0.35f }, { "salaMix", 0.35f } } },
        { u8"Alarma de les 6", 5, { { "lvAsp", 0 }, { "lvSir", 1.f }, { "chSir", 0.85f }, { "cutoff", 6000 }, { "reso", 0.3f }, { "envAmt", 0 }, { "pa", 0.4f }, { "delay", 0.2f } } },
        { u8"Pujada de soroll", 5, { { "lvAsp", 0.3f }, { "lvSir", 0.8f }, { "chSir", 0.1f }, { "attack", 1500 }, { "sustain", 1 }, { "release", 1500 }, { "cutoff", 4000 }, { "salaMix", 0.4f } } },

        // ---- Baixos
        { u8"Baix new beat", 6, { { "lvAsp", 0.3f }, { "lvAcid", 0.8f }, { "chAsp", 0.1f }, { "chAcid", 0.3f }, { "mono", 1 }, { "cutoff", 500 }, { "reso", 0.3f }, { "envAmt", 0.45f }, { "fDecay", 200 }, { "sustain", 0.5f }, { "release", 80 }, { "octava", 1 }, { "chorus", 0 }, { "salaMix", 0.05f }, { "hora", 0.15f } } },
        { u8"Baix EBM de cuir", 6, { { "lvAsp", 0 }, { "lvAcid", 1.f }, { "chAcid", 0.5f }, { "mono", 1 }, { "cutoff", 700 }, { "reso", 0.4f }, { "envAmt", 0.5f }, { "fDecay", 120 }, { "decay", 180 }, { "sustain", 0.2f }, { "release", 50 }, { "octava", 1 }, { "pa", 0.5f }, { "hora", 0.2f }, { "chorus", 0 }, { "salaMix", 0.05f } } },
        { u8"Baix de màquina", 6, { { "lvAsp", 0.6f }, { "lvAcid", 0.6f }, { "chAsp", 0.2f }, { "mono", 1 }, { "cutoff", 900 }, { "reso", 0.3f }, { "envAmt", 0.4f }, { "fDecay", 150 }, { "sustain", 0.4f }, { "release", 60 }, { "octava", 1 }, { "pa", 0.4f }, { "hora", 0.8f }, { "chorus", 0.1f } } },
        { u8"Sub de maleter", 6, { { "lvAsp", 0 }, { "lvAcid", 0.6f }, { "chAcid", 1.f }, { "mono", 1 }, { "cutoff", 220 }, { "reso", 0.1f }, { "envAmt", 0.15f }, { "sustain", 1 }, { "release", 120 }, { "octava", 0 }, { "pa", 0.3f }, { "chorus", 0 }, { "salaMix", 0 }, { "glide", 30 } } },

        // ---- Ruta (frases i ritme)
        { u8"La Ruta sencera", 7, { { "lvAsp", 0.8f }, { "chAsp", 0.5f }, { "ruta", 1 }, { "hora", 0.45f }, { "chorus", 0.5f }, { "bombeig", 0.4f }, { "delay", 0.15f } } },
        { u8"New beat a les 23 h", 7, { { "lvAsp", 0.35f }, { "lvAcid", 0.7f }, { "mono", 1 }, { "cutoff", 600 }, { "reso", 0.4f }, { "envAmt", 0.45f }, { "fDecay", 220 }, { "sustain", 0.4f }, { "release", 80 }, { "ruta", 1 }, { "rutaOct", 0 }, { "hora", 0.1f }, { "salaMix", 0.2f }, { "chorus", 0.1f } } },
        { u8"Bacalao clàssic", 7, { { "lvAsp", 0 }, { "lvEstoc", 0.9f }, { "estocTipus", 0 }, { "acord", 1 }, { "chEstoc", 0.3f }, { "cutoff", 6000 }, { "envAmt", 0.1f }, { "sustain", 0.6f }, { "release", 160 }, { "ruta", 1 }, { "hora", 0.5f }, { "bombeig", 0.45f }, { "chorus", 0.3f }, { "delay", 0.2f } } },
        { u8"Màquina a les 7", 7, { { "lvAsp", 0.7f }, { "lvAcid", 0.4f }, { "chAsp", 0.4f }, { "cutoff", 3800 }, { "reso", 0.3f }, { "envAmt", 0.3f }, { "ruta", 1 }, { "hora", 0.85f }, { "pa", 0.45f }, { "bombeig", 0.55f }, { "bits", 0.2f } } },
        { u8"Trencat de pàrquing", 7, { { "lvAsp", 0 }, { "lvEstoc", 0.8f }, { "estocTipus", 1 }, { "acord", 4 }, { "envAmt", 0 }, { "cutoff", 8000 }, { "sustain", 1 }, { "release", 300 }, { "ruta", 1 }, { "hora", 0.4f }, { "sala", 2 }, { "salaMix", 0.3f }, { "bits", 0.35f } } },
        { u8"Tornada amb crits", 7, { { "lvAsp", 0.5f }, { "lvCrit", 0.7f }, { "chCrit", 0.3f }, { "ruta", 1 }, { "hora", 0.55f }, { "delay", 0.25f }, { "bombeig", 0.3f } } },
        { u8"Àcid de ruta", 7, { { "lvAsp", 0 }, { "lvAcid", 1.f }, { "chAcid", 0.1f }, { "mono", 1 }, { "cutoff", 420 }, { "reso", 0.8f }, { "envAmt", 0.62f }, { "fDecay", 200 }, { "accent", 0.85f }, { "sustain", 0.2f }, { "release", 60 }, { "ruta", 1 }, { "rutaOct", 0 }, { "hora", 0.65f }, { "pa", 0.45f }, { "delay", 0.2f }, { "chorus", 0 } } },
        { u8"Orquestra de tornada", 7, { { "lvAsp", 0 }, { "lvOrq", 0.9f }, { "chOrq", 0.3f }, { "cutoff", 9000 }, { "envAmt", 0.1f }, { "sustain", 1 }, { "release", 300 }, { "ruta", 1 }, { "hora", 0.5f }, { "bits", 0.45f }, { "salaMix", 0.3f } } },

        // ---- Dilluns al matí
        { u8"Dilluns sense dormir", 8, { { "lvAsp", 0.6f }, { "lvEstoc", 0.5f }, { "estocTipus", 2 }, { "acord", 7 }, { "chEstoc", 0.9f }, { "attack", 120 }, { "release", 1500 }, { "cutoff", 1800 }, { "dilluns", 1 }, { "ressaca", 0.6f }, { "boira", 0.5f }, { "lentitud", 2 }, { "ruta", 1 }, { "hora", 0.9f }, { "salaMix", 0.35f }, { "chorus", 0.6f }, { "delay", 0.3f } } },
        { u8"Ulleres de sol", 8, { { "lvAsp", 0 }, { "lvEstoc", 0.9f }, { "estocTipus", 1 }, { "acord", 4 }, { "chEstoc", 0.8f }, { "envAmt", 0 }, { "cutoff", 6000 }, { "sustain", 1 }, { "dilluns", 1 }, { "ressaca", 0.45f }, { "boira", 0.35f }, { "lentitud", 2 }, { "bits", 0.4f }, { "sala", 1 }, { "salaMix", 0.4f }, { "release", 800 } } },
        { u8"Cafè amb llet a la gasolinera", 8, { { "lvAsp", 0 }, { "lvEstoc", 0.8f }, { "estocTipus", 0 }, { "acord", 7 }, { "chEstoc", 0.7f }, { "cutoff", 5000 }, { "envAmt", 0.05f }, { "dilluns", 1 }, { "ressaca", 0.3f }, { "boira", 0.6f }, { "lentitud", 1 }, { "ruta", 1 }, { "salaMix", 0.3f }, { "chorus", 0.4f } } },
        { u8"Persianes abaixades", 8, { { "lvAsp", 0.5f }, { "chAsp", 0.2f }, { "lvSir", 0.15f }, { "chSir", 0.05f }, { "attack", 400 }, { "sustain", 0.9f }, { "release", 2500 }, { "cutoff", 1200 }, { "reso", 0.2f }, { "dilluns", 1 }, { "ressaca", 0.7f }, { "boira", 0.75f }, { "lentitud", 2 }, { "sala", 0 }, { "salaMix", 0.5f }, { "chorus", 0.7f } } },
        { u8"Ressaca de diumenge", 8, { { "lvAsp", 0 }, { "lvCrit", 0.5f }, { "chCrit", 0.9f }, { "lvEstoc", 0.5f }, { "estocTipus", 2 }, { "acord", 2 }, { "chEstoc", 1.f }, { "attack", 200 }, { "release", 2000 }, { "dilluns", 1 }, { "ressaca", 0.8f }, { "boira", 0.55f }, { "lentitud", 2 }, { "sala", 2 }, { "salaMix", 0.5f } } },
        { u8"Tornant a casa per la nacional", 8, { { "lvAsp", 0 }, { "lvAcid", 0.6f }, { "chAcid", 0.5f }, { "mono", 1 }, { "glide", 120 }, { "cutoff", 700 }, { "reso", 0.5f }, { "envAmt", 0.3f }, { "dilluns", 1 }, { "ressaca", 0.5f }, { "boira", 0.45f }, { "lentitud", 2 }, { "ruta", 1 }, { "rutaOct", 0 }, { "delay", 0.35f }, { "salaMix", 0.3f } } },

        // ---- Ràpid: pocs controls, pensats per tocar a l'instant
        { u8"Ruta ràpida", 9, { { "lvAsp", 0.8f }, { "ruta", 1 }, { "hora", 0.5f }, { "bombeig", 0.4f }, { "delay", 0.15f } } },
        { u8"Spook", 9, { { "lvAcid", 0.8f }, { "ruta", 1 }, { "hora", 0.3f }, { "cutoff", 600 }, { "reso", 0.4f }, { "bombeig", 0.5f } } },
        { u8"Actv", 9, { { "lvEstoc", 0.9f }, { "ruta", 1 }, { "hora", 0.6f }, { "bombeig", 0.45f }, { "chorus", 0.3f } } },
        { u8"Chimo Bayo", 9, { { "lvAsp", 0.6f }, { "lvCrit", 0.4f }, { "ruta", 1 }, { "hora", 0.7f }, { "bits", 0.3f }, { "bombeig", 0.5f } } },
        { u8"Punch d'exta", 9, { { "lvAsp", 0.8f }, { "ruta", 1 }, { "hora", 0.5f }, { "exta", 1 }, { "bombeig", 0.3f } } },
        { u8"Màquina neta", 9, { { "lvAcid", 0.5f }, { "ruta", 1 }, { "hora", 0.8f }, { "cutoff", 3800 }, { "bombeig", 0.55f } } },
        { u8"Tornada amb orquestra", 9, { { "lvOrq", 0.8f }, { "ruta", 1 }, { "hora", 0.55f }, { "sala", 2 }, { "salaMix", 0.3f } } },
        { u8"Dilluns fàcil", 9, { { "lvEstoc", 0.6f }, { "dilluns", 1 }, { "lentitud", 2 }, { "ressaca", 0.5f }, { "boira", 0.4f } } },
    };
    return p;
}
} // namespace bacalla
