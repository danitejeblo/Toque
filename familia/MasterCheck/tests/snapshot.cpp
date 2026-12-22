// Render de la interfaz con audio sintetico, para revisar el layout sin DAW
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <random>

static void synth (juce::AudioBuffer<float>& b, double fs, double t0, double brightness, double width, std::mt19937& g)
{
    std::normal_distribution<float> nd;
    static float p[2][3] {};
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double t = t0 + i / fs;
        const double beat = std::fmod (t, 0.5);
        const double kick = std::sin (2 * M_PI * (50 + 80 * std::exp (-beat * 30)) * beat) * std::exp (-beat * 9) * 0.6;
        const double section = (std::fmod (t, 16.0) < 8.0) ? 0.6 : 1.0;  // estrofa / estribillo
        const float c = nd (g);
        for (int ch = 0; ch < 2; ++ch)
        {
            const float w = (float) ((1 - width) * c + width * nd (g));
            p[ch][0] = 0.97f * p[ch][0] + 0.03f * w;  // graves-medios
            p[ch][1] = 0.6f * p[ch][1] + 0.4f * w;
            const float hiss = w - p[ch][1];
            double x = kick + section * (0.9 * p[ch][0] * 3 + 0.25 * p[ch][1] + brightness * 0.12 * hiss);
            if (std::fmod (t, 7.0) > 3.0 && std::fmod (t, 7.0) < 3.12) x += 0.5 * std::sin (2 * M_PI * 7200 * t);   // "eses"
            if (t > 20 && t < 23) x += (ch == 0 ? 0.6 : -0.6) * std::sin (2 * M_PI * 900 * t);                       // fase
            float y = (float) std::tanh (x * 1.4) * 0.85f;
            if (t > 30 && t < 32) y = juce::jlimit (-0.8f, 0.8f, y * 2.0f);                                          // recorte
            if (t < 1.5 || (t > 38 && t < 38.5)) y = 0.0f;                                                             // silencio / corte
            b.setSample (ch, i, y);
        }
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const double fs = 48000;
    std::mt19937 g (3);

    // archivo de referencia (mas brillante)
    juce::File refFile = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("mc_ref.wav");
    {
        refFile.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (refFile), fs, 2, 24, {}, 0));
        juce::AudioBuffer<float> b (2, 4800);
        for (int k = 0; k < 300; ++k) { synth (b, fs, k * 0.1, 2.0, 0.45, g); w->writeFromAudioSampleBuffer (b, 0, 4800); }
    }

    MasterCheckProcessor proc;
    proc.setPlayConfigDetails (2, 2, fs, 512);
    proc.prepareToPlay (fs, 512);
    proc.loadReferenceFiles (juce::Array<juce::File> { refFile }, {});

    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    const double seconds = argc > 1 ? juce::String (argv[1]).getDoubleValue() : 45.0;
    for (int k = 0; k < (int) (seconds * fs / 512); ++k)
    {
        synth (buf, fs, k * 512 / fs, 0.8, 0.35, g);
        proc.processBlock (buf, midi);
        if (k % 64 == 0) juce::Thread::sleep (1);
    }
    for (int i = 0; i < 100 && proc.refStatus.load() == 1; ++i) juce::Thread::sleep (50);
    juce::Thread::sleep (400);

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    if (auto* e = dynamic_cast<MasterCheckEditor*> (ed.get()))
    {
        e->refreshNow();
        e->setHoverForTest ({ 12 + 40 + 330, 520 });
        if (argc > 3) e->openAdvice (argc > 4 ? juce::String (argv[4]).getIntValue() : -1);
    }
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
    juce::File out (argc > 2 ? argv[2] : "/tmp/mastercheck.png");
    out.deleteFile();
    juce::FileOutputStream os (out);
    juce::PNGImageFormat().writeImageToStream (img, os);
    mc::Results r; proc.getSnapshot (r);
    printf ("I=%.2f TP=%.2f LRA=%.2f PLR=%.2f corr=%.2f clip=%d refStatus=%d\n", r.integrated, r.truePeakMax, r.lra, r.plr, r.corrLong, r.clipEvents, proc.refStatus.load());
    ed.reset();
    proc.releaseResources();
    return 0;
}
