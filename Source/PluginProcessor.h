// ChampinAudio Traca - procesador
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Params.h"
#include "SynthVoice.h"
#include "PhraseEngine.h"

class TracaProcessor : public juce::AudioProcessor
{
public:
    TracaProcessor();
    ~TracaProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Traca"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return (int) traca::presets().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    traca::PhraseEngine phrases;

    std::atomic<int> language { 0 };       // 0 català, 1 castellano, 2 English
    std::atomic<int> uiPadRequest { -1 };  // pads pulsados desde la interfaz
    std::atomic<juce::uint64> heldKeysLo { 0 }, heldKeysHi { 0 };
    std::atomic<int> programChanged { 0 };

private:
    void computeSoundParams();
    void handleInputMidi (const juce::MidiBuffer& in, juce::MidiBuffer& toSynth);
    void setKeyHeld (int note, bool on);

    juce::Synthesiser synth;
    traca::SoundParams sound;
    int currentProgram = 0;

    // efectos
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> delayBuf;
    int delayWrite = 0;
    float delayLpL = 0, delayLpR = 0;
    double lfoPhase = 0.0;
    float modWheel = 0.0f;
    float dcX[2] {}, dcY[2] {};
    double sr = 44100.0;
    juce::MidiBuffer synthMidi;
    juce::LinearSmoothedValue<float> outGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TracaProcessor)
};
