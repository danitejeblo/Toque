// ChampinAudio Orella — processador
#pragma once
#include <JuceHeader.h>
#include "OrellaDsp.h"

class OrellaProcessor : public juce::AudioProcessor
{
public:
    OrellaProcessor();
    ~OrellaProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Orella"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    orella::Settings currentSettings() const;
    static std::unique_ptr<juce::PropertiesFile> settingsFile();
    void chooseHeadphone (int index);
    void chooseListenAs (int index);
    bool levelMatchOn() const { return match->load() > 0.5f; }

    int getLanguage() const { return (int) apvts.state.getProperty ("lang", 0); }
    void setLanguage (int l) { apvts.state.setProperty ("lang", l, nullptr); }

    juce::AudioProcessorValueTreeState apvts;

    // Últimes mostres de sortida (mono) per a l'analitzador de la interfície
    static constexpr int kScopeSize = 8192;
    std::array<float, kScopeSize> scope {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<bool> limiting { false };
    std::atomic<bool> renderingNow { false };

private:
    orella::Engine engine;
    std::atomic<float>* hp = nullptr;
    std::atomic<float>* amount = nullptr;
    std::atomic<float>* target = nullptr;
    std::atomic<float>* bass = nullptr;
    std::atomic<float>* treble = nullptr;
    std::atomic<float>* xfeed = nullptr;
    std::atomic<float>* match = nullptr;
    std::atomic<float>* mono = nullptr;
    std::atomic<float>* bypass = nullptr;
    std::atomic<float>* renderBypass = nullptr;
    std::atomic<float>* output = nullptr;
    std::atomic<float>* listenAs = nullptr;
    juce::SmoothedValue<float> outGain { 1.0f };
    int limitHold = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OrellaProcessor)
};
