// ChampinAudio Bacallà — processador
#include "PluginProcessor.h"
#include "BacallaCard.h"
#include "PluginEditor.h"
#include "BacallaStrings.h"

using APVTS = juce::AudioProcessorValueTreeState;
using namespace bacalla;

namespace
{
    std::unique_ptr<juce::AudioParameterFloat> fl (const char* id, const char* name, float lo, float hi, float def,
                                                   float centre = -1.f, const char* unit = "", int decimals = 2)
    {
        juce::NormalisableRange<float> r (lo, hi);
        if (centre > 0) r.setSkewForCentre (centre);
        auto attrs = juce::AudioParameterFloatAttributes().withLabel (unit)
            .withStringFromValueFunction ([decimals] (float v, int) { return juce::String (v, decimals); });
        return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, juce::String::fromUTF8 (name), r, def, attrs);
    }
    std::unique_ptr<juce::AudioParameterFloat> pct (const char* id, const char* name, float def)
    {
        auto attrs = juce::AudioParameterFloatAttributes().withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.f)); })
            .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100.f; });
        return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, juce::String::fromUTF8 (name),
                                                            juce::NormalisableRange<float> (0.f, 1.f), def, attrs);
    }
    std::unique_ptr<juce::AudioParameterChoice> ch (const char* id, const char* name, juce::StringArray opts, int def)
    {
        return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, juce::String::fromUTF8 (name), opts, def);
    }
    std::unique_ptr<juce::AudioParameterBool> bo (const char* id, const char* name, bool def)
    {
        return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, juce::String::fromUTF8 (name), def);
    }

    inline float softClip (float x)
    {
        const float a = std::abs (x);
        if (a < 0.85f) return x;
        const float y = 0.85f + 0.15f * fastTanh ((a - 0.85f) / 0.15f);
        return x < 0 ? -y : y;
    }
}

APVTS::ParameterLayout BacallaProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> v;
    {
        auto attrs = juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float h, int) { return horaText (h, 0); });
        v.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "hora", 1 }, "Hora de la Ruta",
                                                                 juce::NormalisableRange<float> (0.f, 1.f), 0.45f, attrs));
    }
    v.push_back (bo ("dilluns", u8"Dilluns al matí", false));
    v.push_back (pct ("ressaca", "Ressaca", 0.5f));
    v.push_back (pct ("boira", "Boira", 0.4f));
    v.push_back (ch ("lentitud", "Lentitud", { "x1", "x3/4", "x1/2" }, 2));
    v.push_back (fl ("vol", "Volum", -30.f, 6.f, 0.f, -1.f, "dB", 1));

    v.push_back (pct ("lvAsp", "Aspiradora", 0.8f));
    v.push_back (pct ("lvAcid", u8"Àcid", 0.f));
    v.push_back (pct ("lvEstoc", "Estoc", 0.f));
    v.push_back (pct ("lvOrq", "Orquestra", 0.f));
    v.push_back (pct ("lvCrit", "Crit", 0.f));
    v.push_back (pct ("lvSir", "Sirena", 0.f));
    v.push_back (pct ("chAsp", "Aspiradora: caiguda", 0.5f));
    v.push_back (pct ("chAcid", u8"Àcid: forma", 0.f));
    v.push_back (pct ("chEstoc", "Estoc: durada", 0.4f));
    v.push_back (pct ("chOrq", "Orquestra: durada", 0.4f));
    v.push_back (pct ("chCrit", "Crit: vocal", 0.2f));
    v.push_back (pct ("chSir", "Sirena: velocitat", 0.4f));
    v.push_back (ch ("estocTipus", "Estoc: so", { "Orgue", "Piano", "Serres" }, 0));
    v.push_back (ch ("acord", "Estoc: acord", { "Nota sola", "Auto", "Menor", "Major", "Menor 7", "Quinta", "Sus4", "Menor 9" }, 1));

    v.push_back (fl ("cutoff", "Tall", 40.f, 16000.f, 2400.f, 1200.f, "Hz", 0));
    v.push_back (pct ("reso", u8"Ressonància", 0.25f));
    v.push_back (pct ("envAmt", "Env. filtre", 0.35f));
    v.push_back (fl ("fDecay", "Caiguda filtre", 20.f, 3000.f, 300.f, 300.f, "ms", 0));
    v.push_back (pct ("accent", "Accent", 0.5f));
    v.push_back (fl ("attack", "Atac", 0.5f, 3000.f, 3.f, 60.f, "ms", 1));
    v.push_back (fl ("decay", "Caiguda", 20.f, 5000.f, 600.f, 400.f, "ms", 0));
    v.push_back (pct ("sustain", "Sosteniment", 0.8f));
    v.push_back (fl ("release", "Alliberament", 5.f, 5000.f, 220.f, 300.f, "ms", 0));
    v.push_back (fl ("glide", "Glide", 0.f, 500.f, 0.f, 80.f, "ms", 0));
    v.push_back (bo ("mono", "Mono", false));
    v.push_back (ch ("octava", "Octava", { "-2", "-1", "0", "+1", "+2" }, 2));

    v.push_back (bo ("ruta", "Ruta", false));
    v.push_back (bo ("exta", "Exta", false));
    // Macros de la vista simple: 50 % = neutre, per sobre del preset
    v.push_back (pct ("mBrill", "Brillantor", 0.5f));
    v.push_back (pct ("mPes", u8"Contundència", 0.5f));
    v.push_back (pct ("mBrut", "Brutor", 0.5f));
    v.push_back (pct ("mEspai", "Espai", 0.5f));
    {
        auto attrs = juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int n, int) { return noteName (n, 0); });
        v.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "split", 1 }, juce::String::fromUTF8 (u8"Divisió"), 36, 84, 60, attrs));
    }
    v.push_back (bo ("latch", u8"Manté", false));
    v.push_back (pct ("gate", "Durada de nota", 0.6f));
    v.push_back (ch ("rutaOct", "Ruta: octava", { "-1", "0", "+1" }, 1));


    v.push_back (pct ("bits", "12 bits", 0.15f));
    v.push_back (pct ("pa", "Equip", 0.2f));
    v.push_back (pct ("chorus", "Chorus", 0.35f));
    v.push_back (pct ("delay", "Delay", 0.12f));
    v.push_back (ch ("sala", "Sala", { "Nau industrial", "Pineda de platja", u8"Pàrquing a l'alba", "Sala petita" }, 0));
    v.push_back (pct ("salaMix", "Sala: quantitat", 0.18f));
    v.push_back (pct ("bombeig", "Bombeig", 0.f));
    return { v.begin(), v.end() };
}

BacallaProcessor::BacallaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BACALLA", createLayout())
{
    static constexpr const char* ids[] = {
       #define X(n) #n,
        BACALLA_PARAMS
       #undef X
    };
    for (size_t i = 0; i < prm.size(); ++i) { prm[i] = apvts.getRawParameterValue (ids[i]); jassert (prm[i] != nullptr); }

    const auto sys = juce::SystemStats::getUserLanguage().toLowerCase();
    apvts.state.setProperty ("lang", sys.startsWith ("es") ? 1 : (sys.startsWith ("en") ? 2 : 0), nullptr);
    apvts.state.setProperty ("preset", 0, nullptr);
}

bool BacallaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void BacallaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    const float fs = (float) sr;
    synth.prepare (fs);
    chorus.prepare (fs); delay.prepare (fs); rooms.prepare (fs, samplesPerBlock);
    crusher.prepare (fs); sound.prepare (fs); monday.prepare (fs); pump.prepare (fs);
    const auto n = (size_t) std::max (samplesPerBlock, 64);
    for (auto* b : { &mono, &sL, &sR, &dL, &dR, &rvL, &rvR }) b->assign (n, 0.f);
    lastRoomSel = -1;
    lastPhraseK = lastDrumK = -1;
    phraseNote = -1; phraseOffAt = -1; activeRiff = -1;
}

int BacallaProcessor::rutaBaseNote() const
{
    const int pc = lastRoot % 12;
    int base = 60 + pc;
    if (pc > 6) base -= 12;
    return base + ((int) std::lround (p (P::rutaOct)) - 1) * 12;
}

void BacallaProcessor::buildVoiceParams (VoiceParams& vp) const
{
    const float h = p (P::hora);
    const bool mon = p (P::dilluns) > 0.5f;
    const float hang = p (P::ressaca), haze = p (P::boira);
    static constexpr P lvIds[kNumEngines] = { P::lvAsp, P::lvAcid, P::lvEstoc, P::lvOrq, P::lvCrit, P::lvSir };
    static constexpr P chIds[kNumEngines] = { P::chAsp, P::chAcid, P::chEstoc, P::chOrq, P::chCrit, P::chSir };
    for (int i = 0; i < kNumEngines; ++i) { vp.lv[(size_t) i] = p (lvIds[i]); vp.ch[(size_t) i] = p (chIds[i]); }
    vp.estocType = (int) std::lround (p (P::estocTipus));
    static const int chords[8][4] = { { 0 }, { 0, 3, 7 }, { 0, 3, 7 }, { 0, 4, 7 }, { 0, 3, 7, 10 }, { 0, 7, 12 }, { 0, 5, 7 }, { 0, 3, 7, 14 } };
    static const int chordN[8] = { 1, 3, 3, 3, 4, 3, 3, 4 };
    const int c = juce::jlimit (0, 7, (int) std::lround (p (P::acord)));
    vp.chordN = chordN[c];
    for (int i = 0; i < 4; ++i) vp.chord[(size_t) i] = chords[c][i];
    if (c == 1 && quality == 1 && p (P::ruta) > 0.5f) vp.chord[1] = 4;

    const float horaCut = std::exp2 ((h - 0.45f) * 2.2f);
    vp.cutoff = p (P::cutoff) * horaCut * std::exp2 (modWheel * 3.f) * (mon ? std::exp2 (-haze * 1.2f) : 1.f);
    vp.cutoff = juce::jlimit (30.f, 18000.f, vp.cutoff * std::exp2 ((p (P::mBrill) - 0.5f) * 4.f));
    vp.reso = p (P::reso);
    vp.envAmt = p (P::envAmt);
    vp.fDecay = p (P::fDecay) * 0.001f;
    vp.attack = p (P::attack) * 0.001f + (mon ? hang * 0.06f : 0.f);
    vp.decay = p (P::decay) * 0.001f;
    vp.sustain = p (P::sustain);
    vp.release = p (P::release) * 0.001f * (mon ? 1.f + hang * 1.2f : 1.f);
    vp.glide = p (P::glide) * 0.001f;
    vp.accentAmt = p (P::accent);
    vp.diveMul = 0.6f + 0.8f * h;
    vp.drift = mon ? hang * 0.18f : 0.f;
    vp.transpose = ((float) std::lround (p (P::octava)) - 2.f) * 12.f + bend;
}

void BacallaProcessor::startRiff (int idx, float vel, int offset)
{
    const bool restart = activeRiff != idx || ! blockPlaying;
    activeRiff = idx; riffVel = vel;
    uiRiff.store (idx);
    if (! restart) return;
    if (blockPlaying)
    {
        // S'alinea amb la graella del tema; si arribes una mica tard, sona ja
        const double posAt = blockStepPos + offset / stepLen;
        const double fr = posAt - std::floor (posAt);
        lastPhraseK = (int64_t) std::floor (posAt) - (fr < 0.3 ? 1 : 0);
    }
    else
    {
        blockStepPos = -offset / stepLen;
        lastPhraseK = -1;
    }
}

void BacallaProcessor::stopRiff()
{
    if (phraseNote >= 0) synth.noteOff (phraseNote);
    phraseNote = -1; phraseOffAt = -1; activeRiff = -1; prevStepNote = -1;
    uiRiff.store (-1);
}

void BacallaProcessor::handleMidi (const juce::MidiMessage& m, const VoiceParams& vp)
{
    const bool ruta = p (P::ruta) > 0.5f;
    const int split = (int) std::lround (p (P::split));
    const bool latch = p (P::latch) > 0.5f;
    if (m.isNoteOn())
    {
        const int n = m.getNoteNumber();
        const float v = m.getFloatVelocity();
        if (m.getChannel() == 10)
        {
            return;   // canal de bateria: caixa de ritmes eliminada
        }
        if (ruta)
        {
            if (n < split)
            {
                leftHeld.addIfNotAlreadyThere (n);
                int lo = 127; for (int x : leftHeld) lo = std::min (lo, x);
                lastRoot = lo;
                bool has3 = false, has4 = false;
                for (int x : leftHeld) { const int iv = (x - lo) % 12; has3 |= iv == 3; has4 |= iv == 4; }
                if (has4 && ! has3) quality = 1; else if (has3) quality = 0;
                uiRoot.store (lastRoot % 12); uiMajor.store (quality);
            }
            else
            {
                const int idx = (n - split) % (int) riffs().size();
                rightHeld.removeAllInstancesOf (n); rightHeld.add (n);
                if (latch && idx == activeRiff) stopRiff();
                else startRiff (idx, juce::jmax (0.35f, v), currentOffset);
            }
            return;
        }
        sustained.removeAllInstancesOf (n);
        synth.noteOn (n, v, v > 0.84f, false, vp);
    }
    else if (m.isNoteOff())
    {
        const int n = m.getNoteNumber();
        if (m.getChannel() == 10) return;
        if (ruta)
        {
            if (n < split) leftHeld.removeAllInstancesOf (n);
            else
            {
                rightHeld.removeAllInstancesOf (n);
                if (! latch)
                {
                    if (rightHeld.isEmpty()) stopRiff();
                    else
                    {
                        const int idx = (rightHeld.getLast() - split) % (int) riffs().size();
                        if (idx != activeRiff) startRiff (idx, riffVel, currentOffset);
                    }
                }
            }
            synth.noteOff (n);   // per si la nota havia entrat abans d'encendre la Ruta
            return;
        }
        if (sustainOn) sustained.addIfNotAlreadyThere (n);
        else synth.noteOff (n);
    }
    else if (m.isSustainPedalOn()) sustainOn = true;
    else if (m.isSustainPedalOff())
    {
        sustainOn = false;
        for (int n : sustained) synth.noteOff (n);
        sustained.clear();
    }
    else if (m.isController() && m.getControllerNumber() == 1) modWheel = m.getControllerValue() / 127.f;
    else if (m.isPitchWheel()) bend = (float) (m.getPitchWheelValue() - 8192) / 8192.f * 2.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        synth.allOff(); stopRiff(); leftHeld.clear(); rightHeld.clear(); sustained.clear();
    }
}

void BacallaProcessor::phraseStep (int64_t k, const VoiceParams& vp)
{
    if (activeRiff < 0) return;
    const auto& riff = riffs()[(size_t) activeRiff];
    const int len = (int) riff.steps.size();
    const int idx = (int) (((k % len) + len) % len);
    uiRiffStep.store (idx); uiRiffLen.store (len);
    const auto& s = riff.steps[(size_t) idx];

    bool trig = s.on;
    int semi = s.semi;
    bool acc = s.accent, slide = s.slide;
    float vel = riffVel * (s.accent ? 1.f : 0.8f);
    float gateFrac = p (P::gate);
    if (riff.dense)
    {
        // De nit prima, de matinada plena
        if (curHora < 0.22f && (idx & 1) && s.on && ! s.accent) trig = false;
        if (curHora > 0.78f && ! s.on && ! s.tie && prevStepNote >= 0 && (idx & 1))
        {
            trig = true; semi = prevStepSemi + ((idx & 2) ? 12 : 0);
            vel *= 0.5f; acc = false; slide = false; gateFrac = 0.35f;
        }
    }
    if (! trig) return;

    const int semiQ = quality == 1 ? toMajor (semi) : semi;
    const int note = juce::jlimit (0, 127, rutaBaseNote() + semiQ);
    int ties = 0;
    while (ties < len - 1 && riff.steps[(size_t) ((idx + ties + 1) % len)].tie) ++ties;
    double lenSteps = ties > 0 ? ties + 0.92 : gateFrac;
    if (riff.steps[(size_t) ((idx + ties + 1) % len)].slide) lenSteps = ties + 1.08;   // la 303 manté la nota per lliscar

    if (slide && phraseNote >= 0)
        synth.noteOn (note, vel, acc, true, vp);
    else
    {
        if (phraseNote >= 0) synth.noteOff (phraseNote);
        synth.noteOn (note, vel, acc, false, vp);
    }
    phraseNote = note;
    phraseOffAt = sampleClock + currentOffset + (int64_t) (lenSteps * stepLen);
    prevStepNote = note; prevStepSemi = s.on ? s.semi : prevStepSemi;
}

void BacallaProcessor::drumStep (int64_t k)
{
    // Graella de 16 pols: només marca el bombeig (sidechain) a cada negra
    const int step = (int) (((k % 16) + 16) % 16);
    if (p (P::bombeig) > 0.001f && (step % 4) == 0) addPump (currentOffset);
}

void BacallaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if ((int) mono.size() < n) for (auto* b : { &mono, &sL, &sR, &dL, &dR, &rvL, &rvR }) b->resize ((size_t) n);
    std::fill_n (mono.data(), n, 0.f);
    std::fill_n (dL.data(), n, 0.f); std::fill_n (dR.data(), n, 0.f);

    {
        // Exta: pujada ràpida (~30 ms) i baixada lenta (~1,2 s)
        const float tau = p (P::exta) > 0.5f ? 0.03f : 1.2f;
        const float tgt = p (P::exta) > 0.5f ? 1.f : 0.f;
        extaAmt += (tgt - extaAmt) * (1.f - std::exp (-(float) n / ((float) sr * tau)));
    }
    VoiceParams vp; buildVoiceParams (vp);
    vp.transpose += 0.7f * extaAmt;   // Exta: puja mig to
    synth.setMono (p (P::mono) > 0.5f);

    double bpm = 125.0, ppq = 0.0; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    bpm = juce::jlimit (40.0, 250.0, bpm);

    const bool mon = p (P::dilluns) > 0.5f;
    static const double lentF[3] = { 1.0, 0.75, 0.5 };
    const double lent = mon ? lentF[juce::jlimit (0, 2, (int) std::lround (p (P::lentitud)))] : 1.0;
    curHora = p (P::hora);
    beatSec = (float) (60.0 / bpm / lent);
    stepLen = sr * 60.0 / bpm / 4.0 / lent;

    if (p (P::ruta) < 0.5f && activeRiff >= 0) { stopRiff(); leftHeld.clear(); rightHeld.clear(); }

    blockPlaying = playing;
    const double hostPos = ppq * 4.0 * lent;
    if (playing)
    {
        if (! wasPlaying || hostPos < (double) lastDrumK - 1.0 || hostPos > (double) lastDrumK + 4.0)
        {
            lastDrumK = (int64_t) std::ceil (hostPos - 1e-9) - 1;
            if (activeRiff >= 0) lastPhraseK = lastDrumK;
        }
        blockStepPos = hostPos;
    }
    else
    {
        if (wasPlaying) { if (activeRiff >= 0) { freePos = 0; lastPhraseK = -1; } }
        blockStepPos = freePos;
    }
    wasPlaying = playing;
    uiPlaying.store (playing);

    const double swingShift = 0.0;   // swing eliminat amb la bateria

    nPump = 0;
    auto it = midi.cbegin();
    int pos = 0;
    int guard = 0;
    while (pos < n && ++guard < 100000)
    {
        currentOffset = pos;
        int nextMidi = n;
        if (it != midi.cend()) nextMidi = juce::jlimit (pos, n, (*it).samplePosition);

        int nextPhrase = n;
        if (activeRiff >= 0)
        {
            const double off = ((double) (lastPhraseK + 1) - blockStepPos) * stepLen;
            nextPhrase = juce::jlimit (pos, n, (int) std::ceil (off - 1e-7));
            if (off >= (double) n) nextPhrase = n;
        }
        int nextDrum = n;
        if (playing)
        {
            const int64_t k = lastDrumK + 1;
            const double off = ((double) k + ((k & 1) ? swingShift : 0.0) - blockStepPos) * stepLen;
            nextDrum = off >= (double) n ? n : juce::jlimit (pos, n, (int) std::ceil (off - 1e-7));
        }
        int nextOff = n;
        if (phraseOffAt >= 0)
        {
            const int64_t rel = phraseOffAt - sampleClock;
            if (rel < n) nextOff = (int) juce::jlimit ((int64_t) pos, (int64_t) n, rel);
        }

        const int next = std::min ({ nextMidi, nextPhrase, nextDrum, nextOff });
        if (next > pos)
        {
            synth.render (mono.data() + pos, next - pos, vp);
            pos = next;
            continue;
        }
        currentOffset = pos;
        if (phraseOffAt >= 0 && nextOff == pos && phraseOffAt - sampleClock <= pos)
        {
            if (phraseNote >= 0) synth.noteOff (phraseNote);
            phraseNote = -1; phraseOffAt = -1;
            continue;
        }
        if (it != midi.cend() && nextMidi == pos)
        {
            const auto meta = *it;
            const int before = nPump;
            handleMidi (meta.getMessage(), vp);
            for (int i = before; i < nPump; ++i) if (pumpTrig[(size_t) i] < 0) pumpTrig[(size_t) i] = pos;
            ++it;
            continue;
        }
        if (playing && nextDrum == pos) { ++lastDrumK; drumStep (lastDrumK); continue; }
        if (activeRiff >= 0 && nextPhrase == pos) { ++lastPhraseK; phraseStep (lastPhraseK, vp); continue; }
        // No hauria de passar: avança per seguretat
        synth.render (mono.data() + pos, 1, vp);
        ++pos;
    }
    sampleClock += n;
    if (! playing) freePos = blockStepPos + n / stepLen;
    if (activeRiff < 0 && ! playing) { freePos = 0; }

    // ---------------------------------------------------------------- efectes
    const float hang = p (P::ressaca), haze = p (P::boira);
    const float mSp = p (P::mEspai) - 0.5f, mPu = p (P::mPes) - 0.5f, mDi = p (P::mBrut) - 0.5f;
    chorus.process (mono.data(), sL.data(), sR.data(), n, juce::jlimit (0.f, 1.f, p (P::chorus) + 0.6f * mSp));
    delay.process (sL.data(), sR.data(), n, juce::jlimit (0.f, 1.f, p (P::delay) + 0.4f * extaAmt + 0.5f * mSp), beatSec);
    const float pumpDepth = juce::jlimit (0.f, 1.f, p (P::bombeig) + 0.35f * extaAmt + 0.8f * mPu);
    if (pumpDepth > 0.001f)
    {
        int ti = 0;
        std::sort (pumpTrig.begin(), pumpTrig.begin() + nPump);
        for (int i = 0; i < n; ++i)
        {
            while (ti < nPump && pumpTrig[(size_t) ti] <= i) { pump.trigger(); ++ti; }
            const float g = pump.next (pumpDepth, beatSec);
            sL[(size_t) i] *= g; sR[(size_t) i] *= g;
        }
    }
    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : sR.data();
    for (int i = 0; i < n; ++i)
    {
        rvL[(size_t) i] = sL[(size_t) i];
        rvR[(size_t) i] = sR[(size_t) i];
        outL[i] = sL[(size_t) i];
        outR[i] = sR[(size_t) i];
    }
    const int room = (int) std::lround (p (P::sala));
    const float wash = mon ? haze : 0.f;
    if (room != lastRoomSel || std::abs (wash - lastWash) > 0.01f) { rooms.setRoom (room, wash); lastRoomSel = room; lastWash = wash; }
    const float roomMix = p (P::salaMix) * (1.2f - 0.5f * curHora) + (mon ? haze * 0.35f : 0.f) + 0.4f * extaAmt + 0.6f * mSp;
    rooms.process (rvL.data(), rvR.data(), outL, outR, n, juce::jlimit (0.f, 1.f, roomMix));
    crusher.process (outL, outR, n, juce::jlimit (0.f, 1.f, p (P::bits) + 0.5f * extaAmt + mDi));
    sound.process (outL, outR, n, std::max (0.f, p (P::pa) + 0.6f * mPu) * (0.7f + 0.9f * curHora) * (mon ? 1.f - 0.4f * hang : 1.f));
    monday.process (outL, outR, n, mon, hang, haze);

    const float g = juce::Decibels::decibelsToGain (p (P::vol));
    float peak = 0;
    for (int i = 0; i < n; ++i)
    {
        outL[i] = softClip (outL[i] * g);
        outR[i] = softClip (outR[i] * g);
        peak = std::max (peak, std::max (std::abs (outL[i]), std::abs (outR[i])));
    }
    if (buffer.getNumChannels() == 1)
        for (int i = 0; i < n; ++i) outL[i] = 0.5f * (outL[i] + sR[(size_t) i]);
    uiLevel.store (std::max (peak, uiLevel.load() * 0.9f));
}

void BacallaProcessor::setCurrentProgram (int i)
{
    if (i >= 0 && i < getNumPrograms() && i != currentPreset()) applyPreset (i);
}

const juce::String BacallaProcessor::getProgramName (int i)
{
    if (i < 0 || i >= getNumPrograms()) return {};
    return juce::String::fromUTF8 (presets()[(size_t) i].name);
}

void BacallaProcessor::applyPreset (int index)
{
    const auto& all = presets();
    if (index < 0 || index >= (int) all.size()) return;
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            if (r->getParameterID() == "vol") continue;   // el volum no canvia amb el preset
            r->setValueNotifyingHost (r->getDefaultValue());
        }
    for (auto& [id, val] : all[(size_t) index].values)
        if (auto* r = apvts.getParameter (id))
            r->setValueNotifyingHost (r->convertTo0to1 (val));
    apvts.state.setProperty ("preset", index, nullptr);
}

juce::AudioProcessorEditor* BacallaProcessor::createEditor() { return new BacallaCardEditor (*this); }

void BacallaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void BacallaProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BacallaProcessor(); }
