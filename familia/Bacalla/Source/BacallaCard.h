// ChampinAudio Bacallà · portada de la família (targeta del PDF); «Més» obre l'editor complet
#pragma once
#include "../../ChampinShared/ChampinCardEditor.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"

class BacallaCardEditor : public champin::CardEditor
{
public:
    explicit BacallaCardEditor (BacallaProcessor& p) : champin::CardEditor (p, &p.apvts, make (p)) {}

private:
    static champin::CardConfig make (BacallaProcessor& p)
    {
        champin::CardConfig c;
        c.name = juce::String::fromUTF8 ("bacallà"); c.hex = "#FF3D9A"; c.pal = champin::palettes::bacalla(); c.live = champin::LiveStyle::bacalla;
        c.subtitle = { "Sinte de la Ruta del Bakalao", "Sinte de la Ruta del Bakalao", "Ruta del Bakalao synth" };
        c.description = { "Sinte de la Ruta: aspiradora, àcid, estocs i crits, amb frases pròpies i l'hora de la nit.",
                          "Sinte de la Ruta: aspiradora, ácido, stabs y gritos, con frases propias y la hora de la noche.",
                          "Ruta synth: hoover, acid, stabs and shouts, with its own phrases and the hour of the night." };
        c.knobs[0] = { "lvAsp",  { "Aspiradora", "Aspiradora", "Hoover" } };
        c.knobs[1] = { "lvAcid", { "Àcid", "Ácido", "Acid" } };
        c.knobs[2] = { "hora",   { "Hora", "Hora", "Hour" } };
        c.knobs[3] = { "lvCrit", { "Crit", "Grito", "Shout" } };
        c.presetNames = [&p] (champin::Lang) { juce::StringArray s; for (int i = 0; i < p.getNumPrograms(); ++i) s.add (p.getProgramName (i)); return s; };
        c.getPreset = [&p] { return p.getCurrentProgram(); };
        c.setPreset = [&p] (int i) { p.setCurrentProgram (i); p.updateHostDisplay(); };
        c.getLang = [&p] { return (champin::Lang) juce::jlimit (0, 2, p.getLanguage()); };
        c.setLang = [&p] (champin::Lang l) { p.setLanguage ((int) l); };
        c.level = [&p] { return juce::jlimit (0.0f, 1.0f, p.uiLevel.load() * 2.0f); };
        c.step = [&p] { return p.uiPlaying.load() ? p.uiRiffStep.load() : -1; };
        c.makeMore = [&p] { return std::make_unique<BacallaEditor> (p); };
        return c;
    }
};
