#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace veu;

juce::AudioProcessorValueTreeState::ParameterLayout VeuProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto& s : paramSpecs())
    {
        const juce::String id (s.id);
        const juce::String name = moduleName (s.module, 2) + " " + paramLabel (id, 2);
        if (s.kind == K_BOOL)
        {
            layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, s.def > 0.5f));
        }
        else if (s.kind == K_CHOICE)
        {
            layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name,
                                                                      choiceNames (id, 2), (int) s.def));
        }
        else
        {
            juce::NormalisableRange<float> r (s.min, s.max);
            if (s.centre > 0.0f) r.setSkewForCentre (s.centre);
            const auto spec = s;
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { id, 1 }, name, r, s.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                    [spec, id] (float v, int)
                    {
                        if (id == "cl_gthr" && v <= -89.5f) return juce::String ("Off");
                        if (id == "eq_lpf" && v >= 21000.0f) return juce::String ("Off");
                        if ((id == "dly_level" || id == "rv_level") && v <= -47.9f) return juce::String ("-inf");
                        return formatValue (spec, v);
                    })));
        }
    }
    return layout;
}

VeuProcessor::VeuProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VEU", createLayout())
{
    for (auto& s : paramSpecs())
        raw[s.id] = apvts.getRawParameterValue (s.id);
    if (! apvts.state.hasProperty ("lang")) apvts.state.setProperty ("lang", 1, nullptr); // català por defecto
    presetName = factoryPresets()[0].name[1];
}

float VeuProcessor::p (const char* id) const
{
    auto it = raw.find (id);
    jassert (it != raw.end());
    return it->second->load (std::memory_order_relaxed);
}

bool VeuProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo()) return false;
    return in.size() <= out.size();
}

void VeuProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    maxBlock = std::max (64, samplesPerBlock);
    clean.prepare (sr);
    deess.prepare (sr, maxBlock);
    suau.prepare (sr);
    fet.prepare (sr);
    opto.prepare (sr);
    sat.prepare (sr, maxBlock);
    eq.prepare (sr);
    dbl.prepare (sr);
    echo.prepare (sr);
    space.prepare (sr);
    limiter.prepare (sr);

    totalLatency = suau.getLatency() + sat.getLatency() + limiter.getLatency();
    setLatencySamples (totalLatency);
    for (auto& d : dryLine) d.prepare (totalLatency + maxBlock + 8);

    inGainSm.prepare (sr, 30.0f); outGainSm.prepare (sr, 30.0f); mixSm.prepare (sr, 30.0f);
    tmpR.assign ((size_t) maxBlock, 0.0f);
    sendBuf.assign ((size_t) maxBlock, 0.0f);
    learnWinLen = (int) (0.05 * sr);
}

void VeuProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int inCh = getTotalNumInputChannels(), outCh = getTotalNumOutputChannels();
    for (int c = inCh; c < outCh; ++c) buffer.clear (c, 0, n);
    if (n == 0 || buffer.getNumChannels() == 0) return;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) bpm.store (*b);

    float* L = buffer.getWritePointer (0);
    const bool haveR = buffer.getNumChannels() > 1;
    float* Rbuf = haveR ? buffer.getWritePointer (1) : nullptr;

    for (int start = 0; start < n; start += maxBlock)
    {
        const int len = std::min (maxBlock, n - start);
        float* l = L + start;
        float* r;
        if (haveR)
        {
            r = Rbuf + start;
            if (inCh < 2) std::copy (l, l + len, r);
        }
        else
        {
            r = tmpR.data();
            std::copy (l, l + len, r);
        }
        processChunk (l, r, len);
        if (! haveR || outCh < 2)
            for (int i = 0; i < len; ++i) l[i] = 0.5f * (l[i] + r[i]);
    }
}

void VeuProcessor::processChunk (float* L, float* R, int n)
{
    // ---- aprender nivel (sobre la señal cruda)
    if (learnStateA.load() == 1)
    {
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (L[i] + R[i]);
            learnWinEnergy += (double) m * m;
            if (++learnWinPos >= learnWinLen)
            {
                const float db = 10.0f * (float) std::log10 (learnWinEnergy / learnWinLen + 1.0e-12);
                if (db > -55.0f) learnWins.push_back (db);
                learnWinPos = 0; learnWinEnergy = 0.0;
            }
        }
        learnSamples += n;
        if (learnSamples >= learnWinLen * 100) // 5 s
        {
            if (learnWins.size() < 6) learnStateA.store (3);
            else
            {
                std::sort (learnWins.begin(), learnWins.end());
                // media energética del 70 % más fuerte (ignora respiraciones y colas)
                const size_t from = learnWins.size() * 3 / 10;
                double e = 0.0;
                for (size_t k = from; k < learnWins.size(); ++k) e += std::pow (10.0, learnWins[k] / 10.0);
                const float avg = 10.0f * (float) std::log10 (e / (double) (learnWins.size() - from));
                learnResult.store (juce::jlimit (-24.0f, 24.0f, -18.0f - avg));
                learnStateA.store (2);
            }
        }
    }

    // ---- entrada
    const float ig = dbToGain (p ("in_gain")) * (p ("in_phase") > 0.5f ? -1.0f : 1.0f);
    float pk = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float g = inGainSm.next (ig);
        L[i] *= g; R[i] *= g;
        pk = std::max (pk, std::max (std::abs (L[i]), std::abs (R[i])));
        dryLine[0].push (L[i]); dryLine[1].push (R[i]);
    }
    inMeter.setMax (pk);

    // ---- ajustes de los módulos
    { Clean::Settings s; s.on = p ("cl_on") > 0.5f; s.hpf = p ("cl_hpf"); s.slope = (int) p ("cl_slope");
      s.gthr = p ("cl_gthr"); s.grange = p ("cl_grange"); s.grel = p ("cl_grel");
      s.c1f = p ("cl_c1f"); s.c1g = p ("cl_c1g"); s.c1q = p ("cl_c1q"); s.c2f = p ("cl_c2f"); s.c2g = p ("cl_c2g"); s.c2q = p ("cl_c2q");
      clean.setSettings (s); }
    { DeEsser::Settings s; s.on = p ("ds_on") > 0.5f; s.freq = p ("ds_freq"); s.thr = p ("ds_thr"); s.range = p ("ds_range");
      s.mode = (int) p ("ds_mode"); s.listen = p ("ds_listen") > 0.5f; deess.setSettings (s); }
    { Suau::Settings s; s.on = p ("su_on") > 0.5f; s.depth = p ("su_depth"); s.sharp = p ("su_sharp"); s.sel = p ("su_sel");
      s.low = p ("su_low"); s.high = p ("su_high"); s.att = p ("su_att"); s.rel = p ("su_rel"); s.mix = p ("su_mix");
      s.delta = p ("su_delta") > 0.5f; suau.setSettings (s); }
    { FetComp::Settings s; s.on = p ("fet_on") > 0.5f; s.thr = p ("fet_thr"); s.ratio = p ("fet_ratio"); s.att = p ("fet_att");
      s.rel = p ("fet_rel"); s.makeup = p ("fet_makeup"); s.autoGain = p ("fet_auto") > 0.5f; s.color = p ("fet_color");
      s.mix = p ("fet_mix"); fet.setSettings (s); }
    { OptoComp::Settings s; s.on = p ("opto_on") > 0.5f; s.amount = p ("opto_amt"); s.gain = p ("opto_gain");
      s.autoGain = p ("opto_auto") > 0.5f; s.limit = p ("opto_limit") > 0.5f; s.mix = p ("opto_mix"); opto.setSettings (s); }
    { Saturator::Settings s; s.on = p ("sat_on") > 0.5f; s.mode = (int) p ("sat_mode"); s.drive = p ("sat_drive");
      s.tone = p ("sat_tone"); s.mix = p ("sat_mix"); sat.setSettings (s); }
    { ToneEq::Settings s; s.on = p ("eq_on") > 0.5f; s.lf = p ("eq_lf"); s.lg = p ("eq_lg"); s.bf = p ("eq_bf"); s.bg = p ("eq_bg");
      s.bq = p ("eq_bq"); s.pf = p ("eq_pf"); s.pg = p ("eq_pg"); s.pq = p ("eq_pq"); s.af = p ("eq_af"); s.ag = p ("eq_ag");
      s.lpf = p ("eq_lpf"); eq.setSettings (s); }
    { Doubler::Settings s; s.on = p ("dbl_on") > 0.5f; s.amount = p ("dbl_amt"); s.detune = p ("dbl_det"); s.delay = p ("dbl_dly");
      s.width = p ("dbl_width"); dbl.setSettings (s); }
    { Echo::Settings s; s.on = p ("dly_on") > 0.5f; s.mode = (int) p ("dly_mode"); s.sync = (int) p ("dly_sync"); s.time = p ("dly_time");
      s.fb = p ("dly_fb"); s.hp = p ("dly_hp"); s.lp = p ("dly_lp"); s.duck = p ("dly_duck"); s.rev = p ("dly_rev");
      s.level = p ("dly_level"); echo.setSettings (s); }
    { Space::Settings s; s.on = p ("rv_on") > 0.5f; s.rv.type = (int) p ("rv_type"); s.rv.size = p ("rv_size");
      s.rv.decay = p ("rv_decay"); s.rv.pre = p ("rv_pre"); s.rv.damp = p ("rv_damp"); s.rv.lowcut = p ("rv_lowcut");
      s.rv.width = p ("rv_width"); s.rv.mod = p ("rv_mod"); s.duck = p ("rv_duck"); s.level = p ("rv_level");
      space.setSettings (s); }
    { Limiter::Settings s; s.on = p ("out_lim") > 0.5f; s.ceiling = p ("out_ceil"); limiter.setSettings (s); }

    // ---- cadena
    clean.process (L, R, n);
    deess.process (L, R, n);
    suau.process (L, R, n);
    if ((int) p ("comp_order") == 0) { fet.process (L, R, n); opto.process (L, R, n); }
    else                             { opto.process (L, R, n); fet.process (L, R, n); }
    sat.process (L, R, n);
    eq.process (L, R, n);
    dbl.process (L, R, n);
    std::fill (sendBuf.begin(), sendBuf.begin() + n, 0.0f);
    echo.process (L, R, sendBuf.data(), n, bpm.load());
    space.process (L, R, sendBuf.data(), n);

    const float og = dbToGain (p ("out_gain"));
    for (int i = 0; i < n; ++i)
    {
        const float g = outGainSm.next (og);
        L[i] *= g; R[i] *= g;
    }

    // mezcla global (antes del limitador, la seca va alineada con la latencia restante)
    const float mixT = p ("out_mix") / 100.0f;
    const int dryDelay = totalLatency - limiter.getLatency();
    for (int i = 0; i < n; ++i)
    {
        const float m = mixSm.next (mixT);
        if (m < 0.9999f)
        {
            // el retardo cuenta desde la muestra que entra ahora en este bloque
            const int back = dryDelay + (n - i);
            const float dl = dryLine[0].readInt (back), dr = dryLine[1].readInt (back);
            L[i] = dl + m * (L[i] - dl);
            R[i] = dr + m * (R[i] - dr);
        }
    }

    limiter.process (L, R, n);

    float opk = 0.0f;
    for (int i = 0; i < n; ++i) opk = std::max (opk, std::max (std::abs (L[i]), std::abs (R[i])));
    outMeter.setMax (opk);
}

float VeuProcessor::getSatDrive() const { return p ("sat_drive"); }

// ============================================================================
//  Presets, idioma, A/B y aprender
// ============================================================================
int VeuProcessor::getLanguage() const { return (int) apvts.state.getProperty ("lang", 1); }
void VeuProcessor::setLanguage (int l) { apvts.state.setProperty ("lang", juce::jlimit (0, 2, l), nullptr); }

void VeuProcessor::setParam (const juce::String& id, float value)
{
    if (auto* prm = apvts.getParameter (id))
    {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (prm);
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (ranged->convertTo0to1 (value));
        prm->endChangeGesture();
    }
}

void VeuProcessor::resetToDefaults()
{
    for (auto& s : paramSpecs()) setParam (s.id, s.def);
}

int VeuProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

void VeuProcessor::setCurrentProgram (int i)
{
    if (i >= 0 && i < (int) factoryPresets().size()) applyFactoryPreset (i);
}

const juce::String VeuProcessor::getProgramName (int i)
{
    if (i >= 0 && i < (int) factoryPresets().size())
        return u8 (factoryPresets()[(size_t) i].name[juce::jlimit (0, 2, getLanguage())]);
    return {};
}

void VeuProcessor::applyFactoryPreset (int index)
{
    const auto& pr = factoryPresets()[(size_t) juce::jlimit (0, (int) factoryPresets().size() - 1, index)];
    const float keepGain = p ("in_gain"); // la ganancia aprendida no la toca ningún preset
    resetToDefaults();
    for (auto& kv : pr.v) setParam (kv.first, kv.second);
    setParam ("in_gain", keepGain);
    currentProgram = index;
    presetName = u8 (pr.name[juce::jlimit (0, 2, getLanguage())]);
    apvts.state.setProperty ("preset", presetName, nullptr);
}

juce::File VeuProcessor::userPresetDir() const
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory)
               .getChildFile ("ChampinAudio").getChildFile ("Veu").getChildFile ("Presets");
}

juce::Array<juce::File> VeuProcessor::userPresets() const
{
    auto files = userPresetDir().findChildFiles (juce::File::findFiles, false, "*.veupreset");
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFileName().compareNatural (b.getFileName()) < 0; });
    return files;
}

bool VeuProcessor::saveUserPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    auto dir = userPresetDir();
    dir.createDirectory();
    auto state = apvts.copyState();
    state.setProperty ("preset", name.trim(), nullptr);
    if (auto xml = state.createXml())
    {
        if (xml->writeTo (dir.getChildFile (clean + ".veupreset")))
        {
            presetName = name.trim();
            apvts.state.setProperty ("preset", presetName, nullptr);
            return true;
        }
    }
    return false;
}

void VeuProcessor::loadUserPreset (const juce::File& f)
{
    if (auto xml = juce::XmlDocument::parse (f))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.hasType (apvts.state.getType()))
        {
            const auto lang = apvts.state.getProperty ("lang", 1);
            const float keepGain = p ("in_gain");
            apvts.replaceState (tree);
            apvts.state.setProperty ("lang", lang, nullptr);
            setParam ("in_gain", keepGain);
            presetName = f.getFileNameWithoutExtension();
            apvts.state.setProperty ("preset", presetName, nullptr);
        }
    }
}

void VeuProcessor::toggleAB()
{
    abStates[abSlot] = apvts.copyState();
    abSlot = 1 - abSlot;
    if (abStates[abSlot].isValid())
    {
        const auto lang = apvts.state.getProperty ("lang", 1);
        apvts.replaceState (abStates[abSlot].createCopy());
        apvts.state.setProperty ("lang", lang, nullptr);
        presetName = apvts.state.getProperty ("preset", presetName).toString();
    }
}

void VeuProcessor::startLearn()
{
    learnWins.clear();
    learnWins.reserve (200);
    learnSamples = 0; learnWinPos = 0; learnWinEnergy = 0.0;
    learnStateA.store (1);
}

float VeuProcessor::takeLearnResult()
{
    const float r = learnResult.load();
    learnStateA.store (0);
    return r;
}

// ============================================================================
void VeuProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", presetName, nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void VeuProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.hasType (apvts.state.getType()))
        {
            apvts.replaceState (tree);
            presetName = tree.getProperty ("preset", presetName).toString();
            currentProgram = (int) tree.getProperty ("program", 0);
        }
    }
}

juce::AudioProcessorEditor* VeuProcessor::createEditor() { return new VeuEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VeuProcessor(); }
