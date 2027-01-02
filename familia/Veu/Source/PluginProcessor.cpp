#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace veu;

static const char* macroIds[4] = { "m_clean", "m_comp", "m_color", "m_space" };

juce::AudioProcessorValueTreeState::ParameterLayout VeuProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& d : paramDefs())
    {
        const juce::String name = juce::String::fromUTF8 (d.name.ca);
        if (d.kind == Kind::toggle) l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { d.id, 2 }, name, d.def > 0.5f));
        else if (d.kind == Kind::choice)
        { juce::StringArray c; for (auto& t : d.choices) c.add (juce::String::fromUTF8 (t.ca));
          l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { d.id, 2 }, name, c, (int) d.def)); }
        else
        { juce::NormalisableRange<float> r (d.lo, d.hi); if (d.skewCentre > d.lo && d.skewCentre < d.hi) r.setSkewForCentre (d.skewCentre);
          const float span = d.hi - d.lo; const int dec = span >= 50 ? 0 : span > 5 ? 1 : 2;
          const juce::String unit = d.unit;
          auto toText = [dec, unit] (float v, int) { if (std::abs (v) < 0.05f) v = 0; juce::String t = std::abs (v) >= 1000 && unit == "Hz" ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String (v, dec) + (unit.isEmpty() ? "" : " " + unit); return t; };
          l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { d.id, 2 }, name, r, d.def, juce::AudioParameterFloatAttributes().withLabel (d.unit).withStringFromValueFunction (toText))); }
    }
    const char* mn[4] = { "Neteja", "Compressió", "Color", "Espai" };
    for (int i = 0; i < 4; ++i)
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { macroIds[i], 2 }, juce::String::fromUTF8 (mn[i]), juce::NormalisableRange<float> (0, 1), 0.5f));
    return l;
}

VeuProcessor::VeuProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VEU", layout())
{
    for (const auto& d : paramDefs()) raw.push_back (apvts.getRawParameterValue (d.id));
    for (int i = 0; i < 4; ++i) macro[i] = apvts.getRawParameterValue (macroIds[i]);
    setCurrentProgram (0);
    startTimerHz (5);
}

VeuProcessor::~VeuProcessor() { stopTimer(); fitPool.removeAllJobs (true, 4000); }

// ------------------------------------------------------------------ volum dels presets
// En triar un preset, l'entrada i la sortida ja surten ben posades al mateix moment: presetTrimDb() diu quant guanya cada
// preset amb una veu a kWorkLufs, i aquí només cal saber a quin nivell canta la teva. Després no es mou res.
// Si encara no ha sonat cap veu, es fa una sola vegada quan n'hagi sentit segon i mig. L'ESCOLTA sí que ho mesura passant-hi la veu.
void VeuProcessor::hearVoice()
{
    if (engine.memory.seconds() < 1.5f) return;
    const auto v = engine.memory.copy(); const float l = loudness (v.data(), v.data(), (int) v.size(), (float) sampleRate);
    if (l > -60 && std::abs (l - voiceLufs) > 3.0f) voiceLufs = l;      // dins de 3 dB no es toca: els presets s'han de poder comparar
}

void VeuProcessor::levelPreset (veu::Params& p, int i) const
{
    const float want = presetInGain (i);
    p.inGain = juce::jlimit (-24.0f, 24.0f, want + (voiceLufs > -60 ? kWorkLufs - voiceLufs : 0.0f));
    p.outGain = juce::jlimit (-24.0f, 12.0f, presetTrimDb (i) - (p.inGain - want));
}

void VeuProcessor::setGains (float in, float out)
{
    auto set = [this] (const char* id, float v) { if (auto* q = apvts.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } };
    set ("in_gain", in); set ("out_gain", out);
}

void VeuProcessor::askFit (bool measure)
{
    ++fitToken; fitMeasure = measure; fitBusy = false; fitWantIn = presetInGain (currentPreset);
    fitIn = apvts.getRawParameterValue ("in_gain")->load(); fitOut = apvts.getRawParameterValue ("out_gain")->load();
    fitState = 1;
}

void VeuProcessor::timerCallback()
{
    if (fitState.load() != 1 || fitBusy || isNonRealtime()) return;
    // si ja has tocat l'entrada o la sortida, mana la teva mà
    if (std::abs (apvts.getRawParameterValue ("in_gain")->load() - fitIn) > 0.05f || std::abs (apvts.getRawParameterValue ("out_gain")->load() - fitOut) > 0.05f) { fitState = 0; return; }
    if (fitMeasure) { if (engine.memory.seconds() >= 3.0f) runFit(); return; }
    hearVoice();
    if (voiceLufs > -60) { Params p; levelPreset (p, currentPreset); setGains (p.inGain, p.outGain); fitState = 2; }
}

void VeuProcessor::runFit()
{
    fitBusy = true;
    Macros m { macro[0]->load(), macro[1]->load(), macro[2]->load(), macro[3]->load() };
    const int token = fitToken;
    juce::WeakReference<VeuProcessor> weak (this);
    fitPool.addJob ([weak, token, p = applyMacros (currentParams(), m), want = fitWantIn, voice = engine.memory.copy(), sr = (float) sampleRate, bpm = lastBpm.load()]
    {
        juce::ScopedNoDenormals noDenormals;      // les cues que s'apaguen no han d'encallar el càlcul
        const auto f = fitToVoice (p, want, voice, sr, bpm);
        juce::MessageManager::callAsync ([weak, token, f]
        {
            auto* self = weak.get();
            if (self == nullptr || self->fitToken != token) return;      // mentrestant has triat un altre preset
            self->fitBusy = false;
            if (! f.valid) { self->fitState = 0; return; }
            self->setGains (f.inGain, f.outGain);
            self->fitState = 2;
        });
    });
}

bool VeuProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void VeuProcessor::prepareToPlay (double sr, int block)
{
    sampleRate = sr;
    engine.prepare (sr, std::max (block, 32));
    monoR.assign ((size_t) std::max (block, 32) * 2, 0.0f);
    setLatencySamples (engine.latency());
    for (auto& d : bypD) d.assign ((size_t) engine.latency(), 0.0f);
    bypP = 0;
}

Params VeuProcessor::currentParams() const
{
    Params p; const auto& d = paramDefs();
    for (size_t i = 0; i < d.size(); ++i) d[i].apply (p, raw[i]->load());
    return p;
}

void VeuProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buf.getNumSamples();
    if (buf.getNumChannels() < 1 || n == 0) return;
    float* L = buf.getWritePointer (0);
    float* R = buf.getNumChannels() > 1 ? buf.getWritePointer (1) : nullptr;
    if (R == nullptr) { if (n > (int) monoR.size()) return; std::copy (L, L + n, monoR.begin()); R = monoR.data(); }   // monoR reservat a prepareToPlay
    if (buf.getNumChannels() > 1 && getTotalNumInputChannels() == 1) std::copy (L, L + n, R);

    Macros m { macro[0]->load(), macro[1]->load(), macro[2]->load(), macro[3]->load() };
    engine.p = applyMacros (currentParams(), m);
    double bpm = 120;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm()) bpm = *b;
    lastBpm = bpm;

    for (int s = 0; s < n; )
    {
        int m2 = std::min (n - s, (int) engine.dryOut[0].size());
        engine.process (L + s, R + s, m2, bpm);
        if (engine.listening) listenSamples = listenSamples.load() + m2;
        // A/B honest: l'original es compara al mateix volum que el processat
        double w = 0, d = 0;
        for (int i = 0; i < m2; ++i) { w += L[s + i] * L[s + i] + R[s + i] * R[s + i]; d += engine.dryOut[0][(size_t) i] * engine.dryOut[0][(size_t) i] + engine.dryOut[1][(size_t) i] * engine.dryOut[1][(size_t) i]; }
        const float c = std::exp (-(float) m2 / (float) (0.8 * sampleRate));
        rmsWet = (float) w / m2 + c * (rmsWet - (float) w / m2); rmsDry = (float) d / m2 + c * (rmsDry - (float) d / m2);
        const float target = juce::jlimit (0.06f, 16.0f, std::sqrt ((rmsWet + 1e-12f) / (rmsDry + 1e-12f)));
        if (abOriginal)
            for (int i = 0; i < m2; ++i) { abGain += 0.002f * (target - abGain); L[s + i] = engine.dryOut[0][(size_t) i] * abGain; R[s + i] = engine.dryOut[1][(size_t) i] * abGain; }
        else abGain = target;
        s += m2;
    }
}

// amb el bypass del DAW també cal el mateix retard
void VeuProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const int n = buffer.getNumSamples(), nch = juce::jmin (2, buffer.getNumChannels()), len = (int) bypD[0].size();
    if (getTotalNumInputChannels() == 1 && nch > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    if (len == 0) return;
    for (int i = 0; i < n; ++i)
    {
        for (int c = 0; c < nch; ++c) std::swap (buffer.getWritePointer (c)[i], bypD[c][(size_t) bypP]);
        bypP = (bypP + 1) % len;
    }
}

void VeuProcessor::loadParams (const Params& p, bool resetMacros)
{
    const auto& d = paramDefs();
    for (size_t i = 0; i < d.size(); ++i)
        if (auto* pr = apvts.getParameter (d[i].id))
        { float v = d[i].get (p); pr->beginChangeGesture(); pr->setValueNotifyingHost (pr->convertTo0to1 (juce::jlimit (d[i].lo, d[i].hi, v))); pr->endChangeGesture(); }
    if (resetMacros)
        for (auto* id : macroIds) if (auto* pr = apvts.getParameter (id)) pr->setValueNotifyingHost (0.5f);
}

void VeuProcessor::setCurrentProgram (int i)
{
    const auto& ps = presets();
    if (i < 0 || i >= (int) ps.size()) return;
    currentPreset = i;
    Params p = basePreset(); ps[(size_t) i].make (p);
    hearVoice(); levelPreset (p, i);      // tots els presets sonen al volum de l'original, des del primer moment
    loadParams (p, true);
    if (voiceLufs > -60) { ++fitToken; fitBusy = false; fitState = 2; } else askFit (false);
}

const juce::String VeuProcessor::getProgramName (int i) { return (i >= 0 && i < getNumPrograms()) ? presetName (i) : juce::String(); }

void VeuProcessor::startListening() { engine.listener.reset(); listenSamples = 0; engine.listening = true; }

bool VeuProcessor::finishListening()
{
    engine.listening = false;
    juce::Thread::sleep (30);    // deixa acabar el bloc d'àudio en curs
    auto base = currentParams();
    lastResult = engine.listener.analyse (base);
    if (! lastResult.valid) return false;
    // l'ESCOLTA només toca la base (neteja, nivell, de-esser, compressió); el color i els efectes del preset es queden
    hearVoice(); levelPreset (lastResult.suggested, currentPreset);
    loadParams (lastResult.suggested, true);
    askFit (true);      // i la sortida, al volum de l'original
    return true;
}

void VeuProcessor::getStateInformation (juce::MemoryBlock& mb)
{
    auto st = apvts.copyState();
    st.setProperty ("veu2", 1, nullptr); st.setProperty ("voice", voiceLufs, nullptr); st.setProperty ("lang", (int) lang, nullptr); st.setProperty ("preset", currentPreset, nullptr);
    std::unique_ptr<juce::XmlElement> x (st.createXml()); copyXmlToBinary (*x, mb);
}

void VeuProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> x (getXmlFromBinary (data, size));
    if (x == nullptr) return;
    auto st = juce::ValueTree::fromXml (*x);
    if (! st.isValid()) return;
    lang = (champin::Lang) (int) st.getProperty ("lang", 0);
    voiceLufs = (float) st.getProperty ("voice", -100.0f);
    if (! (bool) st.getProperty ("veu2", false))
    {   // sessió feta amb Veu 1.0: els paràmetres volen dir coses diferents, així que es carrega el preset equivalent pel nom
        juce::String old = st.getProperty ("presetName", "").toString();
        int idx = 0; for (int i = 0; i < getNumPrograms(); ++i) for (auto l : { champin::Lang::ca, champin::Lang::es, champin::Lang::en })
            if (champin::tr (presets()[(size_t) i].name, l) == old) idx = i;
        setCurrentProgram (idx); return;
    }
    if (st.hasType (apvts.state.getType())) apvts.replaceState (st);
    fitState = 0; ++fitToken;      // un projecte desat sona tal com el vas deixar
    currentPreset = (int) st.getProperty ("preset", 0);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VeuProcessor(); }
