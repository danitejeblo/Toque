// Prova del plugin Veu sencer: presets, ESCOLTA, A/B, estat i captures de la interfície
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String outDir = argc > 1 ? argv[1] : ".";
    int fails = 0; const double fs = 48000;
    juce::Random rnd (5);
    auto voice = [&] (juce::AudioBuffer<float>& b, long t0)
    { for (int i = 0; i < b.getNumSamples(); ++i) { double t = (t0 + i) / fs, env = std::fmod (t, 2.5) < 1.9 ? 1 : 0; double v = 0;
        for (int h = 1; h < 20; ++h) v += std::sin (2 * juce::MathConstants<double>::pi * 150.0 * h * t) / (h * h);
        v = 0.2 * env * v + (std::fmod (t, 0.75) < 0.08 ? 0.05 * (rnd.nextFloat() * 2 - 1) : 0.0);
        for (int c = 0; c < b.getNumChannels(); ++c) b.setSample (c, i, (float) v); } };
    VeuProcessor p; p.setPlayConfigDetails (2, 2, fs, 512); p.prepareToPlay (fs, 512);
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi; long t = 0;
    // tots els presets: res de NaN ni pics
    for (int k = 0; k < p.getNumPrograms(); ++k)
    {
        p.setCurrentProgram (k); float pk = 0;
        for (int b = 0; b < 200; ++b) { voice (buf, t); t += 512; p.processBlock (buf, midi); pk = std::max (pk, buf.getMagnitude (0, 512)); if (! std::isfinite (pk)) break; }
        if (! std::isfinite (pk) || pk > 0.95f) { ++fails; std::printf ("preset %s: pic %.2f\n", p.getProgramName (k).toRawUTF8(), pk); }
    }
    std::printf ("presets provats: %d\n", p.getNumPrograms());
    // ESCOLTA
    p.setCurrentProgram (0); p.startListening();
    for (int b = 0; b < (int) (fs * 20 / 512); ++b) { voice (buf, t); t += 512; p.processBlock (buf, midi); }
    bool ok = p.finishListening(); std::printf ("ESCOLTA: %s (guany %.1f)\n", ok ? "proposta" : "res", p.lastResult.suggested.inGain); if (! ok) ++fails;
    // A/B al mateix volum
    double wet = 0, dry = 0;
    for (int b = 0; b < 300; ++b) { voice (buf, t); t += 512; p.processBlock (buf, midi); if (b > 150) wet += buf.getRMSLevel (0, 0, 512); }
    p.abOriginal = true;
    for (int b = 0; b < 300; ++b) { voice (buf, t); t += 512; p.processBlock (buf, midi); if (b > 150) dry += buf.getRMSLevel (0, 0, 512); }
    p.abOriginal = false;
    float diff = (float) (20 * std::log10 (dry / wet)); std::printf ("A/B: diferència de volum %.2f dB\n", diff); if (std::abs (diff) > 1.0f) ++fails;
    // CPU
    { auto t0 = juce::Time::getMillisecondCounterHiRes(); p.setCurrentProgram (35);
      for (int b = 0; b < (int) (fs * 10 / 512); ++b) { voice (buf, t); t += 512; p.processBlock (buf, midi); }
      double ms = juce::Time::getMillisecondCounterHiRes() - t0; std::printf ("CPU: 10 s en %.0f ms (%.0fx temps real)\n", ms, 10000 / ms); }
    // estat
    p.setCurrentProgram (12); p.lang = champin::Lang::es; juce::MemoryBlock mb; p.getStateInformation (mb);
    VeuProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    if (q.getCurrentProgram() != 12 || q.lang != champin::Lang::es) { ++fails; std::printf ("estat\n"); }
    // captures
    for (int pass = 0; pass < 3; ++pass)
    {
        p.lang = pass == 2 ? champin::Lang::en : champin::Lang::ca;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto* ve = dynamic_cast<VeuEditor*> (ed.get());
        p.lang = pass == 2 ? champin::Lang::en : champin::Lang::ca;
        for (int b = 0; b < 40; ++b) { voice (buf, t); t += 512; p.processBlock (buf, midi); juce::MessageManager::getInstance()->runDispatchLoopUntil (20); }
        if (pass >= 1) { ve->showDetail (pass == 1 ? veu::mComp : veu::mEspai); juce::MessageManager::getInstance()->runDispatchLoopUntil (50); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (outDir + "/veu-" + juce::String (pass) + ".png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    }
    std::printf (fails ? "HI HA ERRORS (%d)\n" : "TOT CORRECTE\n", fails);
    return fails;
}
