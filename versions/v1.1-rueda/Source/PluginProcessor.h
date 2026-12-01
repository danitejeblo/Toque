#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "TechniqueDetector.h"
#include "Dsp.h"
#include "Lang.h"

namespace toque
{
enum Lane { P_Level = 0, P_Attack, P_Body, P_Bright, P_Warm, P_Space, NumLaneParams };

inline juce::String presParamId (int tech) { return "t" + juce::String (tech) + "_pres"; }

// Una sola rueda por técnica ("Presencia", -1..+1) que mueve varios ajustes a la vez.
inline void laneValues (int tech, float p, float space, float* out)
{
    static const float bodyK[NumTechniques]  = { 35, 0, 10, 15, 25, 15 };
    static const float warmK[NumTechniques]  = { 3, 0, -1, 1.5f, 0, 1 };
    static const float spaceK[NumTechniques] = { 0.25f, 0.7f, 0.9f, 0.8f, 1.3f, 1.1f };
    out[P_Level]  = 6.0f * p;
    out[P_Attack] = (tech == Tremolo ? 15.0f : 40.0f) * p;
    out[P_Body]   = bodyK[tech] * p;
    out[P_Bright] = 2.5f * p;
    out[P_Warm]   = warmK[tech] * p;
    out[P_Space]  = std::clamp (space * spaceK[tech], 0.0f, 100.0f);
}

struct Preset
{
    const char* name;
    float pres[NumTechniques];
    float space, sens;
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

    const juce::String getName() const override { return "Toque Rueda"; }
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

    std::array<std::atomic<float>*, toque::NumTechniques> presParams {};
    std::atomic<float>* sensParam = nullptr;
    std::atomic<float>* spaceParam = nullptr;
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
    float outSm = 1.0f;
    float lastRoom = -1.0f;
    int lookahead = 0, ctlCounter = 0;
    int hopLen = 400, hopCount = 0;
    float hopPeak = 0.0f;
    bool hopOnset = false;
    double sr = 48000.0;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToqueProcessor)
};
