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
        g.drawText (juce::String::fromUTF8 (u8"·"), cx - 6, b[i]->getY(), 12, b[i]->getHeight(), juce::Justification::centred, false);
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

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        const float d = (float) juce::jmin (w, h) - 6.0f;
        auto r = juce::Rectangle<float> (d, d).withCentre (juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre());
        const auto c = r.getCentre();
        { juce::Path sh; sh.addEllipse (r); juce::DropShadow (juce::Colours::black.withAlpha (pal.dark ? 0.4f : 0.13f), 10, { 0, 3 }).drawForPath (g, sh); }
        g.setColour (pal.knob); g.fillEllipse (r);
        g.setColour (pal.line.withAlpha (pal.dark ? 1.0f : 0.6f)); g.drawEllipse (r, 1.0f);

        const float ang = a0 + pos * (a1 - a0);
        const float rad = d * 0.5f - d * 0.13f;
        const float sw = juce::jmax (3.0f, d * 0.075f);
        const auto acc = s.isEnabled() ? pal.accent : pal.ink.withAlpha (0.3f);
        juce::Path track; track.addCentredArc (c.x, c.y, rad, rad, 0, a0, a1, true);
        g.setColour (pal.ink.withAlpha (pal.dark ? 0.18f : 0.08f)); g.strokePath (track, juce::PathStrokeType (sw * 0.45f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (s.getProperties()["bip"])
        {
            const float mid = (a0 + a1) * 0.5f;
            juce::Path arc; arc.addCentredArc (c.x, c.y, rad, rad, 0, juce::jmin (mid, ang), juce::jmax (mid, ang), true);
            g.setColour (acc); g.strokePath (arc, juce::PathStrokeType (sw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        else if (pos > 0.002f)
        {
            juce::Path arc; arc.addCentredArc (c.x, c.y, rad, rad, 0, a0, ang, true);
            g.setColour (acc); g.strokePath (arc, juce::PathStrokeType (sw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        juce::Path ptr;
        const float p0 = d * 0.06f, p1 = d * 0.30f;
        ptr.startNewSubPath (c.x + std::sin (ang) * p0, c.y - std::cos (ang) * p0);
        ptr.lineTo (c.x + std::sin (ang) * p1, c.y - std::cos (ang) * p1);
        g.setColour (pal.ink); g.strokePath (ptr, juce::PathStrokeType (juce::jmax (2.5f, d * 0.05f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& bt, const juce::Colour& c, bool over, bool down) override
    {
        if (bt.getProperties()["flat"]) return;
        if (bt.getProperties()["solid"])
        {
            auto b = bt.getLocalBounds().toFloat().reduced (0.5f);
            auto fill = bt.getToggleState() ? pal.accent.darker (0.25f) : pal.accent;
            if (over) fill = fill.brighter (0.08f); if (down) fill = fill.darker (0.1f);
            g.setColour (fill); g.fillRoundedRectangle (b, b.getHeight() * 0.5f);
            return;
        }
        Look::drawButtonBackground (g, bt, c, over, down);
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& bt, bool over, bool down) override
    {
        if (bt.getProperties()["flat"])
        {
            g.setFont (ui (17.0f, true).withExtraKerningFactor (0.08f));
            g.setColour (bt.getToggleState() ? pal.ink : pal.ink.withAlpha (over ? 0.6f : 0.38f));
            g.drawText (bt.getButtonText(), bt.getLocalBounds(), juce::Justification::centred, false);
            return;
        }
        if (bt.getProperties()["solid"])
        {
            g.setFont (ui (juce::jmin (19.0f, bt.getHeight() * 0.45f), true));
            g.setColour (pal.onAccent);
            g.drawFittedText (bt.getButtonText(), bt.getLocalBounds().reduced (6, 0), juce::Justification::centred, 1);
            return;
        }
        Look::drawButtonText (g, bt, over, down);
    }
};
} // namespace champin
