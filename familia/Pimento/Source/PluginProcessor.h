#pragma once
#include <JuceHeader.h>
#include "PimentoDsp.h"

class PimentoAudioProcessor : public juce::AudioProcessor
{
public:
    PimentoAudioProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return juce::String::fromUTF8 ("Piment\xc3\xb3"); }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> burn { 0.0f };          // quant s'està cremant (0..1)
    std::atomic<int> taste { -1 };             // «Tasta»: quin ingredient s'escolta sol (-1 = tot)
    std::atomic<float> hit { 0.0f };           // el colp més fort des de l'última mirada
    int pull (float* history, int size);       // finestra: porta les mostres noves al final de history; torna quantes

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void processChunk (juce::AudioBuffer<float>&, int start, int n, int channels);

    std::array<std::array<pimento::Band, pimento::kBands>, 2> bands;
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative>, pimento::kBands> freqSm;
    std::array<juce::SmoothedValue<float>, pimento::kBands> gainSm, qSm;
    juce::SmoothedValue<float> pimSm, outSm;

    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    juce::AudioBuffer<float> added;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> delay { 2048 };

    std::array<std::atomic<float>*, pimento::kBands> pF {}, pG {}, pQ {};
    std::atomic<float>* pPim = nullptr; std::atomic<float>* pOut = nullptr; std::atomic<float>* pKey = nullptr;
    std::atomic<float>* pScale = nullptr; std::atomic<float>* pComp = nullptr;

    juce::AbstractFifo fifo { 1 << 15 };
    std::array<float, 1 << 15> fifoData {};
    // Colp i cos, Escampa i filtres
    std::array<std::atomic<float>*, pimento::kBands> pT {}, pW {};
    std::atomic<float>* pLoCut = nullptr; std::atomic<float>* pHiCut = nullptr;
    std::array<juce::SmoothedValue<float>, pimento::kBands> hitSm, wideSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> loCutSm, hiCutSm;
    pimento::Hit hitDet;
    pimento::Cut loCut[2], hiCut[2];
    float loMix = 0, hiMix = 0;
    static constexpr int kSide = 8192;
    std::array<float, kSide> sideBuf {};
    std::array<float, 32> sideIn {};
    int sidePos = 0;
    float sidePhase = 0;

    float tasteMix = 0, tasteZ[2][2] {};
    int tasteBand = 0;

    double sr = 44100.0;
    float dcX[2] {}, dcY[2] {}, dcR = 0.995f, inPow = 0, outPow = 0, comp = 1.0f;
    static constexpr int kChunk = 32;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PimentoAudioProcessor)
};
