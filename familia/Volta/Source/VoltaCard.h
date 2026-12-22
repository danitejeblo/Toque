// ChampinAudio Volta · portada de la família (targeta del PDF); «Més» obre l'editor complet
#pragma once
#include "ChampinCardEditor.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"

class VoltaCardEditor : public champin::CardEditor
{
public:
    explicit VoltaCardEditor (VoltaProcessor& p) : champin::CardEditor (p, &p.apvts, make (p)) {}

private:
    static champin::CardConfig make (VoltaProcessor& p)
    {
        champin::CardConfig c;
        c.name = "volta"; c.hex = "#1E3F8F"; c.pal = champin::palettes::volta(); c.live = champin::LiveStyle::volta;
        c.subtitle = { "Cambres reals", "Cámaras reales", "Real chambers" };
        c.description = { "Reverb de cambres reals: 51 espais per triar, amb el micro i l'altaveu que mous sobre el plànol.",
                          "Reverb de cámaras reales: 51 espacios para elegir, con el micro y el altavoz que mueves sobre el plano.",
                          "Real chamber reverb: 51 spaces to choose from, with the mic and speaker you move around the floor plan." };
        c.knobs[0] = { volta::ids::sala,  { "Sala", "Sala", "Room" } };
        c.knobs[1] = { volta::ids::micX,  { "Distància", "Distancia", "Distance" } };
        c.knobs[2] = { volta::ids::durada,{ "Cua", "Cola", "Tail" } };
        c.knobs[3] = { volta::ids::mix,   { "Mescla", "Mezcla", "Mix" } };
        c.presetNames = [&p] (champin::Lang) { juce::StringArray s; for (int i = 0; i < p.getNumPrograms(); ++i) s.add (p.getProgramName (i)); return s; };
        c.getPreset = [&p] { return p.getCurrentProgram(); };
        c.setPreset = [&p] (int i) { p.setCurrentProgram (i); p.updateHostDisplay(); };
        c.getLang = [] { return (champin::Lang) juce::jlimit (0, 2, VoltaProcessor::getLanguage()); };
        c.setLang = [] (champin::Lang l) { VoltaProcessor::setLanguage ((int) l); };
        c.level = [&p] { return juce::jlimit (0.0f, 1.0f, (p.getVuLevelDb() + 60.0f) / 60.0f); };
        c.makeMore = [&p] { return std::make_unique<VoltaEditor> (p); };
        return c;
    }
};
