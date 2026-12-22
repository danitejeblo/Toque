#pragma once
#include <JuceHeader.h>
#include "DSP.h"
#include "Presets.h"
#include "Lang.h"

namespace volta::ids
{
    inline constexpr const char* sala     = "sala";
    inline constexpr const char* predelay = "predelay";
    inline constexpr const char* durada   = "durada";
    inline constexpr const char* mida     = "mida";
    inline constexpr const char* porta    = "porta";
    inline constexpr const char* spkX     = "spkX";
    inline constexpr const char* spkY     = "spkY";
    inline constexpr const char* micX     = "micX";
    inline constexpr const char* micY     = "micY";
    inline constexpr const char* altaveu  = "altaveu";
    inline constexpr const char* micro    = "micro";
    inline constexpr const char* cinta    = "cinta";
    inline constexpr const char* wow      = "wow";
    inline constexpr const char* valvula  = "valvula";
    inline constexpr const char* greus    = "greus";
    inline constexpr const char* aguts    = "aguts";
    inline constexpr const char* edat     = "edat";
    inline constexpr const char* ambient  = "ambient";
    inline constexpr const char* ress     = "ressonancia";
    inline constexpr const char* nota     = "nota";
    inline constexpr const char* mix      = "mix";
    inline constexpr const char* sortida  = "sortida";
}

class VoltaProcessor : public juce::AudioProcessor
{
public:
    VoltaProcessor();
    ~VoltaProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Volta"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override { return (int) volta::getPresets().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ── API per a la interfície
    juce::AudioProcessorValueTreeState apvts;
    void selectSala (int index);                 // canvia de cambra i posa les posicions per defecte
    void setParam (const char* id, float plainValue);
    float getParam (const char* id) const;
    float getVuLevelDb() const { return vuDb.load(); }

    static int  getLanguage();
    static void setLanguage (int lang);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void applyPreset (int index);

    volta::ChamberEngine engine;
    juce::AudioBuffer<float> wet;
    juce::SmoothedValue<float> mixSm, outSm;
    std::atomic<float> vuDb { -60.0f };
    float vuState = 0.0f;
    int currentProgram = 0;

    struct Raw
    {
        std::atomic<float>* p[22] {};
    } raw;
    std::atomic<float>* rp (const char* id) { return apvts.getRawParameterValue (id); }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoltaProcessor)
};
