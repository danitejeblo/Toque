#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "AbismoReverb.h"

class AbismoProcessor : public juce::AudioProcessor
{
public:
    AbismoProcessor();
    ~AbismoProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Abisme"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 60.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    float getWetLevel() const { return reverb.getLevel(); }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    abismo::Reverb reverb;

    std::atomic<float>* pMix      = nullptr;
    std::atomic<float>* pSize     = nullptr;
    std::atomic<float>* pGravity  = nullptr;
    std::atomic<float>* pPredelay = nullptr;
    std::atomic<float>* pFeedback = nullptr;
    std::atomic<float>* pModDepth = nullptr;
    std::atomic<float>* pModRate  = nullptr;
    std::atomic<float>* pLowCut   = nullptr;
    std::atomic<float>* pHighCut  = nullptr;
    std::atomic<float>* pWidth    = nullptr;
    std::atomic<float>* pOutput   = nullptr;
    std::atomic<float>* pFreeze   = nullptr;
    std::atomic<float>* pMarea    = nullptr;
    std::atomic<float>* pMareaPer = nullptr;

    juce::SmoothedValue<float> mixSmooth, outSmooth;

    // Marea: la cua puja i baixa amb el compàs, com una onada
    juce::SmoothedValue<float> mareaSmooth;
    double freeBeats = 0.0;
    float mareaLp[2] {};
    float mareaCoef = 1.0f;

    static constexpr int kChunk = 512;
    std::array<float, kChunk> wetL {}, wetR {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AbismoProcessor)
};
