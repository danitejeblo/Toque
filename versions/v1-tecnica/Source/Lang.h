#pragma once
#include <juce_core/juce_core.h>

// Textos de la interfaz en castellano, català e inglés.
namespace toque
{
enum Lang { ES = 0, CA = 1, EN = 2 };

inline juce::String u8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

inline juce::String techName (int t, int lang)
{
    static const char* names[3][6] = {
        { "Golpe", "Rasgueo", "Picado", "Alzapúa", "Trémolo", "Arpegio" },
        { "Cop",   "Rasgueig", "Picat", "Alzapúa", "Trèmolo", "Arpegi" },
        { "Golpe", "Rasgueo", "Picado", "Alzapúa", "Tremolo", "Arpeggio" } };
    return u8 (names[juce::jlimit (0, 2, lang)][juce::jlimit (0, 5, t)]);
}

inline juce::String techHint (int t, int lang)
{
    static const char* hints[3][6] = {
        { "Toque en la tapa: seco, sin altura", "Varias cuerdas entrando en cascada", "Notas rápidas y punteadas (i-m)",
          "Pulgar con fuerza en graves", "Repetición regular p-a-m-i", "Todo lo demás: arpegios, acordes, notas largas" },
        { "Cop a la tapa: sec, sense altura", "Diverses cordes entrant en cascada", "Notes ràpides i puntejades (i-m)",
          "Polze amb força als greus", "Repetició regular p-a-m-i", "Tota la resta: arpegis, acords, notes llargues" },
        { "Tap on the top: dry, unpitched", "Several strings cascading in", "Fast rest-stroke runs (i-m)",
          "Strong thumb on the bass strings", "Regular p-a-m-i repetition", "Everything else: arpeggios, chords, long notes" } };
    return u8 (hints[juce::jlimit (0, 2, lang)][juce::jlimit (0, 5, t)]);
}

enum TextId
{
    T_Level, T_Attack, T_Body, T_Bright, T_Warm, T_Space,
    T_Sens, T_Room, T_Mix, T_Output, T_Listen, T_All, T_Preset, T_Language, T_Tagline, T_Detected, T_Hint,
    T_NumTexts
};

inline juce::String tr (TextId id, int lang)
{
    static const char* t[T_NumTexts][3] = {
        { "Nivel", "Nivell", "Level" },
        { "Ataque", "Atac", "Attack" },
        { "Cuerpo", "Cos", "Body" },
        { "Brillo", "Brillantor", "Bright" },
        { "Calor", "Calidesa", "Warmth" },
        { "Espacio", "Espai", "Space" },
        { "Sensibilidad", "Sensibilitat", "Sensitivity" },
        { "Sala", "Sala", "Room" },
        { "Mezcla", "Mescla", "Mix" },
        { "Salida", "Sortida", "Output" },
        { "Escuchar", "Escoltar", "Listen" },
        { "Todo", "Tot", "All" },
        { "Preset", "Preset", "Preset" },
        { "Idioma", "Idioma", "Language" },
        { "procesador por técnica para guitarra flamenca",
          "processador per tècnica per a guitarra flamenca",
          "technique-aware flamenco guitar processor" },
        { "técnica detectada", "tècnica detectada", "detected technique" },
        { "Derecha: más delante y con más pegada  ·  Izquierda: más atrás y más redondo  ·  Doble clic: a cero",
          "Dreta: més davant i amb més empenta  ·  Esquerra: més enrere i més rodó  ·  Doble clic: a zero",
          "Right: more upfront and punchy  ·  Left: further back and rounder  ·  Double-click: reset" } };
    return u8 (t[id][juce::jlimit (0, 2, lang)]);
}
} // namespace toque
