// ChampinAudio Orella — processador
#include "PluginProcessor.h"
#include "OrellaCard.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout OrellaProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    StringArray hpNames;
    for (const auto& h : orella::headphones()) hpNames.add (h.name);
    hpNames.set (orella::kNoneIndex, "None");

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "hp", 1 }, "Headphones", hpNames, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "target", 1 }, "Target", StringArray { "Harman", "Studio" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "amount", 1 }, "Correction",
        NormalisableRange<float> (0.f, 100.f, 1.f), 100.f, AudioParameterFloatAttributes().withLabel ("%")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "bass", 1 }, "Bass",
        NormalisableRange<float> (-6.f, 6.f, 0.1f), 0.f, AudioParameterFloatAttributes().withLabel ("dB")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "treble", 1 }, "Treble",
        NormalisableRange<float> (-6.f, 6.f, 0.1f), 0.f, AudioParameterFloatAttributes().withLabel ("dB")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "xfeed", 1 }, "Crossfeed",
        NormalisableRange<float> (0.f, 100.f, 1.f), 30.f, AudioParameterFloatAttributes().withLabel ("%")));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "match", 1 }, "Match level", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "mono", 1 }, "Mono", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "renderBypass", 1 }, "Bypass on bounce", true));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output",
        NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f, AudioParameterFloatAttributes().withLabel ("dB")));
    return { p.begin(), p.end() };
}

OrellaProcessor::OrellaProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ORELLA", createLayout())
{
    hp           = apvts.getRawParameterValue ("hp");
    amount       = apvts.getRawParameterValue ("amount");
    target       = apvts.getRawParameterValue ("target");
    bass         = apvts.getRawParameterValue ("bass");
    treble       = apvts.getRawParameterValue ("treble");
    xfeed        = apvts.getRawParameterValue ("xfeed");
    match        = apvts.getRawParameterValue ("match");
    mono         = apvts.getRawParameterValue ("mono");
    bypass       = apvts.getRawParameterValue ("bypass");
    renderBypass = apvts.getRawParameterValue ("renderBypass");
    output = apvts.getRawParameterValue ("output");

    // Idioma per defecte segons el sistema (es pot canviar a la interfície)
    const auto sys = juce::SystemStats::getUserLanguage().toLowerCase();
    apvts.state.setProperty ("lang", sys.startsWith ("es") ? 1 : (sys.startsWith ("en") ? 2 : 0), nullptr);
}

bool OrellaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return l.getMainInputChannelSet() == out;
}

orella::Settings OrellaProcessor::currentSettings() const
{
    orella::Settings s;
    s.headphone = (int) std::lround (hp->load());
    s.amount    = amount->load() / 100.0;
    s.bassDb    = bass->load();
    s.trebleDb  = treble->load();
    s.target    = (int) std::lround (target->load());
    return s;
}

void OrellaProcessor::prepareToPlay (double sampleRate, int)
{
    engine.setSettings (currentSettings(), levelMatchOn());
    engine.prepare (sampleRate);
    engine.setSettings (currentSettings(), levelMatchOn());
    engine.reset();
    outGain.reset (sampleRate, 0.05);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (output->load()));
}

void OrellaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    const bool offline = isNonRealtime();
    renderingNow.store (offline);
    auto pushScope = [this, &buffer]
    {
        const int n = buffer.getNumSamples();
        const float* a = buffer.getReadPointer (0);
        const float* b = buffer.getNumChannels() > 1 ? buffer.getReadPointer (1) : a;
        int w = scopeWrite.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i) { scope[(size_t) w] = 0.5f * (a[i] + b[i]); w = (w + 1) & (kScopeSize - 1); }
        scopeWrite.store (w, std::memory_order_release);
    };

    if (bypass->load() > 0.5f || (offline && renderBypass->load() > 0.5f))
    {
        limiting.store (false);
        if (! offline) pushScope();
        return; // passa el so tal qual
    }

    engine.setSettings (currentSettings(), levelMatchOn());
    float* l = buffer.getWritePointer (0);
    float* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    const bool lim = engine.process (l, r, buffer.getNumSamples(),
                                     xfeed->load() / 100.f, mono->load() > 0.5f);
    // Sortida (portada): guany final suavitzat
    outGain.setTargetValue (juce::Decibels::decibelsToGain (output->load()));
    if (outGain.isSmoothing() || std::abs (outGain.getTargetValue() - 1.0f) > 1.0e-4f)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float g = outGain.getNextValue();
            l[i] *= g; if (r != nullptr) r[i] *= g;
        }
    pushScope();
    // Mantén l'avís encés ~0,5 s perquè es pugui veure
    if (lim) limitHold = (int) (getSampleRate() * 0.5);
    else limitHold = std::max (0, limitHold - buffer.getNumSamples());
    limiting.store (limitHold > 0);
}

juce::AudioProcessorEditor* OrellaProcessor::createEditor() { return new OrellaCardEditor (*this); }

void OrellaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void OrellaProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OrellaProcessor(); }
