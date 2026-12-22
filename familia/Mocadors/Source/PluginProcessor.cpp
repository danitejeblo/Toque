// ChampinAudio Mocadors — processador
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mocadors;

juce::AudioProcessorValueTreeState::ParameterLayout MocadorsProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& d : paramDefs())
    {
        const auto name = champin::tr (d.name, champin::Lang::ca);
        if (d.kind == Kind::toggle)
            l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { juce::String (d.id), 1 }, name, d.def > 0.5f));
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
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { juce::String (d.id), 1 }, name, r, d.def, attr));
        }
    }
    return l;
}

MocadorsProcessor::MocadorsProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MOCADORS", layout())
{
    for (const auto& d : paramDefs()) raw.push_back (apvts.getRawParameterValue (juce::String (d.id)));
}

bool MocadorsProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto out = b.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() && (b.getMainInputChannelSet() == out || b.getMainInputChannelSet() == juce::AudioChannelSet::mono());
}

void MocadorsProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
}

void MocadorsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());
    engine.process (buffer, readParams (raw));
}

void MocadorsProcessor::setCurrentProgram (int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    currentPreset = i;
    const auto& pr = presets()[(size_t) i];
    auto set = [this] (const char* id, float v)
    {
        if (auto* q = apvts.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); }
    };
    for (const auto& d : paramDefs()) set (d.id.c_str(), d.def);      // primer, tot com d'origen
    for (const auto& [id, v] : pr.v) set (id, v);
}

const juce::String MocadorsProcessor::getProgramName (int i)
{
    if (i < 0 || i >= getNumPrograms()) return {};
    return champin::tr (presets()[(size_t) i].name, (champin::Lang) juce::jlimit (0, 2, getLanguage()));
}

void MocadorsProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void MocadorsProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPreset = (int) apvts.state.getProperty ("preset", 0);
        }
}

juce::AudioProcessorEditor* MocadorsProcessor::createEditor() { return new MocadorsEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MocadorsProcessor(); }
