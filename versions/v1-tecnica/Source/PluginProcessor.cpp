#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace toque;

// Orden de técnicas: Golpe, Rasgueo, Picado, Alzapúa, Trémolo, Arpegio
// Orden de controles: Nivel dB, Ataque %, Cuerpo %, Brillo dB, Calor dB, Espacio %
const std::vector<Preset>& toque::getPresets()
{
    static const std::vector<Preset> presets = {
        { "Natural",
          { { -3, 0, -20, 0, -2, 10 }, { 0, 20, 0, 1.5f, 0, 15 }, { 1, 25, 10, 2.5f, -1, 20 },
            { 1, 15, 15, 0, 2, 15 }, { 1.5f, -10, 30, 1, 0, 30 }, { 0, 0, 10, 1, 1, 25 } }, 55, 1.4f, 100 },
        { "Estudio pulido",
          { { -6, -10, -40, -2, -3, 5 }, { 0, 15, 5, 2, -1, 12 }, { 1.5f, 30, 10, 3, -1.5f, 15 },
            { 1.5f, 20, 15, 0.5f, 2.5f, 12 }, { 2, -15, 35, 1.5f, 0, 25 }, { 0, 5, 12, 1.5f, 1, 20 } }, 55, 1.2f, 100 },
        { "Tablao en vivo",
          { { 2, 20, -10, 1, 0, 8 }, { 2, 30, 0, 2, 0, 10 }, { 2, 35, 0, 3, 0, 10 },
            { 2, 25, 10, 0, 2, 10 }, { 1, 0, 20, 1, 0, 15 }, { 0, 10, 5, 1, 0, 12 } }, 60, 0.9f, 100 },
        { "Golpe controlado",
          { { -12, -30, -60, -4, -6, 0 }, { 0, 10, 0, 1, 0, 12 }, { 1, 20, 10, 2, -1, 18 },
            { 1, 10, 15, 0, 1.5f, 12 }, { 1, -10, 25, 1, 0, 25 }, { 0, 0, 10, 1, 1, 20 } }, 60, 1.3f, 100 },
        { "Concierto solista",
          { { -4, -5, -20, 0, -2, 15 }, { 0, 10, 10, 1, 1, 30 }, { 1, 20, 15, 2, 0, 35 },
            { 1, 10, 20, 0, 2, 30 }, { 2, -20, 45, 1, 1, 45 }, { 0, 0, 20, 1, 1.5f, 40 } }, 55, 2.4f, 100 },
        { "Picado brillante",
          { { -3, 0, -20, 0, -2, 10 }, { 0, 20, 0, 1.5f, 0, 15 }, { 3, 45, 0, 5, -2, 15 },
            { 1, 15, 15, 0, 2, 15 }, { 2, -10, 30, 2, 0, 25 }, { 0, 0, 10, 1, 1, 22 } }, 58, 1.3f, 100 },
        { "Neutro (para escuchar)",
          { { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 },
            { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 } }, 55, 1.4f, 100 },
    };
    return presets;
}

juce::AudioProcessorValueTreeState::ParameterLayout ToqueProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const auto& def = getPresets()[0];
    using F = juce::AudioParameterFloat;
    using R = juce::NormalisableRange<float>;
    const auto dB  = juce::AudioParameterFloatAttributes().withLabel ("dB");
    const auto pct = juce::AudioParameterFloatAttributes().withLabel ("%");

    for (int t = 0; t < NumTechniques; ++t)
    {
        const auto tn = techName (t, ES);
        auto group = std::make_unique<juce::AudioProcessorParameterGroup> ("tech" + juce::String (t), tn, " | ");
        group->addChild (std::make_unique<F> (juce::ParameterID { laneParamId (t, P_Level), 1 },  tn + " Nivel",   R (-24, 12, 0.1f),  def.lane[t][P_Level],  dB));
        group->addChild (std::make_unique<F> (juce::ParameterID { laneParamId (t, P_Attack), 1 }, tn + " Ataque",  R (-100, 100, 1),   def.lane[t][P_Attack], pct));
        group->addChild (std::make_unique<F> (juce::ParameterID { laneParamId (t, P_Body), 1 },   tn + " Cuerpo",  R (-100, 100, 1),   def.lane[t][P_Body],   pct));
        group->addChild (std::make_unique<F> (juce::ParameterID { laneParamId (t, P_Bright), 1 }, tn + " Brillo",  R (-12, 12, 0.1f),  def.lane[t][P_Bright], dB));
        group->addChild (std::make_unique<F> (juce::ParameterID { laneParamId (t, P_Warm), 1 },   tn + " Calor",   R (-12, 12, 0.1f),  def.lane[t][P_Warm],   dB));
        group->addChild (std::make_unique<F> (juce::ParameterID { laneParamId (t, P_Space), 1 },  tn + " Espacio", R (0, 100, 1),      def.lane[t][P_Space],  pct));
        layout.add (std::move (group));
    }

    layout.add (std::make_unique<F> (juce::ParameterID { "sens", 1 }, "Sensibilidad", R (0, 100, 1), def.sens, pct));
    layout.add (std::make_unique<F> (juce::ParameterID { "room", 1 }, "Sala", R (0.3f, 4.0f, 0.01f, 0.5f), def.room,
                                     juce::AudioParameterFloatAttributes().withLabel ("s")));
    layout.add (std::make_unique<F> (juce::ParameterID { "mix", 1 }, "Mezcla", R (0, 100, 1), def.mix, pct));
    layout.add (std::make_unique<F> (juce::ParameterID { "out", 1 }, "Salida", R (-18, 12, 0.1f), 0.0f, dB));

    juce::StringArray listen { "Todo" };
    for (int t = 0; t < NumTechniques; ++t) listen.add (techName (t, ES));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "listen", 1 }, "Escuchar", listen, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "lang", 1 }, "Idioma",
        juce::StringArray { "Castellano", u8 ("Català"), "English" }, 0,
        juce::AudioParameterChoiceAttributes().withAutomatable (false)));
    return layout;
}

ToqueProcessor::ToqueProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TOQUE", createLayout())
{
    for (int t = 0; t < NumTechniques; ++t)
        for (int p = 0; p < NumLaneParams; ++p)
            laneParams[(size_t) t][(size_t) p] = apvts.getRawParameterValue (laneParamId (t, p));
    sensParam   = apvts.getRawParameterValue ("sens");
    roomParam   = apvts.getRawParameterValue ("room");
    mixParam    = apvts.getRawParameterValue ("mix");
    outParam    = apvts.getRawParameterValue ("out");
    listenParam = apvts.getRawParameterValue ("listen");
    for (auto& h : history) h.store (0);
    for (auto& w : liveWeights) w.store (0.0f);
}

bool ToqueProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in  != juce::AudioChannelSet::mono() && in  != juce::AudioChannelSet::stereo()) return false;
    return ! (in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::mono());
}

void ToqueProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    const float fs = (float) sampleRate;
    detector.prepare (sampleRate);
    room.prepare (sampleRate);
    lastRoom = -1.0f;

    lookahead = detector.getWindowLength() + (int) std::round (0.003 * sampleRate);
    setLatencySamples (lookahead);
    delayL.setMax (lookahead + 2);
    delayR.setMax (lookahead + 2);

    fA.set (0.3f, 40.0f, fs);  sA.set (12.0f, 40.0f, fs);
    fB.set (1.0f, 25.0f, fs);  sB.set (1.0f, 300.0f, fs);
    fA.reset(); sA.reset(); fB.reset(); sB.reset();
    for (int c = 0; c < 2; ++c) { lowShelf[c].reset(); highShelf[c].reset(); }
    appliedBright = appliedWarm = 1000.0f;

    wCoef   = std::exp (-1.0f / (0.004f * fs));
    ctlCoef = std::exp (-16.0f / (0.010f * fs));

    target.fill (0.0f); target[Arpegio] = 1.0f;
    weights = target;
    computeBlend (blend);
    mixSm = *mixParam * 0.01f;
    outSm = dbToGain (*outParam);
    hopLen = juce::jmax (64, (int) (sampleRate / 120.0));
    hopCount = 0; hopPeak = 0.0f; hopOnset = false;
    ctlCounter = 0;
}

void ToqueProcessor::computeBlend (float* out) const
{
    for (int p = 0; p < NumLaneParams; ++p)
    {
        float v = 0.0f;
        for (int t = 0; t < NumTechniques; ++t)
            v += weights[(size_t) t] * laneParams[(size_t) t][(size_t) p]->load();
        out[p] = v;
    }
}

void ToqueProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    const float fs = (float) sr;
    for (int c = numIn; c < numOut; ++c) buffer.copyFrom (c, 0, buffer, 0, 0, n);

    detector.setSensitivity (sensParam->load() * 0.01f);
    const float roomT = roomParam->load();
    if (std::abs (roomT - lastRoom) > 0.005f) { room.setParams (roomT, 0.45f); lastRoom = roomT; }

    const int listen = (int) listenParam->load();
    const float mixTarget = mixParam->load() * 0.01f;
    const float outTarget = dbToGain (outParam->load());
    const bool stereo = numOut > 1;
    float* L = buffer.getWritePointer (0);
    float* R = stereo ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < n; ++i)
    {
        const float inL = L[i];
        const float inR = stereo ? R[i] : inL;
        const float mono = 0.5f * (inL + inR);

        const auto info = detector.process (mono);
        if (info.newDecision)
        {
            target = info.weights;
            lastDecision.store (info.dominant);
            decisionCounter.fetch_add (1);
            hopOnset = true;
        }
        for (int t = 0; t < NumTechniques; ++t)
            weights[(size_t) t] = target[(size_t) t] + wCoef * (weights[(size_t) t] - target[(size_t) t]);

        if (--ctlCounter <= 0)
        {
            ctlCounter = 16;
            float now[NumLaneParams];
            computeBlend (now);
            for (int p = 0; p < NumLaneParams; ++p) blend[p] = now[p] + ctlCoef * (blend[p] - now[p]);
            if (std::abs (blend[P_Bright] - appliedBright) > 0.03f)
            {
                appliedBright = blend[P_Bright];
                for (int c = 0; c < 2; ++c) highShelf[c].setShelf (true, 3800.0f, appliedBright, fs);
            }
            if (std::abs (blend[P_Warm] - appliedWarm) > 0.03f)
            {
                appliedWarm = blend[P_Warm];
                for (int c = 0; c < 2; ++c) lowShelf[c].setShelf (false, 220.0f, appliedWarm, fs);
            }
            mixSm = mixTarget + ctlCoef * (mixSm - mixTarget);
            outSm = outTarget + ctlCoef * (outSm - outTarget);
        }

        delayL.push (inL); delayR.push (inR);
        const float dL = delayL.read (lookahead - 1);
        const float dR = delayR.read (lookahead - 1);
        const float dm = 0.5f * (dL + dR);
        const float pw = dm * dm;

        const float a1 = fA.process (pw), a2 = sA.process (pw);
        const float b1 = fB.process (pw), b2 = sB.process (pw);
        const float trDb  = std::min (20.0f, std::max (0.0f, powToDb (a1) - powToDb (a2)));
        const float susDb = std::min (24.0f, std::max (0.0f, powToDb (b2) - powToDb (b1)));
        const float gate  = smoothstep (powToDb (a1), -66.0f, -46.0f);

        float gDb = blend[P_Level] + blend[P_Attack] * 0.01f * trDb * 0.9f + blend[P_Body] * 0.01f * susDb * 0.6f * gate;
        float g = dbToGain (juce::jlimit (-36.0f, 18.0f, gDb));
        if (listen > 0) g *= weights[(size_t) (listen - 1)];

        float yL = highShelf[0].process (lowShelf[0].process (dL)) * g;
        float yR = highShelf[1].process (lowShelf[1].process (dR)) * g;

        const float send = juce::jlimit (0.0f, 1.0f, blend[P_Space] * 0.01f);
        float rL = 0.0f, rR = 0.0f;
        room.process (yL * send, yR * send, rL, rR);
        yL += rL * 0.6f;
        yR += rR * 0.6f;

        const float dryG = listen > 0 ? 0.0f : 1.0f - mixSm;
        const float wetG = listen > 0 ? 1.0f : mixSm;
        L[i] = (dL * dryG + yL * wetG) * outSm;
        if (stereo) R[i] = (dR * dryG + yR * wetG) * outSm;

        hopPeak = std::max (hopPeak, std::abs (dm));
        if (++hopCount >= hopLen)
        {
            int dom = 0; float dv = 0.0f;
            for (int t = 0; t < NumTechniques; ++t)
                if (weights[(size_t) t] > dv) { dv = weights[(size_t) t]; dom = t; }
            const float db = 20.0f * std::log10 (hopPeak + 1.0e-6f);
            const uint32_t lvl = (uint32_t) juce::jlimit (0, 255, (int) ((db + 60.0f) / 60.0f * 255.0f));
            const uint32_t wv  = (uint32_t) juce::jlimit (0, 255, (int) (dv * 255.0f));
            const uint32_t packed = (uint32_t) dom | (hopOnset ? 8u : 0u) | (lvl << 8) | (wv << 16) | (1u << 24);
            const int w = historyWrite.load (std::memory_order_relaxed);
            history[(size_t) w].store (packed, std::memory_order_relaxed);
            historyWrite.store ((w + 1) % historySize, std::memory_order_release);
            for (int t = 0; t < NumTechniques; ++t) liveWeights[(size_t) t].store (weights[(size_t) t]);
            hopCount = 0; hopPeak = 0.0f; hopOnset = false;
        }
    }
}

int ToqueProcessor::getNumPrograms() { return (int) getPresets().size(); }

const juce::String ToqueProcessor::getProgramName (int index)
{
    const auto& p = getPresets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? juce::String (p[(size_t) index].name) : juce::String();
}

void ToqueProcessor::setCurrentProgram (int index)
{
    const auto& presets = getPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return;
    currentProgram = index;
    const auto& pr = presets[(size_t) index];
    auto set = [this] (const juce::String& id, float v)
    {
        if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
    };
    for (int t = 0; t < NumTechniques; ++t)
        for (int p = 0; p < NumLaneParams; ++p)
            set (laneParamId (t, p), pr.lane[t][p]);
    set ("sens", pr.sens);
    set ("room", pr.room);
    set ("mix", pr.mix);
}

void ToqueProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ToqueProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        currentProgram = tree.getProperty ("program", 0);
        apvts.replaceState (tree);
    }
}

juce::AudioProcessorEditor* ToqueProcessor::createEditor() { return new ToqueEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ToqueProcessor(); }
