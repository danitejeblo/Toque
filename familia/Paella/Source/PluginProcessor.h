// ChampinAudio Paella — processador
#pragma once
#include <JuceHeader.h>
#include "PaellaDsp.h"

class PaellaProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    PaellaProcessor();
    ~PaellaProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Paella"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // Receptes (presets de fàbrica)
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    int getLanguage() const { return (int) apvts.state.getProperty ("lang", 0); }
    void setLanguage (int l) { apvts.state.setProperty ("lang", l, nullptr); }
    bool isXorico() const { return xorico.load(); }

    // Tastar
    enum class Taste { idle, tasting, done, noFit, noTarget };
    void startTasting();
    Taste tasteState() const { return tasteStateNow.load(); }
    float tasteProgress() const { return tasteProgressNow.load(); }
    float tasteResult() const { return tasteResultNow.load(); }
    double tasteChangedAt() const { return tasteChangedMs.load(); }

    void requestMeterReset() { meterResetRequest = true; }

    juce::AudioProcessorValueTreeState apvts;
    paella::Engine engine;

private:
    void timerCallback() override;
    paella::Settings readSettings() const;
    int qualityIndex() const;
    void updateLatency();
    void setParam (const char* id, float plainValue);

    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, 3> os;
    int activeQuality = -1;
    double sr = 48000;
    int maxBlock = 512;

    // bypass amb la mateixa latència, i fosa suau
    static constexpr int kDelay = 16384;
    std::array<std::vector<float>, 2> dry;
    int dryPos = 0, latencyNow = 0;
    float wetMix = 1.f;
    juce::AudioBuffer<float> work;

    std::atomic<bool> xorico { false };
    std::atomic<bool> meterResetRequest { false };
    int currentProgram = 0;

    // Tastar: el fil de missatges decideix, el d'àudio mesura
    std::atomic<Taste> tasteStateNow { Taste::idle };
    std::atomic<float> tasteProgressNow { 0 }, tasteResultNow { 0 };
    std::atomic<double> tasteChangedMs { 0 };
    std::atomic<bool> tasteResetRequest { false }, tasteMeasuring { false };
    std::atomic<int> tasteBlocks { 0 };
    std::atomic<float> tasteLufs { -100 }, tasteGr { 0 };
    double tasteGrSum = 0; long long tasteGrN = 0;
    int tasteRound = 0; double tasteSettleUntil = 0;

    std::atomic<float>* p[32] {};
    enum Id { coccio, hpf, tilt, brou, ratio, attack, sc, mix, soc, socHz, socChar, safra, safraHz, width, mono,
              empenta, ceiling, objectiu, reposar, reposarAuto, out, quality, llimona, diumenge, foc, llenya, numIds };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PaellaProcessor)
};
