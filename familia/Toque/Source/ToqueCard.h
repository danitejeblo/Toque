// ChampinAudio Toque · portada de la família (targeta del PDF); «Més» obre el canal complet
#pragma once
#include "ChampinCardEditor.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"

class ToqueCardEditor : public champin::CardEditor
{
public:
    explicit ToqueCardEditor (ToqueProcessor& p) : champin::CardEditor (p, &p.apvts, make (p)) {}

private:
    // l'idioma de Toque: 0 castellà, 1 català, 2 anglès
    static champin::Lang fromToque (int v) { return v == 1 ? champin::Lang::ca : v == 2 ? champin::Lang::en : champin::Lang::es; }
    static int toToque (champin::Lang l) { return l == champin::Lang::ca ? 1 : l == champin::Lang::en ? 2 : 0; }

    static champin::CardConfig make (ToqueProcessor& p)
    {
        champin::CardConfig c;
        c.name = "toque"; c.hex = "#B5122B"; c.pal = champin::palettes::toque(); c.live = champin::LiveStyle::toque;
        c.subtitle = { "Canal flamenc", "Canal flamenco", "Flamenco channel" };
        c.description = { "Canal per a guitarra flamenca: ungla, cos, cordes simpàtiques i duende, a punt per a cada pal.",
                          "Canal para guitarra flamenca: uña, cuerpo, cuerdas simpáticas y duende, listo para cada palo.",
                          "Flamenco guitar channel: nail, body, sympathetic strings and duende, ready for every palo." };
        c.knobs[0] = { "nail",    { "Uña", "Uña", "Nail" } };
        c.knobs[1] = { "sustain", { "Cos", "Cuerpo", "Body" } };
        c.knobs[2] = { "duende",  { "Duende", "Duende", "Duende" } };
        c.knobs[3] = { "breath",  { "Respiro", "Respiro", "Breath" } };
        c.presetNames = [&p] (champin::Lang) { juce::StringArray s; for (int i = 0; i < p.getNumPrograms(); ++i) s.add (p.getProgramName (i)); return s; };
        c.getPreset = [&p] { return p.getCurrentProgram(); };
        c.setPreset = [&p] (int i) { p.setCurrentProgram (i); p.updateHostDisplay(); };
        c.getLang = [&p] { return fromToque (juce::roundToInt (p.apvts.getRawParameterValue ("lang")->load())); };
        c.setLang = [&p] (champin::Lang l) { if (auto* q = p.apvts.getParameter ("lang")) q->setValueNotifyingHost (q->convertTo0to1 ((float) toToque (l))); };
        c.level = [&p] { return juce::jlimit (0.0f, 1.0f, (p.outMeter.load() + 60.0f) / 60.0f); };
        c.makeMore = [&p] { return std::make_unique<ToqueEditor> (p); };
        return c;
    }
};
