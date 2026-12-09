// ChampinAudio Traca - textos de la interfaz (català / castellano / English)
#pragma once
#include <juce_core/juce_core.h>

namespace traca
{
enum class T { Preset, Style, Chord, Character, Soft, Base, Full, Climax, Latch, Swing, Volume,
               Body, Bright, Motion, Space, Pads, Fills, Break, Stop, CharUp, Language, Hint, PhraseKeys,
               ZoneChar, ZoneChords, ZoneDirect, ZonePhrases, Waiting };

inline juce::String tr (T key, int lang)
{
    struct Row { const char* ca; const char* es; const char* en; };
    static const Row rows[] = {
        { "Preset", "Preset", "Preset" },
        { "Estil", "Estilo", "Style" },
        { "Acord", "Acorde", "Chord" },
        { "Car\xc3\xa0" "cter", "Car\xc3\xa1" "cter", "Character" },
        { "Suau", "Suave", "Soft" },
        { "Base", "Base", "Base" },
        { "Plena", "Plena", "Full" },
        { "Cl\xc3\xadmax", "Cl\xc3\xadmax", "Climax" },
        { "Latch", "Latch", "Latch" },
        { "Swing", "Swing", "Swing" },
        { "Volum", "Volumen", "Volume" },
        { "COS", "CUERPO", "BODY" },
        { "BRILLO", "BRILLO", "BRIGHT" },
        { "MOVIMENT", "MOVIMIENTO", "MOTION" },
        { "ESPAI", "ESPACIO", "SPACE" },
        { "Frases", "Frases", "Phrases" },
        { "Fills", "Fills", "Fills" },
        { "Break", "Break", "Break" },
        { "Stop", "Stop", "Stop" },
        { "Car\xc3\xa0" "cter +", "Car\xc3\xa1" "cter +", "Character +" },
        { "Idioma", "Idioma", "Language" },
        { "M\xc3\xa0 esquerra: acords (C2-B3) i car\xc3\xa0" "cter (C1-B1). Pads del Launchkey en mode Drum: frases.",
          "Mano izquierda: acordes (C2-B3) y car\xc3\xa1" "cter (C1-B1). Pads del Launchkey en modo Drum: frases.",
          "Left hand: chords (C2-B3) and character (C1-B1). Launchkey pads in Drum mode: phrases." },
        { "Frases a les tecles", "Frases en las teclas", "Phrases on keys" },
        { "Car\xc3\xa0" "cter", "Car\xc3\xa1" "cter", "Character" },
        { "Acords", "Acordes", "Chords" },
        { "Directe", "Directo", "Direct" },
        { "Frases", "Frases", "Phrases" },
        { "Toca un acord...", "Toca un acorde...", "Play a chord..." },
    };
    const auto& r = rows[(int) key];
    return juce::String::fromUTF8 (lang == 0 ? r.ca : lang == 1 ? r.es : r.en);
}
} // namespace traca
