// ChampinAudio Paella — interfície ("safrà i ferro")
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PaellaStrings.h"
#include "../../ChampinShared/ChampinCard.h"

namespace paella
{
namespace col
{
    // Paleta pròpia de Paella: crema d'arròs, safrà i terracota (cap altre de la família és daurat)
    const juce::Colour bg      { 0xfff8f2e4 };
    const juce::Colour bg2     { 0xffefe4cc };
    const juce::Colour card    { 0xffffffff };
    const juce::Colour line    { 0xffeadfc6 };
    const juce::Colour ink     { 0xff2b1d12 };   // tinta de fusta fosca
    const juce::Colour dim     { 0xff8b7a64 };
    const juce::Colour accent  { 0xffe3a21a };   // safrà
    const juce::Colour accent2 { 0xffc8541f };   // terracota / pebrot
    const juce::Colour good    { 0xff5f8f4e };   // romaní
    const juce::Colour bad     { 0xffd2402f };
    const juce::Colour shadow  { 0xff4a3010 };
    const juce::Colour knobLo  { 0xfff2ebdd };
    const juce::Colour iron    { 0xff36302b };
    const juce::Colour iron2   { 0xff5a524a };
}

namespace fonts
{
    juce::Font serif (float h, bool italic = false);
    juce::Font ui (float h, bool bold = false);
}

class PaellaLook : public champin::CardLook
{
public:
    PaellaLook() : champin::CardLook (champin::palettes::paella()) {}
};

// Interruptor de 2 o més opcions lligat a un paràmetre de tipus llista
class SegSwitch : public juce::Component, public juce::SettableTooltipClient
{
public:
    SegSwitch (juce::RangedAudioParameter& p, int numOptions, bool vertical);
    void setLabels (const juce::StringArray& l) { labels = l; repaint(); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    juce::ParameterAttachment att;
    juce::StringArray labels;
    int n, value = 0;
    bool vert;
    juce::Rectangle<float> seg (int i) const;
};

// La paella vista des de dalt: l'arròs es torra segons el que fa el plugin. La vora és la Cocció.
class PaellaView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PaellaView (PaellaProcessor& p);
    struct Live
    {
        float brouGr = 0, limGr = 0, color = 0, soc = 0, saf = 0, heat = 1;
        bool cremat = false, llimona = false, xorico = false;
    };
    void setLive (const Live& l);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    int lang = 0;
    float coccioValue() const { return value; }
private:
    struct Grain { float x, y, a, shade; };
    struct Bit   { float x, y, a; int kind; };
    std::vector<Grain> grains;
    std::vector<Bit> bits;
    juce::ParameterAttachment att;
    float value = 45.f, dragStart = 45.f;
    bool ringDrag = false;
    float cook = 0.3f;
    Live live;
    double phase = 0;

    juce::Point<float> centre() const;
    float radius() const;
    float angleFor (float v) const;
    float valueForPoint (juce::Point<float>) const;
    static juce::Colour riceColour (float cook);
    void drawHandle (juce::Graphics&, juce::Point<float> c, float R, int side, float gr, const juce::String& name);
    void drawHandleLabel (juce::Graphics&, juce::Point<float> c, float R, int side, float gr, const juce::String& name);
};

class PaellaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PaellaEditor (PaellaProcessor&);
    ~PaellaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    void timerCallback() override;
    void applyLanguage();
    void setupKnob (juce::Slider&, juce::Label&, double defaultValue);
    void setupLed (juce::TextButton&);
    void drawCard (juce::Graphics&, juce::Rectangle<int>, S title, S desc);
    static void drawLogo (juce::Graphics&, juce::Point<float> c, float r);
    void layoutKnobs (juce::Rectangle<int> area, std::initializer_list<juce::Slider*> ks, std::initializer_list<juce::Label*> ls);
    juce::String statusText (juce::Colour& c) const;

    PaellaProcessor& proc;
    PaellaLook look;
    juce::TooltipWindow tooltip { this, 700 };
    int lang = 0;

    PaellaView pan;
    juce::Slider kCoccio; juce::Label lCoccio;
    juce::ValueTree abOther;
    juce::Slider kHpf, kTilt, kBrou, kRatio, kAttack, kSc, kMix, kSoc, kSocHz, kSafra, kSafraHz, kWidth, kMono, kEmpenta, kCeiling, kReposar, kOut;
    juce::Label  lHpf, lTilt, lBrou, lRatio, lAttack, lSc, lMix, lSoc, lSocHz, lSafra, lSafraHz, lWidth, lMono, lEmpenta, lCeiling, lReposar, lOut;
    SegSwitch charSw;
    juce::TextButton autoBtn, diumengeBtn, llimonaBtn, focBtn, tastarBtn;
    juce::ComboBox targetBox, qualityBox;
    juce::ComboBox presetBox;
    juce::TextButton abBtn { "A/B" }, langBtn[3];
    juce::Rectangle<int> headBand, liveBand, descBand, footBand;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::vector<std::unique_ptr<SA>> sliderAtts;
    std::vector<std::unique_ptr<BA>> buttonAtts;
    std::unique_ptr<CA> targetAtt, qualityAtt;

    juce::TextButton tabEss { "Essencial" }, tabMes { juce::String::fromUTF8 (u8"Més") };
    int tab = 0;
    juce::Rectangle<int> cEss, descArea;
    juce::Rectangle<int> cSofregit, cBrou, cSocarrat, cSafra, cPaella, cAlPunt, footer, meterArea, statusArea;
    float lufsI = -100, lufsS = -100, tp = -100, limAvg = 0;
    double openedAt = 0;
    int loadMsg = 0;
    int shownProgram = -1;
    bool shownXorico = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PaellaEditor)
};
} // namespace paella

using PaellaEditor = paella::PaellaEditor;
