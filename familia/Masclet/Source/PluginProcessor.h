// ChampinAudio Masclet — processador
#pragma once
#include <JuceHeader.h>
#include "MascletDsp.h"
#include "MascletStyles.h"

class MascletProcessor : public juce::AudioProcessor
{
public:
    MascletProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    // el DAW pot demanar d'1 a 8 sortides (mescla + una per veu), mono o estèreo
    bool canAddBus (bool isInput) const override { return ! isInput && getBusCount (false) < masclet::numVoices + 1; }
    bool canRemoveBus (bool isInput) const override { return ! isInput && getBusCount (false) > 1; }
    bool canApplyBusCountChange (bool isInput, bool isAdding, BusProperties& out) override
    {
        if (isInput || ! (isAdding ? canAddBus (false) : canRemoveBus (false))) return false;
        if (isAdding) { out.busName = juce::String::fromUTF8 (masclet::kVoiceNames[(size_t) juce::jlimit (0, masclet::numVoices - 1, getBusCount (false) - 1)].ca); out.defaultLayout = juce::AudioChannelSet::stereo(); out.isActivatedByDefault = true; }
        return true;
    }
    void processorLayoutsChanged() override { note ("sortides"); }
    void note (const juce::String& what);                // registre temporal: què demana el DAW
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Masclet"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return (int) masclet::styles().size(); }
    int getCurrentProgram() override { return kit; }
    void setCurrentProgram (int i) override;
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    int getLanguage() const { return juce::jlimit (0, 2, (int) apvts.state.getProperty ("lang", 0)); }
    void setLanguage (int l) { apvts.state.setProperty ("lang", l, nullptr); }

    // corbes: la còpia bona és aquí; el motor en té la taula
    masclet::Nodes getCurve (int v, int c) const;
    void setCurve (int v, int c, masclet::Nodes n);
    std::atomic<int> curveVersion { 0 };

    void applyStyle (int voice, int style);              // només una veu
    int voiceStyle (int v) const { return vStyle[(size_t) v]; }
    void surprise (int voice);                           // tirada de daus: so nou, amb el volum ja compensat
    void surpriseKit();                                  // tot el kit: barreja de tres estils i algunes veus reinventades

    // ritme: vuit files de fins a setze passos; l'àudio el llegeix sense esperes
    int step (int lane, int s) const { return steps[(size_t) lane][(size_t) s].load(); }
    void setStep (int lane, int s, int vel) { steps[(size_t) lane][(size_t) s] = vel; ++grooveVersion; }
    int laneLength (int lane) const { return laneLen[(size_t) lane].load(); }
    void setLaneLength (int lane, int n) { laneLen[(size_t) lane] = juce::jlimit (1, 16, n); ++grooveVersion; }
    void loadGroove (int kitIndex);
    void newGroove();                                    // variació del ritme
    std::atomic<int> grooveVersion { 0 }, uiStep { -1 };
    std::atomic<bool> freeRun { false };                 // el botó de tocar de la interfície: no es desa amb el projecte

    // desfer i refer: fotos de tot l'estat
    void snapshot();                                     // guarda si alguna cosa ha canviat des de l'última foto
    bool canUndo() const { return histPos > 0; }
    bool canRedo() const { return histPos + 1 < (int) history.size(); }
    void travel (int dir);

    // per arrossegar cap al DAW
    juce::File renderVoiceWav (int v);
    juce::File renderGrooveWav();
    juce::File writeGrooveMidi();
    void audition (int v) { request.store (v + 1); }
    masclet::VoiceParams readVoice (int v) const;

    void put (const juce::String& id, float plain) { setParam (id, plain); }
    static juce::String pid (int v, const char* what) { return juce::String (masclet::kVoiceIds[(size_t) v]) + "_" + what; }
    static const std::vector<juce::StringArray>& modelNames();

    juce::AudioProcessorValueTreeState apvts;
    masclet::Engine engine;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void setParam (const juce::String& id, float plain);

    enum Raw { rModel, rClick, rFoc, rMetxa, rBombeta, rFum, rCos, rBrill, rVel, rAmple, rSala, rVolum, rPan, rInvT, rInvA = rInvT + masclet::kSlots, numRaw = rInvA + masclet::kSlots };
    std::array<std::array<std::atomic<float>*, numRaw>, masclet::numVoices> raw {};
    std::atomic<float> *rawOut = nullptr, *rawRoom = nullptr, *rawKeys = nullptr, *rawGlue = nullptr, *rawFlame = nullptr, *rawDuck = nullptr, *rawHuman = nullptr, *rawSwing = nullptr, *rawFollow = nullptr, *rawSplit = nullptr;

    juce::CriticalSection curveLock;                      // interfície i host; el fil d'àudio no el toca mai
    std::array<std::array<masclet::Nodes, masclet::numCurves>, masclet::numVoices> nodes;
    std::array<int, masclet::numVoices> vStyle {};
    std::array<std::atomic<float>, masclet::numVoices> trim {};   // dB d'equilibri de cada so: el volum que es veu surt sempre de 0
    int kit = 0;
    std::atomic<int> request { 0 };
    juce::Random dice;
    std::vector<juce::MemoryBlock> history; int histPos = -1;
    std::array<std::array<std::atomic<int>, 16>, masclet::numLanes> steps {};
    std::array<std::atomic<int>, masclet::numLanes> laneLen {};
    bool grooveIsKit() const;
    double freePpq = 0; double bpmNow = 120; public: std::atomic<float> uiBpm { 120 }; private:
    struct Ev { int pos, note, lane; float vel; }; std::array<Ev, 512> events {}; int numEvents = 0;
    void addEvent (Ev e);
    void collectGroove (double ppq, double beatsPerSample, int n);
    static juce::File writeWav (const juce::AudioBuffer<float>&, const juce::String& name, double sr);

    static constexpr int kChunk = 256;
    std::array<std::array<float, kChunk>, 7> tmp {};      // principal, sala, veu i corba de bombeig
    int roomTail = 0; double sr = 48000;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MascletProcessor)
};
