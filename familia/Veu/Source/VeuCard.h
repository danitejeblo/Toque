// ChampinAudio Veu · portada de la família (targeta del PDF); «Més» obre la cadena completa
#pragma once
#include "../../ChampinShared/ChampinCardEditor.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"

class VeuCardEditor : public champin::CardEditor
{
public:
    explicit VeuCardEditor (VeuProcessor& p) : champin::CardEditor (p, &p.apvts, make (p)) {}

private:
    static champin::CardConfig make (VeuProcessor& p)
    {
        champin::CardConfig c;
        c.name = "veu"; c.hex = "#D4145E"; c.pal = champin::palettes::veu(); c.live = champin::LiveStyle::veu;
        c.subtitle = { "Cadena de veu", "Cadena de voz", "Vocal chain" };
        c.description = { "Cadena de veu completa: escolta la presa i proposa neteja, de-esser, compressió i color.",
                          "Cadena de voz completa: escucha la toma y propone limpieza, de-esser, compresión y color.",
                          "Complete vocal chain: it listens to the take and suggests cleanup, de-essing, compression and colour." };
        c.knobs[0] = { "m_clean", { "Neteja", "Limpieza", "Clean" } };
        c.knobs[1] = { "m_comp",  { "Compressió", "Compresión", "Compression" } };
        c.knobs[2] = { "m_color", { "Color", "Color", "Colour" } };
        c.knobs[3] = { "m_space", { "Espai", "Espacio", "Space" } };
        c.presetNames = [&p] (champin::Lang) { juce::StringArray s; for (int i = 0; i < p.getNumPrograms(); ++i) s.add (p.presetName (i)); return s; };
        c.getPreset = [&p] { return p.getCurrentProgram(); };
        c.setPreset = [&p] (int i) { p.setCurrentProgram (i); p.updateHostDisplay(); };
        c.setAB = [&p] (bool on) { p.abOriginal = on; };
        c.getAB = [&p] { return p.abOriginal.load(); };
        c.abTip = { "Compara amb la veu original, al mateix volum", "Compara con la voz original, al mismo volumen", "Compare with the original voice, level-matched" };
        c.getLang = [&p] { return p.lang; };
        c.setLang = [&p] (champin::Lang l) { p.lang = l; };
        c.level = [&p] { return juce::jlimit (0.0f, 1.0f, (p.engine.meterOut + 50.0f) / 50.0f); };
        c.actionLabel = { "ESCOLTA", "ESCUCHA", "LISTEN" };
        c.onAction = [&p] { if (! p.isListening()) p.startListening(); else p.finishListening(); };
        c.actionOn = [&p] { return p.isListening(); };
        c.status = [&p] (champin::Lang L)
        {
            if (p.isListening())
            {
                if (p.listenedSeconds() > 40) p.finishListening();
                return (L == champin::Lang::ca ? juce::String::fromUTF8 ("Escoltant… ") : L == champin::Lang::es ? juce::String::fromUTF8 ("Escuchando… ") : juce::String ("Listening… "))
                       + juce::String (p.listenedSeconds(), 0) + " s";
            }
            if (p.fitState.load() == 1)
                return champin::tr ({ "Fes sonar la veu: el volum del preset s'hi ajustarà sol", "Haz sonar la voz: el volumen del preset se ajustará solo", "Play the vocal: the preset level will adjust to it" }, L);
            if (p.fitState.load() == 2)
                return champin::tr ({ "Volum ajustat a la teva veu", "Volumen ajustado a tu voz", "Level matched to your vocal" }, L);
            return juce::String();
        };
        c.makeMore = [&p] { return std::make_unique<VeuEditor> (p); };
        return c;
    }
};
