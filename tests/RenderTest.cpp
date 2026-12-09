// Prueba de render offline de Traca
#include "../Source/PluginProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include "../Source/PluginEditor.h"

struct FakeHead : juce::AudioPlayHead
{
    double ppq = 0, bpm = 120; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing); return p;
    }
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const double sr = 48000; const int bs = 512;
    if (argc > 2 && juce::String (argv[2]) == "ui")
    {
        TracaProcessor proc; proc.setCurrentProgram (4); proc.prepareToPlay (48000, 512);
        FakeHead head; proc.setPlayHead (&head);
        juce::AudioBuffer<float> b (2, 512);
        for (int k = 0; k < 40; ++k)
        {
            juce::MidiBuffer m;
            if (k == 0) { m.addEvent (juce::MidiMessage::noteOn (1, 57, 1.0f), 0); m.addEvent (juce::MidiMessage::noteOn (1, 60, 1.0f), 0); m.addEvent (juce::MidiMessage::noteOn (1, 64, 1.0f), 0); m.addEvent (juce::MidiMessage::noteOn (10, 38, 1.0f), 0); m.addEvent (juce::MidiMessage::noteOn (1, 40, 1.0f), 0); }
            proc.processBlock (b, m); head.ppq += 512.0 / 48000.0 * 2.0;
        }
        proc.language = juce::String (argv[3]).getIntValue();
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f ("/tmp/traca_ui.png"); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
        ed.reset(); proc.setPlayHead (nullptr);
        printf ("ui ok\n"); return 0;
    }
    if (argc > 2 && juce::String (argv[2]) == "events")
    {
        traca::PhraseEngine e; e.prepare (48000);
        e.chordNoteOn (57); e.chordNoteOn (60); e.chordNoteOn (64);
        e.setEnergy (3); e.selectPhrase (0);
        juce::MidiBuffer o;
        e.process (48000, 0.0, 120.0, true, o, 3, 0.35f, 0);
        for (const auto m : o) { auto mm = m.getMessage(); printf ("%6d %s %d\n", m.samplePosition, mm.isNoteOn() ? "ON " : "off", mm.getNoteNumber()); }
        e.chordNoteOff (57); e.chordNoteOn (55); o.clear(); // cambia a C/G
        e.process (24000, 2.0, 120.0, true, o, 3, 0.35f, 0);
        printf ("-- cambio a C/G\n");
        for (const auto m : o) { auto mm = m.getMessage(); printf ("%6d %s %d\n", m.samplePosition, mm.isNoteOn() ? "ON " : "off", mm.getNoteNumber()); }
        for (auto v : std::vector<std::vector<int>> { {57,60,64}, {55,59,62,65}, {52,60,64,67}, {50,53,57,60}, {48,55}, {60}, {50,55,60} })
            printf ("%s\n", traca::chordName (traca::recognise (v)).c_str());
        return 0;
    }
    juce::File outDir (argc > 1 ? argv[1] : "/tmp/traca");
    outDir.createDirectory();
    const auto& P = traca::presets();
    bool ok = true;
    for (int pi = 0; pi < (int) P.size(); ++pi)
    {
        TracaProcessor proc;
        FakeHead head; head.playing = (pi % 2 == 0); // alterna con transporte y sin él
        proc.setPlayHead (&head);
        proc.setCurrentProgram (pi);
        proc.prepareToPlay (sr, bs);
        const double secs = 16.0; const int total = (int) (secs * sr);
        juce::AudioBuffer<float> out (2, total); out.clear();
        juce::AudioBuffer<float> buf (2, bs);
        const int chords[4][3] = { {48,52,55}, {57,60,64}, {53,57,60}, {55,59,62} }; // C Am F G
        int curChord = -1; float peak = 0; double sum = 0; bool bad = false;
        for (int pos = 0; pos < total; pos += bs)
        {
            juce::MidiBuffer midi;
            const double t = pos / sr;
            const int c = (int) (t / 4.0) % 4; // cada 2 compases
            if (pos == 0) { midi.addEvent (juce::MidiMessage::noteOn (10, 36 + (pi % 8), 1.0f), 0); midi.addEvent (juce::MidiMessage::noteOn (1, 40, 1.0f), 0); } // frase + energía Plena (E1)
            if (pos > 0 && (int) ((pos - bs) / sr / 4.0) % 4 != c) { midi.addEvent (juce::MidiMessage::noteOn (10, 36 + ((pi + c) % 8), 1.0f), 0); }
            if (c == 3 && (int) (t * 2) == 30) midi.addEvent (juce::MidiMessage::noteOn (10, 44, 1.0f), 0); // fill
            if (c != curChord)
            {
                if (curChord >= 0) for (int k = 0; k < 3; ++k) midi.addEvent (juce::MidiMessage::noteOff (1, chords[curChord][k]), 0);
                for (int k = 0; k < 3; ++k) midi.addEvent (juce::MidiMessage::noteOn (1, chords[c][k], 0.9f), 1);
                curChord = c;
            }
            if (t > 12.0 && t < 12.02) midi.addEvent (juce::MidiMessage::noteOn (1, 84, 0.8f), 0); // directo
            const int n = juce::jmin (bs, total - pos);
            buf.setSize (2, n, false, false, true);
            proc.processBlock (buf, midi);
            head.ppq += n / sr * head.bpm / 60.0;
            for (int ch = 0; ch < 2; ++ch)
            {
                out.copyFrom (ch, pos, buf, ch, 0, n);
                for (int i = 0; i < n; ++i) { float v = buf.getSample (ch, i); if (! std::isfinite (v)) bad = true; peak = std::max (peak, std::abs (v)); sum += v * v; }
            }
        }
        const double rms = std::sqrt (sum / (2.0 * total));
        juce::String name = juce::String (pi) + "_" + juce::File::createLegalFileName (P[(size_t) pi].name).replaceCharacter (' ', '_') + ".wav";
        juce::File f = outDir.getChildFile (name); f.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), sr, 2, 16, {}, 0));
        w->writeFromAudioSampleBuffer (out, 0, total);
        printf ("%-22s peak %.3f  rms %.4f  %s %s\n", P[(size_t) pi].name, peak, rms, bad ? "NaN!" : "", head.playing ? "(transporte)" : "(libre)");
        if (bad || rms < 0.005 || peak > 1.01) ok = false;
        proc.setPlayHead (nullptr);
    }
    printf (ok ? "OK\n" : "FALLO\n");
    return ok ? 0 : 1;
}
