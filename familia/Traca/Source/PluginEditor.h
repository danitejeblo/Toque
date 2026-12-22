#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class StepView : public juce::Component
{
public:
    StepView (TracaProcessor& p, champin::Palette pal) : proc (p), pal (pal) {}
    void paint (juce::Graphics&) override;
private:
    TracaProcessor& proc; champin::Palette pal;
};

// l'agafador per arrossegar la frase com a MIDI a una pista de Logic
class DragMidi : public juce::Component, public juce::SettableTooltipClient
{
public:
    DragMidi (TracaProcessor& p, champin::Palette pal) : proc (p), pal (pal) {}
    juce::String label;
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
private:
    TracaProcessor& proc; champin::Palette pal; bool hover = false, dragging = false;
};

class TracaEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit TracaEditor (TracaProcessor&);
    ~TracaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void showDetail (int g) { group = g; showMore = true; buildDetail(); refreshTexts(); resized(); repaint(); }
private:
    void timerCallback() override;
    void refreshTexts();
    void buildDetail();
    TracaProcessor& proc;
    champin::Palette pal = champin::palettes::traca();
    champin::Look look { pal };
    champin::Header header { "traca", pal };
    StepView steps { proc, pal };
    DragMidi drag { proc, pal };
    juce::OwnedArray<juce::TextButton> styleBtn, phraseBtn, energyBtn, groupBtn;
    juce::TextButton latchBtn, moreBtn;
    juce::Slider macro[4], swing;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> macroAtt[4], swingAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> latchAtt;
    juce::OwnedArray<juce::Component> detail; std::vector<juce::String> detailLabels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> cAtt;
    bool showMore = false; int group = 0, shownStyle = -1, shownPhrase = -1;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TracaEditor)
};
