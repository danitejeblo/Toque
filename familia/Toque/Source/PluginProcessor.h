#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Flamenco.h"
#include "Lang.h"

namespace toque
{
struct Preset
{
    const char* name;
    float duende, attack, sustain, nail, squeeze;
    int era; float heat, shine;
    int toque; float symp;
    int roomA, roomB; float journey, space, breath;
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
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Toque"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // medidores para la interfaz
    std::atomic<float> grMeter { 0.0f }, inMeter { -90.0f }, outMeter { -90.0f }, sympMeter { 0.0f }, breathMeter { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    toque::Enveloper enveloper;
    toque::Nail nail;
    toque::FlamencoComp comp;
    toque::Saturator sat;
    toque::Exciter exciter;
    toque::Over4 over[2];
    std::vector<float> bypD[2]; int bypP = 0;
    toque::Sympathetic symp;
    toque::Space spaces[toque::NumSpaces];
    toque::OnePole sendHP, sendLP;
    toque::EnvFollower breathEnv;

    float spaceGain[toque::NumSpaces] {};
    float smCoef = 0.999f;
    float sAttack = 0, sSustain = 0, sNail = 0, sSqueeze = 0, sHeat = 0, sShine = 0, sSymp = 0, sSpace = 0, sBreath = 0, sOut = 1;
    float meterIn = 0, meterOut = 0, meterSymp = 0;
    int meterCount = 0;
    double sr = 48000.0;
    int currentProgram = 1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToqueProcessor)
};
