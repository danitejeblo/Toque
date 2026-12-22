#pragma once
#include <JuceHeader.h>
#include "GenetEngine.h"

class GenetProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    GenetProcessor();
    ~GenetProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Genet"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    genet::Engine engine;
    std::atomic<int> lang { 0 };
    std::atomic<float> inDb { -100.f }, outDb { -100.f }, sibGr { 0.f };
    double getSr() const { return sr; }

    // Historial de retocs (només fil de missatges): cada entrada guarda els valors anteriors
    using EditRecord = std::vector<std::pair<int, float>>;
    void pushUndo (EditRecord r) { if (r.empty()) return; undoStack.push_back (std::move (r)); if (undoStack.size() > 80) undoStack.erase (undoStack.begin()); }
    bool canUndo() const { return ! undoStack.empty(); }
    void undo()
    {
        if (undoStack.empty()) return;
        for (auto& [f, v] : undoStack.back()) engine.store.setEdit (f, v);
        undoStack.pop_back();
    }
    void clearEditsWithUndo()
    {
        EditRecord r;
        auto& st = engine.store;
        for (int f = std::max (0, st.editMin.load()); f <= std::min (st.editMax.load(), genet::kMaxFrames - 1); ++f)
            if (st.getEdit (f) != 0.f) r.emplace_back (f, st.getEdit (f));
        st.clearEdits();
        pushUndo (std::move (r));
    }

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void timerCallback() override;

    genet::DeEsser deEsser;
    double sr = 48000;
    juce::SmoothedValue<float> outGain;

    std::atomic<float>* pMode, * pTarget, * pTargetAuto, * pRange, * pSpeed, * pBreath, * pGate, * pSens,
                      * pSib, * pSibFreq, * pOut, * pRide;
    juce::RangedAudioParameter* rideParam = nullptr;
    std::vector<EditRecord> undoStack;
    bool writing = false;
    float lastWritten = 1000.f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GenetProcessor)
};
