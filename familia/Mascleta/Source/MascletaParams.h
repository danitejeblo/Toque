// ChampinAudio Mascletà — paràmetres i presets
#pragma once
#include <JuceHeader.h>
#include "MascletaDsp.h"
#include "../../ChampinShared/ChampinLook.h"

namespace mascleta
{
enum class Kind { real, toggle, choice };
struct ParamDef
{
    const char* id; champin::Tr name; Kind kind; float lo, hi, def; const char* unit;
    std::vector<champin::Tr> choices;
    int group;   // 0 portada, 1 petards, 2 repetidor, 3 revers i coet, 4 eco, 5 filtre i sortida, 6 patró (1.1), 7 força de cada pas (1.2)
};

inline const std::vector<champin::Tr>& groupNames()
{
    static const std::vector<champin::Tr> g = {
        { "Portada", "Portada", "Front" }, { "Petards", "Petardos", "Firecrackers" }, { "Repetidor", "Repetidor", "Repeater" },
        { "Revers i coet", "Reverso y cohete", "Reverse and rocket" }, { "Eco", "Eco", "Echo" }, { "Filtre i sortida", "Filtro y salida", "Filter and output" }, { "Patró", "Patrón", "Pattern" }, { "Força", "Fuerza", "Strength" } };
    return g;
}

inline const std::vector<ParamDef>& paramDefs()
{
    static const std::vector<champin::Tr> divs = { { "1/4", "1/4", "1/4" }, { "1/8", "1/8", "1/8" }, { "1/8T", "1/8T", "1/8T" },
                                                   { "1/16", "1/16", "1/16" }, { "1/16T", "1/16T", "1/16T" }, { "1/32", "1/32", "1/32" } };
    static const std::vector<champin::Tr> evs = { { "Res", "Nada", "Nothing" }, { "Petard", "Petardo", "Firecracker" }, { "Revers", "Reverso", "Reverse" }, { "Repetició", "Repetición", "Repeat" } };
    static const std::vector<ParamDef> d = [] {
        std::vector<ParamDef> v = {
        { "polvora",  { "Pólvora", "Pólvora", "Gunpowder" },   Kind::real,   0, 1, 0.5f, "%", {}, 0 },
        { "ritme",    { "Ritme", "Ritmo", "Rhythm" },          Kind::choice, 0, 5, 3, "", divs, 0 },
        { "fum",      { "Fum", "Humo", "Smoke" },              Kind::real,   0, 1, 0.35f, "%", {}, 0 },
        { "mescla",   { "Mescla", "Mezcla", "Mix" },           Kind::real,   0, 1, 1.0f, "%", {}, 0 },

        { "petOn",    { "Petards", "Petardos", "Firecrackers" }, Kind::toggle, 0, 1, 1, "", {}, 1 },
        { "petDepth", { "Profunditat", "Profundidad", "Depth" },  Kind::real, 0, 1, 0.8f, "%", {}, 1 },
        { "petDensity", { "Densitat", "Densidad", "Density" },   Kind::real, 0, 1, 0.6f, "%", {}, 1 },

        { "repOn",    { "Repetidor", "Repetidor", "Repeater" },  Kind::toggle, 0, 1, 1, "", {}, 2 },
        { "repProb",  { "Probabilitat", "Probabilidad", "Chance" }, Kind::real, 0, 1, 0.35f, "%", {}, 2 },
        { "repLen",   { "Tros", "Trozo", "Slice" },              Kind::choice, 0, 2, 1, "", { { "Pas", "Paso", "Step" }, { "Mig pas", "Medio paso", "Half step" }, { "Quart", "Cuarto", "Quarter" } }, 2 },
        { "repDecay", { "Apagada", "Apagado", "Fade" },          Kind::real, 0, 1, 0.25f, "%", {}, 2 },

        { "revOn",    { "Revers", "Reverso", "Reverse" },        Kind::toggle, 0, 1, 1, "", {}, 3 },
        { "revProb",  { "Probabilitat", "Probabilidad", "Chance" }, Kind::real, 0, 1, 0.2f, "%", {}, 3 },
        { "coet",     { "Coet", "Cohete", "Rocket" },            Kind::real, -12, 12, 0, "st", {}, 3 },
        { "llavor",   { "Llavor", "Semilla", "Seed" },           Kind::real, 1, 99, 7, "", {}, 3 },

        { "ecoOn",    { "Eco", "Eco", "Echo" },                  Kind::toggle, 0, 1, 1, "", {}, 4 },
        { "ecoTime",  { "Temps", "Tiempo", "Time" },             Kind::choice, 0, 3, 1, "", { { "1/8", "1/8", "1/8" }, { "1/8·", "1/8·", "1/8·" }, { "1/4", "1/4", "1/4" }, { "1/4·", "1/4·", "1/4·" } }, 4 },
        { "ecoTone",  { "To", "Tono", "Tone" },                  Kind::real, 0, 1, 0.6f, "%", {}, 4 },
        { "pingpong", { "Ping-pong", "Ping-pong", "Ping-pong" }, Kind::toggle, 0, 1, 1, "", {}, 4 },

        { "filtre",   { "Filtre", "Filtro", "Filter" },          Kind::real, -1, 1, 0, "", {}, 5 },
        { "sortida",  { "Sortida", "Salida", "Output" },         Kind::real, -12, 12, 0, "dB", {}, 5 },
        };
        // 1.1, sempre al final: el patró de 16 passos
        v.push_back ({ "patro", { "Patró", "Patrón", "Pattern" }, Kind::toggle, 0, 1, 0, "", {}, 6 });
        static const int start[16] = { 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 3, 3, 2, 1 };
        static const char* ids[16] = { "p01", "p02", "p03", "p04", "p05", "p06", "p07", "p08", "p09", "p10", "p11", "p12", "p13", "p14", "p15", "p16" };
        static const char* ca[16] = { "Pas 1", "Pas 2", "Pas 3", "Pas 4", "Pas 5", "Pas 6", "Pas 7", "Pas 8", "Pas 9", "Pas 10", "Pas 11", "Pas 12", "Pas 13", "Pas 14", "Pas 15", "Pas 16" };
        static const char* es[16] = { "Paso 1", "Paso 2", "Paso 3", "Paso 4", "Paso 5", "Paso 6", "Paso 7", "Paso 8", "Paso 9", "Paso 10", "Paso 11", "Paso 12", "Paso 13", "Paso 14", "Paso 15", "Paso 16" };
        static const char* en[16] = { "Step 1", "Step 2", "Step 3", "Step 4", "Step 5", "Step 6", "Step 7", "Step 8", "Step 9", "Step 10", "Step 11", "Step 12", "Step 13", "Step 14", "Step 15", "Step 16" };
        for (int i = 0; i < 16; ++i)
            v.push_back ({ ids[i], { ca[i], es[i], en[i] }, Kind::choice, 0, 3, (float) start[i], "", evs, 6 });
        // 1.2: la força de cada pas
        static const char* fids[16] = { "f01", "f02", "f03", "f04", "f05", "f06", "f07", "f08", "f09", "f10", "f11", "f12", "f13", "f14", "f15", "f16" };
        static std::vector<std::string> fn[3];
        for (int i = 0; i < 16; ++i)
        {
            const auto n = std::to_string (i + 1);
            fn[0].push_back ("Força " + n); fn[1].push_back ("Fuerza " + n); fn[2].push_back ("Strength " + n);
        }
        for (size_t i = 0; i < 16; ++i)
            v.push_back ({ fids[i], { fn[0][i].c_str(), fn[1][i].c_str(), fn[2][i].c_str() }, Kind::real, 0, 1, 1, "%", {}, 7 });
        return v;
    }();
    return d;
}

struct Preset { champin::Tr name; std::vector<std::pair<const char*, float>> v; };
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p = {
        { { "Inici", "Inicio", "Default" }, {} },
        { { "Mascletà de la plaça", "Mascletà de la plaza", "Town-square mascletà" },
          { { "polvora", 0.7f }, { "ritme", 3 }, { "fum", 0.3f }, { "petDensity", 0.5f }, { "repProb", 0.45f }, { "revProb", 0.2f }, { "coet", 0 } } },
        { { "Despertà", "Despertà", "Wake-up crackers" },
          { { "polvora", 0.6f }, { "ritme", 1 }, { "fum", 0.15f }, { "petDensity", 0.35f }, { "petDepth", 1.0f }, { "repProb", 0.15f }, { "revProb", 0.0f } } },
        { { "Traca final", "Traca final", "Grand finale" },
          { { "polvora", 1.0f }, { "ritme", 5 }, { "fum", 0.45f }, { "petDensity", 0.4f }, { "repProb", 0.6f }, { "repLen", 2 }, { "coet", 2 }, { "revProb", 0.25f } } },
        { { "Coet que puja", "Cohete que sube", "Rising rocket" },
          { { "polvora", 0.65f }, { "ritme", 3 }, { "fum", 0.4f }, { "petOn", 0 }, { "repProb", 0.7f }, { "repLen", 1 }, { "coet", 3 }, { "revProb", 0.0f } } },
        { { "Coet que cau", "Cohete que cae", "Falling rocket" },
          { { "polvora", 0.65f }, { "ritme", 3 }, { "fum", 0.4f }, { "petOn", 0 }, { "repProb", 0.7f }, { "repLen", 1 }, { "coet", -3 }, { "revProb", 0.0f } } },
        { { "Cordà de Paterna", "Cordà de Paterna", "Paterna cordà" },
          { { "polvora", 0.9f }, { "ritme", 4 }, { "fum", 0.55f }, { "petDensity", 0.45f }, { "repProb", 0.5f }, { "revProb", 0.35f }, { "filtre", 0.25f } } },
        { { "Castell d'artifici", "Castillo de fuegos", "Fireworks castle" },
          { { "polvora", 0.55f }, { "ritme", 2 }, { "fum", 0.75f }, { "ecoTime", 3 }, { "petOn", 0 }, { "repProb", 0.3f }, { "revProb", 0.3f }, { "ecoTone", 0.8f } } },
        { { "Correfoc", "Correfoc", "Fire run" },
          { { "polvora", 0.8f }, { "ritme", 1 }, { "fum", 0.35f }, { "petDensity", 0.55f }, { "repProb", 0.35f }, { "revProb", 0.15f }, { "filtre", -0.35f } } },
        { { "Revetlla de Sant Joan", "Verbena de San Juan", "Midsummer night" },
          { { "polvora", 0.5f }, { "ritme", 3 }, { "fum", 0.5f }, { "petDensity", 0.7f }, { "repProb", 0.25f }, { "revProb", 0.4f }, { "ecoTime", 2 } } },
        { { "Ressaca de Falles", "Resaca de Fallas", "Fallas hangover" },
          { { "polvora", 0.4f }, { "ritme", 0 }, { "fum", 0.7f }, { "petOn", 0 }, { "repProb", 0.3f }, { "repDecay", 0.5f }, { "coet", -5 }, { "revProb", 0.45f }, { "filtre", -0.55f } } },
        { { "Només eco", "Solo eco", "Echo only" },
          { { "polvora", 0.0f }, { "fum", 0.5f }, { "ecoTime", 1 } } },
        { { "Només petards", "Solo petardos", "Gate only" },
          { { "polvora", 0.7f }, { "ritme", 3 }, { "fum", 0.0f }, { "repOn", 0 }, { "revOn", 0 }, { "petDensity", 0.5f }, { "petDepth", 1.0f } } },
        { { "Stutter de veu", "Stutter de voz", "Vocal stutter" },
          { { "polvora", 0.55f }, { "ritme", 3 }, { "fum", 0.25f }, { "petOn", 0 }, { "repProb", 0.55f }, { "repLen", 1 }, { "revProb", 0.1f }, { "mescla", 1.0f } } },
        { { "Bateria trencada", "Batería rota", "Broken drums" },
          { { "polvora", 0.75f }, { "ritme", 5 }, { "fum", 0.1f }, { "petDensity", 0.6f }, { "repProb", 0.5f }, { "repLen", 2 }, { "revProb", 0.3f } } },
        // 1.1: amb el patró dibuixat (al final, perquè els projectes antics conservin els números)
        { { "Patró: final de compàs", "Patrón: final de compás", "Pattern: end of the bar" },
          { { "patro", 1 }, { "polvora", 0.6f }, { "fum", 0.2f } } },
        { { "Patró: a contratemps", "Patrón: a contratiempo", "Pattern: off-beat" },
          { { "patro", 1 }, { "polvora", 0.7f }, { "fum", 0.15f }, { "petDepth", 1.0f },
            { "p01", 1 }, { "p02", 1 }, { "p03", 0 }, { "p04", 0 }, { "p05", 1 }, { "p06", 1 }, { "p07", 0 }, { "p08", 0 },
            { "p09", 1 }, { "p10", 1 }, { "p11", 0 }, { "p12", 0 }, { "p13", 1 }, { "p14", 1 }, { "p15", 0 }, { "p16", 0 } } },
        { { "Patró: 3+3+2", "Patrón: 3+3+2", "Pattern: 3+3+2" },
          { { "patro", 1 }, { "polvora", 0.7f }, { "fum", 0.1f }, { "petDepth", 1.0f },
            { "p01", 0 }, { "p02", 1 }, { "p03", 1 }, { "p04", 0 }, { "p05", 1 }, { "p06", 1 }, { "p07", 0 }, { "p08", 1 },
            { "p09", 0 }, { "p10", 1 }, { "p11", 1 }, { "p12", 0 }, { "p13", 1 }, { "p14", 1 }, { "p15", 0 }, { "p16", 1 } } },
        { { "Patró: pujada amb coet", "Patrón: subida con cohete", "Pattern: rocket build-up" },
          { { "patro", 1 }, { "polvora", 0.7f }, { "fum", 0.35f }, { "coet", 2 }, { "repDecay", 0.0f },
            { "p01", 0 }, { "p02", 0 }, { "p03", 0 }, { "p04", 0 }, { "p05", 0 }, { "p06", 0 }, { "p07", 0 }, { "p08", 0 },
            { "p09", 3 }, { "p10", 3 }, { "p11", 3 }, { "p12", 3 }, { "p13", 3 }, { "p14", 3 }, { "p15", 3 }, { "p16", 3 },
            { "f09", 0.3f }, { "f10", 0.4f }, { "f11", 0.5f }, { "f12", 0.6f }, { "f13", 0.7f }, { "f14", 0.8f }, { "f15", 0.9f }, { "f16", 1.0f } } },
    };
    return p;
}

inline Params readParams (const std::vector<std::atomic<float>*>& raw)
{
    auto g = [&raw] (int i) { return raw[(size_t) i]->load(); };
    Params p;
    p.polvora = g (0); p.ritme = juce::roundToInt (g (1)); p.fum = g (2); p.mescla = g (3);
    p.petOn = g (4) > 0.5f; p.petDepth = g (5); p.petDensity = g (6);
    p.repOn = g (7) > 0.5f; p.repProb = g (8); p.repLen = juce::roundToInt (g (9)); p.repDecay = g (10);
    p.revOn = g (11) > 0.5f; p.revProb = g (12); p.coet = g (13); p.llavor = juce::roundToInt (g (14));
    p.ecoOn = g (15) > 0.5f; p.ecoTime = juce::roundToInt (g (16)); p.ecoTone = g (17); p.pingpong = g (18) > 0.5f;
    p.filtre = g (19); p.sortidaDb = g (20);
    p.patro = g (21) > 0.5f; for (int i = 0; i < 16; ++i) p.pas[i] = (uint8_t) juce::jlimit (0, 3, juce::roundToInt (g (22 + i)));
    for (int i = 0; i < 16; ++i) p.forcaPas[i] = g (38 + i);
    return p;
}
} // namespace mascleta
