// ChampinAudio Mocadors — paràmetres i presets
#pragma once
#include <JuceHeader.h>
#include "MocadorsDsp.h"
#include "../../ChampinShared/ChampinLook.h"

namespace mocadors
{
enum class Kind { real, toggle };
struct ParamDef { std::string id; champin::Tr name; Kind kind; float lo, hi, def; const char* unit; float centre = 0; };

inline const std::vector<champin::Tr>& bandNames()
{
    static const std::vector<champin::Tr> b = { { "Greus", "Graves", "Lows" }, { "Mitjos", "Medios", "Mids" },
                                                { "Presència", "Presencia", "Presence" }, { "Aire", "Aire", "Air" } };
    return b;
}

inline const std::vector<ParamDef>& paramDefs()
{
    static const std::vector<ParamDef> d = []
    {
        std::vector<ParamDef> v = {
            { "forca",  { "Força", "Fuerza", "Amount" },        Kind::real, 0, 1, 0.35f, "%" },
            { "greus",  { "Domar greus", "Domar graves", "Bass tamer" }, Kind::real, 0, 1, 0.3f, "%" },
            { "sibil",  { "Sibilants", "Sibilantes", "De-ess" }, Kind::real, 0, 1, 0.3f, "%" },
            { "mescla", { "Mescla", "Mezcla", "Mix" },          Kind::real, 0, 1, 1.0f, "%" },
            { "x1", { "Creuament 1", "Cruce 1", "Crossover 1" }, Kind::real, 40, 400, 150, "Hz", 120 },
            { "x2", { "Creuament 2", "Cruce 2", "Crossover 2" }, Kind::real, 300, 3000, 1000, "Hz", 1000 },
            { "x3", { "Creuament 3", "Cruce 3", "Crossover 3" }, Kind::real, 2000, 12000, 5500, "Hz", 5000 },
        };
        for (int b = 0; b < kBands; ++b)
        {
            const auto n = juce::String (b + 1).toStdString();
            v.push_back ({ "b" + n + "Amt",  { "Estreny", "Aprieta", "Squeeze" }, Kind::real, 0, 2, 1, "x", 1.0f });
            v.push_back ({ "b" + n + "Gain", { "Pes", "Peso", "Weight" },         Kind::real, -12, 12, 0, "dB" });
            v.push_back ({ "b" + n + "Solo", { "Solo", "Solo", "Solo" },          Kind::toggle, 0, 1, 0, "" });
        }
        v.push_back ({ "autoGain", { "Guany automàtic", "Ganancia automática", "Auto gain" }, Kind::toggle, 0, 1, 1, "" });
        v.push_back ({ "sortida",  { "Sortida", "Salida", "Output" }, Kind::real, -12, 12, 0, "dB" });
        return v;
    }();
    return d;
}

struct Preset { champin::Tr name; std::vector<std::pair<const char*, float>> v; };
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p = {
        { { "Inici", "Inicio", "Default" }, {} },
        { { "Mescla que respira", "Mezcla que respira", "Breathing mix" },
          { { "forca", 0.3f }, { "greus", 0.2f }, { "sibil", 0.1f } } },
        { { "Veu sense essa", "Voz sin eses", "Vocal de-ess" },
          { { "forca", 0.25f }, { "greus", 0.25f }, { "sibil", 0.75f }, { "x3", 6500 } } },
        { { "Veu de locutor", "Voz de locutor", "Broadcast voice" },
          { { "forca", 0.55f }, { "greus", 0.45f }, { "sibil", 0.5f }, { "b3Gain", 1.5f }, { "x1", 180 } } },
        { { "Baix que no balla", "Bajo que no baila", "Steady bass" },
          { { "forca", 0.45f }, { "greus", 0.6f }, { "sibil", 0.0f }, { "x1", 90 }, { "x2", 700 }, { "b2Amt", 1.3f } } },
        { { "Guitarra que no punxa", "Guitarra que no pincha", "Smooth guitar" },
          { { "forca", 0.4f }, { "greus", 0.3f }, { "sibil", 0.3f }, { "b3Amt", 1.6f }, { "x2", 1500 }, { "x3", 4000 } } },
        { { "Bateria compacta", "Batería compacta", "Tight drums" },
          { { "forca", 0.6f }, { "greus", 0.3f }, { "sibil", 0.2f }, { "b1Amt", 1.3f }, { "b3Amt", 1.2f }, { "mescla", 0.7f } } },
        { { "Màster de festa", "Máster de fiesta", "Party master" },
          { { "forca", 0.3f }, { "greus", 0.35f }, { "sibil", 0.2f }, { "x1", 120 }, { "x3", 7000 }, { "b4Gain", 1.0f } } },
        { { "Màster de cantautor", "Máster de cantautor", "Songwriter master" },
          { { "forca", 0.2f }, { "greus", 0.25f }, { "sibil", 0.25f }, { "b2Amt", 0.8f } } },
        { { "Podcast a casa", "Podcast en casa", "Home podcast" },
          { { "forca", 0.6f }, { "greus", 0.55f }, { "sibil", 0.55f }, { "x1", 200 }, { "b3Gain", 1.0f } } },
        { { "Ràdio AM", "Radio AM", "AM radio" },
          { { "forca", 0.8f }, { "b1Gain", -12 }, { "b4Gain", -12 }, { "b2Amt", 1.5f }, { "b3Amt", 1.5f }, { "x1", 300 }, { "x3", 3500 }, { "sortida", 4 } } },
        { { "Mocador al vent", "Pañuelo al viento", "Scarf in the wind" },
          { { "forca", 0.75f }, { "greus", 0.1f }, { "sibil", 0.0f }, { "b4Amt", 2.0f }, { "b3Amt", 1.5f }, { "mescla", 0.6f } } },
        { { "Només domar greus", "Solo domar graves", "Bass tamer only" },
          { { "forca", 0.0f }, { "greus", 0.6f }, { "sibil", 0.0f } } },
        { { "Només sibilants", "Solo sibilantes", "De-ess only" },
          { { "forca", 0.0f }, { "greus", 0.0f }, { "sibil", 0.7f } } },
    };
    return p;
}

inline Params readParams (const std::vector<std::atomic<float>*>& raw)
{
    auto g = [&raw] (int i) { return raw[(size_t) i]->load(); };
    Params p;
    p.forca = g (0); p.greus = g (1); p.sibil = g (2); p.mescla = g (3);
    for (int i = 0; i < 3; ++i) p.x[i] = g (4 + i);
    for (int b = 0; b < kBands; ++b) { p.amt[b] = g (7 + b * 3); p.gainDb[b] = g (8 + b * 3); p.solo[b] = g (9 + b * 3) > 0.5f; }
    p.autoGain = g (19) > 0.5f; p.sortidaDb = g (20);
    return p;
}
} // namespace mocadors
