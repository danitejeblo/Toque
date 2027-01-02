// ChampinAudio Pinça — interfície: portada de la família i, a «Més», tots els controls
#pragma once
#include <JuceHeader.h>
#include "../../ChampinShared/ChampinCardEditor.h"
#include "../../ChampinShared/ChampinParamPanel.h"
#include "PluginProcessor.h"

class PincaEditor : public champin::CardEditor
{
public:
    explicit PincaEditor (PincaProcessor& p) : champin::CardEditor (p, &p.apvts, make (p)) {}

private:
    static champin::CardConfig make (PincaProcessor& p)
    {
        champin::CardConfig c;
        c.name = juce::String::fromUTF8 ("pin\xc3\xa7" "a"); c.hex = "#2F8A57"; c.pal = champin::palettes::pinca(); c.live = champin::LiveStyle::pinca;
        c.subtitle = { "Compressor amb caràcter", "Compresor con carácter", "Character compressor" };
        c.description = { "Quatre mans que estrenyen diferent: suau, opto, FET i bus. Tu tries quant i com.",
                          "Cuatro manos que aprietan distinto: suave, opto, FET y bus. Tú eliges cuánto y cómo.",
                          "Four hands that squeeze differently: gentle, opto, FET and bus. You choose how much and how." };
        c.knobs[0] = { "pinca",  { "Pinça", "Pinza", "Squeeze" } };
        c.knobs[1] = { "ma",     { "Mà", "Mano", "Hand" } };
        c.knobs[2] = { "color",  { "Color", "Color", "Colour" } };
        c.knobs[3] = { "mescla", { "Mescla", "Mezcla", "Mix" } };
        c.presetNames = [&p] (champin::Lang) { juce::StringArray s; for (int i = 0; i < p.getNumPrograms(); ++i) s.add (p.getProgramName (i)); return s; };
        c.getPreset = [&p] { return p.getCurrentProgram(); };
        c.setPreset = [&p] (int i) { p.setCurrentProgram (i); p.updateHostDisplay(); };
        c.getLang = [&p] { return (champin::Lang) juce::jlimit (0, 2, p.getLanguage()); };
        c.setLang = [&p] (champin::Lang l) { p.setLanguage ((int) l); };
        c.level = [&p] { return juce::jlimit (0.0f, 1.0f, -p.engine.uiGr.load() / 18.0f); };
        c.series = [&p] (std::vector<float>& out) { p.readHistory (out); };
        c.status = [&p] (champin::Lang l)
        {
            const int h = juce::jlimit (0, 3, juce::roundToInt (p.apvts.getRawParameterValue ("ma")->load()));
            const float gr = -p.engine.uiGr.load();
            const bool side = p.apvts.getRawParameterValue ("lateral")->load() > 0.5f;
            if (side && p.sideOn.load() == 0)
                return champin::tr ({ "Side Chain: tria la pista que mana al menú de dalt a la dreta de Logic",
                                      "Side Chain: elige la pista que manda en el menú de arriba a la derecha de Logic",
                                      "Side Chain: pick the key track in the menu at the top right of the plug-in window" }, l);
            const juce::String word = champin::tr ({ "Reducció", "Reducción", "Reduction" }, l);
            return (side ? juce::String::fromUTF8 ("Side Chain \xc2\xb7 ") : juce::String()) + champin::tr (pinca::handNames()[(size_t) h], l) + juce::String::fromUTF8 (" \xc2\xb7 ") + word + " "
                   + (gr < 0.05f ? juce::String ("0.0") : juce::String::fromUTF8 ("\xe2\x88\x92") + juce::String (gr, 1)) + " dB";
        };
        c.makeMore = [&p]
        {
            std::vector<champin::PanelGroup> g = {
                { { "La mà", "La mano", "The hand" }, { { "ma", { "Mà", "Mano", "Hand" }, 2 }, { "forca", { "Força", "Fuerza", "Ratio" }, 0 },
                    { "atac", { "Atac", "Ataque", "Attack" }, 0 }, { "allib", { "Alliberament", "Liberación", "Release" }, 0 } } },
                { { "Quant estreny", "Cuánto aprieta", "How hard" }, { { "pinca", { "Pinça", "Pinza", "Squeeze" }, 0 }, { "color", { "Color", "Color", "Colour" }, 0 },
                    { "mescla", { "Mescla", "Mezcla", "Mix" }, 0 } } },
                { { "Qui mana", "Quién manda", "Who leads" }, { { "lateral", { "Side Chain", "Side Chain", "Side Chain" }, 1 }, { "scHz", { "Filtre lateral", "Filtro lateral", "Sidechain filter" }, 0 },
                    { "link", { "Enllaç estèreo", "Enlace estéreo", "Stereo link" }, 0 } } },
                { { "Sortida", "Salida", "Output" }, { { "autoGain", { "Guany automàtic", "Ganancia automática", "Auto gain" }, 1 },
                    { "sortida", { "Volum", "Volumen", "Volume" }, 0 } } },
            };
            return std::make_unique<champin::ParamPanel> (p.apvts, champin::palettes::pinca(), std::move (g),
                                                          [&p] { return (champin::Lang) juce::jlimit (0, 2, p.getLanguage()); });
        };
        return c;
    }
};
