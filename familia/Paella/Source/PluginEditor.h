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

// Paleta de la finestra: crema, tinta i safrà (els colors plans)
namespace night
{
    const juce::Colour bg     { 0xfff8f2e4 };
    const juce::Colour bg2    { 0xfff3ead4 };
    const juce::Colour card   { 0xffffffff };
    const juce::Colour line   { 0xffe4d8bb };
    const juce::Colour ink    { 0xff2b1d12 };
    const juce::Colour dim    { 0xff8b7a64 };
    const juce::Colour saffron{ 0xffdf9a12 };
    const juce::Colour ember  { 0xffd2601c };
    const juce::Colour flame  { 0xffc4381c };
}

inline champin::Palette nightPalette()
{
    champin::Palette p = champin::palettes::paella();
    p.bg = night::bg; p.ink = night::ink; p.accent = night::saffron; p.accent2 = night::ember;
    p.line = night::line; p.chip = night::card; p.stage = night::bg2; p.knob = juce::Colour (0xffffffff);
    p.onAccent = juce::Colour (0xffffffff); p.dark = false;
    return p;
}

class PaellaLook : public champin::CardLook
{
public:
    PaellaLook() : champin::CardLook (nightPalette()) {}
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

// La paella vista des de dalt, en pla: el socarrat creix amb la Cocció i les flames amb la Llenya.
// Les formes es calculen en resized(); paint() només les omple.
class PaellaView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PaellaView (PaellaProcessor& p);
    struct Live
    {
        float brouGr = 0, limGr = 0, color = 0, heat = 1, llenya = 0.45f, punch = 0, lift = 0, level = -100;
        bool cremat = false, llimona = false, xorico = false, off = false;
    };
    void setLive (const Live& l);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    int lang = 0;
    float coccioValue() const { return value; }
private:
    juce::ParameterAttachment att;
    float value = 45.f, dragStart = 45.f;
    bool ringDrag = false;
    float cook = 0.45f, fire = 0.45f, kick = 0.f;
    Live live;
    double phase = 0;
    juce::Path grains, beans, chicken, peppers, garrofo, xorico, lemons, rimHandles, flameOut, flameIn, ringTrack;

    juce::Point<float> centre() const;
    float radius() const;
    float angleFor (float v) const;
    float valueForPoint (juce::Point<float>) const;
    void buildShapes();
    void drawMeter (juce::Graphics&, float x, float gr, const juce::String& name);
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
    void layoutKnobs (juce::Rectangle<int> area, std::initializer_list<juce::Slider*> ks, std::initializer_list<juce::Label*> ls);
    juce::String statusText (juce::Colour& c) const;

    PaellaProcessor& proc;
    PaellaLook look;
    juce::TooltipWindow tooltip { this, 700 };
    int lang = 0;
    float nameWidth = 0, punchHold = 0;
    juce::Rectangle<int> punchArea;

    PaellaView pan;
    juce::Slider kCoccio; juce::Label lCoccio;
    juce::ValueTree abOther;
    juce::Slider kLlenya, kHpf, kTilt, kBrou, kRatio, kAttack, kSc, kMix, kSoc, kSocHz, kSafra, kSafraHz, kWidth, kMono, kEmpenta, kCeiling, kReposar, kOut;
    juce::Label  lLlenya, lHpf, lTilt, lBrou, lRatio, lAttack, lSc, lMix, lSoc, lSocHz, lSafra, lSafraHz, lWidth, lMono, lEmpenta, lCeiling, lReposar, lOut;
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
