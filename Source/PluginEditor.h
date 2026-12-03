#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace veu
{
juce::Colour moduleColour (int m);

class VeuLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VeuLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Font getLabelFont (juce::Label&) override;
};
} // namespace veu

class VeuEditor;

// Visualización del módulo seleccionado
class VeuVisual : public juce::Component
{
public:
    explicit VeuVisual (VeuEditor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    int module = veu::M_CLEAN;
    std::array<float, 220> fetHist {}, optoHist {};
    int histPos = 0;
private:
    void drawResponse (juce::Graphics&, juce::Rectangle<float>, bool includeEq);
    void drawGrBar (juce::Graphics&, juce::Rectangle<float>, float grDb, float maxDb, juce::Colour, const juce::String&);
    VeuEditor& ed;
};

// Una "baldosa" de la cadena: nombre, LED de encendido y mini-medidor
class VeuTile : public juce::Component, public juce::SettableTooltipClient
{
public:
    VeuTile (VeuEditor& e, int m) : ed (e), module (m) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    float meter = 0.0f; // 0..1
    bool selected = false;
    int module;
private:
    VeuEditor& ed;
};

class VeuEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VeuEditor (VeuProcessor&);
    ~VeuEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    VeuProcessor& proc;
    float param (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    int lang() const { return langIdx; }
    void selectModule (int m);
    void toggleModule (int m);

    float suauBands[veu::Suau::kBands] {};
    float grClean = 0, grDeess = 0, grFet = 0, grOpto = 0, grLim = 0;

private:
    struct Ctl
    {
        juce::String id;
        int module = 0, kind = 0;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ToggleButton> toggle;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sa;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ba;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ca;
        juce::Component* comp() const
        {
            if (slider) return slider.get();
            if (toggle) return toggle.get();
            return combo.get();
        }
    };

    void timerCallback() override;
    void applyLanguage();
    void layoutModule();
    void showPresetMenu();
    void stepPreset (int delta);
    void savePreset();
    Ctl* ctl (const juce::String& id);

    veu::VeuLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 500 };

    std::vector<std::unique_ptr<Ctl>> ctls;
    std::vector<std::unique_ptr<VeuTile>> tiles;
    VeuVisual visual { *this };

    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, presetBtn, saveBtn, abBtn, learnBtn;
    juce::ComboBox langBox;
    juce::ToggleButton powerBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAtt;

    juce::Rectangle<int> headerR, tilesR, panelR, knobsR, visualR, leftR, rightR, inMeterR, outMeterR;
    int selected = veu::M_CLEAN;
    int langIdx = -1;
    float inLevel = 0, outLevel = 0, inPeakHold = 0, outPeakHold = 0;
    int learnFlash = 0;
    juce::String learnMsg;
    int lastOrder = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VeuEditor)
};
