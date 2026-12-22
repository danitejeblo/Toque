#include "../Source/PluginEditor.h"
// Proves fora de línia: estabilitat, durada real i nivell de cada cambra i preset
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include <chrono>

using namespace volta;

static void setP (VoltaProcessor& p, const char* id, float v) { p.setParam (id, v); }

struct TResult { bool finite = true; float peak = 0, rms = 0, t30 = 0; };

static TResult runImpulse (VoltaProcessor& proc, double fs, float seconds)
{
    const int block = 512;
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    std::vector<float> out;
    const int total = (int) (seconds * fs);
    // escalfament perquè apliqui la configuració
    for (int k = 0; k < 8; ++k) { buf.clear(); proc.processBlock (buf, midi); }
    for (int pos = 0; pos < total; pos += block)
    {
        buf.clear();
        if (pos == 0) { buf.setSample (0, 0, 1.0f); buf.setSample (1, 0, 1.0f); }
        proc.processBlock (buf, midi);
        for (int i = 0; i < block; ++i) out.push_back (0.5f * (buf.getSample (0, i) + buf.getSample (1, i)));
    }
    TResult r;
    double e = 0;
    for (float v : out) { if (! std::isfinite (v)) r.finite = false; r.peak = std::max (r.peak, std::abs (v)); e += (double) v * v; }
    // corba de Schroeder
    std::vector<double> edc (out.size());
    double acc = 0;
    for (int i = (int) out.size() - 1; i >= 0; --i) { acc += (double) out[(size_t) i] * out[(size_t) i]; edc[(size_t) i] = acc; }
    const double e0 = edc[0] + 1e-30;
    int i5 = -1, i35 = -1;
    for (size_t i = 0; i < edc.size(); ++i)
    {
        const double db = 10 * std::log10 (edc[i] / e0 + 1e-30);
        if (i5 < 0 && db <= -5) i5 = (int) i;
        if (i35 < 0 && db <= -35) { i35 = (int) i; break; }
    }
    r.t30 = (i5 >= 0 && i35 > i5) ? (float) ((i35 - i5) / fs * 2.0) : -1.0f;
    return r;
}

static TResult runNoise (VoltaProcessor& proc, double fs, float seconds, juce::Random& rng)
{
    const int block = 512;
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    const int total = (int) (seconds * fs);
    TResult r; double e = 0; int cnt = 0;
    for (int pos = 0; pos < total; pos += block)
    {
        for (int i = 0; i < block; ++i)
        {
            const float v = (rng.nextFloat() * 2 - 1) * 0.43f;   // ~ -12 dBFS RMS
            buf.setSample (0, i, v); buf.setSample (1, i, v);
        }
        proc.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < block; ++i)
            {
                const float v = buf.getSample (c, i);
                if (! std::isfinite (v)) r.finite = false;
                r.peak = std::max (r.peak, std::abs (v));
                if (pos > total / 2) { e += (double) v * v; ++cnt; }
            }
    }
    r.rms = (float) std::sqrt (e / std::max (1, cnt));
    return r;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc > 2 && juce::String (argv[1]) == "snapshot")
    {
        VoltaProcessor proc;
        proc.prepareToPlay (48000, 512);
        const int preset = argc > 3 ? juce::String (argv[3]).getIntValue() : 0;
        const int langArg = argc > 4 ? juce::String (argv[4]).getIntValue() : 0;
        VoltaProcessor::setLanguage (langArg);
        proc.setCurrentProgram (preset);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        if (std::getenv ("VOLTA_DEMO") != nullptr)
            for (auto* c : ed->getChildren())
                if (auto* pv = dynamic_cast<volta::PlanView*> (c))
                    for (int i = 0; i < 40; ++i) pv->tick (i % 12 < 2 ? -1.0f : -30.0f);
        juce::Image img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat().writeImageToStream (img, os);
        printf ("snapshot %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }
    if (argc > 1 && juce::String (argv[1]) == "edat")
    {
        // L'Edat al màxim: amb so hi ha soroll de cinta; sense so, al cap d'uns segons, silenci
        const double sr = 48000.0;
        int fails = 0;
        for (int sala : { 2, 13, 20 })
        {
            VoltaProcessor proc;
            proc.setPlayConfigDetails (2, 2, sr, 512);
            proc.prepareToPlay (sr, 512);
            proc.selectSala (sala);
            proc.setParam (ids::edat, 1.0f);
            proc.setParam (ids::mix, 100.0f);
            proc.setParam (ids::ambient, 0.0f);
            juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
            auto rmsDb = [&] { double e = 0; for (int i = 0; i < 512; ++i) e += buf.getSample (0, i) * buf.getSample (0, i); return 10 * std::log10 (e / 512 + 1e-20); };
            // 1) silenci des del principi
            double silentStart = -200;
            for (int b = 0; b < 200; ++b) { buf.clear(); proc.processBlock (buf, midi); if (b > 100) silentStart = std::max (silentStart, rmsDb()); }
            // 2) 2 s de so i després silenci fins a 20 s
            double during = -200, after = -200;
            for (int b = 0; b < (int) (20 * sr / 512); ++b)
            {
                buf.clear();
                if (b < (int) (2 * sr / 512)) for (int i = 0; i < 512; ++i) { const float v = 0.3f * std::sin (0.05f * (b * 512 + i)); buf.setSample (0, i, v); buf.setSample (1, i, v); }
                proc.processBlock (buf, midi);
                const double t = b * 512 / sr;
                if (t > 2.5 && t < 3.0) during = std::max (during, rmsDb());
                if (t > 17.0) after = std::max (after, rmsDb());
            }
            printf ("sala %2d: silenci inicial %.0f dB, cua %.0f dB, al final %.0f dB\n", sala, silentStart, during, after);
            if (silentStart > -110 || after > -110) ++fails;
        }
        printf (fails ? "EDAT: %d FALLADES\n" : "EDAT: OK\n", fails);
        return fails;
    }
    if (argc > 3 && juce::String (argv[1]) == "ir")
    {
        const double sr = 48000.0;
        VoltaProcessor proc;
        proc.setPlayConfigDetails (2, 2, sr, 512);
        proc.prepareToPlay (sr, 512);
        proc.selectSala (juce::String (argv[2]).getIntValue());
        for (auto* id : { ids::edat, ids::cinta, ids::wow, ids::valvula, ids::predelay, ids::porta }) proc.setParam (id, 0.0f);
        proc.setParam (ids::mix, 100.0f);
        proc.setParam (ids::ambient, 0.0f);
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
        for (int k = 0; k < 8; ++k) { buf.clear(); proc.processBlock (buf, midi); }
        const int total = (int) (sr * 16.0);
        juce::AudioBuffer<float> out (2, total);
        for (int pos = 0; pos < total; pos += 512)
        {
            buf.clear();
            if (pos == 0) { buf.setSample (0, 0, 1.0f); buf.setSample (1, 0, 1.0f); }
            proc.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, buf, c, 0, std::min (512, total - pos));
        }
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[3]));
        f.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> wr (wav.createWriterFor (new juce::FileOutputStream (f), sr, 2, 32, {}, 0));
        wr->writeFromAudioSampleBuffer (out, 0, total);
        return 0;
    }
    if (argc > 2 && juce::String (argv[1]) == "demo")
    {
        const double sr = 48000.0;
        const int segLen = (int) (6.5 * sr);
        // material sec: caixa, acord puntejat i melodia (Karplus-Strong)
        std::vector<float> dry ((size_t) segLen, 0.0f);
        juce::Random rr (3);
        auto snare = [&] (double t, float amp)
        {
            const int s0 = (int) (t * sr);
            for (int i = 0; i < (int) (0.25 * sr) && s0 + i < segLen; ++i)
            {
                const float e = std::exp (-(float) i / (float) (0.045 * sr));
                const float tone = std::sin (2.0f * juce::MathConstants<float>::pi * 185.0f * (float) i / (float) sr) * std::exp (-(float) i / (float) (0.03 * sr));
                dry[(size_t) (s0 + i)] += amp * (0.7f * (rr.nextFloat() * 2 - 1) * e + 0.6f * tone);
            }
        };
        auto pluck = [&] (double t, float freq, float amp, double dur)
        {
            const int s0 = (int) (t * sr);
            const int N = (int) (sr / freq);
            std::vector<float> ks ((size_t) N);
            for (auto& v : ks) v = rr.nextFloat() * 2 - 1;
            int idx = 0;
            for (int i = 0; i < (int) (dur * sr) && s0 + i < segLen; ++i)
            {
                const int j = (idx + 1) % N;
                const float out = ks[(size_t) idx];
                ks[(size_t) idx] = 0.4985f * (ks[(size_t) idx] + ks[(size_t) j]);
                idx = j;
                const float fadeOut = i > (int) ((dur - 0.05) * sr) ? (float) ((dur * sr - i) / (0.05 * sr)) : 1.0f;
                dry[(size_t) (s0 + i)] += amp * out * fadeOut;
            }
        };
        snare (0.0, 0.5f); snare (0.45, 0.35f);
        pluck (0.9, 130.81f, 0.25f, 1.2); pluck (0.93, 164.81f, 0.22f, 1.2); pluck (0.96, 196.0f, 0.22f, 1.2); pluck (0.99, 261.63f, 0.2f, 1.2);
        pluck (2.0, 659.25f, 0.28f, 0.35); pluck (2.3, 587.33f, 0.28f, 0.35); pluck (2.6, 523.25f, 0.3f, 0.9);
        snare (3.3, 0.45f);

        const int order[] = { -1, 10, 1, 3, 21, 6, 26, 12, 25, 22, 24 };
        VoltaProcessor proc;
        proc.setPlayConfigDetails (2, 2, sr, 512);
        proc.prepareToPlay (sr, 512);
        juce::AudioBuffer<float> outAll (2, segLen * (int) std::size (order));
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
        int w = 0;
        for (int o : order)
        {
            if (o >= 0) { proc.setCurrentProgram (o); proc.setParam (ids::mix, 45.0f); }
            // neteja la cua anterior
            for (int k = 0; k < 600; ++k) { buf.clear(); proc.processBlock (buf, midi); }
            printf ("%5.1f s  %s\n", (double) w / sr, o < 0 ? "SEC (sense reverb)" : proc.getProgramName (o).toRawUTF8());
            for (int pos = 0; pos < segLen; pos += 512)
            {
                const int n = std::min (512, segLen - pos);
                for (int i = 0; i < 512; ++i) { const float v = i < n ? dry[(size_t) (pos + i)] : 0.0f; buf.setSample (0, i, v); buf.setSample (1, i, v); }
                if (o >= 0) proc.processBlock (buf, midi);
                for (int c = 0; c < 2; ++c) outAll.copyFrom (c, w + pos, buf, c, 0, n);
            }
            w += segLen;
        }
        outAll.applyGain (0.9f / std::max (0.01f, outAll.getMagnitude (0, outAll.getNumSamples())));
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> wr (wav.createWriterFor (new juce::FileOutputStream (f), sr, 2, 24, {}, 0));
        wr->writeFromAudioSampleBuffer (outAll, 0, outAll.getNumSamples());
        return 0;
    }
    const double fs = argc > 1 ? juce::String (argv[1]).getDoubleValue() : 48000.0;
    VoltaProcessor proc;
    proc.setPlayConfigDetails (2, 2, fs, 512);
    proc.prepareToPlay (fs, 512);
    juce::Random rng (42);
    int failures = 0;

    auto t0 = std::chrono::steady_clock::now();
    double audioSeconds = 0;

    printf ("=== CAMBRES (mix 100%%, edat 0) @ %.0f Hz ===\n", fs);
    printf ("%-28s %8s %8s %8s %8s %8s\n", "cambra", "RT 500-1k", "T30 ampla", "pic imp", "rms soroll", "porta T30");
    for (int s = 0; s < kNumSpaces; ++s)
    {
        proc.setCurrentProgram (0);
        proc.selectSala (s);
        setP (proc, ids::mix, 100); setP (proc, ids::edat, 0); setP (proc, ids::ambient, 0);
        setP (proc, ids::wow, 0); setP (proc, ids::cinta, 0); setP (proc, ids::valvula, 0);
        setP (proc, ids::predelay, 0); setP (proc, ids::porta, 0);
        auto ri = runImpulse (proc, fs, 12.0f); audioSeconds += 12;
        auto rn = runNoise (proc, fs, 3.0f, rng); audioSeconds += 3;
        setP (proc, ids::porta, 1.0f);
        auto rp = runImpulse (proc, fs, 14.0f); audioSeconds += 14;
        const auto& sp = getSpaces()[s];
        const bool ok = ri.finite && rn.finite && rp.finite && rn.peak < 4.0f && ri.peak < 4.0f;
        if (! ok) ++failures;
        printf ("%-28.28s %8.2f %8.2f %8.3f %8.3f %8.2f %s\n", sp.name, sp.rt, ri.t30, ri.peak, rn.rms, rp.t30, ok ? "" : "  <<< ERROR");
    }

    printf ("\n=== PRESETS (%d) ===\n", proc.getNumPrograms());
    float minR = 99, maxR = 0;
    for (int i = 0; i < proc.getNumPrograms(); ++i)
    {
        proc.setCurrentProgram (i);
        auto rn = runNoise (proc, fs, 2.0f, rng); audioSeconds += 2;
        auto ri = runImpulse (proc, fs, 3.0f); audioSeconds += 3;
        const bool ok = rn.finite && ri.finite && rn.peak < 4.0f;
        if (! ok) { ++failures; printf ("ERROR preset %d %s\n", i, proc.getProgramName (i).toRawUTF8()); }
        minR = std::min (minR, rn.rms); maxR = std::max (maxR, rn.rms);
        if (i < 28) printf ("%3d %-40s rms %.3f pic %.3f\n", i, proc.getProgramName (i).toRawUTF8(), rn.rms, rn.peak);
    }
    printf ("rms dels presets: min %.3f  max %.3f (entrada 0.43*0.577 = %.3f)\n", minR, maxR, 0.43f * 0.577f);

    // canvis bruscos: sala, posicions i automatització ràpida
    {
        juce::AudioBuffer<float> buf (2, 64); juce::MidiBuffer midi; bool fin = true; float pk = 0;
        for (int k = 0; k < 4000; ++k)
        {
            for (int i = 0; i < 64; ++i) { const float v = (rng.nextFloat() * 2 - 1) * 0.5f; buf.setSample (0, i, v); buf.setSample (1, i, v); }
            if (k % 50 == 0) proc.selectSala (rng.nextInt (kNumSpaces));
            setP (proc, ids::spkX, rng.nextFloat()); setP (proc, ids::micY, rng.nextFloat());
            setP (proc, ids::durada, 0.2f + rng.nextFloat() * 2.8f); setP (proc, ids::porta, rng.nextFloat());
            setP (proc, ids::edat, rng.nextFloat()); setP (proc, ids::ambient, rng.nextBool() ? 1.f : 0.f);
            proc.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 64; ++i) { const float v = buf.getSample (c, i); fin &= std::isfinite (v); pk = std::max (pk, std::abs (v)); }
        }
        audioSeconds += 4000 * 64 / fs;
        printf ("\nestrès d'automatització: finit=%d pic=%.3f\n", (int) fin, pk);
        if (! fin) ++failures;
    }

    const double wall = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    printf ("CPU: %.1f s d'àudio en %.2f s  (%.1f%% d'un nucli)\n", audioSeconds, wall, 100.0 * wall / audioSeconds);
    printf (failures == 0 ? "\nTOT CORRECTE\n" : "\nERRORS: %d\n", failures);
    return failures == 0 ? 0 : 1;
}
