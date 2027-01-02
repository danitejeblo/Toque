#include "PluginProcessor.h"
#include "AbismoCard.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;
using FRange = juce::NormalisableRange<float>;

static juce::AudioParameterFloatAttributes withText (std::function<juce::String (float)> f)
{
    return juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [f] (float v, int) { return f (v); });
}

juce::AudioProcessorValueTreeState::ParameterLayout AbismoProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto pct  = [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; };
    auto hz   = [] (float v) { return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz"
                                                   : juce::String (juce::roundToInt (v)) + " Hz"; };
    auto ms   = [] (float v) { return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " s"
                                                   : juce::String (juce::roundToInt (v)) + " ms"; };

    p.push_back (std::make_unique<APF> (juce::ParameterID { "mix", 1 }, "Mezcla",
                                        FRange (0.0f, 100.0f, 0.1f), 50.0f, withText (pct)));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "size", 1 }, "Tamano",
                                        FRange (0.0f, 100.0f, 0.1f), 65.0f, withText (pct)));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "gravity", 1 }, "Gravedad",
                                        FRange (-100.0f, 100.0f, 0.1f), 0.0f,
                                        withText ([] (float v) { return (v > 0.0f ? "+" : "") + juce::String (juce::roundToInt (v)); })));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "predelay", 1 }, "Pre-delay",
                                        FRange (0.0f, 2000.0f, 0.1f, 0.4f), 0.0f, withText (ms)));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "feedback", 1 }, "Cola",
                                        FRange (0.0f, 100.0f, 0.1f), 60.0f, withText (pct)));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "moddepth", 1 }, "Mod profundidad",
                                        FRange (0.0f, 100.0f, 0.1f), 30.0f, withText (pct)));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "modrate", 1 }, "Mod velocidad",
                                        FRange (0.02f, 5.0f, 0.001f, 0.4f), 0.4f,
                                        withText ([] (float v) { return juce::String (v, 2) + " Hz"; })));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "lowcut", 1 }, "Corte graves",
                                        FRange (20.0f, 1000.0f, 1.0f, 0.4f), 80.0f, withText (hz)));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "highcut", 1 }, "Corte agudos",
                                        FRange (1000.0f, 20000.0f, 1.0f, 0.4f), 9000.0f, withText (hz)));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "width", 1 }, "Anchura",
                                        FRange (0.0f, 150.0f, 0.1f), 100.0f, withText (pct)));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "output", 1 }, "Salida",
                                        FRange (-24.0f, 12.0f, 0.1f), 0.0f,
                                        withText ([] (float v) { return juce::String (v, 1) + " dB"; })));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "freeze", 1 }, "Infinito", false));
    // 1.1 (sempre al final)
    p.push_back (std::make_unique<APF> (juce::ParameterID { "marea", 2 }, "Marea",
                                        FRange (0.0f, 100.0f, 0.1f), 0.0f, withText (pct)));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mareaper", 2 }, "Marea periodo",
                                        juce::StringArray { "1/4", "1/2", "1", "2", "4" }, 2));

    return { p.begin(), p.end() };
}

AbismoProcessor::AbismoProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ABISMO", createLayout())
{
    pMix      = apvts.getRawParameterValue ("mix");
    pSize     = apvts.getRawParameterValue ("size");
    pGravity  = apvts.getRawParameterValue ("gravity");
    pPredelay = apvts.getRawParameterValue ("predelay");
    pFeedback = apvts.getRawParameterValue ("feedback");
    pModDepth = apvts.getRawParameterValue ("moddepth");
    pModRate  = apvts.getRawParameterValue ("modrate");
    pLowCut   = apvts.getRawParameterValue ("lowcut");
    pHighCut  = apvts.getRawParameterValue ("highcut");
    pWidth    = apvts.getRawParameterValue ("width");
    pOutput   = apvts.getRawParameterValue ("output");
    pFreeze   = apvts.getRawParameterValue ("freeze");
    pMarea    = apvts.getRawParameterValue ("marea");
    pMareaPer = apvts.getRawParameterValue ("mareaper");
}

bool AbismoProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();

    if (out != juce::AudioChannelSet::stereo())
        return false;

    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void AbismoProcessor::prepareToPlay (double sampleRate, int)
{
    reverb.prepare (sampleRate);
    mixSmooth.reset (sampleRate, 0.05);
    outSmooth.reset (sampleRate, 0.05);
    mareaSmooth.reset (sampleRate, 0.05);
    mareaSmooth.setCurrentAndTargetValue (pMarea->load() * 0.01f);
    mareaLp[0] = mareaLp[1] = 0.0f; freeBeats = 0.0;
    mixSmooth.setCurrentAndTargetValue (pMix->load() * 0.01f);
    outSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
}

void AbismoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n      = buffer.getNumSamples();

    // entrada mono -> duplicamos al canal derecho
    if (numIn == 1 && numOut > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    for (int ch = std::max (numIn, 2); ch < numOut; ++ch)
        buffer.clear (ch, 0, n);

    abismo::Reverb::Params p;
    p.size       = pSize->load() * 0.01f;
    p.gravity    = pGravity->load() * 0.01f;
    p.predelayMs = pPredelay->load();
    p.feedback   = pFeedback->load() * 0.01f;
    p.modDepth   = pModDepth->load() * 0.01f;
    p.modRate    = pModRate->load();
    p.lowCut     = pLowCut->load();
    p.highCut    = pHighCut->load();
    p.width      = pWidth->load() * 0.01f;
    p.freeze     = pFreeze->load() > 0.5f;
    reverb.setParams (p);

    mixSmooth.setTargetValue (pMix->load() * 0.01f);
    outSmooth.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));

    // Marea: fase de l'onada lligada al compàs (amb el transport aturat, corre sola)
    mareaSmooth.setTargetValue (pMarea->load() * 0.01f);
    double bpm = 120.0, ppq = 0.0, beatsPerBar = 4.0; bool playing = false;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (auto v = pos->getBpm()) bpm = juce::jlimit (20.0, 400.0, *v);
            if (auto v = pos->getTimeSignature()) beatsPerBar = v->numerator * 4.0 / juce::jmax (1, v->denominator);
            if (auto v = pos->getPpqPosition()) { ppq = *v; playing = pos->getIsPlaying(); }
        }
    const int per = juce::jlimit (0, 4, juce::roundToInt (pMareaPer->load()));
    const double wave = per == 0 ? 1.0 : per == 1 ? 2.0 : beatsPerBar * (1 << (per - 2));      // negres per onada
    const double beatInc = bpm / 60.0 / getSampleRate();
    const double beat0 = playing ? ppq : freeBeats;
    freeBeats = beat0 + n * beatInc;

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    for (int start = 0; start < n; start += kChunk)
    {
        const int len = std::min (kChunk, n - start);
        reverb.process (L + start, R + start, wetL.data(), wetR.data(), len);

        for (int i = 0; i < len; ++i)
        {
            const float m = mixSmooth.getNextValue();
            const float g = outSmooth.getNextValue();
            const int   k = start + i;
            const float t = mareaSmooth.getNextValue();
            if (t > 0.0001f)
            {
                // comença buida a cada onada, creix fins a tres quarts i es retira; en retirar-se també s'enfosqueix
                const double ph = (beat0 + k * beatInc) / wave;
                const float x = (float) (ph - std::floor (ph));
                const float up = x < 0.75f ? x / 0.75f : (1.0f - x) / 0.25f;
                const float swell = up * up * (3.0f - 2.0f * up);
                if ((i & 15) == 0)
                    mareaCoef = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 18000.0f * std::pow (0.035f, t * (1.0f - swell)) / (float) getSampleRate());
                const float amp = (1.0f - t * (1.0f - swell)) * (1.0f + 0.4f * t);
                float* w[2] = { wetL.data(), wetR.data() };
                for (int c = 0; c < 2; ++c)
                {
                    mareaLp[c] += mareaCoef * (w[c][i] - mareaLp[c]);
                    w[c][i] += juce::jmin (1.0f, t * 20.0f) * (mareaLp[c] * amp - w[c][i]);
                }
            }
            L[k] = (L[k] * (1.0f - m) + wetL[(size_t) i] * m) * g;
            R[k] = (R[k] * (1.0f - m) + wetR[(size_t) i] * m) * g;
        }
    }
}

juce::AudioProcessorEditor* AbismoProcessor::createEditor()
{
    return new AbismoCardEditor (*this);
}

void AbismoProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void AbismoProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AbismoProcessor();
}
