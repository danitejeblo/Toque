// ChampinAudio Pinça — paràmetres i presets
#pragma once
#include <JuceHeader.h>
#include "PincaDsp.h"
#include "../../ChampinShared/ChampinLook.h"

namespace pinca
{
enum class Kind { real, toggle, choice };
struct ParamDef
{
    const char* id; champin::Tr name; Kind kind; float lo, hi, def; const char* unit;
    std::vector<champin::Tr> choices;
    float centre = 0;   // si no és 0, el knob té el centre en aquest valor
};

inline const std::vector<champin::Tr>& handNames()
{
    static const std::vector<champin::Tr> h = { { "Suau", "Suave", "Gentle" }, { "Opto", "Opto", "Opto" }, { "FET", "FET", "FET" }, { "Bus", "Bus", "Bus" } };
    return h;
}

inline const std::vector<ParamDef>& paramDefs()
{
    static const std::vector<ParamDef> d = {
        { "pinca",   { "Pinça", "Pinza", "Squeeze" },        Kind::real,   0, 1, 0.4f, "%", {} },
        { "ma",      { "Mà", "Mano", "Hand" },               Kind::choice, 0, 3, 1, "", handNames() },
        { "color",   { "Color", "Color", "Colour" },         Kind::real,   0, 1, 0.2f, "%", {} },
        { "mescla",  { "Mescla", "Mezcla", "Mix" },          Kind::real,   0, 1, 1.0f, "%", {} },
        { "forca",   { "Força", "Fuerza", "Ratio" },         Kind::real,   0.5f, 2.0f, 1.0f, "x", {}, 1.0f },
        { "atac",    { "Atac", "Ataque", "Attack" },         Kind::real,   0.25f, 4.0f, 1.0f, "x", {}, 1.0f },
        { "allib",   { "Alliberament", "Liberación", "Release" }, Kind::real, 0.25f, 4.0f, 1.0f, "x", {}, 1.0f },
        { "scHz",    { "Filtre lateral", "Filtro lateral", "Sidechain filter" }, Kind::real, 20, 500, 60, "Hz", {}, 100.0f },
        { "link",    { "Enllaç estèreo", "Enlace estéreo", "Stereo link" }, Kind::real, 0, 1, 1.0f, "%", {} },
        { "autoGain",{ "Guany automàtic", "Ganancia automática", "Auto gain" }, Kind::toggle, 0, 1, 1, "", {} },
        { "sortida", { "Sortida", "Salida", "Output" },      Kind::real, -12, 12, 0, "dB", {} },
        { "lateral", { "Side Chain", "Side Chain", "Side Chain" }, Kind::toggle, 0, 1, 0, "", {} },      // 1.1: sempre al final
    };
    return d;
}

struct Preset { champin::Tr name; std::vector<std::pair<const char*, float>> v; };
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p = {
        { { "Inici", "Inicio", "Default" }, {} },
        { { "Veu que no s'escapa", "Voz que no se escapa", "Steady vocal" },
          { { "pinca", 0.5f }, { "ma", 1 }, { "color", 0.15f }, { "scHz", 110 } } },
        { { "Veu de ràdio", "Voz de radio", "Radio voice" },
          { { "pinca", 0.7f }, { "ma", 2 }, { "color", 0.45f }, { "atac", 0.6f }, { "scHz", 150 } } },
        { { "Bateria aixafada", "Batería aplastada", "Smashed drums" },
          { { "pinca", 0.85f }, { "ma", 2 }, { "color", 0.5f }, { "mescla", 0.45f }, { "forca", 1.6f }, { "allib", 0.6f } } },
        { { "Caixa amb cop", "Caja con pegada", "Punchy snare" },
          { { "pinca", 0.6f }, { "ma", 2 }, { "color", 0.3f }, { "atac", 3.0f }, { "allib", 0.7f } } },
        { { "Baix ferm", "Bajo firme", "Solid bass" },
          { { "pinca", 0.55f }, { "ma", 1 }, { "color", 0.3f }, { "atac", 1.5f }, { "scHz", 20 } } },
        { { "Guitarra acústica", "Guitarra acústica", "Acoustic guitar" },
          { { "pinca", 0.35f }, { "ma", 0 }, { "color", 0.1f }, { "scHz", 90 } } },
        { { "Piano de cua", "Piano de cola", "Grand piano" },
          { { "pinca", 0.25f }, { "ma", 0 }, { "color", 0.05f }, { "allib", 1.6f }, { "link", 1.0f } } },
        { { "Cola de bus", "Pegamento de bus", "Bus glue" },
          { { "pinca", 0.35f }, { "ma", 3 }, { "color", 0.15f }, { "atac", 2.0f }, { "scHz", 120 } } },
        { { "Màster amable", "Máster amable", "Gentle master" },
          { { "pinca", 0.2f }, { "ma", 3 }, { "forca", 0.6f }, { "atac", 3.0f }, { "color", 0.05f }, { "scHz", 140 } } },
        { { "Pinça d'estendre", "Pinza de tender", "Clothes peg" },
          { { "pinca", 0.6f }, { "ma", 1 }, { "color", 0.35f }, { "allib", 1.4f } } },
        { { "Bombeig de festa", "Bombeo de fiesta", "Party pump" },
          { { "pinca", 0.9f }, { "ma", 2 }, { "color", 0.35f }, { "atac", 2.5f }, { "allib", 0.5f }, { "scHz", 20 }, { "forca", 2.0f } } },
        { { "Ràdio de la iaia", "Radio de la abuela", "Grandma's radio" },
          { { "pinca", 0.8f }, { "ma", 2 }, { "color", 0.9f }, { "sortida", -3 } } },
        { { "Només color", "Solo color", "Colour only" },
          { { "pinca", 0.0f }, { "color", 0.6f } } },
        // 1.1 (al final, perquè els projectes antics conservin els números)
        { { "Bombeig amb el bombo (Side Chain)", "Bombeo con el bombo (Side Chain)", "Pump to the kick (Side Chain)" },
          { { "lateral", 1 }, { "pinca", 0.6f }, { "ma", 2 }, { "color", 0.0f }, { "allib", 0.5f }, { "scHz", 20 } } },
        { { "Fes lloc al bombo (Side Chain)", "Deja sitio al bombo (Side Chain)", "Make room for the kick (Side Chain)" },
          { { "lateral", 1 }, { "pinca", 0.25f }, { "ma", 2 }, { "color", 0.0f }, { "forca", 0.5f }, { "allib", 0.25f }, { "scHz", 20 } } },
        { { "Fes lloc a la veu (Side Chain)", "Deja sitio a la voz (Side Chain)", "Make room for the vocal (Side Chain)" },
          { { "lateral", 1 }, { "pinca", 0.5f }, { "ma", 0 }, { "color", 0.0f }, { "forca", 0.7f }, { "scHz", 120 } } },
    };
    return p;
}

inline Params readParams (const std::vector<std::atomic<float>*>& raw)
{
    auto g = [&raw] (int i) { return raw[(size_t) i]->load(); };
    Params p;
    p.pinca = g (0); p.hand = juce::roundToInt (g (1)); p.color = g (2); p.mescla = g (3);
    p.forca = g (4); p.atac = g (5); p.allib = g (6); p.scHz = g (7); p.link = g (8);
    p.autoGain = g (9) > 0.5f; p.sortidaDb = g (10); p.lateral = g (11) > 0.5f;
    return p;
}
} // namespace pinca
