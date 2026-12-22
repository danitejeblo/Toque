// ChampinAudio Traca · portada de la família (targeta del PDF); «Més» obre l'editor complet
#pragma once
#include "../../ChampinShared/ChampinCardEditor.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"

class TracaCardEditor : public champin::CardEditor
{
public:
    explicit TracaCardEditor (TracaProcessor& p) : champin::CardEditor (p, &p.apvts, make (p)) {}

private:
    static champin::CardConfig make (TracaProcessor& p)
    {
        champin::CardConfig c;
        c.name = "traca"; c.hex = "#D9FF3F"; c.pal = champin::palettes::traca(); c.live = champin::LiveStyle::traca;
        c.subtitle = { "Sinte de frases", "Sinte de frases", "Phrase synth" };
        c.description = { "Sinte de frases: toques una tecla i sona una frase sencera, de l'electro a la rumba.",
                          "Sinte de frases: tocas una tecla y suena una frase entera, del electro a la rumba.",
                          "Phrase synth: play one key and a whole phrase plays, from electro to rumba." };
        c.knobs[0] = { "cos",      { "Cos", "Cuerpo", "Body" } };
        c.knobs[1] = { "brillo",   { "Brillo", "Brillo", "Bright" } };
        c.knobs[2] = { "moviment", { "Moviment", "Movimiento", "Motion" } };
        c.knobs[3] = { "espai",    { "Espai", "Espacio", "Space" } };
        c.presetNames = [&p] (champin::Lang) { juce::StringArray s; for (int i = 0; i < p.getNumPrograms(); ++i) s.add (p.getProgramName (i)); return s; };
        c.getPreset = [&p] { return p.getCurrentProgram(); };
        c.setPreset = [&p] (int i) { p.setCurrentProgram (i); p.updateHostDisplay(); };
        c.getLang = [&p] { return p.lang; };
        c.setLang = [&p] (champin::Lang l) { p.lang = l; };
        c.step = [&p] { return p.engine.currentStep; };
        c.level = [&p] { return p.engine.currentStep >= 0 ? 0.8f : 0.0f; };
        c.status = [&p] (champin::Lang L)
        {
            const juce::String ch (p.engine.chordText);
            if (ch.isEmpty())
                return L == champin::Lang::ca ? juce::String::fromUTF8 ("Toca un acord entre C2 i B3; de C1 a B1 tries la frase.")
                     : L == champin::Lang::es ? juce::String::fromUTF8 ("Toca un acorde entre C2 y B3; de C1 a B1 eliges la frase.")
                                              : juce::String ("Play a chord between C2 and B3; C1 to B1 picks the phrase.");
            return (L == champin::Lang::en ? juce::String ("Chord: ") : L == champin::Lang::es ? juce::String ("Acorde: ") : juce::String ("Acord: ")) + ch;
        };
        c.makeMore = [&p] { return std::make_unique<TracaEditor> (p); };
        return c;
    }
};
