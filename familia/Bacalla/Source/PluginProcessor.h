// ChampinAudio Bacallà — processador
#pragma once
#include <JuceHeader.h>
#include "BacallaDsp.h"
#include "BacallaPhrases.h"
#include "BacallaPresets.h"

// Llista única d'IDs de paràmetre: d'aquí surten l'enum i els noms
#define BACALLA_PARAMS \
    X(hora) \
    X(dilluns) \
    X(ressaca) \
    X(boira) \
    X(lentitud) \
    X(vol) \
    X(lvAsp) \
    X(lvAcid) \
    X(lvEstoc) \
    X(lvOrq) \
    X(lvCrit) \
    X(lvSir) \
    X(chAsp) \
    X(chAcid) \
    X(chEstoc) \
    X(chOrq) \
    X(chCrit) \
    X(chSir) \
    X(estocTipus) \
    X(acord) \
    X(cutoff) \
    X(reso) \
    X(envAmt) \
    X(fDecay) \
    X(accent) \
    X(attack) \
    X(decay) \
    X(sustain) \
    X(release) \
    X(glide) \
    X(mono) \
    X(octava) \
    X(ruta) \
    X(split) \
    X(latch) \
    X(gate) \
    X(rutaOct) \
    X(bits) \
    X(pa) \
    X(chorus) \
    X(delay) \
    X(sala) \
    X(salaMix) \
    X(bombeig) \
    X(exta) \
    X(mBrill) \
    X(mPes) \
    X(mBrut) \
    X(mEspai)

// Llista fixa de notes (sense memòria dinàmica al fil d'àudio)
struct NoteList
{
    std::array<int, 128> v {};
    int n = 0;
    void clear() { n = 0; }
    bool isEmpty() const { return n == 0; }
    int getLast() const { return n > 0 ? v[(size_t) n - 1] : -1; }
    bool contains (int x) const { for (int i = 0; i < n; ++i) if (v[(size_t) i] == x) return true; return false; }
    void add (int x) { if (n < (int) v.size()) v[(size_t) n++] = x; }
    void addIfNotAlreadyThere (int x) { if (! contains (x)) add (x); }
    void removeAllInstancesOf (int x) { int j = 0; for (int i = 0; i < n; ++i) if (v[(size_t) i] != x) v[(size_t) j++] = v[(size_t) i]; n = j; }
    const int* begin() const { return v.data(); }
    const int* end() const { return v.data() + n; }
};

class BacallaProcessor : public juce::AudioProcessor
{
public:
    BacallaProcessor();
    ~BacallaProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return juce::String::fromUTF8 (u8"Bacallà"); }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return (int) bacalla::presets().size(); }
    int getCurrentProgram() override { return currentPreset(); }
    void setCurrentProgram (int i) override;
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void applyPreset (int index);
    int currentPreset() const { return (int) apvts.state.getProperty ("preset", 0); }
    int getLanguage() const { return (int) apvts.state.getProperty ("lang", 0); }
    void setLanguage (int l) { apvts.state.setProperty ("lang", l, nullptr); }

    juce::AudioProcessorValueTreeState apvts;

    // Estat per a la interfície
    std::atomic<int> uiRiff { -1 }, uiRiffStep { 0 }, uiRiffLen { 16 }, uiRoot { 9 }, uiMajor { 0 };
    std::atomic<bool> uiPlaying { false };
    std::atomic<float> uiLevel { 0.f };

private:
    enum class P
    {
       #define X(n) n,
        BACALLA_PARAMS
       #undef X
        count
    };
    float p (P id) const { return prm[(size_t) id]->load (std::memory_order_relaxed); }
    void buildVoiceParams (bacalla::VoiceParams&) const;
    void handleMidi (const juce::MidiMessage&, const bacalla::VoiceParams&);
    void startRiff (int idx, float vel, int offset);
    void stopRiff();
    void phraseStep (int64_t k, const bacalla::VoiceParams&);
    void drumStep (int64_t k);
    int rutaBaseNote() const;

    std::array<std::atomic<float>*, (size_t) P::count> prm {};

    double sr = 48000.0;
    bacalla::Synth synth;
    bacalla::Chorus chorus;
    bacalla::PingDelay delay;
    bacalla::Rooms rooms;
    bacalla::Crusher crusher;
    bacalla::SoundSystem sound;
    bacalla::Monday monday;
    bacalla::Pump pump;

    std::vector<float> mono, sL, sR, dL, dR, rvL, rvR;
    std::array<int, 256> pumpTrig {};
    int nPump = 0;
    void addPump (int v) { if (nPump < (int) pumpTrig.size()) pumpTrig[(size_t) nPump++] = v; }

    // Ruta
    NoteList leftHeld, rightHeld;
    int lastRoot = 57, quality = 0;   // 0 menor, 1 major
    int activeRiff = -1;
    float riffVel = 0.9f;
    bool riffJustStarted = false;
    int64_t lastPhraseK = -1, lastDrumK = -1;
    double freePos = 0.0;
    int phraseNote = -1;
    int64_t phraseOffAt = -1;        // en mostres absolutes
    int prevStepNote = -1, prevStepSemi = 0;
    int currentOffset = 0;
    int64_t sampleClock = 0;
    bool wasPlaying = false;

    // Context del bloc actual
    double blockStepPos = 0, stepLen = 1;   // posició en semicorxeres a l'inici del bloc i mida en mostres
    bool blockPlaying = false;
    float curHora = 0.45f;
    int curBar = 0;
    float beatSec = 0.5f;
    float extaAmt = 0.f;   // envolupant del botó Exta (0..1)

    // Pedal i rodes
    bool sustainOn = false;
    NoteList sustained;
    float bend = 0.f, modWheel = 0.f;
    int lastRoomSel = -1; float lastWash = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BacallaProcessor)
};
