// ChampinAudio — sistema de disseny comú (capçalera, fonts, knobs, botons, idiomes)
// Un sol fitxer per a tots els plugins: millorar-lo els millora tots.
#pragma once
#include <JuceHeader.h>
#include "ChampinFontData.h"
#include <functional>

namespace champin
{
// ------------------------------------------------------------------ paleta
struct Palette
{
    juce::Colour bg, ink, accent, accent2;
    juce::Colour line   { 0x1f14141e };   // vores fines
    juce::Colour chip   { 0xffffffff };   // fons de menús i caixes
    juce::Colour stage  { 0x8cffffff };   // fons de l'element viu
    juce::Colour knob   { 0xffffffff };   // cos del knob
    juce::Colour onAccent { 0xffffffff };
    bool dark = false;
    juce::Colour dim() const { return ink.withAlpha (0.62f); }
};

// Les paletes de la família (làmina «Una casa, deu caràcters»)
namespace palettes
{
    inline Palette volta()  { Palette p; p.bg = juce::Colour (0xfff5f2ec); p.ink = juce::Colour (0xff141c33); p.accent = juce::Colour (0xff1e3f8f); p.accent2 = juce::Colour (0xffe0552f); return p; }
    inline Palette fusta()  { Palette p; p.bg = juce::Colour (0xfff4eadb); p.ink = juce::Colour (0xff2b1e14); p.accent = juce::Colour (0xff8a4f1f); p.accent2 = juce::Colour (0xffd9902f); return p; }
    inline Palette orella() { Palette p; p.bg = juce::Colour (0xffece6ff); p.ink = juce::Colour (0xff221d3a); p.accent = juce::Colour (0xff6d4cf0); p.accent2 = juce::Colour (0xff2fb5a3); return p; }
    inline Palette abismo() { Palette p; p.bg = juce::Colour (0xff0f0d16); p.ink = juce::Colour (0xffede7da); p.accent = juce::Colour (0xffe8b04a); p.accent2 = juce::Colour (0xff8c7bd9);
                              p.line = juce::Colour (0xff2c2838); p.chip = juce::Colour (0xff1a1724); p.stage = juce::Colour (0xff14111d); p.knob = juce::Colour (0xff1c1926); p.onAccent = juce::Colour (0xff0f0d16); p.dark = true; return p; }
    inline Palette genet()  { Palette p; p.bg = juce::Colour (0xffddf2e4); p.ink = juce::Colour (0xff0f3322); p.accent = juce::Colour (0xff1c7a4a); p.accent2 = juce::Colour (0xffe2683c); return p; }
    inline Palette mirall() { Palette p; p.bg = juce::Colour (0xffdff7f6); p.ink = juce::Colour (0xff0e2e3b); p.accent = juce::Colour (0xff007f86); p.accent2 = juce::Colour (0xff2b59ff); return p; }
    inline Palette master() { Palette p; p.bg = juce::Colour (0xffffe14d); p.ink = juce::Colour (0xff151515); p.accent = juce::Colour (0xff151515); p.accent2 = juce::Colour (0xffd9261c);
                              p.line = juce::Colour (0x2e000000); p.chip = juce::Colour (0xfffff4b8); p.stage = juce::Colour (0x73ffffff); p.onAccent = juce::Colour (0xffffe14d); return p; }
    inline Palette toque()  { Palette p; p.bg = juce::Colour (0xffb5122b); p.ink = juce::Colour (0xfffff3e0); p.accent = juce::Colour (0xffffc93c); p.accent2 = juce::Colour (0xff1c0b0b);
                              p.line = juce::Colour (0x38fff3e0); p.chip = juce::Colour (0xff9a0e24); p.stage = juce::Colour (0xffa00f26); p.knob = juce::Colour (0xffc8263d); p.onAccent = juce::Colour (0xff3a0710); p.dark = true; return p; }
    inline Palette veu()    { Palette p; p.bg = juce::Colour (0xffffd6e6); p.ink = juce::Colour (0xff3b0a25); p.accent = juce::Colour (0xffd4145e); p.accent2 = juce::Colour (0xff7a3cff); return p; }
    inline Palette traca()  { Palette p; p.bg = juce::Colour (0xffd9ff3f); p.ink = juce::Colour (0xff121212); p.accent = juce::Colour (0xff121212); p.accent2 = juce::Colour (0xffff4d00);
                              p.line = juce::Colour (0x33000000); p.chip = juce::Colour (0xffeeff9e); p.stage = juce::Colour (0x59ffffff); p.onAccent = juce::Colour (0xffd9ff3f); return p; }
    // Blau: paper blau clar i accent blau intens, com a la làmina de la família
    inline Palette blau()   { Palette p; p.bg = juce::Colour (0xffdfe6fb); p.ink = juce::Colour (0xff121a3d); p.accent = juce::Colour (0xff2446d8); p.accent2 = juce::Colour (0xffef8a2c);
                              p.line = juce::Colour (0x26121a3d); p.chip = juce::Colour (0xffffffff); p.stage = juce::Colour (0x99ffffff); p.knob = juce::Colour (0xffffffff); p.onAccent = juce::Colour (0xffffffff); return p; }
    // Paella i Bacallà: a partir dels colors que ja fan servir els seus projectes
    inline Palette paella() { Palette p; p.bg = juce::Colour (0xfff8f2e4); p.ink = juce::Colour (0xff3a2412); p.accent = juce::Colour (0xffd88a07); p.accent2 = juce::Colour (0xffb8401e);
                              p.line = juce::Colour (0x263a2412); p.chip = juce::Colour (0xfffffaf0); p.stage = juce::Colour (0x99ffffff); p.onAccent = juce::Colour (0xff2a1708); return p; }
    // Bacallà: de nit, rosa de neó i groc de matinada (làmina de la família)
    // Mascletà: paper de coet, pólvora vermella i or de les espurnes
    inline Palette mascleta() { Palette p; p.bg = juce::Colour (0xfffff1e2); p.ink = juce::Colour (0xff2a140c); p.accent = juce::Colour (0xffe8401c); p.accent2 = juce::Colour (0xffe9a80b);
                              p.line = juce::Colour (0x262a140c); p.chip = juce::Colour (0xffffffff); p.stage = juce::Colour (0x99ffffff); p.knob = juce::Colour (0xffffffff); p.onAccent = juce::Colour (0xffffffff); return p; }
    // Pinça: verd de pinça de fusta i taronja de molla
    inline Palette pinca() { Palette p; p.bg = juce::Colour (0xffeef2e6); p.ink = juce::Colour (0xff17251c); p.accent = juce::Colour (0xff2f8a57); p.accent2 = juce::Colour (0xffe2643a);
                              p.line = juce::Colour (0x2417251c); p.chip = juce::Colour (0xffffffff); p.stage = juce::Colour (0x99ffffff); p.knob = juce::Colour (0xffffffff); p.onAccent = juce::Colour (0xffffffff); return p; }
    // Mocadors: morat de mocador de festa i turquesa
    inline Palette mocadors() { Palette p; p.bg = juce::Colour (0xfff3eef9); p.ink = juce::Colour (0xff221a35); p.accent = juce::Colour (0xff7340cf); p.accent2 = juce::Colour (0xff17a594);
                              p.line = juce::Colour (0x24221a35); p.chip = juce::Colour (0xffffffff); p.stage = juce::Colour (0x99ffffff); p.knob = juce::Colour (0xffffffff); p.onAccent = juce::Colour (0xffffffff); return p; }
    // Bacallà, panell complet («Més»): la versió de dia, clara
    inline Palette bacallaDia() { Palette p; p.bg = juce::Colour (0xfff3f1e4); p.ink = juce::Colour (0xff1a1830); p.accent = juce::Colour (0xff6f9a00); p.accent2 = juce::Colour (0xffd9a400);
                              p.line = juce::Colour (0x241a1830); p.chip = juce::Colour (0xffffffff); p.stage = juce::Colour (0xfffbfaf3); p.knob = juce::Colour (0xffffffff); p.onAccent = juce::Colour (0xffffffff); return p; }
    inline Palette bacalla() { Palette p; p.bg = juce::Colour (0xff24202e); p.ink = juce::Colour (0xfff3eef6); p.accent = juce::Colour (0xffff3d9a); p.accent2 = juce::Colour (0xfff2a33a);
                              p.line = juce::Colour (0xff3a3446); p.chip = juce::Colour (0xff2e2939); p.stage = juce::Colour (0xff2b2636); p.knob = juce::Colour (0xff332d3f); p.onAccent = juce::Colour (0xff1a0f17); p.dark = true; return p; }
}

// ------------------------------------------------------------------ fonts integrades
// Cada plugin hi passa les dades de BinaryData (DMSerifDisplay-Regular, FiraSans-Regular, FiraSans-SemiBold)
struct Fonts
{
    juce::Typeface::Ptr serif, sans, sansBold;
    static Fonts& get() { static Fonts* f = new Fonts(); return *f; }   // sense destructor: les fonts no poden morir després de JUCE
    void load (const void* serifData, size_t serifSize, const void* sansData, size_t sansSize, const void* boldData, size_t boldSize)
    {
        if (serif == nullptr) serif = juce::Typeface::createSystemTypefaceFor (serifData, serifSize);
        if (sans == nullptr) sans = juce::Typeface::createSystemTypefaceFor (sansData, sansSize);
        if (sansBold == nullptr) sansBold = juce::Typeface::createSystemTypefaceFor (boldData, boldSize);
    }
};
inline juce::Font serif (float h) { auto& f = Fonts::get(); return f.serif != nullptr ? juce::Font (juce::FontOptions (f.serif).withHeight (h)) : juce::Font (juce::FontOptions (h)); }
inline juce::Font ui (float h, bool bold = false)
{ auto& f = Fonts::get(); auto tf = bold ? f.sansBold : f.sans; return tf != nullptr ? juce::Font (juce::FontOptions (tf).withHeight (h)) : juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }

// ------------------------------------------------------------------ idiomes
enum class Lang { ca = 0, es = 1, en = 2 };
struct Tr { const char* ca; const char* es; const char* en; };
inline juce::String tr (const Tr& t, Lang l) { return juce::String::fromUTF8 (l == Lang::ca ? t.ca : l == Lang::es ? t.es : t.en); }
// majúscules que també giren els accents (toUpperCase no ho fa amb tots)
inline juce::String upperAll (const juce::String& t)
{
    auto u = t.toUpperCase();
    const char* lo[] = { "\xc3\xa0", "\xc3\xa8", "\xc3\xa9", "\xc3\xad", "\xc3\xaf", "\xc3\xb2", "\xc3\xb3", "\xc3\xba", "\xc3\xbc", "\xc3\xa7", "\xc3\xb1", "\xc3\xa1" };
    const char* up[] = { "\xc3\x80", "\xc3\x88", "\xc3\x89", "\xc3\x8d", "\xc3\x8f", "\xc3\x92", "\xc3\x93", "\xc3\x9a", "\xc3\x9c", "\xc3\x87", "\xc3\x91", "\xc3\x81" };
    for (int i = 0; i < 12; ++i) u = u.replace (juce::String::fromUTF8 (lo[i]), juce::String::fromUTF8 (up[i]));
    return u;
}

// ------------------------------------------------------------------ aparença
// carrega les fonts integrades una sola vegada (DM Serif Display per al nom, Fira Sans per al text)
inline void loadFonts()
{
    Fonts::get().load (fontdata::DmSerifDisplay400, fontdata::DmSerifDisplay400Size,
                       fontdata::FiraSans400, fontdata::FiraSans400Size,
                       fontdata::FiraSans700, fontdata::FiraSans700Size);
}

class Look : public juce::LookAndFeel_V4
{
public:
    Palette pal;
    explicit Look (Palette p) : pal (p)
    {
        loadFonts();
        setColour (juce::PopupMenu::backgroundColourId, pal.chip);
        setColour (juce::PopupMenu::textColourId, pal.ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, pal.accent);
        setColour (juce::PopupMenu::highlightedTextColourId, pal.onAccent);
        setColour (juce::ComboBox::textColourId, pal.ink);
        setColour (juce::ComboBox::arrowColourId, pal.ink);
        setColour (juce::TooltipWindow::backgroundColourId, pal.ink);
        setColour (juce::TooltipWindow::textColourId, pal.bg);
        setColour (juce::Slider::textBoxTextColourId, pal.ink);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, pal.accent.withAlpha (0.3f));
        setColour (juce::Label::textColourId, pal.ink);
        setColour (juce::TextButton::textColourOffId, pal.ink);
        setColour (juce::TextButton::textColourOnId, pal.onAccent);
    }
    juce::Font getPopupMenuFont() override { return ui (14.0f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return ui (13.5f); }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return ui (juce::jmin (13.0f, h * 0.55f), true); }
    juce::Font getLabelFont (juce::Label& l) override { return ui (l.getFont().getHeight()); }
    // aplica els colors del sistema a un knob (els quadres de text els agafen del knob, no de l'aparença)
    void styleSlider (juce::Slider& s) const
    {
        s.setColour (juce::Slider::textBoxTextColourId, pal.ink.withAlpha (0.8f));
        s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        s.setColour (juce::Slider::textBoxHighlightColourId, pal.accent.withAlpha (0.3f));
    }

    // knob de porcellana: arc de color, cos clar amb ombra suau, indicador de tinta i punt de color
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
        const juce::Colour base = s.getProperties().contains ("acc") ? juce::Colour ((juce::uint32) (juce::int64) s.getProperties()["acc"]) : pal.accent;
        const auto acc = s.isEnabled() ? base : pal.ink.withAlpha (0.3f);
        juce::Path track; track.addCentredArc (c.x, c.y, rad, rad, 0, a0, a1, true);
        g.setColour (pal.ink.withAlpha (pal.dark ? 0.18f : 0.08f)); g.strokePath (track, juce::PathStrokeType (sw * 0.45f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (s.getProperties()["bip"] || (s.getMinimum() < 0 && s.getMaximum() > 0))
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


    // valor sota el knob: text petit de tinta, sense caixa
    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = juce::LookAndFeel_V4::createSliderTextBox (s);
        l->setColour (juce::Label::textColourId, pal.ink.withAlpha (0.8f));
        l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::textWhenEditingColourId, pal.ink);
        l->setColour (juce::TextEditor::backgroundColourId, pal.chip);
        l->setColour (juce::TextEditor::highlightColourId, pal.accent.withAlpha (0.3f));
        l->setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        l->setColour (juce::TextEditor::focusedOutlineColourId, pal.accent);
        l->setFont (ui (12.0f)); l->setJustificationType (juce::Justification::centred);
        return l;
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto b = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (box.isMouseOver (true) ? pal.chip.brighter (0.04f) : pal.chip); g.fillRoundedRectangle (b, b.getHeight() * 0.5f);
        g.setColour (pal.line); g.drawRoundedRectangle (b, b.getHeight() * 0.5f, 1.0f);
        juce::Path ar; const float ax = b.getRight() - 16.0f, ay = b.getCentreY();
        ar.startNewSubPath (ax - 4, ay - 2); ar.lineTo (ax, ay + 2); ar.lineTo (ax + 4, ay - 2);
        g.setColour (pal.ink.withAlpha (0.7f)); g.strokePath (ar, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& l) override
    { l.setBounds (12, 0, box.getWidth() - 34, box.getHeight()); l.setFont (getComboBoxFont (box)); }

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
        legacyButtonBackground (g, bt, over, down);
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
        legacyButtonText (g, bt);
    }
    void legacyButtonBackground (juce::Graphics& g, juce::Button& bt, bool over, bool down)
    {
        auto b = bt.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = bt.getToggleState();
        auto fill = on ? pal.accent : pal.chip;
        if (over) fill = fill.brighter (0.06f); if (down) fill = fill.darker (0.08f);
        g.setColour (fill); g.fillRoundedRectangle (b, b.getHeight() * 0.5f);
        if (! on) { g.setColour (pal.line); g.drawRoundedRectangle (b, b.getHeight() * 0.5f, 1.0f); }
        if (bt.getProperties()["led"])
        {
            g.setColour (on ? pal.accent : pal.line.darker (0.2f));
            g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ b.getX() + 14.0f, b.getCentreY() }));
        }
    }
    void legacyButtonText (juce::Graphics& g, juce::TextButton& bt)
    {
        g.setFont (bt.getProperties()["lamp"] ? ui (juce::jmin (19.0f, bt.getHeight() * 0.45f), true) : getTextButtonFont (bt, bt.getHeight()));
        g.setColour (bt.getToggleState() ? pal.onAccent : pal.ink);
        g.drawFittedText (bt.getButtonText(), bt.getLocalBounds().reduced (6, 0), juce::Justification::centred, 1);
    }
    void drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h) override
    {
        g.setColour (pal.ink); g.fillRoundedRectangle (0, 0, (float) w, (float) h, 6.0f);
        g.setColour (pal.bg); g.setFont (ui (13.0f));
        g.drawFittedText (text, juce::Rectangle<int> (w, h).reduced (10, 6), juce::Justification::centredLeft, 6);
    }
    juce::Rectangle<int> getTooltipBounds (const juce::String& text, juce::Point<int> pos, juce::Rectangle<int> parent) override
    {
        juce::AttributedString s; s.append (text, ui (13.0f)); juce::TextLayout tl; tl.createLayout (s, 280.0f);
        int w = (int) tl.getWidth() + 22, h = (int) tl.getHeight() + 14;
        return juce::Rectangle<int> (pos.x - w / 2, pos.y + 18, w, h).constrainedWithin (parent);
    }
};

// ------------------------------------------------------------------ capçalera comuna
// nom en serif amb punt de color · descripció · menú de presets · A/B · CA·ES·EN · ChampinAudio
class Header : public juce::Component
{
public:
    juce::ComboBox presets; juce::TextButton ab { "A/B" };
    std::function<void (Lang)> onLanguage;
    Header (juce::String nameIn, Palette p) : name (std::move (nameIn)), pal (p)
    {
        addAndMakeVisible (presets); addAndMakeVisible (ab);
        ab.setClickingTogglesState (true);
        ab.getProperties().set ("solid", true);
        for (int i = 0; i < 3; ++i)
        {
            auto* b = langBtn.add (new juce::TextButton (i == 0 ? "CA" : i == 1 ? "ES" : "EN"));
            b->setRadioGroupId (7731); b->setClickingTogglesState (true);
            b->getProperties().set ("flat", true);
            b->onClick = [this, i] { if (onLanguage) onLanguage ((Lang) i); };
            addAndMakeVisible (b);
        }
    }
    void setLanguage (Lang l) { langBtn[(int) l]->setToggleState (true, juce::dontSendNotification); }
    void setSubtitle (const juce::String& s) { subtitle = s; repaint(); }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().reduced (24, 0);
        auto nf = serif (44.0f);
        g.setFont (nf); g.setColour (pal.ink);
        const float nw = juce::GlyphArrangement::getStringWidth (nf, name);
        g.drawText (name, b.getX(), 8, (int) nw + 6, 50, juce::Justification::centredLeft);
        g.setColour (pal.accent);
        g.fillEllipse ((float) b.getX() + nw + 2.0f, 41.0f, 8.0f, 8.0f);
        g.setFont (ui (14.5f)); g.setColour (pal.ink.withAlpha (0.66f));
        g.drawText (subtitle, b.getX(), 56, juce::jmax (200, presets.getX() - b.getX() - 10), 18, juce::Justification::centredLeft);
        g.setColour (pal.ink.withAlpha (0.7f)); g.setFont (ui (15.0f, true));
        for (int i = 0; i < 2; ++i)
        {
            const int cx = (langBtn[i]->getRight() + langBtn[i + 1]->getX()) / 2;
            g.drawText (juce::String::fromUTF8 ("\xc2\xb7"), cx - 5, langBtn[i]->getY(), 10, langBtn[i]->getHeight(), juce::Justification::centred, false);
        }
        g.setColour (pal.line); g.fillRect (0, getHeight() - 1, getWidth(), 1);
    }
    void resized() override
    {
        auto b = getLocalBounds().reduced (24, 0);
        int x = b.getRight();
        for (int i = 2; i >= 0; --i) { x -= 40; langBtn[i]->setBounds (x, 20, 38, 30); x -= 10; }
        x -= 12; ab.setBounds (x - 58, 18, 58, 34); x -= 70;
        presets.setBounds (x - 260, 18, 260, 34);
    }
private:
    juce::String name, subtitle; Palette pal; juce::OwnedArray<juce::TextButton> langBtn;
};

// ------------------------------------------------------------------ peu: mesuradors d'entrada i sortida
inline void drawMeter (juce::Graphics& g, juce::Rectangle<float> r, float db, const Palette& p, const juce::String& label)
{
    g.setColour (p.ink.withAlpha (0.08f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    float t = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    auto f = r.withWidth (r.getWidth() * t);
    g.setColour (db > -0.5f ? p.accent2 : p.accent); g.fillRoundedRectangle (f, r.getHeight() * 0.5f);
    g.setColour (p.dim()); g.setFont (ui (11.0f, true));
    g.drawText (label, r.translated (0, -16).withHeight (14), juce::Justification::centredLeft);
}

} // namespace champin
