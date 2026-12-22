// ChampinAudio · panell «Més» genèric: targetes per grup amb knobs, menús i interruptors
#pragma once
#include "ChampinLook.h"

namespace champin
{
struct PanelParam { const char* id; Tr label; int kind; };          // kind: 0 knob, 1 interruptor, 2 menú
struct PanelGroup { Tr title; std::vector<PanelParam> params; };

class ParamPanel : public juce::Component, private juce::Timer
{
public:
    ParamPanel (juce::AudioProcessorValueTreeState& s, Palette p, std::vector<PanelGroup> g, std::function<Lang()> langFn, int w = 920, int h = 630)
        : apvts (s), pal (p), groups (std::move (g)), lang (std::move (langFn))
    {
        for (size_t gi = 0; gi < groups.size(); ++gi)
            for (auto& pp : groups[gi].params)
            {
                Item it; it.group = (int) gi; it.kind = pp.kind; it.label = pp.label; it.id = pp.id;
                if (pp.kind == 0)
                {
                    it.slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
                    it.slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 16);
                    it.slider->setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
                    it.slider->setColour (juce::Slider::textBoxTextColourId, pal.ink.withAlpha (0.8f));
                    it.slider->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
                    it.slider->setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
                    addAndMakeVisible (*it.slider);
                    it.sAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, pp.id, *it.slider);
                    if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (pp.id)))
                        it.slider->setDoubleClickReturnValue (true, rp->convertFrom0to1 (rp->getDefaultValue()));
                }
                else if (pp.kind == 1)
                {
                    it.button = std::make_unique<juce::TextButton>();
                    it.button->setClickingTogglesState (true);
                    it.button->getProperties().set ("led", true);
                    addAndMakeVisible (*it.button);
                    it.bAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, pp.id, *it.button);
                }
                else
                {
                    it.combo = std::make_unique<juce::ComboBox>();
                    if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (pp.id)))
                        it.combo->addItemList (cp->choices, 1);
                    addAndMakeVisible (*it.combo);
                    it.cAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, pp.id, *it.combo);
                }
                items.push_back (std::move (it));
            }
        setSize (w, h);
        refresh();
        startTimerHz (4);
    }
    ~ParamPanel() override { stopTimer(); for (auto& it : items) { it.sAtt.reset(); it.bAtt.reset(); it.cAtt.reset(); } }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (pal.bg);
        const auto L = lang ? lang() : Lang::ca;
        for (size_t gi = 0; gi < groups.size() && gi < cards.size(); ++gi)
        {
            auto c = cards[gi].toFloat();
            g.setColour (pal.dark ? pal.bg.brighter (0.06f) : pal.bg.interpolatedWith (juce::Colours::white, 0.55f));
            g.fillRoundedRectangle (c, 12.0f);
            g.setColour (pal.line); g.drawRoundedRectangle (c.reduced (0.5f), 12.0f, 1.0f);
            g.setColour (pal.accent); g.fillEllipse (c.getX() + 16, c.getY() + 18, 7, 7);
            g.setColour (pal.ink); g.setFont (ui (14.0f, true).withExtraKerningFactor (0.12f));
            g.drawText (tr (groups[gi].title, L).toUpperCase(), (int) c.getX() + 30, (int) c.getY() + 10, (int) c.getWidth() - 140, 24, juce::Justification::centredLeft);
        }
        g.setColour (pal.ink.withAlpha (0.8f)); g.setFont (ui (12.5f));
        for (auto& it : items)
            if (it.kind != 1 && ! it.labelArea.isEmpty())
                g.drawText (tr (it.label, L), it.labelArea, juce::Justification::centred, false);
    }

    void resized() override
    {
        cards.clear();
        const int n = (int) groups.size(), cols = n <= 4 ? 2 : 3, rows = (n + cols - 1) / cols;
        auto b = getLocalBounds().reduced (24, 20);
        const int gap = 14, cw = (b.getWidth() - gap * (cols - 1)) / cols, ch = (b.getHeight() - gap * (rows - 1)) / rows;
        for (int gi = 0; gi < n; ++gi)
            cards.push_back ({ b.getX() + (gi % cols) * (cw + gap), b.getY() + (gi / cols) * (ch + gap), cw, ch });
        for (int gi = 0; gi < n; ++gi)
        {
            auto c = cards[(size_t) gi];
            auto body = c.reduced (12, 0).withTrimmedTop (40).withTrimmedBottom (10);
            // el primer interruptor del grup va a dalt a la dreta; la resta ocupen una cel·la
            int nCells = 0; bool first = true;
            for (auto& it : items) if (it.group == gi) { if (it.kind == 1 && first) first = false; else ++nCells; }
            const int kw = nCells > 0 ? body.getWidth() / nCells : body.getWidth();
            int k = 0; first = true;
            for (auto& it : items)
            {
                if (it.group != gi) continue;
                if (it.kind == 1 && first) { first = false; it.button->setBounds (c.getRight() - 112, c.getY() + 10, 98, 26); continue; }
                if (it.kind == 1)
                {
                    auto cell = juce::Rectangle<int> (body.getX() + k * kw, body.getY(), kw, body.getHeight()); ++k;
                    it.button->setBounds (cell.getCentreX() - juce::jmin (cell.getWidth() - 8, 110) / 2, cell.getY() + 32, juce::jmin (cell.getWidth() - 8, 110), 28);
                    continue;
                }
                auto cell = juce::Rectangle<int> (body.getX() + k * kw, body.getY(), kw, body.getHeight()); ++k;
                it.labelArea = cell.removeFromTop (18);
                cell.removeFromTop (6);
                if (it.kind == 0) { const int s = juce::jmin (cell.getWidth() - 6, cell.getHeight() - 22, 104); it.slider->setBounds (cell.getCentreX() - s / 2, cell.getY(), s, s + 20); }
                else it.combo->setBounds (cell.getX() + 2, cell.getY() + 30, cell.getWidth() - 4, 32);
            }
        }
    }

private:
    struct Item
    {
        int group = 0, kind = 0; Tr label {}; const char* id = nullptr;
        std::unique_ptr<juce::Slider> slider; std::unique_ptr<juce::TextButton> button; std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> cAtt;
        juce::Rectangle<int> labelArea;
    };
    juce::AudioProcessorValueTreeState& apvts;
    Palette pal;
    std::vector<PanelGroup> groups;
    std::function<Lang()> lang;
    std::vector<Item> items;
    std::vector<juce::Rectangle<int>> cards;
    Lang shown = (Lang) -1;

    void refresh()
    {
        const auto L = lang ? lang() : Lang::ca;
        shown = L;
        for (auto& it : items) if (it.kind == 1) it.button->setButtonText (tr (it.label, L));
        repaint();
    }
    void timerCallback() override { if ((lang ? lang() : Lang::ca) != shown) refresh(); }
};
} // namespace champin
