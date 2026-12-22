// ChampinAudio Mascletà — interfície: portada de la família i, a «Més», tots els mòduls
#pragma once
#include <JuceHeader.h>
#include "../../ChampinShared/ChampinCardEditor.h"
#include "../../ChampinShared/ChampinParamPanel.h"
#include "PluginProcessor.h"

class MascletaEditor : public champin::CardEditor
{
public:
    explicit MascletaEditor (MascletaProcessor& p) : champin::CardEditor (p, &p.apvts, make (p)) {}

private:
    static champin::CardConfig make (MascletaProcessor& p)
    {
        champin::CardConfig c;
        c.name = juce::String::fromUTF8 ("mascletà"); c.hex = "#E8401C"; c.pal = champin::palettes::mascleta(); c.live = champin::LiveStyle::mascleta;
        c.subtitle = { "Efectes al tempo", "Efectos al tempo", "Tempo FX" };
        c.description = { "Petards, repeticions, revers i coets al tempo: més pólvora, més traca.",
                          "Petardos, repeticiones, reverso y cohetes al tempo: más pólvora, más traca.",
                          "Firecrackers, repeats, reverse and rockets in time: more gunpowder, more bang." };
        c.knobs[0] = { "polvora", { "Pólvora", "Pólvora", "Gunpowder" } };
        c.knobs[1] = { "ritme",   { "Ritme", "Ritmo", "Rhythm" } };
        c.knobs[2] = { "fum",     { "Fum", "Humo", "Smoke" } };
        c.knobs[3] = { "mescla",  { "Mescla", "Mezcla", "Mix" } };
        c.presetNames = [&p] (champin::Lang) { juce::StringArray s; for (int i = 0; i < p.getNumPrograms(); ++i) s.add (p.getProgramName (i)); return s; };
        c.getPreset = [&p] { return p.getCurrentProgram(); };
        c.setPreset = [&p] (int i) { p.setCurrentProgram (i); p.updateHostDisplay(); };
        c.getLang = [&p] { return (champin::Lang) juce::jlimit (0, 2, p.getLanguage()); };
        c.setLang = [&p] (champin::Lang l) { p.setLanguage ((int) l); };
        c.level = [&p] { return juce::jlimit (0.0f, 1.0f, p.engine.uiLevel.load() * 1.5f); };
        c.step = [&p] { return p.engine.uiStep.load(); };
        c.series = [&p] (std::vector<float>& out) { for (auto& e : p.engine.uiEvents) out.push_back (e.load() / 3.0f); };
        c.makeMore = [&p]
        {
            using champin::PanelParam;
            std::vector<champin::PanelGroup> g = {
                { { "Petards", "Petardos", "Firecrackers" }, { { "petOn", { "Petards", "Petardos", "Firecrackers" }, 1 },
                    { "petDepth", { "Profunditat", "Profundidad", "Depth" }, 0 }, { "petDensity", { "Densitat", "Densidad", "Density" }, 0 } } },
                { { "Repetidor", "Repetidor", "Repeater" }, { { "repOn", { "Repetidor", "Repetidor", "Repeater" }, 1 },
                    { "repProb", { "Probabilitat", "Probabilidad", "Chance" }, 0 }, { "repLen", { "Tros", "Trozo", "Slice" }, 2 }, { "repDecay", { "Apagada", "Apagado", "Fade" }, 0 } } },
                { { "Revers i coet", "Reverso y cohete", "Reverse and rocket" }, { { "revOn", { "Revers", "Reverso", "Reverse" }, 1 },
                    { "revProb", { "Probabilitat", "Probabilidad", "Chance" }, 0 }, { "coet", { "Coet", "Cohete", "Rocket" }, 0 }, { "llavor", { "Llavor", "Semilla", "Seed" }, 0 } } },
                { { "Eco", "Eco", "Echo" }, { { "ecoOn", { "Eco", "Eco", "Echo" }, 1 },
                    { "ecoTime", { "Temps", "Tiempo", "Time" }, 2 }, { "ecoTone", { "To", "Tono", "Tone" }, 0 }, { "pingpong", { "Ping-pong", "Ping-pong", "Ping-pong" }, 1 } } },
                { { "Filtre", "Filtro", "Filter" }, { { "filtre", { "Baix · Alt", "Bajo · Alto", "Low · High" }, 0 } } },
                { { "Sortida", "Salida", "Output" }, { { "sortida", { "Volum", "Volumen", "Volume" }, 0 } } },
            };
            return std::make_unique<champin::ParamPanel> (p.apvts, champin::palettes::mascleta(), std::move (g),
                                                          [&p] { return (champin::Lang) juce::jlimit (0, 2, p.getLanguage()); });
        };
        return c;
    }
};
