#pragma once
#include <JuceHeader.h>
#include "ChampinLook.h"
#include "PluginProcessor.h"

namespace volta
{
    namespace col
    {
        // Paleta mediterrània: calç, cobalt i un sol accent de terracota
        const juce::Colour ivory    { 0xFFF5F2EC };   // fons de calç
        const juce::Colour ivoryDk  { 0xFFE6E1D7 };
        const juce::Colour paper    { 0xFFFFFFFF };   // targetes
        const juce::Colour bakelite { 0xFF1E3F8F };   // cobalt (abans baquelita)
        const juce::Colour bakeLt   { 0xFF3D63C2 };
        const juce::Colour ink      { 0xFF141C33 };   // tinta blau nit
        const juce::Colour inkSoft  { 0xFF5D6679 };
        const juce::Colour orange   { 0xFFE0552F };   // terracota viva
        const juce::Colour gold     { 0xFFE7A83A };
        const juce::Colour water    { 0xFF8FB6E8 };
        const juce::Colour leaf     { 0xFF9FC48A };
        const juce::Colour cobalt   { 0xFF1E3F8F };
        const juce::Colour cobaltDk { 0xFF142C6A };
    }

    juce::Font serif (float h, bool bold = false, bool italic = false);
    void toBlueprintImage (juce::Image&);
    juce::Font sans (float h, bool bold = false);

    // Capçalera: una arcada de claustre gravada; els arcs s'il·luminen i en surten ecos amb el so
    class Arcada : public juce::Component
    {
    public:
        Arcada() { setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics&) override;
        void tick (float levelDb);
        int lang = 0;
    private:
        struct Ona { float x = 0, age = 0; };
        std::vector<Ona> ones;
        float lvl = 0, phase = 0, spawn = 0;
        juce::Random rng { 17 };
        juce::Image fons;
    };

    class VoltaLookAndFeel : public champin::Look
    {
    public:
        VoltaLookAndFeel();
        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
        void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox& b) override { return b.getName() == "sala" ? serif (23.0f) : sans (14.0f, true); }
        juce::Font getPopupMenuFont() override { return serif (15.0f); }
        juce::Font getLabelFont (juce::Label& l) override { return dynamic_cast<juce::ComboBox*> (l.getParentComponent()) != nullptr ? l.getFont() : sans (13.0f, true); }
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
        void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool hl, bool down) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool hl, bool down) override;
        juce::Font getTextButtonFont (juce::TextButton&, int) override { return serif (13.0f, true); }
        void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
    };

    class PlanView : public juce::Component
    {
    public:
        explicit PlanView (VoltaProcessor& p) : proc (p) {}
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void setLanguage (int l) { lang = l; repaint(); }
        bool needsRepaint();

    private:
        juce::Rectangle<float> roomRect() const;
        juce::Point<float> toScreen (float nx, float ny) const;
        void drawRoom (juce::Graphics&, const SpaceDef&, juce::Rectangle<float>);
        void drawSpeaker (juce::Graphics&, juce::Point<float>, bool hot);
        void drawMic (juce::Graphics&, juce::Point<float>, bool hot);

        VoltaProcessor& proc;
        int lang = 0;
        int dragging = 0, hover = 0;   // 1 altaveu, 2 micro
        float last[6] { -1, -1, -1, -1, -1, -1 };
    public:
        void tick (float levelDb);   // fronts d'ona animats
    private:
        struct Ona { float age = 0, sx = 0, sy = 0; };
        std::vector<Ona> ones;
        float lvl = 0, spawnAcc = 0, prevLvl = 0;
        juce::Image cache; juce::String cacheKey;
    };

    class VuMeter : public juce::Component
    {
    public:
        void paint (juce::Graphics&) override;
        void setLevel (float db);
    private:
        float needleDb = -40.0f;
    };

    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
}

class VoltaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VoltaEditor (VoltaProcessor&);
    ~VoltaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshTexts();
    void buildSalaMenu();
    void showSalaName();
    int shownSalaLabel = -1;
    void buildPresetMenu();
    void showPresetName();
    void buildChoiceMenus();
    void updateInfo();
    void drawSection (juce::Graphics&, juce::Rectangle<float>);
    void drawSectionInk (juce::Graphics&, juce::Rectangle<float>);
    float shownRt = -1.0f, shownMida = -1.0f;
    void setupKnob (volta::Knob&, const char* paramId);
    void placeKnob (volta::Knob&, int x, int y, int w = 84);
    void syncCombo (juce::ComboBox&, const char* id, int idOffset = 1);

    VoltaProcessor& proc;
    volta::VoltaLookAndFeel lnf;
    int lang = 0;

    juce::ComboBox salaBox, presetBox, altaveuBox, microBox, notaBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    juce::TextButton langBtn[3];
    juce::Label altaveuLbl, microLbl, notaLbl;
    juce::ToggleButton ambientBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ambientAtt;

    volta::Knob kPredelay, kDurada, kMida, kPorta, kRess, kCinta, kWow, kValvula, kGreus, kAguts, kEdat, kMix, kSortida;
    volta::PlanView plan;
    volta::VuMeter vu;
    volta::Arcada arcada;

    juce::String placeText, descText, portaText, hintText, calibText;
    int calibLevel = 2;
    int shownSala = -1, shownPreset = -1;
    juce::Rectangle<int> secCambra, secCadena, secRetorn, infoArea, planArea, sectionArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoltaEditor)
};
