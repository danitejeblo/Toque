#pragma once
#include <JuceHeader.h>
#include "BlauPresets.h"

class BlauProcessor : public juce::AudioProcessor
{
public:
    BlauProcessor();
    void prepareToPlay (double sr, int block) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& b) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Blau"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return (int) blau::presets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int i) override;
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    champin::Lang lang = champin::Lang::ca;
    int currentPreset = 0;
    std::atomic<float> inDb { -100 }, outDb { -100 }, compGr { 0 };

    void setParam (const juce::String& id, float value);
    blau::Settings currentSettings() const;
    bool isModified() const;                    // els paràmetres ja no són els de la variant carregada
    juce::String variantName (int i) const { return champin::tr (blau::presets()[(size_t) i].name, lang); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    blau::Engine engine;
    std::vector<std::atomic<float>*> raw;
    std::atomic<float>* macro[3] {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlauProcessor)
};
