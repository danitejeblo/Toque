#pragma once
#include <JuceHeader.h>
#include "Analyzer.h"
#include "Checks.h"
#include <mutex>

class MasterCheckProcessor : public juce::AudioProcessor, private juce::Thread
{
public:
    MasterCheckProcessor();
    ~MasterCheckProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Master Check"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    void getSnapshot (mc::Results& out);
    void requestReset() { resetRequested = true; }

    // Referencias: biblioteca comun a todos los proyectos + seleccion actual
    mc::Reference getReference();
    juce::StringArray getLibraryNames();
    int getSelectedReference();
    void selectReference (int index);           // -1 = ninguna (guia generica)
    void addReference (const mc::Reference& r);  // la anade y la selecciona
    void removeSelectedReference();
    void captureReferenceFromLive();
    void loadReferenceFiles (const juce::Array<juce::File>& files, const juce::String& profileName);
    std::atomic<int> libraryVersion { 0 };

    // Escucha: 0 normal, 1 mono, 2 side, 3 graves (<150 Hz). No se guarda y se apaga en bounce.
    std::atomic<int> monitorMode { 0 };

    // 0 = nada, 1 = cargando, 2 = error, 3 = ok
    std::atomic<int> refStatus { 0 };
    std::atomic<float> refProgress { 0.0f };
    juce::String refError;

    mc::Targets getTargets() const { return { targetLufs.load(), targetCeiling.load() }; }
    std::atomic<float> targetLufs { -14.0f }, targetCeiling { -1.0f };
    std::atomic<int> presetIndex { 5 };
    std::atomic<int> uiLang { 1 }, cardPreset { 0 };   // portada: idioma (0 ca, 1 es, 2 en) i preset
    std::atomic<bool> autoReset { true };
    std::atomic<bool> transportPlaying { false }, hostHasTransport { false };

private:
    void run() override;   // hilo de analisis

    mc::MasterAnalyzer analyzer;
    juce::AbstractFifo fifo { 1 };
    juce::AudioBuffer<float> fifoBuffer;
    std::atomic<bool> resetRequested { false }, prepared { false };
    bool wasPlaying = false;

    std::mutex snapMutex;
    mc::Results snapshot;

    std::mutex refMutex;
    std::vector<mc::Reference> library;
    int selectedRef = -1;
    static juce::File libraryFile();
    void loadLibrary();
    void saveLibraryLocked();

    void pushToAnalyzer (const juce::AudioBuffer<float>& buffer);
    void applyMonitor (juce::AudioBuffer<float>& buffer);
    int currentMonitor = 0;
    mc::Biquad monLp[2][2];
    double monSampleRate = 48000;

    class RefLoader;
    std::unique_ptr<RefLoader> refLoader;
    juce::AudioFormatManager formatManager;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MasterCheckProcessor)
};
