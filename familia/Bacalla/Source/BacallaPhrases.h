// ChampinAudio Bacallà — frases pròpies de la Ruta (no són les de Traca)
// Format: un element per semicorxera. Número = semitons sobre la tònica (en menor),
// 'a' = accent, 's' = lligat (slide) des de la nota anterior, '.' = silenci, '-' = mantén.
#pragma once
#include <JuceHeader.h>
#include <vector>

namespace bacalla
{
struct Step { bool on = false, tie = false, accent = false, slide = false; int semi = 0; };

struct Riff
{
    juce::String name;
    std::vector<Step> steps;
    bool dense = true;   // l'Hora hi pot afegir notes fantasma de matinada
};

struct RiffSource { const char* name; const char* pattern; bool dense; };

inline Riff parseRiff (const RiffSource& src)
{
    Riff r; r.name = juce::String::fromUTF8 (src.name); r.dense = src.dense;
    auto tokens = juce::StringArray::fromTokens (src.pattern, " ", "");
    tokens.removeEmptyStrings();
    for (auto& t : tokens)
    {
        Step s;
        if (t == ".") { }
        else if (t == "-") s.tie = true;
        else
        {
            s.on = true;
            s.accent = t.containsChar ('a');
            s.slide = t.containsChar ('s');
            s.semi = t.retainCharacters ("-0123456789").getIntValue();
        }
        r.steps.push_back (s);
    }
    if (r.steps.empty()) r.steps.push_back ({});
    return r;
}

// 24 frases: la primera octava de la mà dreta (a partir de la divisió) i la segona.
inline const std::vector<Riff>& riffs()
{
    static const RiffSource src[] =
    {
        // ---- 1a octava
        { u8"Marxa EBM",           "0a 0 12 0 0 0 12 0 0a 0 12 0 3 3 15 3", true },
        { u8"New beat lent",       "0a - . 0 . . 0 - 7 - . 7 . . 5 -", false },
        { u8"Àcid de sèquia",      "0a 0 12s 0 3 0 15a 12 0 0 10s 12 7 0a 12 0", true },
        { u8"Àcid que puja",       "0 12a 0 0s 3 15 3 0 . 0a 7 10s 12 . 0 12", true },
        { u8"Àcid de 2 compassos", "0a . 0 12s 0 . 3 . 0a 0 15s 12 10 . 7 . 0a . 0 12s 0 . 5 . 7a 7 10s 12 15 12a 10s 7", true },
        { u8"Aspiradora tornada",  "0a - - - - - - . 7 - - . 10 - 12 -", false },
        { u8"Aspiradora que cau",  "12a - - . 12 - . 10 - - . 7 - . 3 - 0a - - - - - - . 5 - - . 7 - - -", false },
        { u8"Estoc a contratemps", ". . 0a . . . 0 . . . 0a . . 0 . 0", true },
        { u8"Estoc 3-3-2",         "0a . . 0 . . 0 . 0a . . 0 . . 0 .", true },
        { u8"Piano de matinada",   "0a . 0 . 7 . 0 10a . 7 . 3 . 0 . 7", true },
        { u8"Tornada de pista",    "7a - . 7 10 - 12 - 10 - 7 - 5 - 3 - 7a - . 7 10 - 12 - 15 - 14 - 12 - 10 -", false },
        { u8"Nota llarga",         "0a - - - - - - - - - - - - - - -", false },
        // ---- 2a octava
        { u8"Màquina que puja",    "0a 3 7 12 0 3 7 12 0a 3 7 12 0 3 7 12", false },
        { u8"Màquina que baixa",   "12a 7 3 0 12 7 3 0 15a 10 7 3 15 10 7 3", false },
        { u8"Tres contra quatre",  "0a . 12 0 . 12 0a . 12 0 . 12 0a . 12 .", true },
        { u8"Baix a contratemps",  ". . 0a . . . 0 . . . 0a . . . 0 12", true },
        { u8"Hey! a l'1 i al 3",   "0a . . . . . . . 0a . . . . . . .", false },
        { u8"Oh-oh de cotxe",      ". . . . 0a - . . . . . . 0 - 0 -", false },
        { u8"Cops d'orquestra",    "0a . . . . . . . . . 0a . . . 0a .", false },
        { u8"Orquestra que avisa", "0a . . 0a . . 0a . . . . . -2a . 0a .", false },
        { u8"Galop",               "0a 0 12 0 0 12 0a 0 12 0 0 12 0 12 0 12", false },
        { u8"Rodolí",              "0a 12 0 12 0 12 0 12 3a 15 3 15 5a 17 5 17", false },
        { u8"Dilluns: persianes",  "0a - - - - - - - - - - - . . . . 7 - - - - - - - 3 - - - - - - .", false },
        { u8"Dilluns: tornant",    "12a - - - - - - - 10 - - - 7 - - - 5 - - - - - - - 3 - - - - - - .", false },
    };
    static const std::vector<Riff> all = []
    {
        std::vector<Riff> v;
        for (auto& s : src) v.push_back (parseRiff (s));
        return v;
    }();
    return all;
}

// En major, la tercera i la sexta pugen
inline int toMajor (int semi)
{
    const int pc = ((semi % 12) + 12) % 12;
    if (pc == 3 || pc == 8) return semi + 1;
    return semi;
}
} // namespace bacalla
