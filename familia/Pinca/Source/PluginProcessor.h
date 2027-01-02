// ChampinAudio Pinça — processador
#pragma once
#include <JuceHeader.h>
#include "PincaParams.h"

class PincaProcessor : public juce::AudioProcessor
{
public:
    PincaProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Pinca"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return (int) pinca::presets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int i) override;
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    int getLanguage() const { return (int) apvts.state.getProperty ("lang", 0); }
    void setLanguage (int l) { apvts.state.setProperty ("lang", l, nullptr); }

    juce::AudioProcessorValueTreeState apvts;
    pinca::Engine engine;
    void readHistory (std::vector<float>& out) const
    { const int p = histPos.load(); for (int i = 0; i < 64; ++i) out.push_back (hist[(p + i) % 64].load()); }
    int currentPreset = 0;

    std::atomic<int> sideOn { 0 };      // > 0: arriba senyal pel Side Chain

private:
    juce::AudioBuffer<float> keyBuf;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::vector<std::atomic<float>*> raw;
    std::atomic<float> hist[64] {}; std::atomic<int> histPos { 0 }; int histAcc = 0; float histMin = 0; double fs = 48000;
    float bypD[2][pinca::Engine::latency()] {}; int bypP = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PincaProcessor)
};
