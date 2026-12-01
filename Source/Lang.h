#pragma once
#include <juce_core/juce_core.h>

// Textos de la interfaz en castellano, català e inglés.
namespace toque
{
enum Lang { ES = 0, CA = 1, EN = 2 };

inline juce::String u8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

enum TextId
{
    // módulos
    M_Envelope, M_Nail, M_Comp, M_Sat, M_Exciter, M_Symp, M_Space, M_Duende,
    // controles
    T_Attack, T_Sustain, T_Nail, T_Squeeze, T_Era, T_Heat, T_Shine, T_Toque, T_Amount,
    T_RoomA, T_RoomB, T_Journey, T_Space, T_Breath, T_Output, T_Duende,
    T_Preset, T_Language, T_Tagline, T_GR,
    // ayudas
    H_Envelope, H_Nail, H_Comp, H_Sat, H_Exciter, H_Symp, H_Space, H_Breath, H_Duende,
    T_NumTexts
};

inline juce::String tr (TextId id, int lang)
{
    static const char* t[T_NumTexts][3] = {
        { "Envolvente", "Envolupant", "Envelope" },
        { "Uña", "Ungla", "Nail" },
        { "Compresión", "Compressió", "Compression" },
        { "Saturación", "Saturació", "Saturation" },
        { "Excitador", "Excitador", "Exciter" },
        { "Simpáticas", "Simpàtiques", "Sympathetic" },
        { "Espacio", "Espai", "Space" },
        { "Duende", "Duende", "Duende" },

        { "Ataque", "Atac", "Attack" },
        { "Sostén", "Sosteniment", "Sustain" },
        { "Uña", "Ungla", "Nail" },
        { "Apretar", "Estrènyer", "Squeeze" },
        { "Época", "Època", "Era" },
        { "Calor", "Calor", "Heat" },
        { "Brillo", "Brillantor", "Shine" },
        { "Toque", "Toc", "Key" },
        { "Cantidad", "Quantitat", "Amount" },
        { "Sala A", "Sala A", "Room A" },
        { "Sala B", "Sala B", "Room B" },
        { "Viaje", "Viatge", "Journey" },
        { "Cantidad", "Quantitat", "Amount" },
        { "Respiro", "Respir", "Breath" },
        { "Salida", "Sortida", "Output" },
        { "Duende", "Duende", "Duende" },
        { "Preset", "Preset", "Preset" },
        { "Idioma", "Idioma", "Language" },
        { "canal flamenco para guitarra", "canal flamenc per a guitarra", "flamenco guitar channel" },
        { "reducción", "reducció", "reduction" },

        { "Ataque y sostén de cada nota", "Atac i sosteniment de cada nota", "Attack and sustain of every note" },
        { "Sólo el chasquido agudo del ataque", "Només l'espetec agut de l'atac", "Only the bright click of the attack" },
        { "No bombea con el pulgar ni con el golpe", "No bomba amb el polze ni amb el cop", "Won't pump on thumb or golpe" },
        { "El color de cada época del flamenco grabado", "El color de cada època del flamenc gravat", "The colour of each era of recorded flamenco" },
        { "Armónicos nuevos sólo en el aire", "Harmònics nous només a l'aire", "New harmonics only in the air band" },
        { "Seis cuerdas que vibran por simpatía, afinadas al toque", "Sis cordes que vibren per simpatia, afinades al toc",
          "Six strings ringing in sympathy, tuned to the key" },
        { "Mezcla dos espacios flamencos y viaja entre ellos", "Barreja dos espais flamencs i viatja entre ells",
          "Blend two flamenco spaces and travel between them" },
        { "La sala se aparta mientras tocas y florece en los silencios", "La sala s'aparta mentre toques i floreix als silencis",
          "The room steps aside while you play and blooms in the gaps" },
        { "Un solo mando que lo empuja todo a la vez", "Un sol comandament que ho empeny tot alhora", "One knob that pushes everything at once" } };
    return u8 (t[id][juce::jlimit (0, 2, lang)]);
}

inline juce::String eraName (int e, int lang)
{
    static const char* n[3][3] = {
        { "Pizarra 1930", "Pissarra 1930", "Shellac 1930" },
        { "Cinta 1975", "Cinta 1975", "Tape 1975" },
        { "Válvula", "Vàlvula", "Valve" } };
    return u8 (n[juce::jlimit (0, 2, e)][juce::jlimit (0, 2, lang)]);
}

inline juce::String spaceName (int s, int lang)
{
    static const char* n[6][3] = {
        { "Tablao", "Tablao", "Tablao" },
        { "Patio andaluz", "Pati andalús", "Andalusian patio" },
        { "Cueva del Sacromonte", "Cova del Sacromonte", "Sacromonte cave" },
        { "Placa 70s", "Placa 70s", "70s plate" },
        { "Teatro", "Teatre", "Theatre" },
        { "Mezquita", "Mesquita", "Mosque" } };
    return u8 (n[juce::jlimit (0, 5, s)][juce::jlimit (0, 2, lang)]);
}

inline juce::String toqueName (int k, int lang)
{
    static const char* n[6][3] = {
        { "Por arriba (Mi)", "Per dalt (Mi)", "Por arriba (E)" },
        { "Por medio (La)", "Per mig (La)", "Por medio (A)" },
        { "Taranta (Fa#)", "Taranta (Fa#)", "Taranta (F#)" },
        { "Granaína (Si)", "Granaïna (Si)", "Granaína (B)" },
        { "Minera (Sol#)", "Minera (Sol#)", "Minera (G#)" },
        { "Rondeña (Do#)", "Rondenya (Do#)", "Rondeña (C#)" } };
    return u8 (n[juce::jlimit (0, 5, k)][juce::jlimit (0, 2, lang)]);
}
} // namespace toque
