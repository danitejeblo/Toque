// Prova del plugin sencer: processa una guitarra, ESCOLTA, estat i captures
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String outDir = argc > 1 ? argv[1] : ".";
    int fails = 0;
    const double fs = 48000;
    juce::Random rnd (3);

    // senyal semblant a guitarra: tons harmònics amb atac i soroll
    auto makeBlock = [&] (juce::AudioBuffer<float>& b, long t0)
    {
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = (t0 + i) / fs;
            const double ph = std::fmod (t, 0.5);
            const double env = std::exp (-ph * 5.0);
            double v = 0;
            for (int h = 1; h < 12; ++h) v += std::sin (2 * juce::MathConstants<double>::pi * 110.0 * h * t) / h;
            v = 0.2 * env * v + 0.01 * env * (rnd.nextFloat() * 2 - 1) + 0.08 * std::sin (2 * juce::MathConstants<double>::pi * 185 * t) * env;
            b.setSample (0, i, (float) v);
            if (b.getNumChannels() > 1) b.setSample (1, i, (float) v);
        }
    };

    FustaProcessor p;
    p.setPlayConfigDetails (1, 2, fs, 512);
    p.prepareToPlay (fs, 512);
    p.startListening();
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    long t = 0;
    for (int b = 0; b < (int) (fs * 16 / 512); ++b)
    {
        makeBlock (buf, t); t += 512;
        p.processBlock (buf, midi);
        if (! std::isfinite (buf.getMagnitude (0, 512))) { ++fails; std::printf ("NaN\n"); break; }
        if (b % 40 == 0) juce::MessageManager::getInstance()->runDispatchLoopUntil (1);
    }
    juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
    std::printf ("escolta: estat %d, progres %.2f, diag %d\n", p.getListenState(), p.getListenProgress(), (int) p.getDiagnosis().valid);
    if (p.getListenState() != FustaProcessor::Done) { ++fails; std::printf ("ESCOLTA no acaba\n"); }

    // rendiment: quantes vegades més ràpid que temps real
    {
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        const int blocks = (int) (fs * 10 / 512);
        for (int b = 0; b < blocks; ++b) { makeBlock (buf, t); t += 512; p.processBlock (buf, midi); }
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::printf ("CPU: 10 s d'audio en %.0f ms (%.0fx temps real)\n", ms, 10000.0 / ms);
    }

    // estat
    juce::MemoryBlock mb; p.getStateInformation (mb);
    FustaProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    if (! q.getDiagnosis().valid || q.getListenState() != FustaProcessor::Done) { ++fails; std::printf ("estat\n"); }

    // captures
    for (int lang : { 0, 2 })
    {
        p.language = lang;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        for (int b = 0; b < 30; ++b) { makeBlock (buf, t); t += 512; p.processBlock (buf, midi); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (outDir + "/fusta_l" + juce::String (lang) + ".png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat().writeImageToStream (img, os);
    }
    std::printf (fails ? "%d FALLADES\n" : "OK\n", fails);
    return fails;
}
