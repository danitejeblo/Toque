// Prova del plugin sencer: processa àudio, desa/recupera estat i fa captures de la interfície
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String outDir = argc > 1 ? argv[1] : ".";
    int fails = 0;

    OrellaProcessor p;
    p.setPlayConfigDetails (2, 2, 48000, 512);
    p.prepareToPlay (48000, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    for (int hp = 0; hp < 4; ++hp)
    {
        p.apvts.getParameter ("hp")->setValueNotifyingHost (hp / 3.f);
        for (int b = 0; b < 100; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                buf.setSample (0, i, 0.5f * std::sin (0.07f * (b * 512 + i)));
                buf.setSample (1, i, 0.5f * std::sin (0.11f * (b * 512 + i)));
            }
            p.processBlock (buf, midi);
        }
        if (! std::isfinite (buf.getMagnitude (0, 512))) { ++fails; std::printf ("NaN hp=%d\n", hp); }
    }
    // Bypass en exportar: amb renderització offline el so ha de quedar idèntic
    p.setNonRealtime (true);
    for (int i = 0; i < 512; ++i) buf.setSample (0, i, 0.3f), buf.setSample (1, i, -0.3f);
    p.processBlock (buf, midi);
    if (std::abs (buf.getSample (0, 100) - 0.3f) > 1e-6f) { ++fails; std::printf ("render bypass\n"); }
    p.setNonRealtime (false);

    // Estat
    p.apvts.getParameter ("bass")->setValueNotifyingHost (0.25f);
    juce::MemoryBlock mb; p.getStateInformation (mb);
    OrellaProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    if (std::abs (q.apvts.getRawParameterValue ("bass")->load() - p.apvts.getRawParameterValue ("bass")->load()) > 1e-4f)
    { ++fails; std::printf ("estat\n"); }

    // Captures
    for (int hp : { 0, 2 })
    for (int lang : { 0, 1 })
    {
        OrellaProcessor s;
        s.apvts.getParameter ("hp")->setValueNotifyingHost (hp / 3.f);
        s.setLanguage (lang);
        s.setPlayConfigDetails (2, 2, 48000, 512);
        s.prepareToPlay (48000, 512);
        juce::Random rnd (7);
        float pk = 0;
        for (int b2 = 0; b2 < 40; ++b2)
        {
            for (int i = 0; i < 512; ++i)
            {
                // soroll amb pendent de -3 dB/oct (aprox. a música) + una mica de greu
                const float w = rnd.nextFloat() * 2 - 1;
                pk = 0.985f * pk + 0.06f * w;
                const float v = 0.25f * pk + 0.03f * w + 0.15f * std::sin (0.013f * (b2 * 512 + i));
                buf.setSample (0, i, v); buf.setSample (1, i, v * 0.9f);
            }
            s.processBlock (buf, midi);
        }
        std::unique_ptr<juce::AudioProcessorEditor> ed (s.createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (outDir + "/orella_hp" + juce::String (hp) + "_l" + juce::String (lang) + ".png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat().writeImageToStream (img, os);
    }
    std::printf (fails ? "%d FALLADES\n" : "OK\n", fails);
    return fails;
}
