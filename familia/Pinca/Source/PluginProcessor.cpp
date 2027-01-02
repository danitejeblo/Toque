// ChampinAudio Pinça — processador
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace pinca;

juce::AudioProcessorValueTreeState::ParameterLayout PincaProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& d : paramDefs())
    {
        const auto name = champin::tr (d.name, champin::Lang::ca);
        if (d.kind == Kind::toggle)
            l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { d.id, juce::String (d.id) == "lateral" ? 2 : 1 }, name, d.def > 0.5f));
        else if (d.kind == Kind::choice)
        {
            juce::StringArray c; for (auto& t : d.choices) c.add (champin::tr (t, champin::Lang::ca));
            l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { d.id, 1 }, name, c, (int) d.def));
        }
        else
        {
            const bool pct = juce::String (d.unit) == "%";
            const bool whole = false;
            const bool mult = juce::String (d.unit) == "x";
            auto attr = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                [pct, whole, mult, unit = juce::String (d.unit)] (float v, int)
                {
                    if (pct) return juce::String (juce::roundToInt (v * 100.0f)) + " %";
                    if (mult) return juce::String::fromUTF8 ("\xc3\x97") + juce::String (v, 2);
                    if (unit == "Hz") return juce::String (juce::roundToInt (v)) + " Hz";
                    if (whole) return juce::String (juce::roundToInt (v));
                    return juce::String (v, 1) + (unit.isNotEmpty() ? " " + unit : juce::String());
                });
            juce::NormalisableRange<float> r (d.lo, d.hi, whole ? 1.0f : 0.0f);
            if (d.centre != 0) r.setSkewForCentre (d.centre);
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { d.id, 1 }, name, r, d.def, attr));
        }
    }
    return l;
}

PincaProcessor::PincaProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withInput ("Side Chain", juce::AudioChannelSet::stereo(), false)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PINCA", layout())
{
    for (const auto& d : paramDefs()) raw.push_back (apvts.getRawParameterValue (d.id));
}

bool PincaProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto out = b.getMainOutputChannelSet(), side = b.getChannelSet (true, 1);
    if (! (side.isDisabled() || side == juce::AudioChannelSet::mono() || side == juce::AudioChannelSet::stereo())) return false;
    return out == juce::AudioChannelSet::stereo() && (b.getMainInputChannelSet() == out || b.getMainInputChannelSet() == juce::AudioChannelSet::mono());
}

void PincaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    keyBuf.setSize (2, juce::jmax (samplesPerBlock, 8192), false, false, true);
    fs = sampleRate;
    engine.prepare (sampleRate);
    setLatencySamples (pinca::Engine::latency());   // el sobremostreig del color
    for (auto& d : bypD) for (auto& v : d) v = 0;
    bypP = 0;
}

void PincaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    // la pista que mana es copia abans de tocar res (pot compartir canals amb la sortida)
    const float* key[2] = { nullptr, nullptr };
    const int len = buffer.getNumSamples();
    if (auto* bus = getBus (true, 1); bus != nullptr && bus->isEnabled() && len <= keyBuf.getNumSamples())
    {
        auto side = getBusBuffer (buffer, true, 1);
        for (int c = 0; c < 2 && side.getNumChannels() > 0; ++c)
        {
            keyBuf.copyFrom (c, 0, side, juce::jmin (c, side.getNumChannels() - 1), 0, len);
            key[c] = keyBuf.getReadPointer (c);
        }
    }
    sideOn.store (key[0] != nullptr && keyBuf.getMagnitude (0, len) > 1.0e-5f ? 50 : juce::jmax (0, sideOn.load() - 1));
    if (getMainBusNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());
    engine.process (buffer, readParams (raw), key[0] != nullptr ? key : nullptr);
    // història de la reducció per a la portada: un punt cada ~40 ms (24 dB = baix de tot)
    histMin = std::min (histMin, engine.uiGr.load());
    histAcc += buffer.getNumSamples();
    if (histAcc >= (int) (fs * 0.04))
    {
        const int p = histPos.load();
        hist[p].store (juce::jlimit (0.0f, 1.0f, -histMin / 24.0f));
        histPos.store ((p + 1) % 64);
        histAcc = 0; histMin = 0;
    }
}

// amb el bypass de Logic també cal el mateix retard
void PincaProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    constexpr int D = pinca::Engine::latency();
    const int n = buffer.getNumSamples(), nch = juce::jmin (2, buffer.getNumChannels());
    if (getMainBusNumInputChannels() == 1 && nch > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    for (int i = 0; i < n; ++i)
    {
        for (int ch = 0; ch < nch; ++ch)
        {
            float* x = buffer.getWritePointer (ch);
            const float v = x[i]; x[i] = bypD[ch][bypP]; bypD[ch][bypP] = v;
        }
        bypP = (bypP + 1) % D;
    }
}

void PincaProcessor::setCurrentProgram (int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    currentPreset = i;
    const auto& pr = presets()[(size_t) i];
    auto set = [this] (const char* id, float v)
    {
        if (auto* q = apvts.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); }
    };
    for (const auto& d : paramDefs()) set (d.id, d.def);      // primer, tot com d'origen
    for (const auto& [id, v] : pr.v) set (id, v);
}

const juce::String PincaProcessor::getProgramName (int i)
{
    if (i < 0 || i >= getNumPrograms()) return {};
    return champin::tr (presets()[(size_t) i].name, (champin::Lang) juce::jlimit (0, 2, getLanguage()));
}

void PincaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void PincaProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPreset = (int) apvts.state.getProperty ("preset", 0);
        }
}

juce::AudioProcessorEditor* PincaProcessor::createEditor() { return new PincaEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PincaProcessor(); }
