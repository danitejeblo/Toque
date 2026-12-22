// ChampinAudio Blau — prova del plugin sencer (processador + interfície) sense DAW
// Ús: BlauTest [captura.png] [preset] [mòdul]
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static int failures = 0;
static void check (bool ok, const juce::String& what, double v)
{
    std::printf ("%s  %-60s %.3f\n", ok ? "OK  " : "FALLA", what.toRawUTF8(), v);
    if (! ok) ++failures;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const double fs = 48000; const int block = 512;

    // 1. Tots els presets passen pel plugin sencer: so sense NaN, entrada mono i estèreo
    {
        BlauProcessor p; p.prepareToPlay (fs, block);
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi; juce::Random rnd (4);
        bool ok = true; double pk = 0;
        for (int pr = 0; pr < p.getNumPrograms(); ++pr)
        {
            p.setCurrentProgram (pr);
            for (int b = 0; b < 20; ++b)
            {
                for (int i = 0; i < block; ++i) { const float v = (rnd.nextFloat() * 2 - 1) * 0.2f; buf.setSample (0, i, v); buf.setSample (1, i, v); }
                p.processBlock (buf, midi);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) { const float v = buf.getSample (c, i); if (! std::isfinite (v)) ok = false; pk = std::max (pk, (double) std::abs (v)); }
            }
        }
        check (ok && pk <= 1.0, "Els 50 presets pel plugin sencer: sense NaN, pic <= 0 dBFS", pk);
    }

    // 2. Preset: es carrega, es marca com a modificat quan toques un knob, i l'estat es recorda
    {
        BlauProcessor p; p.setCurrentProgram (8);
        const bool clean = ! p.isModified();
        p.setParam ("gain", 0.9f);
        const bool mod = p.isModified();
        p.lang = champin::Lang::es;
        juce::MemoryBlock mb; p.getStateInformation (mb);
        BlauProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        const float g = q.apvts.getRawParameterValue ("gain")->load();
        check (clean && mod, "Preset carregat net; modificat en tocar el guany", mod);
        check (q.getCurrentProgram() == 8 && std::abs (g - 0.9f) < 1e-4 && q.lang == champin::Lang::es, "Estat: el projecte recorda variant, knobs i idioma", q.getCurrentProgram());
        check (p.getProgramName (8).startsWith ("Wes Montgomery"), "Nom del preset per a Logic: " + p.getProgramName (8), 0);
    }

    // 3. Interfície: es crea, es dibuixa i en desa una captura
    {
        BlauProcessor p; p.prepareToPlay (fs, block);
        if (argc > 2) p.setCurrentProgram (juce::String (argv[2]).getIntValue());
        if (argc > 4) p.lang = (champin::Lang) juce::String (argv[4]).getIntValue();
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setBounds (0, 0, ed->getWidth(), ed->getHeight());
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi; juce::Random rnd (5);
        for (int b = 0; b < 60; ++b)
        {
            for (int i = 0; i < block; ++i) { const float v = (rnd.nextFloat() * 2 - 1) * 0.3f; buf.setSample (0, i, v); buf.setSample (1, i, v); }
            p.processBlock (buf, midi);
            if (b % 4 == 0) juce::MessageManager::getInstance()->runDispatchLoopUntil (35);
        }
        if (argc > 3 && juce::String (argv[3]).getIntValue() >= 0)
        {
            if (auto* e = dynamic_cast<BlauEditor*> (ed.get())) e->openModule (juce::String (argv[3]).getIntValue());
            juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
        }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f);
        check (img.isValid(), "Interficie: captura feta (amplada)", img.getWidth());
        if (argc > 1)
        {
            juce::File f { juce::String (argv[1]) };
            f.deleteFile();
            juce::FileOutputStream os (f);
            juce::PNGImageFormat().writeImageToStream (img, os);
        }
    }

    std::printf ("\n%s\n", failures == 0 ? "Totes les proves del plugin han passat." : "HI HA PROVES QUE FALLEN.");
    return failures == 0 ? 0 : 1;
}
