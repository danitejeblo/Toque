// Banco de pruebas offline de Veu: latencia, reconstrucción, estabilidad de todos los presets.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"
#include <random>
#include <chrono>

using namespace veu;

static void setP (VeuProcessor& p, const char* id, float v)
{
    auto* prm = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter (id));
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

// "voz" sintética: diente de sierra con vibrato, formantes, eses de ruido y silencios
static std::vector<float> makeVoice (double fs, int n, float levelDb)
{
    std::vector<float> x ((size_t) n);
    std::mt19937 rng (1234);
    std::normal_distribution<float> nd (0.0f, 1.0f);
    Biquad f1, f2, f3, sib;
    f1.setBandPass (fs, 700, 4); f2.setBandPass (fs, 1200, 5); f3.setBandPass (fs, 2900, 6);
    sib.setHighPass (fs, 5500, 0.7);
    double ph = 0.0;
    const float g = dbToGain (levelDb);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs;
        const double seg = std::fmod (t, 2.0);
        const double f0 = 180.0 * (1.0 + 0.01 * std::sin (2 * kPi * 5.5 * t)) * (seg < 1.0 ? 1.0 : 1.26);
        ph += f0 / fs; if (ph > 1) ph -= 1;
        float saw = (float) (2 * ph - 1);
        float v = f1.process (saw, 0) * 1.0f + f2.process (saw, 0) * 0.6f + f3.process (saw, 0) * 0.35f;
        float env = seg < 1.6 ? (float) std::min (1.0, seg * 20.0) * (0.6f + 0.4f * (float) std::sin (2 * kPi * 1.3 * t)) : 0.0f;
        // eses
        float s = 0.0f;
        if (seg > 1.6 && seg < 1.75) s = sib.process (nd (rng), 0) * 0.5f;
        x[(size_t) i] = g * 3.0f * (v * env + s) + 0.0005f * nd (rng);
    }
    return x;
}

static double rmsDb (const float* x, int n)
{
    double e = 0; for (int i = 0; i < n; ++i) e += x[i] * x[i];
    return 10 * std::log10 (e / n + 1e-20);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    const double fs = 48000.0; const int bs = 512;
    int failures = 0;

    // ---------- 1. latencia y reconstrucción con todo apagado
    {
        VeuProcessor p;
        p.setPlayConfigDetails (2, 2, fs, bs);
        p.prepareToPlay (fs, bs);
        for (auto id : { "cl_on", "ds_on", "su_on", "fet_on", "opto_on", "sat_on", "eq_on", "dbl_on", "dly_on", "rv_on", "out_lim" })
            setP (p, id, 0);
        const int lat = p.getLatencySamples();
        std::printf ("Latencia: %d muestras (%.1f ms)\n", lat, 1000.0 * lat / fs);
        const int n = bs * 120;
        auto x = makeVoice (fs, n, -18);
        juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer mb;
        std::vector<float> out ((size_t) n);
        for (int b = 0; b < n / bs; ++b)
        {
            for (int c = 0; c < 2; ++c) std::copy (x.begin() + b * bs, x.begin() + (b + 1) * bs, buf.getWritePointer (c));
            p.processBlock (buf, mb);
            std::copy (buf.getReadPointer (0), buf.getReadPointer (0) + bs, out.begin() + b * bs);
        }
        double err = 0, ref = 0;
        for (int i = lat + 4000; i < n; ++i) { const double d = out[(size_t) i] - x[(size_t) (i - lat)]; err += d * d; ref += x[(size_t) (i - lat)] * x[(size_t) (i - lat)]; }
        const double snr = 10 * std::log10 (ref / (err + 1e-30));
        std::printf ("Reconstrucción todo apagado: SNR %.1f dB %s\n", snr, snr > 60 ? "OK" : "FALLO");
        if (snr < 60) ++failures;

        // mezcla global 0 % con todo encendido -> debe ser la seca retrasada
        p.applyFactoryPreset (4);
        setP (p, "out_mix", 0); setP (p, "out_lim", 0);
        for (int b = 0; b < n / bs; ++b)
        {
            for (int c = 0; c < 2; ++c) std::copy (x.begin() + b * bs, x.begin() + (b + 1) * bs, buf.getWritePointer (c));
            p.processBlock (buf, mb);
            std::copy (buf.getReadPointer (0), buf.getReadPointer (0) + bs, out.begin() + b * bs);
        }
        err = ref = 0;
        for (int i = lat + 20000; i < n; ++i) { const double d = out[(size_t) i] - x[(size_t) (i - lat)]; err += d * d; ref += x[(size_t) (i - lat)] * x[(size_t) (i - lat)]; }
        const double snr2 = 10 * std::log10 (ref / (err + 1e-30));
        std::printf ("Mezcla global 0%% alineada: SNR %.1f dB %s\n", snr2, snr2 > 50 ? "OK" : "FALLO");
        if (snr2 < 50) ++failures;
    }

    // ---------- 2. todos los presets: estabilidad, niveles, CPU
    {
        const int n = (int) fs * 8;
        auto x = makeVoice (fs, n, -18);
        std::printf ("\n%-34s %8s %8s %8s %6s %6s %6s %6s\n", "Preset", "inRMS", "outRMS", "peak", "FET", "Opto", "DeEs", "x RT");
        const auto& fp = factoryPresets();
        for (int pi = 0; pi < (int) fp.size(); ++pi)
        {
            for (int layout = 0; layout < (pi == 0 ? 2 : 1); ++layout)
            {
                VeuProcessor p;
                const int ch = layout == 0 ? 2 : 1;
                p.setPlayConfigDetails (ch, ch, fs, bs);
                p.prepareToPlay (fs, bs);
                p.applyFactoryPreset (pi);
                juce::AudioBuffer<float> buf (ch, bs); juce::MidiBuffer mb;
                double e = 0; float pk = 0; bool bad = false;
                float fetMax = 0, optoMax = 0, dsMax = 0;
                auto t0 = std::chrono::high_resolution_clock::now();
                for (int b = 0; b < n / bs; ++b)
                {
                    for (int c = 0; c < ch; ++c) std::copy (x.begin() + b * bs, x.begin() + (b + 1) * bs, buf.getWritePointer (c));
                    p.processBlock (buf, mb);
                    fetMax = std::max (fetMax, p.fet.grMeter.getAndReset());
                    optoMax = std::max (optoMax, p.opto.grMeter.getAndReset());
                    dsMax = std::max (dsMax, p.deess.grMeter.getAndReset());
                    if (b > (n / bs) / 4)
                        for (int c = 0; c < ch; ++c)
                            for (int i = 0; i < bs; ++i)
                            {
                                const float v = buf.getSample (c, i);
                                if (! std::isfinite (v)) bad = true;
                                e += v * v; pk = std::max (pk, std::abs (v));
                            }
                }
                auto t1 = std::chrono::high_resolution_clock::now();
                const double secs = std::chrono::duration<double> (t1 - t0).count();
                const double outRms = 10 * std::log10 (e / ((n * 3 / 4) * ch) + 1e-20);
                const double inRms = rmsDb (x.data() + n / 4, n * 3 / 4);
                std::printf ("%-34s %8.1f %8.1f %8.1f %6.1f %6.1f %6.1f %6.0f %s%s\n",
                             (juce::String (fp[(size_t) pi].name[0]) + (layout ? " [mono]" : "")).toRawUTF8(),
                             inRms, outRms, gainToDb (pk), fetMax, optoMax, dsMax, 8.0 / secs,
                             bad ? "NaN!" : "", pk > 1.0f ? " CLIP" : "");
                if (bad || pk > 1.0f) ++failures;
            }
        }
    }

    // ---------- 3. extremos: todos los parámetros al máximo / mínimo con ruido fuerte
    {
        for (int ext = 0; ext < 2; ++ext)
        {
            VeuProcessor p;
            p.setPlayConfigDetails (2, 2, fs, 256);
            p.prepareToPlay (fs, 256);
            for (auto& s : paramSpecs()) setP (p, s.id, ext ? s.max : s.min);
            setP (p, "out_lim", 1);
            std::mt19937 rng (7); std::uniform_real_distribution<float> ud (-1, 1);
            juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer mb;
            bool bad = false; float pk = 0;
            for (int b = 0; b < 2000; ++b)
            {
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) buf.setSample (c, i, ud (rng) * (b % 50 < 25 ? 1.0f : 0.0f));
                p.processBlock (buf, mb);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i)
                { const float v = buf.getSample (c, i); if (! std::isfinite (v)) bad = true; pk = std::max (pk, std::abs (v)); }
            }
            std::printf ("Extremos %s: %s pico %.2f dBFS\n", ext ? "máx" : "mín", bad ? "NaN!" : "OK", gainToDb (pk));
            if (bad) ++failures;
        }
    }

    // ---------- 4. aprender nivel
    {
        VeuProcessor p;
        p.setPlayConfigDetails (1, 1, fs, bs);
        p.prepareToPlay (fs, bs);
        auto x = makeVoice (fs, (int) fs * 6, -30);
        p.startLearn();
        juce::AudioBuffer<float> buf (1, bs); juce::MidiBuffer mb;
        for (int b = 0; b < (int) fs * 6 / bs && p.learnState() == 1; ++b)
        {
            std::copy (x.begin() + b * bs, x.begin() + (b + 1) * bs, buf.getWritePointer (0));
            p.processBlock (buf, mb);
        }
        std::printf ("\nAprender: estado %d, ganancia %+.1f dB (voz a -30 dBFS aprox.)\n", p.learnState(), p.takeLearnResult());
    }

    // ---------- 5. estado: guardar y recuperar
    {
        VeuProcessor a, b;
        a.applyFactoryPreset (10);
        a.setLanguage (2);
        juce::MemoryBlock mbk; a.getStateInformation (mbk);
        b.setStateInformation (mbk.getData(), (int) mbk.getSize());
        bool same = true;
        for (auto& s : paramSpecs())
            if (std::abs (a.apvts.getRawParameterValue (s.id)->load() - b.apvts.getRawParameterValue (s.id)->load()) > 1e-4f) same = false;
        std::printf ("Estado guardado/recuperado: %s (preset '%s', idioma %d)\n", same ? "OK" : "FALLO",
                     b.currentPresetName().toRawUTF8(), b.getLanguage());
        if (! same) ++failures;
    }

    std::printf ("\n%s (%d fallos)\n", failures == 0 ? "TODO OK" : "HAY FALLOS", failures);
    return failures;
}
