#include <cstdlib>
// ChampinAudio Paella — prova del plugin sencer (processador + interfície) sense DAW
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static int failures = 0;
static void check (bool ok, const juce::String& what, double v)
{
    std::printf ("%s  %-60s %.3f\n", ok ? "OK  " : "FALLA", what.toRawUTF8(), v);
    if (! ok) ++failures;
}

static void setP (PaellaProcessor& p, const char* id, float v)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const double fs = 48000; const int block = 512;

    // 1. Latència real = declarada, a les tres qualitats
    for (int q = 0; q < 3; ++q)
    {
        PaellaProcessor p;
        setP (p, "quality", (float) q); setP (p, "coccio", 0); setP (p, "mono", 30); setP (p, "hpf", 10);
        p.prepareToPlay (fs, block);
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
        std::vector<float> outL;
        for (int b = 0; b < 16; ++b)
        {
            buf.clear();
            if (b == 2) { buf.setSample (0, 10, 0.5f); buf.setSample (1, 10, 0.5f); }
            p.processBlock (buf, midi);
            for (int i = 0; i < block; ++i) outL.push_back (buf.getSample (0, i));
        }
        size_t at = 0; for (size_t i = 0; i < outL.size(); ++i) if (std::abs (outL[i]) > std::abs (outL[at])) at = i;
        const int real = (int) at - (2 * block + 10);
        check (std::abs (real - p.getLatencySamples()) <= 1, "Latencia " + juce::String (1 << q) + "x: real vs declarada (" + juce::String (p.getLatencySamples()) + ")", real);
    }

    // 2. Bypass (Apagar el foc) = senyal sec retardat exactament
    {
        PaellaProcessor p; setP (p, "foc", 1); p.prepareToPlay (fs, block);
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
        juce::Random rnd (3); std::vector<float> in, out;
        for (int b = 0; b < 20; ++b)
        {
            for (int i = 0; i < block; ++i) { const float v = rnd.nextFloat() * 0.5f - 0.25f; buf.setSample (0, i, v); buf.setSample (1, i, v); in.push_back (v); }
            p.processBlock (buf, midi);
            for (int i = 0; i < block; ++i) out.push_back (buf.getSample (0, i));
        }
        const int L = p.getLatencySamples(); double err = 0;
        for (size_t i = 4000; i < out.size(); ++i) err = std::max (err, (double) std::abs (out[i] - in[i - (size_t) L]));
        check (err < 1e-6, "Apagar el foc: el so passa tal qual (error maxim)", err);
    }

    // 3. Receptes: Amb xoriço apaga, una altra torna a encendre
    {
        PaellaProcessor p; p.prepareToPlay (fs, block);
        p.setCurrentProgram (8);
        const bool x1 = p.isXorico();
        p.setCurrentProgram (2);
        const bool x2 = p.isXorico();
        const float soc = p.apvts.getRawParameterValue ("soc")->load();
        check (x1 && ! x2 && std::abs (soc - 50.f) < 0.01f, "Receptes: xorico s'encen i s'apaga; Arros negre = Socarrat 50 %", soc);

        // estat guardat i recuperat
        p.setCurrentProgram (8);
        juce::MemoryBlock mb; p.getStateInformation (mb);
        PaellaProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        check (q.isXorico() && q.getCurrentProgram() == 8, "Estat: el projecte recorda la recepta", q.getCurrentProgram());
    }

    // 4. Màster fort: el sostre es respecta passant pel plugin sencer (2x)
    {
        PaellaProcessor p; setP (p, "empenta", 10); setP (p, "coccio", 70); p.prepareToPlay (fs, block);
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi; juce::Random rnd (9);
        double pk = 0; double lp = 0;
        for (int b = 0; b < 300; ++b)
        {
            for (int i = 0; i < block; ++i)
            {
                lp += 0.08 * ((rnd.nextFloat() * 2 - 1) - lp);
                const double t = (b * block + i) / fs;
                const float v = (float) (0.6 * lp + 0.3 * std::sin (2 * juce::MathConstants<double>::pi * 60 * t));
                buf.setSample (0, i, v); buf.setSample (1, i, v * 0.8f);
            }
            p.processBlock (buf, midi);
            if (b > 20) pk = std::max ({ pk, (double) buf.getMagnitude (0, 0, block), (double) buf.getMagnitude (1, 0, block) });
        }
        check (juce::Decibels::gainToDecibels (pk) <= -1.0 + 1e-4, "Plugin sencer: pic de sortida <= -1 dBTP", juce::Decibels::gainToDecibels (pk));
        check (p.engine.mLufsI.load() > -30, "Mesura LUFS integrats en marxa", p.engine.mLufsI.load());
    }

    // 5. Interfície: es crea, es dibuixa i en desa una captura
    {
        PaellaProcessor p; p.prepareToPlay (fs, block);
        setP (p, "llimona", argc > 2 ? 1.f : 0.f);
        if (argc > 3) setP (p, "coccio", (float) juce::String (argv[3]).getDoubleValue());
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setBounds (0, 0, ed->getWidth(), ed->getHeight());
        // fem sonar una mica perquè l'arròs es torri
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi; juce::Random rnd (5);
        for (int b = 0; b < 200; ++b)
        {
            for (int i = 0; i < block; ++i) { const float v = (rnd.nextFloat() * 2 - 1) * 0.4f; buf.setSample (0, i, v); buf.setSample (1, i, v); }
            p.processBlock (buf, midi);
            if (b % 4 == 0) juce::MessageManager::getInstance()->runDispatchLoopUntil (35);
        }
        if (std::getenv ("PAELLA_MES"))
            for (auto* c : ed->getChildren())
                if (auto* tb = dynamic_cast<juce::TextButton*> (c))
                    if (tb->getButtonText() == juce::String::fromUTF8 (u8"Més")) { tb->setToggleState (true, juce::sendNotificationSync); tb->onClick(); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.f);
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
