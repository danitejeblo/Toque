// ChampinAudio Abismo · portada de la família (targeta del PDF); «Més» obre l'editor complet
#pragma once
#include "ChampinCardEditor.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"

class AbismoCardEditor : public champin::CardEditor
{
public:
    explicit AbismoCardEditor (AbismoProcessor& p) : champin::CardEditor (p, &p.apvts, make (p)) {}

private:
    static champin::CardConfig make (AbismoProcessor& p)
    {
        champin::CardConfig c;
        c.name = "abisme"; c.hex = "#E8B04A"; c.pal = champin::palettes::abismo(); c.live = champin::LiveStyle::abismo;
        c.subtitle = { "Espais impossibles", "Espacios imposibles", "Impossible spaces" };
        c.description = { "Reverb d'espais impossibles: cues infinites, swells i congelacions per a pads i ambients.",
                          "Reverb de espacios imposibles: colas infinitas, swells y congelaciones para pads y ambientes.",
                          "Impossible-space reverb: endless tails, swells and freezes for pads and ambiences." };
        c.knobs[0] = { "gravity",  { "Gravetat", "Gravedad", "Gravity" } };
        c.knobs[1] = { "size",     { "Mida", "Tamaño", "Size" } };
        c.knobs[2] = { "feedback", { "Cua", "Cola", "Tail" } };
        c.knobs[3] = { "mix",      { "Mescla", "Mezcla", "Mix" } };
        c.presets = {
            { { "Inici", "Inicio", "Default" }, { { "mix", 50.0f }, { "size", 65.0f }, { "gravity", 0.0f }, { "predelay", 0.0f }, { "feedback", 60.0f }, { "moddepth", 30.0f }, { "modrate", 0.4f }, { "lowcut", 80.0f }, { "highcut", 9000.0f }, { "width", 100.0f }, { "freeze", 0.0f }, { "output", 0.0f } } },
            { { "Nit al Maestrat", "Noche en el Maestrat", "Night in the Maestrat" }, { { "mix", 45.0f }, { "size", 80.0f }, { "gravity", 0.0f }, { "predelay", 40.0f }, { "feedback", 75.0f }, { "moddepth", 35.0f }, { "modrate", 0.3f }, { "lowcut", 120.0f }, { "highcut", 8000.0f }, { "width", 120.0f }, { "freeze", 0.0f }, { "output", 0.0f } } },
            { { "Cova de les Calaveres", "Cueva de las Calaveras", "Skull Cave" }, { { "mix", 50.0f }, { "size", 95.0f }, { "gravity", -40.0f }, { "predelay", 0.0f }, { "feedback", 85.0f }, { "moddepth", 25.0f }, { "modrate", 0.2f }, { "lowcut", 80.0f }, { "highcut", 5000.0f }, { "width", 130.0f }, { "freeze", 0.0f }, { "output", 0.0f } } },
            { { "Forat negre", "Agujero negro", "Black hole" }, { { "mix", 60.0f }, { "size", 100.0f }, { "gravity", -80.0f }, { "predelay", 0.0f }, { "feedback", 98.0f }, { "moddepth", 40.0f }, { "modrate", 0.15f }, { "lowcut", 60.0f }, { "highcut", 7000.0f }, { "width", 140.0f }, { "freeze", 0.0f }, { "output", 0.0f } } },
            { { "Gravetat invertida", "Gravedad invertida", "Reverse gravity" }, { { "mix", 55.0f }, { "size", 75.0f }, { "gravity", 70.0f }, { "predelay", 0.0f }, { "feedback", 70.0f }, { "moddepth", 30.0f }, { "modrate", 0.4f }, { "lowcut", 150.0f }, { "highcut", 10000.0f }, { "width", 110.0f }, { "freeze", 0.0f }, { "output", 0.0f } } },
            { { "Pad de Penyagolosa", "Pad del Penyagolosa", "Penyagolosa pad" }, { { "mix", 40.0f }, { "size", 85.0f }, { "gravity", 20.0f }, { "predelay", 80.0f }, { "feedback", 80.0f }, { "moddepth", 45.0f }, { "modrate", 0.25f }, { "lowcut", 200.0f }, { "highcut", 9000.0f }, { "width", 130.0f }, { "freeze", 0.0f }, { "output", 0.0f } } },
            { { "Veu en el buit", "Voz en el vacío", "Voice in the void" }, { { "mix", 30.0f }, { "size", 60.0f }, { "gravity", -20.0f }, { "predelay", 120.0f }, { "feedback", 55.0f }, { "moddepth", 20.0f }, { "modrate", 0.5f }, { "lowcut", 180.0f }, { "highcut", 8000.0f }, { "width", 100.0f }, { "freeze", 0.0f }, { "output", 0.0f } } },
            { { "Guitarra a l'infinit", "Guitarra al infinito", "Guitar to infinity" }, { { "mix", 45.0f }, { "size", 70.0f }, { "gravity", 10.0f }, { "predelay", 60.0f }, { "feedback", 88.0f }, { "moddepth", 35.0f }, { "modrate", 0.35f }, { "lowcut", 120.0f }, { "highcut", 7000.0f }, { "width", 120.0f }, { "freeze", 0.0f }, { "output", 0.0f } } },
            { { "Sala petita impossible", "Sala pequeña imposible", "Impossible small room" }, { { "mix", 25.0f }, { "size", 30.0f }, { "gravity", 0.0f }, { "predelay", 10.0f }, { "feedback", 40.0f }, { "moddepth", 15.0f }, { "modrate", 0.6f }, { "lowcut", 100.0f }, { "highcut", 12000.0f }, { "width", 90.0f }, { "freeze", 0.0f }, { "output", 0.0f } } },
            { { "Swell de llevant", "Swell de levante", "Easterly swell" }, { { "mix", 50.0f }, { "size", 80.0f }, { "gravity", 85.0f }, { "predelay", 0.0f }, { "feedback", 72.0f }, { "moddepth", 40.0f }, { "modrate", 0.3f }, { "lowcut", 150.0f }, { "highcut", 9500.0f }, { "width", 125.0f }, { "freeze", 0.0f }, { "output", 0.0f } } },
            { { "Congelat", "Congelado", "Frozen" }, { { "mix", 60.0f }, { "size", 90.0f }, { "gravity", 0.0f }, { "predelay", 0.0f }, { "feedback", 90.0f }, { "moddepth", 35.0f }, { "modrate", 0.25f }, { "lowcut", 120.0f }, { "highcut", 8000.0f }, { "width", 130.0f }, { "freeze", 1.0f }, { "output", 0.0f } } },
            { { "Batec submarí", "Latido submarino", "Underwater heartbeat" }, { { "mix", 40.0f }, { "size", 65.0f }, { "gravity", -60.0f }, { "predelay", 20.0f }, { "feedback", 65.0f }, { "moddepth", 60.0f }, { "modrate", 1.2f }, { "lowcut", 100.0f }, { "highcut", 3500.0f }, { "width", 100.0f }, { "freeze", 0.0f }, { "output", 0.0f } } },
            { { "Estrelles de Morella", "Estrellas de Morella", "Morella stars" }, { { "mix", 35.0f }, { "size", 75.0f }, { "gravity", 40.0f }, { "predelay", 30.0f }, { "feedback", 78.0f }, { "moddepth", 50.0f }, { "modrate", 0.2f }, { "lowcut", 300.0f }, { "highcut", 16000.0f }, { "width", 140.0f }, { "freeze", 0.0f }, { "output", 0.0f } } },
            // 1.1: amb Marea
            { { "Marea de Benicarló", "Marea de Benicarló", "Benicarló tide" }, { { "mix", 45.0f }, { "size", 80.0f }, { "gravity", 0.0f }, { "predelay", 0.0f }, { "feedback", 78.0f }, { "moddepth", 30.0f }, { "modrate", 0.25f }, { "lowcut", 150.0f }, { "highcut", 9000.0f }, { "width", 125.0f }, { "freeze", 0.0f }, { "output", 0.0f }, { "marea", 85.0f }, { "mareaper", 2.0f } } },
            { { "Mar de fons", "Mar de fondo", "Groundswell" }, { { "mix", 50.0f }, { "size", 90.0f }, { "gravity", -20.0f }, { "predelay", 0.0f }, { "feedback", 88.0f }, { "moddepth", 35.0f }, { "modrate", 0.2f }, { "lowcut", 90.0f }, { "highcut", 6500.0f }, { "width", 130.0f }, { "freeze", 0.0f }, { "output", 0.0f }, { "marea", 70.0f }, { "mareaper", 4.0f } } },
            { { "Onades a la negra", "Olas a la negra", "Quarter-note waves" }, { { "mix", 40.0f }, { "size", 60.0f }, { "gravity", 0.0f }, { "predelay", 0.0f }, { "feedback", 65.0f }, { "moddepth", 20.0f }, { "modrate", 0.4f }, { "lowcut", 200.0f }, { "highcut", 10000.0f }, { "width", 115.0f }, { "freeze", 0.0f }, { "output", 0.0f }, { "marea", 90.0f }, { "mareaper", 0.0f } } },
        };
        // els presets d'abans no coneixien la Marea: la deixen a zero
        for (auto& pr : c.presets)
            if (pr.values.size() == 12) { pr.values.push_back ({ "marea", 0.0f }); pr.values.push_back ({ "mareaper", 2.0f }); }
        c.getLang = [&p] { return (champin::Lang) juce::jlimit (0, 2, (int) p.apvts.state.getProperty ("lang", 0)); };
        c.setLang = [&p] (champin::Lang l) { p.apvts.state.setProperty ("lang", (int) l, nullptr); };
        c.level = [&p] { return juce::jlimit (0.0f, 1.0f, std::sqrt (p.getWetLevel()) * 1.5f); };
        c.makeMore = [&p] { return std::make_unique<AbismoEditor> (p); };
        return c;
    }
};
