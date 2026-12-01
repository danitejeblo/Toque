#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "TechniqueDetector.h"
#include "Dsp.h"
#include "Lang.h"

namespace toque
{
enum Lane { P_Level = 0, P_Attack, P_Body, P_Bright, P_Warm, P_Space, NumLaneParams };

inline juce::String laneParamId (int tech, int p)
{
    static const char* suffix[NumLaneParams] = { "lvl", "atk", "body", "bright", "warm", "space" };
    return "t" + juce::String (tech) + "_" + suffix[p];
}

struct Preset
{
    const char* name;
    float lane[NumTechniques][NumLaneParams];
    float sens, room, mix;
};

const std::vector<Preset>& getPresets();
} // namespace toque

class ToqueProcessor : public juce::AudioProcessor
{
public:
    ToqueProcessor();
    ~ToqueProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Toque Tecnica"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    static constexpr int historySize = 600;
    std::array<std::atomic<uint32_t>, historySize> history {};
    std::atomic<int> historyWrite { 0 };
    std::array<std::atomic<float>, toque::NumTechniques> liveWeights {};
    std::atomic<int> lastDecision { -1 };
    std::atomic<int> decisionCounter { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void computeBlend (float* out) const;

    std::array<std::array<std::atomic<float>*, toque::NumLaneParams>, toque::NumTechniques> laneParams {};
    std::atomic<float>* sensParam = nullptr;
    std::atomic<float>* roomParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* outParam = nullptr;
    std::atomic<float>* listenParam = nullptr;

    toque::TechniqueDetector detector;
    toque::FdnRoom room;
    toque::Delay delayL, delayR;
    toque::EnvFollower fA, sA, fB, sB;
    toque::Biquad lowShelf[2], highShelf[2];

    std::array<float, toque::NumTechniques> target {}, weights {};
    float wCoef = 0.99f, ctlCoef = 0.9f;
    float blend[toque::NumLaneParams] {};
    float appliedBright = 1000.0f, appliedWarm = 1000.0f;
    float mixSm = 1.0f, outSm = 1.0f;
    float lastRoom = -1.0f;
    int lookahead = 0, ctlCounter = 0;
    int hopLen = 400, hopCount = 0;
    float hopPeak = 0.0f;
    bool hopOnset = false;
    double sr = 48000.0;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToqueProcessor)
};
