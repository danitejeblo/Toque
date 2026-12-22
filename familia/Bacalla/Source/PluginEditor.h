// ChampinAudio Bacallà — interfície ("flyer de matinada": negre i fluor)
#pragma once
#include <JuceHeader.h>
#include "../../ChampinShared/ChampinCard.h"
#include "../../ChampinShared/ChampinLook.h"
#include "PluginProcessor.h"
#include "BacallaStrings.h"
#include <map>
#include <utility>
#include <cstdint>

namespace bacalla
{
namespace col
{
    const juce::Colour bg     { 0xfff3f1e4 };
    const juce::Colour bg2    { 0xffe9e6d6 };
    const juce::Colour panel  { 0xfffbfaf3 };
    const juce::Colour panel2 { 0xffffffff };
    const juce::Colour line   { 0xffd9d5c3 };
    const juce::Colour ink    { 0xff1a1830 };
    const juce::Colour dim    { 0xff6c6880 };
    const juce::Colour lime   { 0xff6f9a00 };
    const juce::Colour yellow { 0xffc9a000 };
    const juce::Colour cyan   { 0xff0089ad };
    const juce::Colour orange { 0xffd9a400 };
    const juce::Colour pink   { 0xffd81b72 };
    const juce::Colour violet { 0xff6d4cf0 };
    const juce::Colour dawn1  { 0xfff7cba9 };
    const juce::Colour dawn2  { 0xffcdb6e3 };
    const juce::Colour dawnInk{ 0xff3b2c47 };
}

namespace fonts
{
    juce::Font serif (float h, bool italic = false);
    juce::Font ui (float h, bool bold = false);
}

class BacallaLook : public champin::Look
{
public:
    struct PathCache { std::int64_t key = -1; juce::Path path; };
    std::map<std::pair<const void*, int>, PathCache> pathCache;   // arcs: es reconstrueixen només quan canvia el valor
    BacallaLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox& b) override { return fonts::ui (b.getProperties()["small"] ? 11.5f : 13.f, true); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override { return fonts::ui (14.f); }
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
private:
    void drawHoraDial (juce::Graphics&, juce::Rectangle<float>, float pos, float a0, float a1, juce::Slider&);
};

// Llums de passos (frase o ritme)
class StepLeds : public juce::Component
{
public:
    void set (int step, int len, juce::Colour c) { if (step != cur || len != length || c != colour) { cur = step; length = len; colour = c; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    int cur = -1, length = 16; juce::Colour colour = col::pink;
};

class BacallaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BacallaEditor (BacallaProcessor&);
    ~BacallaEditor() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider s;
        juce::Label l;
        S key;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a;
    };
    struct Combo
    {
        juce::ComboBox box;
        juce::String paramId;
        std::function<juce::StringArray (int)> opts;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> a;
    };
    struct Toggle
    {
        juce::TextButton b;
        S key;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> a;
    };

    Knob& knob (const char* id, S label, juce::Colour c, const juce::String& suffix = {}, S tip = S::count);
    Combo& combo (const char* id, std::function<juce::StringArray (int)> opts);
    Toggle& toggle (const char* id, S label, juce::Colour c, S tip = S::count);
    Knob* find (const char* id);
    void timerCallback() override;
    void applyLanguage();
    void fillPresets();
    static void drawPanel (juce::Graphics&, juce::Rectangle<int>, const juce::String& title, juce::Colour accent, bool dawn = false);
    void drawLogo (juce::Graphics&, juce::Point<float> c, float r);
    void placeKnob (Knob&, juce::Rectangle<int> cell, int knobSize);

    BacallaProcessor& proc;
    BacallaLook look;
    juce::TooltipWindow tooltip { this, 700 };
    int lang = 0;

    std::map<juce::String, std::unique_ptr<Knob>> knobs;
    std::map<juce::String, std::unique_ptr<Combo>> combos;
    std::map<juce::String, std::unique_ptr<Toggle>> toggles;

    juce::Slider hora;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> horaAtt;
    juce::ComboBox presetBox;
    juce::TextButton prevBtn { juce::String::fromUTF8 (u8"‹") }, nextBtn { juce::String::fromUTF8 (u8"›") };
    juce::TextButton langBtn[3];

    StepLeds riffLeds;
    juce::TextButton moreBtn;
    bool simple = true;
    juce::Rectangle<int> charCard, actCard;

    // Paths precalculats (es reconstrueixen només si canvia la mida)
    juce::Path logoFish, sunHalf;
    juce::Point<float> logoC; float logoR = -1.f;
    juce::Rectangle<float> sunBox;

    juce::Rectangle<int> horaCard, motorCard, filterCard, fxCard, rutaCard, ritmeCard, monCard, rutaDisplay;
    std::array<juce::Rectangle<int>, kNumEngines> engineCols;
    bool monOn = false;
    int shownRiff = -2, shownRoot = -1, shownMajor = -1, shownPreset = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BacallaEditor)
};
} // namespace bacalla

using BacallaEditor = bacalla::BacallaEditor;
