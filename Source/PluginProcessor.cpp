// ChampinAudio Traca - procesador
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace traca;

// Zonas del teclado (numeración de Logic: C3 = 60)
static constexpr int kCharLo = 36, kCharHi = 47;     // C1-B1  carácter
static constexpr int kChordLo = 48, kChordHi = 71;   // C2-B3  acordes
static constexpr int kKeysPhraseLo = 72, kKeysPhraseHi = 83; // C4-B4 frases (modo teclas)
static constexpr int kPadChannel = 10, kPadLo = 36, kPadHi = 51;

TracaProcessor::TracaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TRACA", createLayout())
{
    for (int i = 0; i < 16; ++i) synth.addVoice (new TracaVoice (&sound));
    synth.addSound (new TracaSound());
    synth.setNoteStealingEnabled (true);
    setCurrentProgram (0);
}

bool TracaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& o = layouts.getMainOutputChannelSet();
    return o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono();
}

void TracaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    synth.setCurrentPlaybackSampleRate (sampleRate);
    phrases.prepare (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 2 };
    chorus.prepare (spec); chorus.setRate (0.6f); chorus.setDepth (0.35f); chorus.setCentreDelay (9.0f); chorus.setFeedback (0.1f);
    reverb.prepare (spec);

    delayBuf.setSize (2, (int) (sampleRate * 4.0) + 1);
    delayBuf.clear(); delayWrite = 0; delayLpL = delayLpR = 0;
    outGain.reset (sampleRate, 0.05);
    synthMidi.ensureSize (4096);
}

void TracaProcessor::setKeyHeld (int note, bool on)
{
    auto& a = note < 64 ? heldKeysLo : heldKeysHi;
    const juce::uint64 bit = (juce::uint64) 1 << (note & 63);
    auto v = a.load();
    a.store (on ? (v | bit) : (v & ~bit));
}

void TracaProcessor::computeSoundParams()
{
    auto v = [&] (const char* pid) { return apvts.getRawParameterValue (pid)->load(); };
    auto& s = sound;
    s.engine = (int) v (id::engine);
    s.waveA = (int) v (id::waveA); s.waveB = (int) v (id::waveB);
    s.mixB = v (id::mixB); s.detune = v (id::detune); s.semiB = std::round (v (id::semiB));
    s.sub = v (id::sub); s.noise = v (id::noise); s.pw = v (id::pw);
    s.fmRatio = v (id::fmRatio); s.fmIndex = v (id::fmIndex); s.fmDecay = v (id::fmDecay);
    s.cordaDecay = v (id::cordaDecay); s.cordaBright = v (id::cordaBright);
    s.cutoff = v (id::cutoff); s.reso = v (id::reso); s.fenv = v (id::fenv); s.drive = v (id::drive);
    s.aA = v (id::aA); s.aD = v (id::aD); s.aS = v (id::aS); s.aR = v (id::aR);
    s.fA = v (id::fA); s.fD = v (id::fD); s.fS = v (id::fS); s.fR = v (id::fR);
    s.lfoRate = v (id::lfoRate); s.lfoPitch = v (id::lfoPitch); s.lfoFilter = v (id::lfoFilter);

    // ---- macros (0.5 = tal como viene el preset)
    const float kC = (v (id::cos) - 0.5f) * 2.0f;
    const float kB = (v (id::brillo) - 0.5f) * 2.0f;
    const float kM = juce::jlimit (-1.0f, 1.0f, (v (id::moviment) - 0.5f) * 2.0f + modWheel);

    s.sub = juce::jlimit (0.0f, 1.0f, s.sub + 0.35f * kC);
    s.drive = juce::jlimit (0.0f, 1.0f, s.drive + 0.35f * kC);
    s.cutoff *= std::pow (2.0f, -0.3f * kC);

    s.cutoff *= std::pow (2.0f, 2.2f * kB);
    s.cutoff = juce::jlimit (20.0f, 20000.0f, s.cutoff);
    s.fenv = juce::jlimit (-1.0f, 1.0f, s.fenv + 0.25f * kB);
    s.fmIndex = juce::jlimit (0.0f, 12.0f, s.fmIndex * std::pow (2.0f, kB));
    s.cordaBright = juce::jlimit (0.0f, 1.0f, s.cordaBright + 0.35f * kB);

    if (kM >= 0.0f)
    {
        s.lfoFilter = juce::jlimit (0.0f, 1.0f, s.lfoFilter + 0.45f * kM);
        s.lfoPitch = juce::jlimit (0.0f, 1.0f, s.lfoPitch + 0.12f * kM);
    }
    else { s.lfoFilter *= 1.0f + kM; s.lfoPitch *= 1.0f + kM; }
}

void TracaProcessor::handleInputMidi (const juce::MidiBuffer& in, juce::MidiBuffer& toSynth)
{
    const bool phraseKeys = apvts.getRawParameterValue (id::phraseKeys)->load() > 0.5f;
    const int directLo = phraseKeys ? kKeysPhraseHi + 1 : kKeysPhraseLo;

    for (const auto meta : in)
    {
        const auto m = meta.getMessage();
        const int pos = meta.samplePosition;

        if (m.isController())
        {
            if (m.getControllerNumber() == 1) modWheel = m.getControllerValue() / 127.0f;
            toSynth.addEvent (m, pos);
            continue;
        }
        if (m.isChannelPressure()) { modWheel = juce::jmax (modWheel, m.getChannelPressureValue() / 127.0f); continue; }
        if (m.isAllNotesOff() || m.isAllSoundOff()) { phrases.reset(); toSynth.addEvent (m, pos); continue; }
        if (! m.isNoteOnOrOff()) { toSynth.addEvent (m, pos); continue; }

        const int n = m.getNoteNumber();
        const bool on = m.isNoteOn();

        // Pads del Launchkey (modo Drum, canal 10)
        if (m.getChannel() == kPadChannel)
        {
            if (on && n >= kPadLo && n <= kPadHi) phrases.pad (n - kPadLo);
            continue;
        }

        setKeyHeld (n, on);

        if (n >= kCharLo && n <= kCharHi)
        {
            if (! on) continue;
            switch (n - kCharLo)
            {
                case 0: phrases.setEnergy (0); break;  // C  Suau
                case 2: phrases.setEnergy (1); break;  // D  Base
                case 4: phrases.setEnergy (2); break;  // E  Plena
                case 5: phrases.setEnergy (3); break;  // F  Clímax
                case 7: phrases.setBreak(); break;     // G  Break
                case 9: phrases.stop(); break;         // A  Stop
                case 11: phrases.triggerFill (0); break; // B Fill 1
                case 1: phrases.triggerFill (1); break;  // C# Fill 2
                case 3: phrases.triggerFill (2); break;  // D# Fill 3
                case 6: phrases.triggerFill (3); break;  // F# Fill 4
                case 8: phrases.toggleLatch(); break;    // G# Latch
                default: break;
            }
        }
        else if (n >= kChordLo && n <= kChordHi)
        {
            if (on) phrases.chordNoteOn (n); else phrases.chordNoteOff (n);
        }
        else if (phraseKeys && n >= kKeysPhraseLo && n <= kKeysPhraseHi)
        {
            if (! on) continue;
            static const int map[12] = { 0, 7, 1, 8, 2, 3, 12, 4, 9, 5, 13, 6 }; // blancas: frases 1-7; negras: 8, fill, break, fill, stop
            const int a = map[n - kKeysPhraseLo];
            phrases.pad (a);
        }
        else if (n >= directLo || n < kCharLo)
        {
            toSynth.addEvent (m, pos); // directo: suena el preset a mano
        }
    }
}

void TracaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    if (int pad = uiPadRequest.exchange (-1); pad >= 0)
    {
        if (pad >= 100) phrases.setEnergy (pad - 100);
        else if (pad == 50) phrases.toggleLatch();
        else phrases.pad (pad);
    }

    computeSoundParams();

    // transporte
    double ppq = 0.0, bpm = 120.0; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto p = pos->getPpqPosition()) ppq = *p;
            playing = pos->getIsPlaying();
        }

    synthMidi.clear();
    handleInputMidi (midi, synthMidi);
    midi.clear();

    const int style = (int) apvts.getRawParameterValue (id::style)->load();
    const float swing = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue (id::swing)->load());
    const int octave = (int) apvts.getRawParameterValue (id::octave)->load();
    phrases.process (n, ppq, bpm, playing, synthMidi, style, swing, octave);

    // síntesis en trozos de 32 muestras para que el LFO sea suave
    const double lfoInc = sound.lfoRate / sr;
    for (int start = 0; start < n; start += 32)
    {
        const int len = juce::jmin (32, n - start);
        const float lfo = (float) std::sin (lfoPhase * juce::MathConstants<double>::twoPi);
        for (int v = 0; v < synth.getNumVoices(); ++v)
            if (auto* tv = dynamic_cast<TracaVoice*> (synth.getVoice (v))) tv->setLfo (lfo);
        synth.renderNextBlock (buffer, synthMidi, start, len);
        lfoPhase += lfoInc * len; if (lfoPhase >= 1.0) lfoPhase -= 1.0;
    }

    if (buffer.getNumChannels() < 2) return;

    // ---- efectos
    auto v = [&] (const char* pid) { return apvts.getRawParameterValue (pid)->load(); };
    const float kM = juce::jlimit (-1.0f, 1.0f, (v (id::moviment) - 0.5f) * 2.0f + modWheel);
    const float kE = (v (id::espai) - 0.5f) * 2.0f;
    const float chorusMix = juce::jlimit (0.0f, 1.0f, v (id::chorus) + 0.3f * kM);
    const float delayMix = juce::jlimit (0.0f, 1.0f, v (id::delayMix) + 0.25f * kE);
    const float revMix = juce::jlimit (0.0f, 1.0f, v (id::reverbMix) + 0.35f * kE);
    const float revSize = juce::jlimit (0.0f, 1.0f, v (id::reverbSize) + 0.25f * kE);

    juce::dsp::AudioBlock<float> block (buffer);
    if (chorusMix > 0.001f)
    {
        chorus.setMix (chorusMix * 0.6f);
        chorus.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    if (delayMix > 0.001f)
    {
        static const double beats[] = { 0.25, 0.5, 0.75, 1.0, 1.5 };
        const double dsec = beats[(int) v (id::delayTime)] * 60.0 / juce::jlimit (30.0, 300.0, bpm);
        const int dlen = juce::jlimit (1, delayBuf.getNumSamples() - 1, (int) (dsec * sr));
        const float fb = v (id::delayFb);
        auto* L = buffer.getWritePointer (0); auto* R = buffer.getWritePointer (1);
        auto* dL = delayBuf.getWritePointer (0); auto* dR = delayBuf.getWritePointer (1);
        const int size = delayBuf.getNumSamples();
        for (int i = 0; i < n; ++i)
        {
            int rp = delayWrite - dlen; if (rp < 0) rp += size;
            const float yl = dL[rp], yr = dR[rp];
            delayLpL += 0.35f * (yl - delayLpL); delayLpR += 0.35f * (yr - delayLpR);
            dL[delayWrite] = L[i] + delayLpR * fb; // ping-pong
            dR[delayWrite] = R[i] * 0.3f + delayLpL * fb;
            L[i] += yl * delayMix; R[i] += yr * delayMix;
            if (++delayWrite >= size) delayWrite = 0;
        }
    }

    if (revMix > 0.001f)
    {
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = 0.3f + 0.68f * revSize; rp.damping = 0.45f; rp.width = 1.0f;
        rp.wetLevel = revMix * 0.6f; rp.dryLevel = 1.0f - revMix * 0.35f;
        reverb.setParameters (rp);
        reverb.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    outGain.setTargetValue (juce::Decibels::decibelsToGain (v (id::level)));
    for (int i = 0; i < n; ++i)
    {
        const float g = outGain.getNextValue();
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            const float x = d[i];
            const float y = x - dcX[ch] + 0.9995f * dcY[ch]; dcX[ch] = x; dcY[ch] = y;
            d[i] = std::tanh (y * g * 1.2f) / 1.2f; // limitador suave
        }
    }
}

void TracaProcessor::setCurrentProgram (int index)
{
    const auto& P = presets();
    if (index < 0 || index >= (int) P.size()) return;
    currentProgram = index;

    // todos los parámetros de sonido a su valor por defecto, menos interpretación y volumen
    static const char* keep[] = { id::phraseKeys, id::level, id::octave };
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            bool skip = false;
            for (auto* k : keep) if (rp->getParameterID() == k) skip = true;
            if (! skip) rp->setValueNotifyingHost (rp->getDefaultValue());
        }
    for (auto& [pid, val] : P[(size_t) index].values)
        if (auto* rp = apvts.getParameter (pid))
            rp->setValueNotifyingHost (rp->convertTo0to1 (val));
    if (auto* oct = apvts.getParameter (id::octave))
    {
        float o = 0;
        for (auto& [pid, val] : P[(size_t) index].values) if (juce::String (pid) == id::octave) o = val;
        oct->setValueNotifyingHost (oct->convertTo0to1 (o));
    }
    ++programChanged;
}

const juce::String TracaProcessor::getProgramName (int index)
{
    const auto& P = presets();
    return index >= 0 && index < (int) P.size() ? juce::String (P[(size_t) index].name) : juce::String();
}

void TracaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("lang", language.load(), nullptr);
    state.setProperty ("latch", phrases.latch.load(), nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("energy", phrases.getEnergy(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void TracaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.hasType (apvts.state.getType()))
        {
            language = (int) tree.getProperty ("lang", 0);
            phrases.latch = (bool) tree.getProperty ("latch", false);
            currentProgram = (int) tree.getProperty ("program", 0);
            phrases.setEnergy ((int) tree.getProperty ("energy", 1));
            apvts.replaceState (tree);
            ++programChanged;
        }
    }
}

juce::AudioProcessorEditor* TracaProcessor::createEditor() { return new TracaEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TracaProcessor(); }
