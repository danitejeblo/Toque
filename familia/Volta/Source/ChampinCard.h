// ChampinAudio · targeta de família («Una casa, tretze caràcters»)
// Bandes: capçalera, element viu (més clar), descripció + knobs, peu.
#pragma once
#include "ChampinLook.h"

namespace champin
{
namespace card
{
struct Bands { juce::Rectangle<int> head, live, desc, foot; };

inline Bands split (juce::Rectangle<int> b, int headH, int liveH, int footH)
{
    Bands r;
    r.head = b.removeFromTop (headH);
    r.foot = b.removeFromBottom (footH);
    r.live = b.removeFromTop (liveH);
    r.desc = b;
    return r;
}

inline juce::Colour liveColour (const Palette& p) { return p.dark ? p.bg.brighter (0.08f) : p.bg.interpolatedWith (juce::Colours::white, 0.62f); }

// Pinta les bandes, el nom en sèrif amb el punt d'accent, el subtítol i el peu
inline void paint (juce::Graphics& g, const Bands& bd, const Palette& p, const juce::String& name,
                   const juce::String& subtitle, const juce::String& hex, int padX = 40)
{
    g.setColour (p.bg); g.fillRect (bd.head.getUnion (bd.desc).getUnion (bd.foot));
    g.setColour (liveColour (p)); g.fillRect (bd.live);
    g.setColour (p.line.withAlpha (p.dark ? 1.0f : 0.5f));
    g.fillRect (bd.foot.getX(), bd.foot.getY(), bd.foot.getWidth(), 1);

    const auto nf = serif (66.0f);
    g.setFont (nf); g.setColour (p.ink);
    const float x = (float) (bd.head.getX() + padX);
    const float nw = juce::GlyphArrangement::getStringWidth (nf, name);
    g.drawText (name, juce::Rectangle<float> (x, (float) bd.head.getY() + 14.0f, nw + 6.0f, 76.0f), juce::Justification::centredLeft, false);
    g.setColour (p.accent);
    g.fillEllipse (x + nw + 2.0f, (float) bd.head.getY() + 61.0f, 11.0f, 11.0f);

    g.setColour (p.ink.withAlpha (0.66f)); g.setFont (ui (21.0f));
    g.drawText (subtitle, juce::Rectangle<float> (x, (float) bd.head.getY() + 92.0f, (float) bd.head.getWidth() - 2.0f * padX, 28.0f), juce::Justification::centredLeft, true);

    auto f = bd.foot.reduced (padX, 0);
    g.setColour (p.ink.withAlpha (0.8f));
    g.setFont (ui (14.0f, true).withExtraKerningFactor (0.2f));
    g.drawText ("CHAMPINAUDIO", f, juce::Justification::centredLeft, false);
    g.drawText (hex.toUpperCase(), f, juce::Justification::centredRight, false);
}

// Punts separadors entre els botons d'idioma (CA · ES · EN)
inline void paintLangDots (juce::Graphics& g, juce::Button* const* b, int n, const Palette& p)
{
    g.setColour (p.ink.withAlpha (0.7f)); g.setFont (ui (16.0f, true));
    for (int i = 0; i + 1 < n; ++i)
    {
        const int cx = (b[i]->getRight() + b[i + 1]->getX()) / 2;
        g.drawText (juce::String::fromUTF8 ("\xc2\xb7"), cx - 6, b[i]->getY(), 12, b[i]->getHeight(), juce::Justification::centred, false);
    }
}
} // namespace card

// Aparença de la targeta: knobs de porcellana amb arc d'accent, idiomes en text i A/B rodó
class CardLook : public Look
{
public:
    explicit CardLook (Palette p) : Look (p) {}

    juce::Font getComboBoxFont (juce::ComboBox& b) override { return ui (b.getProperties()["big"] ? 19.0f : 13.5f); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& l) override
    {
        const bool big = box.getProperties()["big"];
        l.setBounds (big ? 22 : 12, 0, box.getWidth() - (big ? 52 : 34), box.getHeight());
        l.setFont (getComboBoxFont (box));
    }

};
} // namespace champin
