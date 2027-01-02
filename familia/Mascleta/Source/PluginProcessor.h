// ChampinAudio Mascletà — processador
#pragma once
#include <JuceHeader.h>
#include "MascletaParams.h"

class MascletaProcessor : public juce::AudioProcessor
{
public:
    MascletaProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Mascleta"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override { return (int) mascleta::presets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int i) override;
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    int getLanguage() const { return (int) apvts.state.getProperty ("lang", 0); }
    void setLanguage (int l) { apvts.state.setProperty ("lang", l, nullptr); }

    juce::AudioProcessorValueTreeState apvts;
    mascleta::Engine engine;
    int currentPreset = 0;

    // patró dibuixat (des de la interfície)
    bool patternOn() const { return raw[21]->load() > 0.5f; }
    int  patternStep (int i) const { return juce::roundToInt (raw[(size_t) (22 + i)]->load()); }
    float patternForce (int i) const { return patternOn() ? raw[(size_t) (38 + i)]->load() : 1.0f; }
    int  shownStep (int i) const { return patternOn() ? patternStep (i) : (int) engine.uiEvents[(size_t) i].load(); }
    void setPatternStep (int i, int ev, float force = 1.0f)
    {
        if (i < 0 || i > 15) return;
        if (patternStep (i) != ev) setParam (mascleta::paramDefs()[(size_t) (22 + i)].id, (float) ev);
        if (ev != 0 && std::abs (raw[(size_t) (38 + i)]->load() - force) > 0.001f) setParam (mascleta::paramDefs()[(size_t) (38 + i)].id, force);
    }
    void togglePattern() { setParam ("patro", patternOn() ? 0.0f : 1.0f); }
    void startPattern()       // de l'atzar al patró: es queda el que es veia
    {
        if (patternOn()) return;
        for (int i = 0; i < 16; ++i) setPatternStep (i, engine.uiEvents[(size_t) i].load());
        togglePattern();
    }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::vector<std::atomic<float>*> raw;
    double lastBpm = 120.0;
    void setParam (const char* id, float v)
    {
        if (auto* q = apvts.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); }
    }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MascletaProcessor)
};
