#pragma once
#include <JuceHeader.h>
#include "VeuPresets.h"

class VeuProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    VeuProcessor();
    ~VeuProcessor() override;
    void prepareToPlay (double sr, int block) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Veu"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    int getNumPrograms() override { return (int) veu::presets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int i) override;
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    veu::Engine engine;
    std::atomic<bool> abOriginal { false };
    champin::Lang lang = champin::Lang::ca;
    int currentPreset = 0;

    // ESCOLTA
    void startListening();
    bool finishListening();          // true si ha pogut proposar ajustos
    bool isListening() const { return engine.listening.load(); }
    double listenedSeconds() const { return listenSamples.load() / std::max (1.0, sampleRate); }
    veu::Listener::Result lastResult;

    void loadParams (const veu::Params& p, bool resetMacros);
    veu::Params currentParams() const;
    juce::String presetName (int i) const { return champin::tr (veu::presets()[(size_t) i].name, lang); }

    // volum dels presets: 0 = res pendent, 1 = espera sentir la veu, 2 = ajustat a la veu
    std::atomic<int> fitState { 0 };

private:
    void timerCallback() override;
    void askFit (bool measure);
    void hearVoice();
    void levelPreset (veu::Params& p, int i) const;
    void setGains (float in, float out);
    void runFit();
    juce::ThreadPool fitPool { 1 };
    int fitToken = 0; float fitWantIn = 0, fitIn = 0, fitOut = 0; bool fitBusy = false, fitMeasure = false; float voiceLufs = -100;      // només el fil de la interfície
    std::atomic<double> lastBpm { 120.0 };
    JUCE_DECLARE_WEAK_REFERENCEABLE (VeuProcessor)
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::vector<std::atomic<float>*> raw;
    std::atomic<float>* macro[4] {};
    double sampleRate = 48000; std::atomic<double> listenSamples { 0 };
    float abGain = 1.0f, rmsWet = 1e-6f, rmsDry = 1e-6f;
    std::vector<float> monoR, bypD[2]; int bypP = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VeuProcessor)
};
