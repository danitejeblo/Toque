// ChampinAudio Traca - motor de frases
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include "Chords.h"
#include "Phrases.h"

namespace traca
{
class PhraseEngine
{
public:
    // ---- estado visible para la interfaz
    std::atomic<int> uiPhrase { 0 }, uiStep { -1 }, uiKind { 0 }, uiFill { -1 }, uiEnergy { 1 };
    std::atomic<int> uiChordRoot { 0 }, uiChordQuality { 0 }, uiChordBass { 0 };
    std::atomic<bool> uiChordValid { false }, uiActive { false }, latch { false };
    std::atomic<int> lastPad { -1 };
    std::atomic<juce::uint32> lastPadTime { 0 };

    void prepare (double sampleRate) { sr = sampleRate; reset(); }

    void reset()
    {
        held.clear(); act.clear(); active = false; stopped = false;
        pendingPhrase = -1; pendingFill = -1; fillIdx = -1; breakMode = false; pendingBreak = false;
        lastPpqEnd = -1.0; wasHostPlaying = false;
    }

    // ---------------------------------------------------------------- entradas
    void chordNoteOn (int note)
    {
        if (std::find (held.begin(), held.end(), note) == held.end()) held.push_back (note);
        updateChord();
        stopped = false;
    }
    void chordNoteOff (int note)
    {
        held.erase (std::remove (held.begin(), held.end(), note), held.end());
        if (! held.empty()) updateChord();
    }
    void selectPhrase (int i) { pendingPhrase = juce::jlimit (0, 7, i); pendingBreak = false; stopped = false; }
    void triggerFill (int i) { pendingFill = juce::jlimit (0, 3, i); stopped = false; }
    void setBreak() { pendingBreak = true; stopped = false; }
    void stop() { stopped = true; }
    void setEnergy (int e) { energy = juce::jlimit (0, 3, e); uiEnergy = energy; stopped = false; }
    int  getEnergy() const { return energy; }
    void toggleLatch() { latch = ! latch.load(); }

    // Acciones de los 16 pads (Launchkey 61 MK4, modo Drum, canal 10)
    void pad (int idx)
    {
        lastPad = idx; lastPadTime = juce::Time::getMillisecondCounter();
        if (idx < 0) return;
        if (idx < 8) selectPhrase (idx);
        else if (idx < 12) triggerFill (idx - 8);
        else if (idx == 12) setBreak();
        else if (idx == 13) stop();
        else if (idx == 14) toggleLatch();
        else if (idx == 15) setEnergy ((energy + 1) % 4);
    }

    // ---------------------------------------------------------------- proceso
    void process (int numSamples, double hostPpq, double bpm, bool hostPlaying,
                  juce::MidiBuffer& out, int style, float swing, int octave)
    {
        const auto& B = bank();
        styleIdx = juce::jlimit (0, (int) B.styles.size() - 1, style);
        swingAmt = swing; octaveShift = octave;
        bpm = juce::jlimit (30.0, 300.0, bpm > 0 ? bpm : 120.0);
        const double pps = bpm / 60.0 / sr; // negras por muestra

        double ppq0 = hostPlaying ? hostPpq : internalPpq;
        if (hostPlaying && wasHostPlaying && lastPpqEnd >= 0.0 && std::abs (ppq0 - lastPpqEnd) > 0.05)
            allOff (out, 0); // salto de transporte (loop, localizar)
        wasHostPlaying = hostPlaying;

        const bool shouldBeActive = ! stopped && haveChord && (! held.empty() || latch.load());
        if (shouldBeActive && ! active)
        {
            active = true;
            if (! hostPlaying) { internalPpq = 0.0; ppq0 = 0.0; }
            if (pendingPhrase >= 0) { phraseIdx = pendingPhrase; pendingPhrase = -1; breakMode = false; }
            if (pendingBreak) { breakMode = true; pendingBreak = false; }
            startK = (long long) std::ceil (ppq0 * 4.0 - 1e-6);
        }
        else if (! shouldBeActive && active)
        {
            active = false; allOff (out, 0); fillIdx = -1; pendingFill = -1;
        }

        if (chordChanged && active) revoice (out);
        chordChanged = false;

        const double ppq1 = ppq0 + numSamples * pps;

        if (active)
        {
            const long long kFirst = (long long) std::floor (ppq0 * 4.0) - 1;
            const long long kLast  = (long long) std::ceil (ppq1 * 4.0) + 1;
            for (long long k = kFirst; k <= kLast; ++k)
            {
                if (k < 0) continue;
                const double t = stepTime (k);
                if (t < ppq0 || t >= ppq1) continue;
                const int off = juce::jlimit (0, numSamples - 1, (int) ((t - ppq0) / pps));
                emitOffsBefore (t, ppq0, pps, numSamples, out);
                doStep (k, t, off, out);
            }
        }
        emitOffsBefore (ppq1, ppq0, pps, numSamples, out);

        internalPpq = ppq1;
        lastPpqEnd = ppq1;
        uiActive = active;
        if (! active) uiStep = -1;
    }

private:
    struct ActiveNote { int note; double offPpq; int lane; int tone; char target; int laneOct; float vel; };

    double sr = 44100.0, internalPpq = 0.0, lastPpqEnd = -1.0;
    bool wasHostPlaying = false;
    std::vector<int> held;
    Chord chord; bool haveChord = false, chordChanged = false;
    int energy = 1, phraseIdx = 0, pendingPhrase = -1, pendingFill = -1, fillIdx = -1, styleIdx = 0, octaveShift = 0;
    bool breakMode = false, pendingBreak = false, active = false, stopped = false;
    long long fillEndK = 0, startK = 0;
    float swingAmt = 0.0f;
    std::vector<ActiveNote> act;
    juce::Random rnd;

    double stepTime (long long k) const { return (double) k * 0.25 + ((k & 1) ? swingAmt * 0.0833 : 0.0); }

    void updateChord()
    {
        Chord c = recognise (held);
        if (! c.valid) return;
        if (! haveChord || c.root != chord.root || c.bass != chord.bass || c.tones != chord.tones)
            chordChanged = true;
        chord = c; haveChord = true;
        uiChordRoot = c.root; uiChordQuality = c.quality; uiChordBass = c.bass; uiChordValid = true;
    }

    const Phrase& currentPhrase() const
    {
        const auto& B = bank();
        if (fillIdx >= 0) return B.fills[(size_t) fillIdx];
        if (breakMode) return B.breakPhrase;
        const auto& st = B.styles[(size_t) styleIdx];
        return st[(size_t) juce::jlimit (0, (int) st.size() - 1, phraseIdx)];
    }

    void pitchesFor (char target, int laneOct, int tone, std::vector<int>& p) const
    {
        p.clear();
        const int base = 60 + octaveShift * 12;
        int rootNote = base + chord.root; if (chord.root > 6) rootNote -= 12;
        const int oct = laneOct * 12;
        const auto& tn = chord.tones;
        const int n = (int) tn.size();
        switch (target)
        {
            case 'B': { int b = base - 12 + chord.bass; if (chord.bass > 6) b -= 12; p.push_back (b + oct); break; }
            case 'R': p.push_back (rootNote + oct); break;
            case 'P': p.push_back (rootNote + oct); p.push_back (rootNote + 7 + oct); p.push_back (rootNote + 12 + oct); break;
            case 'C':
                if (tone >= 0) { if (tone < n) p.push_back (rootNote + tn[(size_t) tone] + oct); }
                else for (int i = 0; i < juce::jmin (n, 5); ++i) p.push_back (rootNote + tn[(size_t) i] + oct);
                break;
            case 'T': default:
                if (n > 0) p.push_back (rootNote + tn[(size_t) (tone % n)] + 12 * (tone / n) + oct);
                break;
        }
        for (auto& x : p) x = juce::jlimit (0, 127, x);
    }

    void noteOnAt (int note, float v, int off, juce::MidiBuffer& out)
    {
        for (auto it = act.begin(); it != act.end();)
        {
            if (it->note == note) { out.addEvent (juce::MidiMessage::noteOff (1, note), off); it = act.erase (it); }
            else ++it;
        }
        out.addEvent (juce::MidiMessage::noteOn (1, note, juce::jlimit (0.05f, 1.0f, v)), off);
    }

    void doStep (long long k, double t, int off, juce::MidiBuffer& out)
    {
        if (k % 4 == 0)
        {
            if (pendingPhrase >= 0) { phraseIdx = pendingPhrase; pendingPhrase = -1; breakMode = false; }
            if (pendingBreak) { breakMode = true; pendingBreak = false; }
            if (pendingFill >= 0) { fillIdx = pendingFill; pendingFill = -1; fillEndK = (k / 16 + 1) * 16; }
        }
        if (fillIdx >= 0 && k >= fillEndK) fillIdx = -1;

        const Phrase& ph = currentPhrase();
        const int pos = (int) (k % ph.length);
        uiPhrase = phraseIdx; uiStep = pos; uiKind = fillIdx >= 0 ? 1 : (breakMode ? 2 : 0); uiFill = fillIdx;

        static const float eScale[4] = { 0.6f, 0.78f, 0.9f, 1.0f };
        std::vector<int> pitches;
        for (int li = 0; li < (int) ph.lanes.size(); ++li)
        {
            const auto& ln = ph.lanes[(size_t) li];
            if (energy < ln.minE) continue;
            const char c = ln.steps[(size_t) pos];
            float v = 0.0f; int tone = -1;
            if (ln.target == 'T')
            {
                if (c < '1' || c > '9') continue;
                tone = c - '1'; v = 0.8f;
            }
            else
            {
                if (c == 'X') v = 1.0f;
                else if (c == 'x') v = 0.78f;
                else if (c == 'o') { if (energy < ln.minE + 1) continue; v = 0.5f; }
                else continue;
            }
            int len = 1;
            while (pos + len < ph.length && ln.steps[(size_t) (pos + len)] == '-') ++len;
            const double offPpq = t + len * 0.25 * (len == 1 ? 0.85 : 0.97);

            float vel = v * eScale[energy] + (k % 4 == 0 ? 0.06f : 0.0f) + (rnd.nextFloat() - 0.5f) * 0.08f;

            if (ln.target == 'C')
            {
                pitchesFor ('C', ln.octave, -1, pitches);
                for (int i = 0; i < (int) pitches.size(); ++i)
                {
                    noteOnAt (pitches[(size_t) i], vel, off, out);
                    act.push_back ({ pitches[(size_t) i], offPpq, li, i, 'C', ln.octave, vel });
                }
            }
            else
            {
                pitchesFor (ln.target, ln.octave, tone, pitches);
                for (int i = 0; i < (int) pitches.size(); ++i)
                {
                    noteOnAt (pitches[(size_t) i], vel, off, out);
                    act.push_back ({ pitches[(size_t) i], offPpq, li, ln.target == 'P' ? i : tone, ln.target, ln.octave, vel });
                }
            }
        }
    }

    void emitOffsBefore (double t, double ppq0, double pps, int numSamples, juce::MidiBuffer& out)
    {
        for (auto it = act.begin(); it != act.end();)
        {
            if (it->offPpq <= t)
            {
                const int off = juce::jlimit (0, numSamples - 1, (int) ((it->offPpq - ppq0) / pps));
                out.addEvent (juce::MidiMessage::noteOff (1, it->note), off);
                it = act.erase (it);
            }
            else ++it;
        }
    }

    void allOff (juce::MidiBuffer& out, int off)
    {
        for (auto& a : act) out.addEvent (juce::MidiMessage::noteOff (1, a.note), off);
        act.clear();
    }

    void revoice (juce::MidiBuffer& out)
    {
        std::vector<int> p;
        std::vector<ActiveNote> next;
        for (auto& a : act)
        {
            if (a.target == 'P') { p.clear(); pitchesFor ('P', a.laneOct, 0, p); }
            else if (a.target == 'C') pitchesFor ('C', a.laneOct, a.tone, p);
            else pitchesFor (a.target, a.laneOct, a.tone < 0 ? 0 : a.tone, p);
            int np = -1;
            if (a.target == 'P') { if (a.tone < (int) p.size()) np = p[(size_t) a.tone]; }
            else if (! p.empty()) np = p[0];
            if (np == a.note) { next.push_back (a); continue; }
            out.addEvent (juce::MidiMessage::noteOff (1, a.note), 0);
            if (np >= 0)
            {
                bool dup = false;
                for (auto& n : next) if (n.note == np) dup = true;
                if (! dup) { auto b = a; b.note = np; next.push_back (b); }
            }
        }
        for (auto& n : next)
        {
            bool kept = false;
            for (auto& a : act) if (a.note == n.note && a.lane == n.lane && a.tone == n.tone) kept = true;
            if (! kept) out.addEvent (juce::MidiMessage::noteOn (1, n.note, juce::jlimit (0.05f, 1.0f, n.vel)), 0);
        }
        act = next;
    }
};
} // namespace traca
