// ChampinAudio Fusta 2 — processador
#pragma once
#include <JuceHeader.h>
#include "FustaDsp.h"
#include "FustaPresets.h"

class FustaProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    FustaProcessor();
    ~FustaProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Fusta"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return fusta::kNumPresets; }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

    // Escolta
    enum ListenState { Idle = 0, Listening, Done };
    void startListening();
    int getListenState() const { return listenState.load(); }
    float getListenProgress() const { return listenProgress.load(); }
    fusta::Diagnosis getDiagnosis() const;
    bool isLearning() const { return ! frozen.load(); }

    // Visualització
    const fusta::Channel& getChannel() const { return channel; }
    static constexpr int kScope = 8192;
    std::array<float, kScope> scopeIn {}, scopeOut {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<float> compGr { 0 };

    int language = 0; // 0 ca, 1 es, 2 en

    // Abans/després: mentre és actiu se sent la presa original
    std::atomic<bool> original { false };
    int currentPreset = 0;

private:
    void timerCallback() override;
    fusta::Params readParams() const;

    fusta::Channel channel;
    double sr = 48000;
    std::vector<float> dry[2];
    double envIn = 1e-6, envOut = 1e-6, agCoef = 0.9999; float autoG = 1.f;
    juce::SmoothedValue<float> mixSm, outSm, abSm;

    std::atomic<int> listenState { Idle };
    std::atomic<float> listenProgress { 0 };
    std::atomic<bool> frozen { false };    // un cop ESCOLTA ha acabat, el diagnòstic queda fix
    std::atomic<bool> applyPending { false };
    std::atomic<bool> loadPending { false };
    long listenStartFrames = 0;
    fusta::Diagnosis savedDiag;            // el que es desa amb el projecte
    juce::SpinLock diagLock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FustaProcessor)
};
