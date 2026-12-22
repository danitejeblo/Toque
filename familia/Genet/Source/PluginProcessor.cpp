#include "PluginProcessor.h"
#include "GenetCard.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

static juce::AudioParameterFloatAttributes dbAttr (int decimals = 1)
{
    return juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [decimals] (float v, int) { return juce::String (v, decimals) + " dB"; }).withLabel ("dB");
}

APVTS::ParameterLayout GenetProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode", 1 }, "Mode",
                   juce::StringArray { "Automatic", "Frozen", "Write automation", "Read automation" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "target", 1 }, "Target",
                   juce::NormalisableRange<float> (-40.f, -6.f, 0.1f), -20.f, dbAttr()));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "targetAuto", 1 }, "Target auto", true));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "range", 1 }, "Range",
                   juce::NormalisableRange<float> (0.f, 24.f, 0.1f), 9.f, dbAttr()));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "speed", 1 }, "Smooth",
                   juce::NormalisableRange<float> (30.f, 2000.f, 1.f, 0.45f), 250.f,
                   juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String ((int) v) + " ms"; })));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "breath", 1 }, "Breaths",
                   juce::NormalisableRange<float> (0.f, 30.f, 0.1f), 8.f, dbAttr()));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "gate", 1 }, "Gate",
                   juce::NormalisableRange<float> (0.f, 40.f, 0.1f), 6.f, dbAttr()));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "sens", 1 }, "Gate threshold",
                   juce::NormalisableRange<float> (2.f, 30.f, 0.1f), 8.f, dbAttr()));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "sib", 1 }, "Sibilance",
                   juce::NormalisableRange<float> (0.f, 100.f, 1.f), 30.f,
                   juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String ((int) v) + " %"; })));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "sibFreq", 1 }, "S freq",
                   juce::NormalisableRange<float> (3000.f, 11000.f, 10.f, 0.6f), 6000.f,
                   juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v / 1000.f, 1) + " kHz"; })));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "output", 1 }, "Output",
                   juce::NormalisableRange<float> (-18.f, 18.f, 0.1f), 0.f, dbAttr()));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "ride", 1 }, "Guany Genet",
                   juce::NormalisableRange<float> (-40.f, 24.f, 0.01f), 0.f, dbAttr (2)));
    return { p.begin(), p.end() };
}

GenetProcessor::GenetProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GENET", createLayout())
{
    pMode = apvts.getRawParameterValue ("mode");
    pTarget = apvts.getRawParameterValue ("target");
    pTargetAuto = apvts.getRawParameterValue ("targetAuto");
    pRange = apvts.getRawParameterValue ("range");
    pSpeed = apvts.getRawParameterValue ("speed");
    pBreath = apvts.getRawParameterValue ("breath");
    pGate = apvts.getRawParameterValue ("gate");
    pSens = apvts.getRawParameterValue ("sens");
    pSib = apvts.getRawParameterValue ("sib");
    pSibFreq = apvts.getRawParameterValue ("sibFreq");
    pOut = apvts.getRawParameterValue ("output");
    pRide = apvts.getRawParameterValue ("ride");
    rideParam = apvts.getParameter ("ride");
    engine.startWorker();
    startTimerHz (40);
}

GenetProcessor::~GenetProcessor()
{
    stopTimer();
    if (writing && rideParam != nullptr) rideParam->endChangeGesture();
    engine.stopWorker();
}

bool GenetProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void GenetProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    engine.prepare (sampleRate, std::max (samplesPerBlock, 512));
    deEsser.prepare (sampleRate, std::max (1, getTotalNumOutputChannels()));
    deEsser.setFreq (pSibFreq->load(), true);
    outGain.reset (sampleRate, 0.03);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOut->load()));
}

void GenetProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nch = std::min (buffer.getNumChannels(), getTotalNumInputChannels());
    for (int c = nch; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (n == 0 || nch == 0) return;

    // paràmetres cap al motor
    auto& pr = engine.params;
    pr.targetDb = pTarget->load(); pr.targetAuto = pTargetAuto->load(); pr.rangeDb = pRange->load();
    pr.speedMs = pSpeed->load(); pr.breathDb = pBreath->load(); pr.gateDb = pGate->load(); pr.sensDb = pSens->load();

    // posició al timeline
    bool playing = false; int64_t t = -1;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            playing = pos->getIsPlaying() || pos->getIsRecording();
            if (auto ts = pos->getTimeInSamples()) t = *ts;
        }
    if (t < 0) playing = false;

    float in = 0;
    for (int c = 0; c < nch; ++c) in = std::max (in, buffer.getMagnitude (c, 0, n));
    inDb = juce::Decibels::gainToDecibels (in, -100.f);

    engine.process (buffer.getArrayOfWritePointers(), nch, n, t, playing, (int) pMode->load(), pRide->load());

    deEsser.setFreq (pSibFreq->load());
    deEsser.process (buffer.getArrayOfWritePointers(), nch, n, pSib->load() / 100.f);
    sibGr = deEsser.lastGr;

    outGain.setTargetValue (juce::Decibels::decibelsToGain (pOut->load()));
    if (outGain.isSmoothing())
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = outGain.getNextValue();
            for (int c = 0; c < nch; ++c) buffer.getWritePointer (c)[i] *= g;
        }
    }
    else
        buffer.applyGain (0, n, outGain.getCurrentValue());

    float o = 0;
    for (int c = 0; c < nch; ++c) o = std::max (o, buffer.getMagnitude (c, 0, n));
    outDb = juce::Decibels::gainToDecibels (o, -100.f);
}

// Mode "Escriu": publica la corba com a paràmetre perquè Logic l'enregistre
void GenetProcessor::timerCallback()
{
    if (rideParam == nullptr) return;
    const bool shouldWrite = (int) pMode->load() == genet::mWrite && engine.playingNow.load();
    if (shouldWrite)
    {
        if (! writing) { rideParam->beginChangeGesture(); writing = true; lastWritten = 1000.f; }
        const float v = juce::jlimit (-40.f, 24.f, engine.curGainDb.load());
        if (std::abs (v - lastWritten) > 0.05f)
        {
            rideParam->setValueNotifyingHost (rideParam->convertTo0to1 (v));
            lastWritten = v;
        }
    }
    else if (writing)
    {
        rideParam->endChangeGesture();
        writing = false;
    }
}

void GenetProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("lang", lang.load(), nullptr);

    const auto blob = engine.store.serialize();
    juce::MemoryOutputStream zipped;
    {
        juce::GZIPCompressorOutputStream gz (zipped, 6);
        gz.write (blob.data(), blob.size());
    }
    state.setProperty ("analysis", zipped.getMemoryBlock().toBase64Encoding(), nullptr);

    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void GenetProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = juce::ValueTree::fromXml (*xml);
    lang = (int) state.getProperty ("lang", 0);

    const juce::String a = state.getProperty ("analysis", juce::String()).toString();
    state.removeProperty ("analysis", nullptr);
    apvts.replaceState (state);

    if (a.isNotEmpty())
    {
        juce::MemoryBlock zipped;
        if (zipped.fromBase64Encoding (a))
        {
            juce::MemoryInputStream mis (zipped, false);
            juce::GZIPDecompressorInputStream gz (mis);
            juce::MemoryBlock raw;
            gz.readIntoMemoryBlock (raw);
            engine.store.deserialize (static_cast<const uint8_t*> (raw.getData()), raw.getSize());
        }
    }
}

juce::AudioProcessorEditor* GenetProcessor::createEditor() { return new GenetCardEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GenetProcessor(); }
