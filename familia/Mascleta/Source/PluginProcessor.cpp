// ChampinAudio Mascletà — processador
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mascleta;

juce::AudioProcessorValueTreeState::ParameterLayout MascletaProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& d : paramDefs())
    {
        const auto name = champin::tr (d.name, champin::Lang::ca);
        if (d.kind == Kind::toggle)
            l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { d.id, d.group == 7 ? 3 : d.group == 6 ? 2 : 1 }, name, d.def > 0.5f));
        else if (d.kind == Kind::choice)
        {
            juce::StringArray c; for (auto& t : d.choices) c.add (champin::tr (t, champin::Lang::ca));
            l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { d.id, d.group == 7 ? 3 : d.group == 6 ? 2 : 1 }, name, c, (int) d.def));
        }
        else
        {
            const bool pct = juce::String (d.unit) == "%";
            const bool whole = juce::String (d.id) == "llavor";
            auto attr = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                [pct, whole, unit = juce::String (d.unit)] (float v, int)
                {
                    if (pct) return juce::String (juce::roundToInt (v * 100.0f)) + " %";
                    if (whole) return juce::String (juce::roundToInt (v));
                    return juce::String (v, 1) + (unit.isNotEmpty() ? " " + unit : juce::String());
                });
            juce::NormalisableRange<float> r (d.lo, d.hi, whole ? 1.0f : 0.0f);
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { d.id, d.group == 7 ? 3 : d.group == 6 ? 2 : 1 }, name, r, d.def, attr));
        }
    }
    return l;
}

MascletaProcessor::MascletaProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MASCLETA", layout())
{
    for (const auto& d : paramDefs()) raw.push_back (apvts.getRawParameterValue (d.id));
}

bool MascletaProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto out = b.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() && (b.getMainInputChannelSet() == out || b.getMainInputChannelSet() == juce::AudioChannelSet::mono());
}

void MascletaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
}

void MascletaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());
    double ppq = 0, bpm = lastBpm; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            playing = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) ppq = *q; else playing = false;
        }
    lastBpm = bpm;
    engine.process (buffer, readParams (raw), ppq, bpm, playing);
}

void MascletaProcessor::setCurrentProgram (int i)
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

const juce::String MascletaProcessor::getProgramName (int i)
{
    if (i < 0 || i >= getNumPrograms()) return {};
    return champin::tr (presets()[(size_t) i].name, (champin::Lang) juce::jlimit (0, 2, getLanguage()));
}

void MascletaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void MascletaProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPreset = (int) apvts.state.getProperty ("preset", 0);
        }
}

juce::AudioProcessorEditor* MascletaProcessor::createEditor() { return new MascletaEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MascletaProcessor(); }
