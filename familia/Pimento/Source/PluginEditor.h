#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PlatView.h"

// barres de valor arrodonides; la dels dB creix des del zero
struct PlatLook : public champin::CardLook
{
    using CardLook::CardLook;
    juce::String leftTag, rightTag;
    juce::Font tagFont { champin::ui (13.0f) }, barFont { champin::ui (15.0f) };
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool down) override
    {
        const auto t = b.getButtonText();
        if (t.length() != 1) { CardLook::drawButtonText (g, b, over, down); return; }
        const auto c = b.getLocalBounds().toFloat().getCentre();      // les fletxes dels presets
        const float d = t[0] == 0x2039 ? -1.0f : 1.0f;
        juce::Path p; p.startNewSubPath (c.x - 4.0f * d, c.y - 8.0f); p.lineTo (c.x + 4.0f * d, c.y); p.lineTo (c.x - 4.0f * d, c.y + 8.0f);
        g.setColour (pal.ink.withAlpha (down ? 1.0f : over ? 0.9f : 0.6f));
        g.strokePath (p, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    void drawComboBoxTextWhenNothingSelected (juce::Graphics& g, juce::ComboBox& box, juce::Label& l) override
    {
        g.setColour (pal.ink.withAlpha (0.8f)); g.setFont (l.getFont());
        g.drawText (box.getTextWhenNothingSelected(), l.getBounds().withTrimmedLeft (5), juce::Justification::centredLeft, true);
    }
    // Escampa: sembla una barra, però es mou amunt i avall i no s'obre mai per a escriure
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        if (! s.getProperties()["wide"]) { CardLook::drawRotarySlider (g, x, y, w, h, pos, a0, a1, s); return; }
        const auto b = s.getLocalBounds().toFloat().reduced (0.5f);
        drawBar (g, s, b, b.getX(), 1.0f + pos * (float) (s.getWidth() - 2));
        g.setColour (s.findColour (juce::Slider::textBoxTextColourId)); g.setFont (barFont);
        g.drawText (s.getTextFromValue (s.getValue()), s.getLocalBounds(), juce::Justification::centred, false);
    }
    void drawBar (juce::Graphics& g, juce::Slider& s, juce::Rectangle<float> b, float zero, float pos)
    {
        juce::Path clip; clip.addRoundedRectangle (b, 8.0f);
        juce::Graphics::ScopedSaveState keep (g);
        g.setColour (s.findColour (juce::Slider::backgroundColourId)); g.fillPath (clip);
        g.reduceClipRegion (clip);
        g.setColour (s.findColour (juce::Slider::trackColourId));
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (zero, pos), b.getY(), juce::jmax (zero, pos), b.getBottom()));
        g.setColour (pal.ink.withAlpha (s.isMouseOverOrDragging (true) ? 0.45f : 0.16f)); g.drawRoundedRectangle (b, 8.0f, 1.0f);
    }
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float lo, float hi, juce::Slider::SliderStyle st, juce::Slider& s) override
    {
        if (st != juce::Slider::LinearBar) { CardLook::drawLinearSlider (g, x, y, w, h, pos, lo, hi, st, s); return; }
        const auto b = s.getLocalBounds().toFloat().reduced (0.5f);
        if (s.getProperties()["colp"])      // Colp o cos: un punt que tria entre l'atac i la cua
        {
            const float r = 5.5f, x0 = b.getX() + 46.0f, x1 = b.getRight() - 52.0f, cy = b.getCentreY(), v = (float) s.getValue();
            const float px = juce::jmap (v, -1.0f, 1.0f, x0, x1), mid0 = (x0 + x1) * 0.5f;
            const auto col = s.findColour (juce::Slider::trackColourId).withAlpha (1.0f);
            g.setColour (pal.ink.withAlpha (0.22f)); g.fillRoundedRectangle (x0, cy - 1.5f, x1 - x0, 3.0f, 1.5f);
            g.setColour (col); g.fillRoundedRectangle (juce::jmin (mid0, px), cy - 1.5f, std::abs (px - mid0), 3.0f, 1.5f);
            g.fillEllipse (juce::Rectangle<float> (3, 3).withCentre ({ mid0, cy - 7.0f }));
            g.setColour (std::abs (v) < 0.01f ? pal.ink.withAlpha (0.85f) : col);
            g.fillEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre ({ px, cy }));
            g.setFont (tagFont);
            g.setColour (pal.ink.withAlpha (juce::jlimit (0.3f, 1.0f, 0.62f - 0.45f * v)));
            g.drawText (leftTag, b.withWidth (42.0f), juce::Justification::centredLeft, false);
            g.setColour (pal.ink.withAlpha (juce::jlimit (0.3f, 1.0f, 0.62f + 0.45f * v)));
            g.drawText (rightTag, b.withTrimmedLeft (b.getWidth() - 46.0f), juce::Justification::centredRight, false);
            return;
        }
        drawBar (g, s, b, s.getMinimum() < 0 ? b.getCentreX() : b.getX(), pos);
    }
};

class PimentoAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PimentoAudioProcessorEditor (PimentoAudioProcessor&);
    ~PimentoAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    pimento::PlatView& view() { return plat; }
    void frame (float dt);
    juce::Slider& wideBar (int i) { return wide[i]; }
    juce::Slider& colpBar (int i) { return colp[i]; }
    juce::ComboBox& presetBox() { return presets; }
    juce::Button& step (int i) { return stepBtn[i]; }

private:
    void timerCallback() override;
    void refreshTexts();
    void applyPreset (int);
    void stepPreset (int);
    bool matchesPreset (int) const;
    juce::Rectangle<int> card (int band) const;
    champin::Lang lang() const;

    PimentoAudioProcessor& proc;
    champin::Palette pal;
    PlatLook look;
    pimento::PlatView plat;
    pimento::Icons icons;
    juce::ComboBox presets, key, scale;
    juce::TextButton compBtn, langBtn[3], stepBtn[2], tasteBtn[4];
    juce::Slider out, cell[4][3], colp[4], wide[4];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outAtt, cellAtt[4][3], colpAtt[4], wideAtt[4];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt, scaleAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> compAtt;
    champin::card::Bands bands;
    juce::Font nameFont, unitFont, labelFont, noteFont;
    std::array<juce::String, 4> notes;
    champin::Lang shownLang = champin::Lang::ca;
    std::vector<int> order;                    // els presets en l'ordre del menú
    double lastTime = 0;
    float shownBurn = 0;
    int shownKey = -1, shownScale = -1, frames = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PimentoAudioProcessorEditor)
};
