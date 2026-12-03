#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Modules.h"
#include "Suau.h"
#include "Presets.h"

class VeuProcessor : public juce::AudioProcessor
{
public:
    VeuProcessor();
    ~VeuProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Veu"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- utilidades para la interfaz
    juce::AudioProcessorValueTreeState apvts;

    int getLanguage() const;
    void setLanguage (int);

    void applyFactoryPreset (int index);
    juce::File userPresetDir() const;
    juce::Array<juce::File> userPresets() const;
    bool saveUserPreset (const juce::String& name);
    void loadUserPreset (const juce::File&);
    juce::String currentPresetName() const { return presetName; }

    void toggleAB();
    int currentAB() const { return abSlot; }

    // aprender nivel de entrada
    void startLearn();
    int learnState() const { return learnStateA.load(); } // 0 nada, 1 escuchando, 2 listo, 3 sin señal
    float takeLearnResult();

    // medidores
    veu::AtomicMeter inMeter, outMeter;
    veu::Clean clean;
    veu::DeEsser deess;
    veu::Suau suau;
    veu::FetComp fet;
    veu::OptoComp opto;
    veu::Limiter limiter;
    float getSatDrive() const;
    double getBpm() const { return bpm.load(); }
    int getTotalLatency() const { return totalLatency; }

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void processChunk (float* L, float* R, int n);
    float p (const char* id) const;
    void resetToDefaults();
    void setParam (const juce::String& id, float value);

    std::unordered_map<std::string, std::atomic<float>*> raw;

    veu::Saturator sat;
    veu::ToneEq eq;
    veu::Doubler dbl;
    veu::Echo echo;
    veu::Space space;

    veu::DelayLine dryLine[2];
    veu::Smooth inGainSm, outGainSm, mixSm;
    std::vector<float> tmpR, sendBuf;
    int maxBlock = 512, totalLatency = 0;
    std::atomic<double> bpm { 120.0 };

    // aprender
    std::atomic<int> learnStateA { 0 };
    std::atomic<float> learnResult { 0.0f };
    int learnSamples = 0, learnWinPos = 0, learnWinLen = 2400;
    double learnWinEnergy = 0.0;
    std::vector<float> learnWins;

    int currentProgram = 0;
    juce::String presetName;
    juce::ValueTree abStates[2];
    int abSlot = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VeuProcessor)
};
