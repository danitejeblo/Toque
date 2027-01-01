// ChampinAudio Orella — interfície (1.1: "porcellana i corall")
#pragma once
#include <JuceHeader.h>
#include "../../ChampinShared/ChampinCard.h"
#include "../../ChampinShared/ChampinLook.h"
#include "PluginProcessor.h"
#include "OrellaStrings.h"
#include "OrellaMenus.h"

namespace orella
{
namespace col
{
    // Paleta pròpia d'Orella: lavanda freda i violeta (Volta és cobalt, Fusta és fusta)
    const juce::Colour bg      { 0xffece6ff };   // gris lavanda
    const juce::Colour bg2     { 0xffe6e2f0 };
    const juce::Colour card    { 0xffffffff };
    const juce::Colour line    { 0xffdfdaea };
    const juce::Colour ink     { 0xff221d3a };   // tinta indi
    const juce::Colour dim     { 0xff78728c };
    const juce::Colour accent  { 0xff6d4cf0 };   // violeta
    const juce::Colour accent2 { 0xff2fb5a3 };   // orquídia, per als degradats
    const juce::Colour raw     { 0xffa59fb5 };   // l'auricular sense corregir
    const juce::Colour live    { 0xff2fb5a3 };   // verd menta: el que sona
    const juce::Colour bad     { 0xffe0485e };
    const juce::Colour shadow  { 0xff2a1f5c };
    const juce::Colour selFill { 0xfff4f0ff };
    const juce::Colour hovFill { 0xfffbfaff };
    const juce::Colour knobLo  { 0xffecebf3 };
}

namespace fonts
{
    juce::Font serif (float h, bool italic = false);
    juce::Font ui (float h, bool bold = false);
}

class OrellaLook : public champin::Look
{
public:
    OrellaLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }
};

// Targetes per triar l'auricular, amb el dibuix de cada tipus
class HeadphoneCards : public juce::Component
{
public:
    explicit HeadphoneCards (OrellaProcessor&);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    int lang = 0;
private:
    static constexpr int kSlots = 5, kMoreSlot = 4;
    juce::Rectangle<float> cardRect (int slot) const;
    int hit (juce::Point<float>) const;
    void choose (int index);
    void showMenu();
    OrellaProcessor& proc;
    juce::ParameterAttachment att;
    int selected = 0, hover = -1;
};

// Selector d'objectiu Harman / Estudi
class TargetSwitch : public juce::Component, public juce::SettableTooltipClient
{
public:
    TargetSwitch (juce::RangedAudioParameter& p);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    int lang = 0;
private:
    juce::ParameterAttachment att;
    int value = 0;
};

// Corba de correcció + auricular sense corregir + analitzador de la sortida
class CurveView : public juce::Component
{
public:
    explicit CurveView (OrellaProcessor& p);
    void setSettings (const Settings& s, bool hasHeadphone);
    void updateSpectrum();
    void paint (juce::Graphics&) override;
    int lang = 0;
private:
    static constexpr int kPoints = 240, kOrder = 11, kFft = 1 << kOrder;
    OrellaProcessor& proc;
    juce::dsp::FFT fft { kOrder };
    std::vector<float> window, work;
    std::array<float, kPoints> corr {}, rawResp {}, spec {};
    bool showRaw = false, specActive = false;
    static float xFor (float f, float w);
};

class OrellaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit OrellaEditor (OrellaProcessor&);
    ~OrellaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void applyLanguage();
    void setupKnob (juce::Slider&, juce::Label&);
    static void drawCard (juce::Graphics&, juce::Rectangle<int>);
    static void drawLogo (juce::Graphics&, juce::Point<float> c, float r);

    OrellaProcessor& proc;
    OrellaLook look;
    juce::TooltipWindow tooltip { this, 600 };
    int lang = 0;

    HeadphoneCards cards;
    Pill asPill { champin::palettes::orella() };
    TargetSwitch targetSw;
    juce::Label noteLabel;
    CurveView curve;
    juce::Slider amountKnob, bassKnob, trebleKnob, xfeedKnob;
    juce::Label amountLbl, bassLbl, trebleLbl, xfeedLbl;
    juce::TextButton matchBtn, monoBtn, bypassBtn, renderBtn;
    juce::TextButton langBtn[3];
    void paintOverChildren (juce::Graphics& g) override { juce::Button* lb[] = { &langBtn[0], &langBtn[1], &langBtn[2] }; champin::card::paintLangDots (g, lb, 3, look.pal); }


    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SA> amountAtt, bassAtt, trebleAtt, xfeedAtt;
    std::unique_ptr<BA> matchAtt, monoAtt, bypassAtt, renderAtt;

    Settings lastSettings { -1, -1, -99, -99, -1 };
    bool lastMatch = false, limitingShown = false;
    double shownGain = 0;
    juce::Rectangle<int> headerArea, curveCard, ctrlCard, statusArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OrellaEditor)
};
} // namespace orella

using OrellaEditor = orella::OrellaEditor;
