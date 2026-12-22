// ChampinAudio Fusta 2 — interfície
#pragma once
#include <JuceHeader.h>
#include "../../ChampinShared/ChampinLook.h"
#include "../../ChampinShared/ChampinCard.h"
#include "PluginProcessor.h"
#include "FustaStrings.h"

namespace fusta
{
namespace col
{
    // Paleta clara: avet, auró i nogal, amb ambre i sàlvia
    const juce::Colour bgTop    { 0xfff4eadb };
    const juce::Colour bgBot    { 0xffe8d8bc };
    const juce::Colour card     { 0xfffcf8f0 };
    const juce::Colour card2    { 0xfff4eadb };
    const juce::Colour line     { 0xffdfcdae };
    const juce::Colour wood     { 0xff8a4f1f };   // ambre (accent)
    const juce::Colour wood2    { 0xffd9902f };   // nogal clar
    const juce::Colour cream    { 0xff2b1e14 };   // text principal (tinta de nogal)
    const juce::Colour dim      { 0xff8c765c };
    const juce::Colour inCol    { 0xffa8977f };
    const juce::Colour outCol   { 0xffc27a32 };
    const juce::Colour green    { 0xff6f9a55 };
    const juce::Colour red      { 0xffc75b43 };
    // Un color per a cada knob gran; el gràfic pinta la seva zona amb el mateix color
    const juce::Colour knobAcc[6] { juce::Colour (0xffc8643c), juce::Colour (0xffd29a2e), juce::Colour (0xff6f9a55),
                                    juce::Colour (0xff4f8fbf), juce::Colour (0xffa0679f), juce::Colour (0xff3f8f86) };
}

class FustaLook : public champin::CardLook
{
public:
    FustaLook();
};

// Botó ESCOLTA amb anell de progrés
class ListenButton : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<void()> onClick;
    juce::String text, sub;
    float progress = 0; bool listening = false; bool done = false;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override { if (contains (e.getPosition()) && onClick) onClick(); }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
private:
    bool hover = false;
};

// Espectre d'entrada/sortida + corba de correcció + ressonàncies domades
class Display : public juce::Component
{
public:
    explicit Display (FustaProcessor& p);
    void update();
    void paint (juce::Graphics&) override;
    int lang = 0;
private:
    static constexpr int kPoints = 220, kOrder = 12, kFft = 1 << kOrder;
    FustaProcessor& proc;
    juce::dsp::FFT fft { kOrder };
    std::vector<float> window, work;
    std::array<float, kPoints> sIn {}, sOut {}, eqDb {};
    std::array<float, 10> tamCut {}, tamF {};
    bool active = false;
    void analyse (const std::array<float, FustaProcessor::kScope>& src, int w, std::array<float, kPoints>& dst);
};

class FustaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FustaEditor (FustaProcessor&);
    ~FustaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void applyLanguage();
    void setupKnob (juce::Slider&, juce::Label&, bool big);
    static void drawCard (juce::Graphics&, juce::Rectangle<int>);
    static void drawLogo (juce::Graphics&, juce::Point<float> c, float r);
    static juce::Image makeWood (int w, int h);
    juce::Image woodBg;

    FustaProcessor& proc;
    FustaLook look;
    juce::TooltipWindow tooltip { this, 500 };
    int lang = 0;

    ListenButton listen;
    Display display;
    juce::ComboBox presetBox;
    juce::TextButton abBtn;
    juce::TextButton moreBtn;
    bool moreOpen = false;
    int shownPreset = -1;
    juce::Slider greus, correccio, brillantor, calidesa, control;
    juce::Label greusL, correccioL, brillantorL, calidesaL, controlL;
    juce::Slider amplada, lowcut, mescla, sortida;
    juce::Label ampladaL, lowcutL, mesclaL, sortidaL;
    juce::ComboBox font, hum;
    juce::Label fontL, humL;
    juce::TextButton autoBtn;
    juce::TextButton langBtn[3];

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::vector<std::unique_ptr<SA>> sAtt;
    std::unique_ptr<CA> fontAtt, humAtt;
    std::unique_ptr<BA> autoAtt;

    juce::StringArray findings;
    juce::String status;
    float shownGr = 0;
    juce::Rectangle<int> header, presetBand, liveBand, descBand, footBand, cardArea, listenCard, displayCard, knobsCard, bottomCard, findingsArea, statusArea, grArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FustaEditor)
};
} // namespace fusta

using FustaEditor = fusta::FustaEditor;
