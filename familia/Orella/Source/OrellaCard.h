// ChampinAudio Orella · portada de la família (targeta del PDF); «Més» obre l'editor complet
#pragma once
#include "../../ChampinShared/ChampinCardEditor.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"

class OrellaCardEditor : public champin::CardEditor
{
public:
    explicit OrellaCardEditor (OrellaProcessor& p) : champin::CardEditor (p, &p.apvts, make (p)) {}

private:
    static champin::CardConfig make (OrellaProcessor& p)
    {
        champin::CardConfig c;
        c.name = "orella"; c.hex = "#6D4CF0"; c.pal = champin::palettes::orella(); c.live = champin::LiveStyle::orella;
        c.subtitle = { "Correcció d'auriculars", "Corrección de auriculares", "Headphone correction" };
        c.description = { "Fa que els teus auriculars sonin neutres per mesclar, amb el perfil mesurat de cada model.",
                          "Hace que tus auriculares suenen neutros para mezclar, con el perfil medido de cada modelo.",
                          "Makes your headphones sound neutral for mixing, with the measured profile of each model." };
        c.knobs[0] = { "amount", { "Correcció", "Corrección", "Correction" } };
        c.knobs[1] = { "bass",   { "Greus", "Graves", "Bass" } };
        c.knobs[2] = { "target", { "Objectiu", "Objetivo", "Target" } };
        c.knobs[3] = { "output", { "Sortida", "Salida", "Output" } };
        c.presets = {
            { { "HD 280 Pro · Estudi", "HD 280 Pro · Estudio", "HD 280 Pro · Studio" }, { { "hp", 0.0f }, { "target", 1.0f }, { "amount", 100.0f }, { "bass", 0.0f }, { "treble", 0.0f }, { "xfeed", 30.0f }, { "output", 0.0f } } },
            { { "HD 280 Pro · Harman", "HD 280 Pro · Harman", "HD 280 Pro · Harman" }, { { "hp", 0.0f }, { "target", 0.0f }, { "amount", 100.0f }, { "bass", 0.0f }, { "treble", 0.0f }, { "xfeed", 30.0f }, { "output", 0.0f } } },
            { { "HD 280 Pro · Mescla de nit", "HD 280 Pro · Mezcla de noche", "HD 280 Pro · Late-night mix" }, { { "hp", 0.0f }, { "target", 1.0f }, { "amount", 100.0f }, { "bass", -1.0f }, { "treble", -1.0f }, { "xfeed", 55.0f }, { "output", 0.0f } } },
            { { "Slate VSX · Estudi", "Slate VSX · Estudio", "Slate VSX · Studio" }, { { "hp", 1.0f }, { "target", 1.0f }, { "amount", 100.0f }, { "bass", 0.0f }, { "treble", 0.0f }, { "xfeed", 30.0f }, { "output", 0.0f } } },
            { { "Slate VSX · Harman", "Slate VSX · Harman", "Slate VSX · Harman" }, { { "hp", 1.0f }, { "target", 0.0f }, { "amount", 100.0f }, { "bass", 0.0f }, { "treble", 0.0f }, { "xfeed", 30.0f }, { "output", 0.0f } } },
            { { "Sony WF-C700N · Estudi", "Sony WF-C700N · Estudio", "Sony WF-C700N · Studio" }, { { "hp", 2.0f }, { "target", 1.0f }, { "amount", 100.0f }, { "bass", 0.0f }, { "treble", 0.0f }, { "xfeed", 30.0f }, { "output", 0.0f } } },
            { { "Sony WF-C700N · Harman", "Sony WF-C700N · Harman", "Sony WF-C700N · Harman" }, { { "hp", 2.0f }, { "target", 0.0f }, { "amount", 100.0f }, { "bass", 0.0f }, { "treble", 0.0f }, { "xfeed", 30.0f }, { "output", 0.0f } } },
            { { "Sony WF-C700N · De viatge", "Sony WF-C700N · De viaje", "Sony WF-C700N · Travelling" }, { { "hp", 2.0f }, { "target", 0.0f }, { "amount", 80.0f }, { "bass", 1.0f }, { "treble", 0.0f }, { "xfeed", 20.0f }, { "output", 0.0f } } },
            { { "Correcció suau", "Corrección suave", "Gentle correction" }, { { "hp", 0.0f }, { "target", 0.0f }, { "amount", 60.0f }, { "bass", 0.0f }, { "treble", 0.0f }, { "xfeed", 20.0f }, { "output", 0.0f } } },
            { { "Sense correcció", "Sin corrección", "No correction" }, { { "hp", 3.0f }, { "target", 0.0f }, { "amount", 100.0f }, { "bass", 0.0f }, { "treble", 0.0f }, { "xfeed", 0.0f }, { "output", 0.0f } } },
        };
        c.setAB = [&p] (bool on) { if (auto* q = p.apvts.getParameter ("bypass")) { q->beginChangeGesture(); q->setValueNotifyingHost (on ? 1.0f : 0.0f); q->endChangeGesture(); } };
        c.getAB = [&p] { return p.apvts.getRawParameterValue ("bypass")->load() > 0.5f; };
        c.abTip = { "Compara amb els auriculars sense corregir", "Compara con los auriculares sin corregir", "Compare with the uncorrected headphones" };
        c.getLang = [&p] { return (champin::Lang) juce::jlimit (0, 2, p.getLanguage()); };
        c.setLang = [&p] (champin::Lang l) { p.setLanguage ((int) l); };
        c.level = [&p]
        {
            const int w = p.scopeWrite.load(); float m = 0;
            for (int i = 1; i <= 512; ++i) m = std::max (m, std::abs (p.scope[(size_t) ((w - i) & (OrellaProcessor::kScopeSize - 1))]));
            return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (m, -60.0f) + 60.0f) / 60.0f);
        };
        c.status = [&p] (champin::Lang L)
        {
            if (p.limiting.load()) return L == champin::Lang::ca ? juce::String::fromUTF8 ("Protecció activa: abaixa la Sortida o els greus.")
                                        : L == champin::Lang::es ? juce::String::fromUTF8 ("Protección activa: baja la Salida o los graves.")
                                                                 : juce::String ("Protection on: lower the Output or the bass.");
            return juce::String();
        };
        c.makeMore = [&p] { return std::make_unique<OrellaEditor> (p); };
        return c;
    }
};
