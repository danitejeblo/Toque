// ChampinAudio Mocadors — processador
#pragma once
#include <JuceHeader.h>
#include "MocadorsParams.h"

class MocadorsProcessor : public juce::AudioProcessor
{
public:
    MocadorsProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Mocadors"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return (int) mocadors::presets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int i) override;
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    int getLanguage() const { return (int) apvts.state.getProperty ("lang", 0); }
    void setLanguage (int l) { apvts.state.setProperty ("lang", l, nullptr); }

    juce::AudioProcessorValueTreeState apvts;
    mocadors::Engine engine;
    int currentPreset = 0;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::vector<std::atomic<float>*> raw;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MocadorsProcessor)
};
