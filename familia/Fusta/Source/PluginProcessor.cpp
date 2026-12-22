// ChampinAudio Fusta 2 — processador
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace fusta;

FustaProcessor::FustaProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::mono(),   true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "FUSTA2", createLayout())
{
    const auto sys = juce::SystemStats::getUserLanguage().toLowerCase();
    language = sys.startsWith ("es") ? 1 : (sys.startsWith ("en") ? 2 : 0);
    startTimerHz (15);
}

FustaProcessor::~FustaProcessor() { stopTimer(); }

juce::AudioProcessorValueTreeState::ParameterLayout FustaProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto pct = [&p] (const char* id, const char* name, float def)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 3 }, name,
                         NormalisableRange<float> (0.f, 100.f, 1.f), def,
                         AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; })));
    };
    pct ("correccio",  "Correccio",  70.f);
    pct ("greus",      "Greus",      30.f);
    pct ("calidesa",   "Calidesa",    0.f);
    pct ("brillantor", "Brillantor", 50.f);
    pct ("control",    "Control",    20.f);
    pct ("amplada",    "Amplada",     0.f);
    pct ("mescla",     "Mescla",    100.f);
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "font", 2 }, "Font",
                     StringArray { "Microfon", "Mobil", "Piezo" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "lowcut", 2 }, "Talla greus",
                     NormalisableRange<float> (0.f, 250.f, 1.f, 0.6f), 0.f,
                     AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 20.f ? String ("Auto") : String (roundToInt (v)) + " Hz"; })));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "hum", 2 }, "Brunzit", StringArray { "No", "50 Hz", "60 Hz" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "sortida", 2 }, "Sortida",
                     NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f,
                     AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "autogain", 2 }, "Iguala volum", true));
    return { p.begin(), p.end() };
}

bool FustaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo()) return false;
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return out.size() >= in.size();
}

fusta::Params FustaProcessor::readParams() const
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    Params p;
    p.correccio = v ("correccio") / 100.f; p.greus = v ("greus") / 100.f; p.calidesa = v ("calidesa") / 100.f;
    p.brillantor = v ("brillantor") / 100.f; p.control = v ("control") / 100.f;
    p.amplada = v ("amplada") / 100.f;
    const float lc = v ("lowcut");
    p.lowCut = lc < 20.f ? 0.f : lc;
    p.source = (int) v ("font");
    p.hum = (int) v ("hum");
    return p;
}

void FustaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    channel.prepare (sr, 2);
    channel.setParams (readParams());
    {
        const juce::SpinLock::ScopedLockType l (diagLock);
        if (frozen.load() && savedDiag.valid) { channel.setLearned (savedDiag); channel.setFrozen (true); }
    }
    for (auto& d : dry) d.assign ((size_t) std::max (1, samplesPerBlock), 0.f);
    envIn = envOut = 1e-6; autoG = 1.f;
    agCoef = std::exp (-1.0 / (2.5 * sr));
    mixSm.reset (sr, 0.05); outSm.reset (sr, 0.05); abSm.reset (sr, 0.03);
    mixSm.setCurrentAndTargetValue (1.f); outSm.setCurrentAndTargetValue (1.f);
}

void FustaProcessor::startListening()
{
    listenProgress = 0;
    frozen = false;
    listenState = Listening;
}

fusta::Diagnosis FustaProcessor::getDiagnosis() const
{
    const juce::SpinLock::ScopedLockType l (diagLock);
    return frozen.load() ? savedDiag : channel.getLearned();
}

void FustaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    if (n == 0) return;

    // estat recuperat del projecte: el diagnòstic desat torna a manar
    if (loadPending.load())
    {
        const juce::SpinLock::ScopedTryLockType tl (diagLock);
        if (tl.isLocked())
        {
            loadPending = false;
            if (frozen.load() && savedDiag.valid) { channel.setLearned (savedDiag); channel.setFrozen (true); }
        }
    }
    // ESCOLTA acabada de prémer: comença a aprendre de zero
    if (listenState.load() == Listening && listenProgress.load() == 0.f)
    {
        channel.setFrozen (false);
        channel.resetLearning();
        listenProgress = 0.0001f;
    }
    channel.setParams (readParams());
    mixSm.setTargetValue (apvts.getRawParameterValue ("mescla")->load() / 100.f);
    abSm.setTargetValue (original.load() ? 1.f : 0.f);
    outSm.setTargetValue (dbToGain (apvts.getRawParameterValue ("sortida")->load()));
    const bool autoOn = apvts.getRawParameterValue ("autogain")->load() > 0.5f;

    // còpia del sec (sense latència: Fusta no en té)
    for (int c = 0; c < 2; ++c)
    {
        if ((int) dry[c].size() < n) dry[c].resize ((size_t) n);
        const float* src = buffer.getReadPointer (std::min (c, numIn - 1));
        std::copy (src, src + n, dry[c].begin());
    }
    const bool stereoIn = numIn > 1;
    float* L = buffer.getWritePointer (0);
    float* R = numOut > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R != nullptr && ! stereoIn) std::copy (L, L + n, R);
    channel.process (L, R, n, stereoIn);

    int w = scopeWrite.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        const float xin = stereoIn ? 0.5f * (dry[0][(size_t) i] + dry[1][(size_t) i]) : dry[0][(size_t) i];
        float l = L[i], r = R ? R[i] : L[i];
        const float m = 0.5f * (l + r);
        envIn  = agCoef * envIn  + (1 - agCoef) * (double) xin * xin;
        envOut = agCoef * envOut + (1 - agCoef) * (double) m * m;
        float target = 1.f;
        if (autoOn && envIn > 1.0e-8 && envOut > 1.0e-10)
            target = (float) juce::jlimit (0.35, 2.8, std::sqrt (envIn / envOut));
        autoG += 0.0002f * (target - autoG);
        const float mx = mixSm.getNextValue(), og = outSm.getNextValue(), ab = abSm.getNextValue();
        l = (mx * l * autoG + (1.f - mx) * dry[0][(size_t) i]) * og;
        r = (mx * r * autoG + (1.f - mx) * dry[stereoIn ? 1 : 0][(size_t) i]) * og;
        l += ab * (dry[0][(size_t) i] - l);
        r += ab * (dry[stereoIn ? 1 : 0][(size_t) i] - r);
        L[i] = l; if (R) R[i] = r;
        scopeIn[(size_t) w] = xin; scopeOut[(size_t) w] = 0.5f * (l + r);
        w = (w + 1) & (kScope - 1);
    }
    scopeWrite.store (w, std::memory_order_release);
    compGr = channel.getCompGrDb();

    // progrés d'ESCOLTA: ~12 s de guitarra sonant
    if (listenState.load() == Listening)
    {
        const double framesNeeded = 12.0 * sr / (fusta::Analyzer::kN / 2);
        const long fr = channel.getAnalyzer().getFrames();
        listenProgress = (float) juce::jlimit (0.0001, 1.0, fr / framesNeeded);
        if (fr >= (long) framesNeeded && channel.getLearned().valid)
        {
            {
                const juce::SpinLock::ScopedLockType l (diagLock);
                savedDiag = channel.getLearned();
            }
            channel.setFrozen (true);
            frozen = true;
            applyPending = true;
            listenState = Done;
        }
    }
}

void FustaProcessor::setCurrentProgram (int i)
{
    if (i < 0 || i >= fusta::kNumPresets) return;
    currentPreset = i;
    const auto& p = fusta::kPresets[i];
    auto set = [this] (const char* id, float v)
    {
        if (auto* q = apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v));
    };
    set ("correccio", p.correccio); set ("greus", p.greus); set ("calidesa", p.calidesa); set ("brillantor", p.brillantor);
    set ("control", p.control); set ("amplada", p.amplada); set ("mescla", p.mescla);
    set ("font", (float) p.font); set ("lowcut", p.lowcut);
}

const juce::String FustaProcessor::getProgramName (int i)
{
    if (i < 0 || i >= fusta::kNumPresets) return {};
    return fusta::tr (fusta::kPresets[i].name, language);
}

void FustaProcessor::timerCallback()
{
    if (! applyPending.exchange (false)) return;
    Diagnosis d;
    { const juce::SpinLock::ScopedLockType l (diagLock); d = savedDiag; }
    const auto p = suggest (d, readParams());
    auto set = [this] (const char* id, float v)
    {
        if (auto* q = apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v));
    };
    set ("correccio", p.correccio * 100); set ("greus", p.greus * 100); set ("calidesa", p.calidesa * 100);
    set ("brillantor", p.brillantor * 100); set ("control", p.control * 100);
    set ("greus", p.greus * 100);
    set ("font", (float) p.source);
}

void FustaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    auto* e = xml->createNewChildElement ("FustaExtra");
    e->setAttribute ("lang", language);
    e->setAttribute ("frozen", frozen.load());
    Diagnosis d;
    { const juce::SpinLock::ScopedLockType l (diagLock); d = savedDiag; }
    e->setAttribute ("valid", d.valid);
    e->setAttribute ("boomFreq", d.boomFreq); e->setAttribute ("boomExcess", d.boomExcess);
    e->setAttribute ("boxFreq", d.boxFreq); e->setAttribute ("boxExcess", d.boxExcess);
    e->setAttribute ("presence", d.presenceDeficit); e->setAttribute ("air", d.airDeficit);
    e->setAttribute ("thin", d.thinness); e->setAttribute ("lowCut", d.lowCutHz);
    e->setAttribute ("topCut", d.topCutHz); e->setAttribute ("quack", d.quack);
    {
        juce::StringArray m, rf, rd;
        for (auto v : d.matchDb) m.add (juce::String (v, 2));
        for (int k = 0; k < Diagnosis::kRes; ++k) { rf.add (juce::String (d.resFreq[(size_t) k], 1)); rd.add (juce::String (d.resDb[(size_t) k], 2)); }
        e->setAttribute ("match", m.joinIntoString (" ")); e->setAttribute ("resF", rf.joinIntoString (" ")); e->setAttribute ("resD", rd.joinIntoString (" "));
    }
    copyXmlToBinary (*xml, destData);
}

void FustaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr) return;
    if (auto* e = xml->getChildByName ("FustaExtra"))
    {
        language = e->getIntAttribute ("lang", language);
        Diagnosis d;
        d.valid = e->getBoolAttribute ("valid");
        d.boomFreq = (float) e->getDoubleAttribute ("boomFreq", 140); d.boomExcess = (float) e->getDoubleAttribute ("boomExcess");
        d.boxFreq = (float) e->getDoubleAttribute ("boxFreq", 400); d.boxExcess = (float) e->getDoubleAttribute ("boxExcess");
        d.presenceDeficit = (float) e->getDoubleAttribute ("presence"); d.airDeficit = (float) e->getDoubleAttribute ("air");
        d.thinness = (float) e->getDoubleAttribute ("thin"); d.lowCutHz = (float) e->getDoubleAttribute ("lowCut");
        d.topCutHz = (float) e->getDoubleAttribute ("topCut"); d.quack = (float) e->getDoubleAttribute ("quack");
        {
            juce::StringArray m, rf, rd;
            m.addTokens (e->getStringAttribute ("match"), " ", ""); rf.addTokens (e->getStringAttribute ("resF"), " ", ""); rd.addTokens (e->getStringAttribute ("resD"), " ", "");
            for (int i = 0; i < Diagnosis::kMatchN && i < m.size(); ++i) d.matchDb[(size_t) i] = m[i].getFloatValue();
            for (int k = 0; k < Diagnosis::kRes && k < rf.size() && k < rd.size(); ++k) { d.resFreq[(size_t) k] = rf[k].getFloatValue(); d.resDb[(size_t) k] = rd[k].getFloatValue(); }
            if (m.size() < Diagnosis::kMatchN) d.valid = false;   // projecte de Fusta 2: cal tornar a escoltar
        }
        { const juce::SpinLock::ScopedLockType l (diagLock); savedDiag = d; }
        const bool fz = e->getBoolAttribute ("frozen") && d.valid;
        frozen = fz;
        if (fz) listenState = Done;
        loadPending = true;
        xml->removeChildElement (e, true);
    }
    if (xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* FustaProcessor::createEditor() { return new FustaEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FustaProcessor(); }
