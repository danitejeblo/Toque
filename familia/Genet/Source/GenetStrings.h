// ChampinAudio Genet — textos en català, castellà i anglès
#pragma once
#include <JuceHeader.h>

namespace genet
{
enum Lang { CA = 0, ES = 1, EN = 2 };
struct Tr { const char* ca; const char* es; const char* en; };

inline juce::String tr (const Tr& t, int lang)
{
    return juce::String::fromUTF8 (lang == ES ? t.es : (lang == EN ? t.en : t.ca));
}

namespace txt
{
    inline const Tr subtitle  { "Rider de veu · aprèn la presa i la porta a lloc", "Rider de voz · aprende la toma y la coloca", "Vocal rider · learns the take and rides it" };

    inline const Tr objectiu  { "Objectiu",    "Objetivo",     "Target" };
    inline const Tr rang      { "Rang",        "Rango",        "Range" };
    inline const Tr suavitat  { "Suavitat",    "Suavidad",     "Smooth" };
    inline const Tr alens     { "Alens",       "Respiración",  "Breaths" };
    inline const Tr porta     { "Porta",       "Puerta",       "Gate" };
    inline const Tr llindar   { "Llindar",     "Umbral",       "Threshold" };
    inline const Tr sib       { "Sibilància",  "Sibilancia",   "Sibilance" };
    inline const Tr sibFreq   { "Freq. «s»",   "Frec. «s»",    "«S» freq" };
    inline const Tr sortida   { "Sortida",     "Salida",       "Output" };
    inline const Tr autoT     { "Auto",        "Auto",         "Auto" };
    inline const Tr oblida    { "Oblida",      "Olvida",       "Forget" };

    inline const Tr mAuto     { "Automàtic",               "Automático",              "Automatic" };
    inline const Tr mFreeze   { "Congelat",                "Congelado",               "Frozen" };
    inline const Tr mWrite    { "Escriu automatització",   "Escribe automatización",  "Write automation" };
    inline const Tr mRead     { "Llegeix automatització",  "Lee automatización",      "Read automation" };

    inline const Tr stEmpty   { "Reprodueix la pista de cap a cap: Genet aprèn la presa mentre sona",
                                "Reproduce la pista de principio a fin: Genet aprende la toma mientras suena",
                                "Play the track through once: Genet learns the take while it plays" };
    inline const Tr stLearning{ "Aprenent… (on encara no sap el futur, rider en temps real)",
                                "Aprendiendo… (donde aún no conoce el futuro, rider en tiempo real)",
                                "Learning… (real-time rider where the future is still unknown)" };
    inline const Tr stApplied { "Corba apresa aplicada · lookahead complet",
                                "Curva aprendida aplicada · lookahead completo",
                                "Learned curve applied · full lookahead" };
    inline const Tr stReady   { "Llest · veu apresa: ", "Listo · voz aprendida: ", "Ready · voice learned: " };
    inline const Tr stFreeze  { "Congelat: no aprèn res nou, només aplica la corba",
                                "Congelado: no aprende nada nuevo, solo aplica la curva",
                                "Frozen: learns nothing new, only applies the curve" };
    inline const Tr stWrite   { "Escrivint «Guany Genet»: posa l'automatització de la pista en Latch o Touch",
                                "Escribiendo «Guany Genet»: pon la automatización de la pista en Latch o Touch",
                                "Writing «Guany Genet»: set the track automation to Latch or Touch" };
    inline const Tr stRead    { "Llegint «Guany Genet» de l'automatització de Logic (pista en Read)",
                                "Leyendo «Guany Genet» de la automatización de Logic (pista en Read)",
                                "Reading «Guany Genet» from Logic's automation (track in Read)" };

    inline const Tr unknownZone { "encara no après", "aún no aprendido", "not learned yet" };
    inline const Tr legVoice  { "veu",     "voz",      "voice" };
    inline const Tr legBreath { "alè",     "respiración", "breath" };
    inline const Tr legSib    { "sibilant","sibilante","sibilant" };
    inline const Tr legSil    { "silenci", "silencio", "silence" };
    inline const Tr legGain   { "guany",   "ganancia", "gain" };
    inline const Tr desfes    { "Desfés",          "Deshacer",        "Undo" };
    inline const Tr esborra   { "Esborra retocs",  "Borra retoques",  "Clear edits" };
    inline const Tr segueix   { "Segueix",         "Seguir",          "Follow" };
    inline const Tr hint      { "Dibuixa a la franja de guany · ⌥ esborra · roda sobre una frase: puja/baixa · arrossega: mou-te · ⌘+roda: zoom · doble clic: reinicia la frase",
                                "Dibuja en la franja de ganancia · ⌥ borra · rueda sobre una frase: sube/baja · arrastra: muévete · ⌘+rueda: zoom · doble clic: reinicia la frase",
                                "Draw in the gain strip · ⌥ erases · wheel over a phrase: up/down · drag: move · ⌘+wheel: zoom · double-click: reset phrase" };
    inline const Tr retocada  { "frase", "frase", "phrase" };
    inline const Tr deEss     { "«s» ",    "«s» ",     "«s» " };
}
} // namespace genet
