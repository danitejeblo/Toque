// ChampinAudio Mocadors — interfície: portada de la família i, a «Més», cada banda
#pragma once
#include <JuceHeader.h>
#include "../../ChampinShared/ChampinCardEditor.h"
#include "../../ChampinShared/ChampinParamPanel.h"
#include "PluginProcessor.h"

class MocadorsEditor : public champin::CardEditor
{
public:
    explicit MocadorsEditor (MocadorsProcessor& p) : champin::CardEditor (p, &p.apvts, make (p)) {}

private:
    static champin::CardConfig make (MocadorsProcessor& p)
    {
        champin::CardConfig c;
        c.name = "mocadors"; c.hex = "#7340CF"; c.pal = champin::palettes::mocadors(); c.live = champin::LiveStyle::mocadors;
        c.subtitle = { "Multibanda de quatre mocadors", "Multibanda de cuatro pañuelos", "Four-scarf multiband" };
        c.description = { "Quatre bandes esteses a la corda: doma els greus, treu les esses i lliga la mescla sense aixafar-la.",
                          "Cuatro bandas tendidas en la cuerda: doma los graves, quita las eses y une la mezcla sin aplastarla.",
                          "Four bands on the line: tame the lows, soften the esses and glue the mix without squashing it." };
        c.knobs[0] = { "forca",  { "Força", "Fuerza", "Amount" } };
        c.knobs[1] = { "greus",  { "Domar greus", "Domar graves", "Bass tamer" } };
        c.knobs[2] = { "sibil",  { "Sibilants", "Sibilantes", "De-ess" } };
        c.knobs[3] = { "mescla", { "Mescla", "Mezcla", "Mix" } };
        c.presetNames = [&p] (champin::Lang) { juce::StringArray s; for (int i = 0; i < p.getNumPrograms(); ++i) s.add (p.getProgramName (i)); return s; };
        c.getPreset = [&p] { return p.getCurrentProgram(); };
        c.setPreset = [&p] (int i) { p.setCurrentProgram (i); p.updateHostDisplay(); };
        c.getLang = [&p] { return (champin::Lang) juce::jlimit (0, 2, p.getLanguage()); };
        c.setLang = [&p] (champin::Lang l) { p.setLanguage ((int) l); };
        c.level = [&p] { float m = 0; for (auto& g : p.engine.uiGr) m = std::min (m, g.load()); return juce::jlimit (0.0f, 1.0f, -m / 12.0f); };
        // llargada de cada mocador: el nivell de la banda (de −48 a 0 dBFS)
        c.series = [&p] (std::vector<float>& out)
        { for (auto& l : p.engine.uiLevel) out.push_back (juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (l.load(), -60.0f) + 48.0f) / 48.0f)); };
        // el mocador que més estreny surt destacat
        c.step = [&p]
        {
            int best = -1; float m = -1.0f;
            for (int b = 0; b < mocadors::kBands; ++b) if (p.engine.uiGr[b].load() < m) { m = p.engine.uiGr[b].load(); best = b; }
            return best;
        };
        c.status = [&p] (champin::Lang l)
        {
            juce::String s;
            for (int b = 0; b < mocadors::kBands; ++b)
            {
                const float gr = -p.engine.uiGr[b].load();
                if (b) s << juce::String::fromUTF8 ("  \xc2\xb7  ");
                s << champin::tr (mocadors::bandNames()[(size_t) b], l) << " "
                  << (gr < 0.05f ? juce::String ("0.0") : juce::String::fromUTF8 ("\xe2\x88\x92") + juce::String (gr, 1));
            }
            return s + " dB";
        };
        c.makeMore = [&p]
        {
            const champin::Tr sq { "Estreny", "Aprieta", "Squeeze" }, wt { "Pes", "Peso", "Weight" }, so { "Solo", "Solo", "Solo" };
            std::vector<champin::PanelGroup> g = {
                { { "Greus", "Graves", "Lows" },        { { "b1Solo", so, 1 }, { "b1Amt", sq, 0 }, { "b1Gain", wt, 0 }, { "greus", { "Domar", "Domar", "Tame" }, 0 } } },
                { { "Mitjos", "Medios", "Mids" },       { { "b2Solo", so, 1 }, { "b2Amt", sq, 0 }, { "b2Gain", wt, 0 } } },
                { { "Presència", "Presencia", "Presence" }, { { "b3Solo", so, 1 }, { "b3Amt", sq, 0 }, { "b3Gain", wt, 0 } } },
                { { "Aire", "Aire", "Air" },            { { "b4Solo", so, 1 }, { "b4Amt", sq, 0 }, { "b4Gain", wt, 0 }, { "sibil", { "Sibilants", "Sibilantes", "De-ess" }, 0 } } },
                { { "Creuaments", "Cruces", "Crossovers" }, { { "x1", { "Greus · Mitjos", "Graves · Medios", "Lows · Mids" }, 0 },
                    { "x2", { "Mitjos · Presència", "Medios · Presencia", "Mids · Presence" }, 0 }, { "x3", { "Presència · Aire", "Presencia · Aire", "Presence · Air" }, 0 } } },
                { { "Sortida", "Salida", "Output" },    { { "autoGain", { "Guany automàtic", "Ganancia automática", "Auto gain" }, 1 },
                    { "forca", { "Força", "Fuerza", "Amount" }, 0 }, { "mescla", { "Mescla", "Mezcla", "Mix" }, 0 }, { "sortida", { "Volum", "Volumen", "Volume" }, 0 } } },
            };
            return std::make_unique<champin::ParamPanel> (p.apvts, champin::palettes::mocadors(), std::move (g),
                                                          [&p] { return (champin::Lang) juce::jlimit (0, 2, p.getLanguage()); });
        };
        return c;
    }
};
