#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../../ChampinShared/ChampinLook.h"

// la cinta 3D: la geometria es calcula al temporitzador i paint() només la pinta
class TapeView : public juce::Component
{
public:
    explicit TapeView (RovellProcessor&);
    void tick (bool animate);
    void paint (juce::Graphics&) override;
    void resized() override { rebuild(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    static constexpr int segs = 150;
    struct Quad { juce::Path face, edge; juce::Colour colour; float depth = 0; };
    void rebuild();
    bool paintAt (juce::Point<float>, bool erase);
    std::array<juce::Point<float>, segs> centres;
    juce::Point<float> headA, headB;
    juce::RangedAudioParameter* machine; juce::RangedAudioParameter* drive;
    RovellProcessor& proc;
    std::array<Quad, segs> quads;
    std::array<int, segs> order {};
    std::array<juce::Path, 5> ghosts;
    int copies = 1;
    float phase = 0, level = 0, startM = 0, startD = 0;
    float off = 0, lastRing = 0, run = 1, light = 0;   // cinta que corre
    int shift = 0;
    bool painting = false;
};

class RovellEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RovellEditor (RovellProcessor&);
    ~RovellEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void drawVu (juce::Graphics&, juce::Rectangle<float>);
    void applyLanguage();
    void showMore (bool);

    RovellProcessor& proc;
    champin::Palette pal;
    champin::Look look;
    champin::Header header;
    TapeView tapeView;
    juce::Slider sliders[12];
    juce::Label labels[12], speedLabel, brushLabel, barsLabel, groupLabel;
    juce::ComboBox speed, brush, bars, group;
    juce::TextButton more, stop, clean, lowLat;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> brushA, barsA, groupA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lowA;
    float needle = -60;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> sa;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> speedA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> stopA;
    juce::MemoryBlock slotA, slotB;
    bool moreShown = false;
    juce::TooltipWindow tips { this };
};
