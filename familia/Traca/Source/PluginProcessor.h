#pragma once
#include <JuceHeader.h>
#include "TracaParams.h"

class TracaProcessor : public juce::AudioProcessor
{
public:
    TracaProcessor();
    void prepareToPlay (double sr, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& b) const override { return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Traca"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return (int) traca::presets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int i) override;
    const juce::String getProgramName (int i) override { return (i >= 0 && i < getNumPrograms()) ? champin::tr (traca::presets()[(size_t) i].name, lang) : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    traca::Engine engine;
    champin::Lang lang = champin::Lang::ca;
    int currentPreset = 0;
    double lastBpm = 120;
    juce::File writePhraseMidi();                 // per arrossegar la frase a Logic
    void setParam (const juce::String& id, float value);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::vector<std::atomic<float>*> raw;
    std::atomic<float>* pStyle = nullptr, *pPhrase = nullptr, *pEnergy = nullptr, *pLatch = nullptr, *pSwing = nullptr, *pMacro[4] {};
    int lastStyle = -1;
public:
    int lastPhraseParam = -1;
    int lastStyleParam = -1; bool lastLatchParam = false;   // l'editor el sincronitza quan la frase canvia per tecla o pad
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TracaProcessor)
};
