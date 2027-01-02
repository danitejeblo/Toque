#pragma once
#include <JuceHeader.h>
#include "ChampinLook.h"
#include "PluginProcessor.h"

class MasterCheckLookAndFeel : public champin::Look
{
public:
    MasterCheckLookAndFeel();
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
};

// Ventana "Que corregir": lista de problemas con explicacion y consejos
class AdviceOverlay : public juce::Component
{
public:
    AdviceOverlay();
    void setEvaluation (const mc::Evaluation& e);
    void scrollToCheck (int index);
    void refreshTexts();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void()> onClose;

    struct Content : public juce::Component
    {
        mc::Evaluation ev;
        std::vector<int> itemY;
        int render (juce::Graphics* g, int width);
        void paint (juce::Graphics& g) override { render (&g, getWidth()); }
    };

private:
    juce::Rectangle<int> panel;
    Content content;
    juce::Viewport viewport;
    juce::TextButton closeBtn;
};

class MasterCheckEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MasterCheckEditor (MasterCheckProcessor&);
    ~MasterCheckEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void openAdvice (int checkIndex = -1);

    // para tests / capturas
    void refreshNow() { timerCallback(); }
    void setHoverForTest (juce::Point<int> p) { hoverPos = p; }

private:
    void timerCallback() override;
    void applyPreset (int id);
    void refreshTexts();
    int shownLang = -1;

    juce::Rectangle<int> drawPanel (juce::Graphics&, juce::Rectangle<int>, const juce::String& title);
    void paintHeader (juce::Graphics&);
    void paintLoudness (juce::Graphics&, juce::Rectangle<int>);
    void paintTonal (juce::Graphics&, juce::Rectangle<int>);
    void paintStereo (juce::Graphics&, juce::Rectangle<int>);
    void paintHistory (juce::Graphics&, juce::Rectangle<int>);
    void paintChecks (juce::Graphics&, juce::Rectangle<int>);
    void paintVerdict (juce::Graphics&, juce::Rectangle<int>);

    MasterCheckProcessor& proc;
    MasterCheckLookAndFeel lnf;

    mc::Results res;
    mc::Reference ref;
    mc::Evaluation ev;
    float tpHold[2] { mc::kSilence, mc::kSilence }, tpDisp[2] { mc::kSilence, mc::kSilence };
    int tpHoldAge[2] { 0, 0 };

    juce::ComboBox presetBox;
    juce::Slider lufsSlider, ceilSlider;
    juce::TextButton resetBtn, loadRefBtn, captureRefBtn, clearRefBtn;
    juce::ComboBox refBox;
    int lastLibVersion = -1;
    void rebuildRefBox();
    void askProfileName (juce::Array<juce::File> files);
    std::unique_ptr<juce::AlertWindow> nameDialog;

    juce::TextButton monoBtn, sideBtn, lowBtn;
    void setMonitor (int mode);

    juce::Rectangle<int> histGraph;
    juce::Point<int> hoverPos { -1, -1 };
    juce::ToggleButton autoResetBtn;
    std::unique_ptr<juce::FileChooser> chooser;

    AdviceOverlay overlay;
    juce::Rectangle<int> verdictBox;
    int checkIndexAt (juce::Point<int>) const;
    juce::Rectangle<int> rHeader, rLoud, rTonal, rStereo, rHist, rChecks, rVerdict;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MasterCheckEditor)
};
