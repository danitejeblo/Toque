// Prova de Bacallà: renderitza tots els presets, comprova nivells i NaN, desa WAV i captura la interfície
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

struct FakeHead : juce::AudioPlayHead
{
    double bpm = 125, ppq = 0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing);
        p.setTimeSignature (TimeSignature { 4, 4 });
        return p;
    }
};

static void writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
    auto opts = juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (16);
    if (auto w = wav.createWriterFor (os, opts)) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File::getCurrentWorkingDirectory());
    outDir.createDirectory();
    const bool wavs = argc > 2 && juce::String (argv[2]) == "wav";
    int fails = 0;
    const double sr = 48000; const int bs = 512;

    BacallaProcessor proc;
    FakeHead head;
    proc.setPlayHead (&head);
    proc.setPlayConfigDetails (0, 2, sr, bs);
    proc.prepareToPlay (sr, bs);

    const int nPresets = proc.getNumPrograms();
    std::printf ("%d presets\n", nPresets);
    const bool diag = argc > 2 && juce::String (argv[2]) == "diag";
    for (int pi = 0; pi < (diag ? 0 : nPresets); ++pi)
    {
        proc.applyPreset (pi);
        proc.prepareToPlay (sr, bs);
        const bool ruta = proc.apvts.getRawParameterValue ("ruta")->load() > 0.5f;
        const int split = (int) proc.apvts.getRawParameterValue ("split")->load();
        const double seconds = 6.0;
        const int total = (int) (seconds * sr);
        juce::AudioBuffer<float> all (2, total);
        head.ppq = 0; head.playing = true;
        int riffKey = split + (pi % 12);
        for (int pos = 0; pos < total; pos += bs)
        {
            const int n = std::min (bs, total - pos);
            juce::AudioBuffer<float> buf (2, n);
            juce::MidiBuffer midi;
            const double t0 = pos / sr, t1 = (pos + n) / sr;
            auto at = [&] (double t) { return t >= t0 && t < t1 ? (int) ((t - t0) * sr) : -1; };
            if (ruta)
            {
                if (int o = at (0.0); o >= 0) { midi.addEvent (juce::MidiMessage::noteOn (1, 45, (juce::uint8) 100), o); midi.addEvent (juce::MidiMessage::noteOn (1, riffKey, (juce::uint8) 110), o); }
                if (int o = at (2.5); o >= 0) midi.addEvent (juce::MidiMessage::noteOn (1, 41, (juce::uint8) 100), o);
                if (int o = at (2.5); o >= 0) midi.addEvent (juce::MidiMessage::noteOff (1, 45), o);
                if (int o = at (4.5); o >= 0) midi.addEvent (juce::MidiMessage::noteOff (1, riffKey), o);
            }
            else
            {
                const int notes[] = { 57, 60, 64, 57, 55, 52 };
                for (int k = 0; k < 6; ++k)
                {
                    if (int o = at (k * 0.7); o >= 0) midi.addEvent (juce::MidiMessage::noteOn (1, notes[k], (juce::uint8) (k % 2 ? 90 : 120)), o);
                    if (int o = at (k * 0.7 + 0.5); o >= 0) midi.addEvent (juce::MidiMessage::noteOff (1, notes[k]), o);
                }
            }
            proc.processBlock (buf, midi);
            head.ppq += n / sr * head.bpm / 60.0;
            for (int c = 0; c < 2; ++c) all.copyFrom (c, pos, buf, c, 0, n);
        }
        float peak = all.getMagnitude (0, total);
        float rms = 0.5f * (all.getRMSLevel (0, 0, total) + all.getRMSLevel (1, 0, total));
        bool nan = false;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < total; ++i) if (! std::isfinite (all.getSample (c, i))) nan = true;
        const juce::String name = proc.getProgramName (pi);
        std::printf ("%2d %-34s peak %6.3f  rms %6.1f dB %s%s\n", pi, name.toRawUTF8(), peak,
                     juce::Decibels::gainToDecibels (rms), nan ? " NaN!" : "", (peak < 0.02f) ? " SILENCI!" : "");
        if (nan || peak < 0.02f) ++fails;
        if (wavs) writeWav (outDir.getChildFile (juce::String (pi).paddedLeft ('0', 2) + ".wav"), all, sr);
    }

    if (argc > 2 && juce::String (argv[2]) == "ruta")
    {
        proc.applyPreset (6);
        auto set = [&] (const char* id, float v) { proc.apvts.getParameter (id)->setValueNotifyingHost (proc.apvts.getParameter (id)->convertTo0to1 (v)); };
        set ("ruta", 1); set ("delay", 0); set ("salaMix", 0); set ("reso", 0.2f); set ("cutoff", 3000); set ("envAmt", 0); set ("pa", 0); set ("bits", 0);
        set ("hora", 0.45f);
        proc.prepareToPlay (sr, bs);
        head.ppq = 0.37; head.playing = argc > 3;
        const int total = (int) (4 * sr);
        juce::AudioBuffer<float> all (2, total);
        for (int pos = 0; pos < total; pos += bs)
        {
            juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi;
            if (pos == 0) { midi.addEvent (juce::MidiMessage::noteOn (1, 45, (juce::uint8) 100), 100); midi.addEvent (juce::MidiMessage::noteOn (1, 62, (juce::uint8) 110), 100); }
            proc.processBlock (buf, midi);
            head.ppq += bs / sr * head.bpm / 60.0;
            for (int c = 0; c < 2; ++c) all.copyFrom (c, pos, buf, c, 0, bs);
        }
        writeWav (outDir.getChildFile ("ruta.wav"), all, sr);
        return 0;
    }
    // Escenaris de diagnosi (nivells per component)
    if (argc > 2 && juce::String (argv[2]) == "diag")
    {
        struct Sc { const char* name; std::vector<std::pair<const char*, float>> v; bool notes; };
        std::vector<Sc> sc = {
            { "asp sec", { { "lvAsp", 1 }, { "pa", 0 }, { "bits", 0 }, { "salaMix", 0 }, { "chorus", 0 }, { "delay", 0 } }, true },
            { "acid sec", { { "lvAsp", 0 }, { "lvAcid", 1 }, { "pa", 0 }, { "bits", 0 }, { "salaMix", 0 }, { "chorus", 0 }, { "delay", 0 } }, true },
            { "estoc orgue", { { "lvAsp", 0 }, { "lvEstoc", 1 }, { "pa", 0 }, { "bits", 0 }, { "salaMix", 0 }, { "chorus", 0 }, { "delay", 0 } }, true },
            { "estoc piano", { { "lvAsp", 0 }, { "lvEstoc", 1 }, { "estocTipus", 1 }, { "pa", 0 }, { "bits", 0 }, { "salaMix", 0 }, { "chorus", 0 }, { "delay", 0 } }, true },
            { "estoc serres", { { "lvAsp", 0 }, { "lvEstoc", 1 }, { "estocTipus", 2 }, { "pa", 0 }, { "bits", 0 }, { "salaMix", 0 }, { "chorus", 0 }, { "delay", 0 } }, true },
            { "orq", { { "lvAsp", 0 }, { "lvOrq", 1 }, { "pa", 0 }, { "bits", 0 }, { "salaMix", 0 }, { "chorus", 0 }, { "delay", 0 } }, true },
            { "crit", { { "lvAsp", 0 }, { "lvCrit", 1 }, { "pa", 0 }, { "bits", 0 }, { "salaMix", 0 }, { "chorus", 0 }, { "delay", 0 } }, true },
            { "sirena", { { "lvAsp", 0 }, { "lvSir", 1 }, { "pa", 0 }, { "bits", 0 }, { "salaMix", 0 }, { "chorus", 0 }, { "delay", 0 } }, true },
        };
        for (auto& s : sc)
        {
            proc.applyPreset (0);
            for (auto& [id, val] : s.v) proc.apvts.getParameter (id)->setValueNotifyingHost (proc.apvts.getParameter (id)->convertTo0to1 (val));
            proc.prepareToPlay (sr, bs);
            head.ppq = 0;
            const int total = (int) (3 * sr);
            double sum = 0; float pk = 0;
            for (int pos = 0; pos < total; pos += bs)
            {
                juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi;
                if (s.notes && pos == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100), 0);
                proc.processBlock (buf, midi);
                head.ppq += bs / sr * head.bpm / 60.0;
                for (int i = 0; i < bs; ++i) { const float x = buf.getSample (0, i); sum += x * x; pk = std::max (pk, std::abs (x)); }
            }
            std::printf ("%-20s peak %.3f rms %.1f dB\n", s.name, pk, juce::Decibels::gainToDecibels ((float) std::sqrt (sum / total)));
        }
        return 0;
    }

    // Estat
    proc.applyPreset (5);
    proc.apvts.getParameter ("hora")->setValueNotifyingHost (0.9f);
    juce::MemoryBlock mb; proc.getStateInformation (mb);
    BacallaProcessor p2; p2.setStateInformation (mb.getData(), (int) mb.getSize());
    if (std::abs (p2.apvts.getRawParameterValue ("hora")->load() - 0.9f) > 0.01f) { ++fails; std::printf ("estat: hora\n"); }
    if (p2.currentPreset() != 5) { ++fails; std::printf ("estat: preset\n"); }

    // Rendiment: 10 s de "La Ruta sencera" amb acords
    {
        proc.applyPreset (0);
        proc.apvts.getParameter ("lvAsp")->setValueNotifyingHost (1.f);
        proc.apvts.getParameter ("lvEstoc")->setValueNotifyingHost (1.f);
        proc.apvts.getParameter ("lvOrq")->setValueNotifyingHost (1.f);
        proc.apvts.getParameter ("lvCrit")->setValueNotifyingHost (1.f);
        proc.apvts.getParameter ("lvSir")->setValueNotifyingHost (1.f);
        proc.apvts.getParameter ("lvAcid")->setValueNotifyingHost (1.f);
        proc.apvts.getParameter ("acord")->setValueNotifyingHost (proc.apvts.getParameter ("acord")->convertTo0to1 (4));
        juce::AudioBuffer<float> buf (2, bs);
        juce::MidiBuffer midi;
        for (int k = 0; k < 8; ++k) midi.addEvent (juce::MidiMessage::noteOn (1, 48 + k * 3, (juce::uint8) 100), 0);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        const int blocks = (int) (10 * sr / bs);
        for (int b = 0; b < blocks; ++b) { proc.processBlock (buf, midi); midi.clear(); head.ppq += bs / sr * head.bpm / 60.0; }
        const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::printf ("Rendiment: 10 s amb 8 veus i tots els motors en %.0f ms (%.1f%% d'un nucli)\n", ms, ms / 100.0);
    }

    // Captura de la interfície en els tres idiomes
    for (int lang = 0; lang < 3; ++lang)
    {
        proc.applyPreset (lang == 2 ? 35 : 27);
        proc.setLanguage (lang);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setVisible (true);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat png;
        auto f = outDir.getChildFile ("ui_" + juce::String (lang) + ".png");
        f.deleteFile();
        if (auto os = f.createOutputStream()) png.writeImageToStream (img, *os);
    }

    std::printf (fails == 0 ? "TOT CORRECTE\n" : "FALLADES: %d\n", fails);
    return fails == 0 ? 0 : 1;
}
