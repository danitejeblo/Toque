// ChampinAudio Blau · portada de la família (targeta del PDF); «Més» obre la cadena completa
#pragma once
#include "../../ChampinShared/ChampinCardEditor.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"

class BlauCardEditor : public champin::CardEditor
{
public:
    explicit BlauCardEditor (BlauProcessor& p) : champin::CardEditor (p, &p.apvts, make (p)) {}

private:
    static champin::CardConfig make (BlauProcessor& p)
    {
        champin::CardConfig c;
        c.name = "blau"; c.hex = "#2446D8"; c.pal = champin::palettes::blau(); c.live = champin::LiveStyle::blau;
        c.subtitle = { "Cadena de guitarra jazz", "Cadena de guitarra jazz", "Jazz guitar chain" };
        c.description = { "Cadena de guitarra jazz: tretze guitarristes, cinquanta sons, de Freddie Green a Julian Lage.",
                          "Cadena de guitarra jazz: trece guitarristas, cincuenta sonidos, de Freddie Green a Julian Lage.",
                          "Jazz guitar chain: thirteen guitarists, fifty sounds, from Freddie Green to Julian Lage." };
        c.knobs[0] = { "tone",     { "To", "Tono", "Tone" } };
        c.knobs[1] = { "gain",     { "Ampli", "Ampli", "Amp" } };
        c.knobs[2] = { "room",     { "Sala", "Sala", "Room" } };
        c.knobs[3] = { "ambience", { "Mescla", "Mezcla", "Mix" } };
        c.presetNames = [&p] (champin::Lang) { juce::StringArray s; for (int i = 0; i < p.getNumPrograms(); ++i) s.add (p.getProgramName (i).replace (" - ", juce::String::fromUTF8 (" · "))); return s; };
        c.getPreset = [&p] { return p.getCurrentProgram(); };
        c.setPreset = [&p] (int i) { p.setCurrentProgram (i); p.updateHostDisplay(); };
        c.getLang = [&p] { return p.lang; };
        c.setLang = [&p] (champin::Lang l) { p.lang = l; };
        c.level = [&p] { return juce::jlimit (0.0f, 1.0f, (p.outDb.load() + 60.0f) / 60.0f); };
        c.makeMore = [&p] { return std::make_unique<BlauEditor> (p); };
        return c;
    }
};
