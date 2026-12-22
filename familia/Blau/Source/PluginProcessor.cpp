#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace blau;

juce::AudioProcessorValueTreeState::ParameterLayout BlauProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& d : paramDefs())
    {
        auto name = juce::String::fromUTF8 (d.name.ca);
        if (d.kind == Kind::choice)
        {
            juce::StringArray c; for (auto& t : d.choices) c.add (juce::String::fromUTF8 (t.ca));
            l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { d.id, 1 }, name, c, (int) d.def));
        }
        else if (d.kind == Kind::toggle)
            l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { d.id, 1 }, name, d.def > 0.5f));
        else
        {
            juce::NormalisableRange<float> r (d.lo, d.hi);
            if (d.skew > d.lo && d.skew < d.hi) r.setSkewForCentre (d.skew);
            const float span = d.hi - d.lo; const int dec = span >= 100 ? 0 : span > 5 ? 1 : 2;
            const juce::String unit = d.unit; const bool pct = unit.isEmpty() && d.lo >= 0 && d.hi <= 1.5f;
            l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { d.id, 1 }, name, r, d.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction ([dec, unit, pct] (float v, int)
                {
                    if (pct) return juce::String (juce::roundToInt (v * 100)) + " %";
                    if (std::abs (v) < 0.005f) v = 0;
                    return juce::String (v, dec) + (unit.isEmpty() ? "" : " " + unit);
                })));
        }
    }
    for (auto& m : macros())
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { m.id, 1 }, juce::String::fromUTF8 (m.name.ca), juce::NormalisableRange<float> (m.lo, m.hi), m.def));
    return l;
}

BlauProcessor::BlauProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BLAU", layout())
{
    for (auto& d : paramDefs()) raw.push_back (apvts.getRawParameterValue (d.id));
    for (int i = 0; i < 3; ++i) macro[i] = apvts.getRawParameterValue (macros()[(size_t) i].id);
    setCurrentProgram (0);
}

bool BlauProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    if (b.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    const auto in = b.getMainInputChannelSet();
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void BlauProcessor::prepareToPlay (double sr, int) { engine.prepare (sr); }

void BlauProcessor::setParam (const juce::String& id, float v)
{ if (auto* p = apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }

Settings BlauProcessor::currentSettings() const
{
    Settings s; const auto& defs = paramDefs();
    for (size_t i = 0; i < defs.size(); ++i) defs[i].apply (s, raw[i]->load());
    s.warmth = macro[0]->load(); s.grit = macro[1]->load(); s.ambience = macro[2]->load();
    return s;
}

void BlauProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buf.getNumSamples();
    if (buf.getNumChannels() < 2) return;
    if (getTotalNumInputChannels() < 2) buf.copyFrom (1, 0, buf, 0, 0, n);
    double bpm = 120;
    if (auto* h = getPlayHead()) if (auto pos = h->getPosition()) if (auto b = pos->getBpm()) bpm = *b;
    const auto s = currentSettings();
    engine.process (buf.getWritePointer (0), buf.getWritePointer (1), n, s, bpm);
    for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear (c, 0, n);
    inDb = juce::Decibels::gainToDecibels (engine.inPeak, -100.0f);
    outDb = juce::Decibels::gainToDecibels (engine.outPeak, -100.0f);
    compGr = engine.compGr;
}

void BlauProcessor::setCurrentProgram (int i)
{
    const auto& ps = presets(); if (i < 0 || i >= (int) ps.size()) return;
    currentPreset = i;
    Settings s; ps[(size_t) i].make (s);
    for (auto& d : paramDefs()) setParam (d.id, d.get (s));
    // les macros (Calidesa, Greix, Ambient) es queden com estan: són per a la teva guitarra i la teva sala
}

const juce::String BlauProcessor::getProgramName (int i)
{
    const auto& ps = presets(); if (i < 0 || i >= (int) ps.size()) return {};
    return juce::String (guitarists()[(size_t) ps[(size_t) i].who].name) + " - " + champin::tr (ps[(size_t) i].name, lang);
}

bool BlauProcessor::isModified() const
{
    Settings p; presets()[(size_t) currentPreset].make (p);
    const auto& defs = paramDefs();
    for (size_t i = 0; i < defs.size(); ++i)
    {
        const float a = raw[i]->load(), b = defs[i].get (p), span = std::max (1e-6f, defs[i].hi - defs[i].lo);
        if (std::abs (a - b) / span > 0.004f) return true;
    }
    return false;
}

void BlauProcessor::getStateInformation (juce::MemoryBlock& mb)
{
    auto st = apvts.copyState(); st.setProperty ("lang", (int) lang, nullptr); st.setProperty ("preset", currentPreset, nullptr);
    std::unique_ptr<juce::XmlElement> x (st.createXml()); copyXmlToBinary (*x, mb);
}
void BlauProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> x (getXmlFromBinary (data, size)); if (x == nullptr) return;
    auto st = juce::ValueTree::fromXml (*x); if (! st.isValid()) return;
    lang = (champin::Lang) juce::jlimit (0, 2, (int) st.getProperty ("lang", 0));
    currentPreset = juce::jlimit (0, getNumPrograms() - 1, (int) st.getProperty ("preset", 0));
    if (st.hasType (apvts.state.getType())) apvts.replaceState (st);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BlauProcessor(); }
