#pragma once
#include <JuceHeader.h>
#include "RovellDsp.h"

class RovellProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    RovellProcessor();
    ~RovellProcessor() override;
    void paintStain (int slot, int kind);
    void clearStains();
    int stain (int slot) const { return stains[(size_t) slot].load(); }
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Rovell"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    static juce::String presetName (int index, int lang);

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> level { 0 }, vuDb { -60 }, ringPhase { 0 };
    int language = 0;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;          // latència i grup (fil de missatges)
    std::array<std::atomic<uint8_t>, rovell::kSlots> stains {};
    juce::SmoothedValue<float> inSm;
    double freePhase = 0, sampleRate = 48000;
    float vuSq = 0;
    int latencyFull = 0, latencyLow = 0, lastGroup = 0;
    std::array<float, 11> lastShared {};
    uint32_t stainVersion = 0, lastStainVersion = 0;
    rovell::Tape tape;
    rovell::Drive drive;
    juce::dsp::Oversampling<float> os { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 48000 };
    juce::AudioBuffer<float> dry;
    juce::SmoothedValue<float> gainSm, mixSm, outSm, asymSm, compSm;
    std::atomic<float>* raw[18] {};
    int program = 0, maxBlock = 512;
};
