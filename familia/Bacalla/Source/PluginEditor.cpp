// ChampinAudio Bacallà — interfície
#include "PluginEditor.h"
#include "BinaryData.h"
#include "BacallaPresets.h"
#include "BacallaPhrases.h"

namespace bacalla
{
using juce::Graphics; using juce::Colour;

// ===================================================================== Fonts
namespace
{
    juce::Typeface::Ptr tf (const void* d, int n) { return juce::Typeface::createSystemTypefaceFor (d, (size_t) n); }
    juce::Typeface::Ptr& serifTf()   { static auto t = tf (BinaryData::DMSerifDisplayRegular_ttf, BinaryData::DMSerifDisplayRegular_ttfSize); return t; }
    juce::Typeface::Ptr& serifItTf() { static auto t = tf (BinaryData::DMSerifDisplayItalic_ttf, BinaryData::DMSerifDisplayItalic_ttfSize); return t; }
    juce::Typeface::Ptr& uiTf()      { static auto t = tf (BinaryData::FiraSansRegular_ttf, BinaryData::FiraSansRegular_ttfSize); return t; }
    juce::Typeface::Ptr& uiBoldTf()  { static auto t = tf (BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize); return t; }

    void drawTracked (Graphics& g, const juce::String& s, juce::Rectangle<float> r, juce::Font f, float track, juce::Justification j)
    {
        f.setExtraKerningFactor (track);
        g.setFont (f);
        g.drawText (s, r, j);
    }

    // Text amb resplendor de neó
    void drawNeon (Graphics& g, const juce::String& s, juce::Rectangle<float> r, juce::Font f, Colour c, juce::Justification j)
    {
        g.setFont (f);
        for (int k = 3; k >= 1; --k)
        {
            g.setColour (c.withAlpha (0.07f * (4 - k)));
            for (int dx = -k; dx <= k; dx += k) for (int dy = -k; dy <= k; dy += k)
                g.drawText (s, r.translated ((float) dx, (float) dy), j);
        }
        g.setColour (c);
        g.drawText (s, r, j);
    }

    const Colour engineCol[kNumEngines] = { col::lime, col::yellow, col::cyan, col::orange, col::pink, col::violet };
    const S engineName[kNumEngines] = { S::engAsp, S::engAcid, S::engEstoc, S::engOrq, S::engCrit, S::engSir };
    const S engineChar[kNumEngines] = { S::chAsp, S::chAcid, S::chEstoc, S::chOrq, S::chCrit, S::chSir };
    const char* lvIds[kNumEngines] = { "lvAsp", "lvAcid", "lvEstoc", "lvOrq", "lvCrit", "lvSir" };
    const char* chIds[kNumEngines] = { "chAsp", "chAcid", "chEstoc", "chOrq", "chCrit", "chSir" };

    // Era de cada tram del dial
    const Colour eraCol[4] = { col::violet, col::pink, col::orange, col::dawn1 };
}

// Les fonts es creen una sola vegada per mida i estil; després només es consulten
juce::Font fonts::serif (float h, bool italic)
{
    static auto* cache = new std::map<int, juce::Font>();   // no es destrueix: evita tancar fonts després de JUCE
    const int key = (int) std::lround (h * 10.f) * 2 + (italic ? 1 : 0);
    if (auto it = cache->find (key); it != cache->end()) return it->second;
    return cache->emplace (key, juce::Font (juce::FontOptions (italic ? serifItTf() : serifTf()).withHeight (h))).first->second;
}
juce::Font fonts::ui (float h, bool bold)
{
    static auto* cache = new std::map<int, juce::Font>();   // no es destrueix: evita tancar fonts després de JUCE
    const int key = (int) std::lround (h * 10.f) * 2 + (bold ? 1 : 0);
    if (auto it = cache->find (key); it != cache->end()) return it->second;
    return cache->emplace (key, juce::Font (juce::FontOptions (bold ? uiBoldTf() : uiTf()).withHeight (h))).first->second;
}

// ===================================================================== Look
BacallaLook::BacallaLook() : champin::Look (champin::palettes::bacallaDia())
{
    setColour (juce::Slider::textBoxTextColourId, col::ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, col::ink);
    setColour (juce::TooltipWindow::backgroundColourId, col::panel2);
    setColour (juce::TooltipWindow::textColourId, col::ink);
    setColour (juce::TooltipWindow::outlineColourId, col::line);
    setColour (juce::ComboBox::textColourId, col::ink);
    setColour (juce::ComboBox::backgroundColourId, col::panel2);
    setColour (juce::ComboBox::outlineColourId, col::line);
    setColour (juce::ComboBox::arrowColourId, col::dim);
    setColour (juce::PopupMenu::backgroundColourId, col::panel2);
    setColour (juce::PopupMenu::textColourId, col::ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::lime.withAlpha (0.22f));
    setColour (juce::PopupMenu::highlightedTextColourId, col::ink);
    setColour (juce::PopupMenu::headerTextColourId, col::lime);
    setColour (juce::TextButton::buttonColourId, col::panel2);
}

juce::Label* BacallaLook::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (fonts::ui (12.f, true));
    l->setColour (juce::Label::textColourId, col::dim);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::TextEditor::textColourId, col::ink);
    l->setColour (juce::TextEditor::backgroundColourId, col::panel2);
    l->setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::TextEditor::highlightColourId, col::lime.withAlpha (0.3f));
    return l;
}

void BacallaLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.f);
    if (s.getProperties()["hora"]) { drawHoraDial (g, b, pos, a0, a1, s); return; }
    champin::Look::drawRotarySlider (g, x, y, w, h, pos, a0, a1, s); return;

    const float r = std::min (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float alpha = s.isEnabled() ? 1.f : 0.35f;
    const Colour accent = Colour ((juce::uint32) (juce::int64) s.getProperties().getWithDefault ("col", (juce::int64) col::lime.getARGB())).withMultipliedAlpha (alpha);
    const float ringR = r * 0.9f, th = std::max (2.5f, r * 0.085f);

    const std::int64_t geo = (std::int64_t) std::lround (ringR * 100.f) * 1000000007LL + std::lround (a0 * 1000.f) * 1009LL
                           + std::lround (a1 * 1000.f) + (std::int64_t) std::lround (c.x * 10.f) * 7919LL + (std::int64_t) std::lround (c.y * 10.f) * 104729LL;
    auto& tc = pathCache[{ &s, 0 }];
    if (tc.key != geo) { tc.path.clear(); tc.path.addCentredArc (c.x, c.y, ringR, ringR, 0.f, a0, a1, true); tc.key = geo; }
    g.setColour (col::line.withAlpha (alpha));
    g.strokePath (tc.path, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float a = a0 + pos * (a1 - a0);
    const bool bip = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bip ? (a0 + a1) * 0.5f : a0;
    if (std::abs (a - from) > 0.002f)
    {
        const std::int64_t vk = geo * 31 + (std::int64_t) std::lround (a * 10000.f) * 13 + (std::int64_t) std::lround (from * 10000.f);
        auto& vc = pathCache[{ &s, 1 }];
        if (vc.key != vk) { vc.path.clear(); vc.path.addCentredArc (c.x, c.y, ringR, ringR, 0.f, std::min (from, a), std::max (from, a), true); vc.key = vk; }
        g.setColour (accent.withAlpha (0.18f * alpha));
        g.strokePath (vc.path, juce::PathStrokeType (th * 3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent);
        g.strokePath (vc.path, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const float kr = r * 0.64f;
    auto knob = juce::Rectangle<float> (kr * 2, kr * 2).withCentre (c);
    g.setGradientFill (juce::ColourGradient (Colour (0xffffffff).withMultipliedAlpha (alpha), c.x, knob.getY(),
                                             Colour (0xffe4e0d0).withMultipliedAlpha (alpha), c.x, knob.getBottom(), false));
    g.fillEllipse (knob);
    g.setColour (col::ink.withAlpha (0.12f * alpha)); g.drawEllipse (knob.reduced (0.5f), 1.f);
    const float r1 = kr * 0.2f, r2 = kr * 0.8f;
    g.setColour (col::ink.withAlpha (alpha));
    g.drawLine (c.x + r1 * std::sin (a), c.y - r1 * std::cos (a), c.x + r2 * std::sin (a), c.y - r2 * std::cos (a), std::max (2.f, r * 0.07f));
}

void BacallaLook::drawHoraDial (Graphics& g, juce::Rectangle<float> b, float pos, float a0, float a1, juce::Slider& s)
{
    const int lang = (int) s.getProperties()["lang"];
    const bool mon = (bool) s.getProperties()["mon"];
    const float r = std::min (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ringR = r * 0.84f, th = r * 0.075f;
    const float bounds[4] = { 0.f, 0.3f, 0.62f, 1.f };
    // trams d'època
    for (int e = 0; e < 3; ++e)
    {
        const float s0 = a0 + bounds[e] * (a1 - a0) + 0.02f, s1 = a0 + bounds[e + 1] * (a1 - a0) - 0.02f;
        const std::int64_t ek = (std::int64_t) std::lround (s0 * 10000.f) * 1009LL + std::lround (s1 * 10000.f) * 7LL
                              + std::lround (ringR * 100.f) * 100003LL + (std::int64_t) std::lround (c.x * 10.f) * 7919LL + (std::int64_t) std::lround (c.y * 10.f) * 104729LL;
        auto& ec = pathCache[{ &s, 2 + e }];
        if (ec.key != ek) { ec.path.clear(); ec.path.addCentredArc (c.x, c.y, ringR, ringR, 0.f, s0, s1, true); ec.key = ek; }
        g.setColour (eraCol[e].withAlpha (0.22f));
        g.strokePath (ec.path, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    }
    // valor
    const float a = a0 + pos * (a1 - a0);
    {
        const std::int64_t vk = (std::int64_t) std::lround (a * 10000.f) * 1013LL + std::lround (a0 * 10000.f) * 17LL
                              + std::lround (ringR * 100.f) * 100003LL + (std::int64_t) std::lround (c.x * 10.f) * 7919LL + (std::int64_t) std::lround (c.y * 10.f) * 104729LL;
        auto& vc = pathCache[{ &s, 5 }];
        if (vc.key != vk) { vc.path.clear(); vc.path.addCentredArc (c.x, c.y, ringR, ringR, 0.f, a0, a, true); vc.key = vk; }
        juce::ColourGradient grad (col::violet, c.x - r, c.y + r * 0.6f, col::orange, c.x + r, c.y + r * 0.6f, false);
        grad.addColour (0.5, col::pink);
        g.setGradientFill (grad);
        g.strokePath (vc.path, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // marques horàries (cada 2 hores)
    for (int hh = 0; hh <= 34; hh += 2)
    {
        const float an = a0 + (hh / 34.f) * (a1 - a0);
        const float ro = ringR + th * 0.9f, ri = ringR + th * (hh % 6 == 1 ? 0.6f : 0.45f);
        g.setColour (col::dim.withAlpha (0.6f));
        g.drawLine (c.x + ri * std::sin (an), c.y - ri * std::cos (an), c.x + ro * std::sin (an), c.y - ro * std::cos (an), 1.f);
    }
    // etiquetes
    auto label = [&] (float v, const juce::String& txt, Colour cc)
    {
        const float an = a0 + v * (a1 - a0);
        const float rr = ringR + th * 2.4f;
        const juce::Point<float> p (c.x + rr * std::sin (an), c.y - rr * std::cos (an));
        g.setColour (cc);
        g.setFont (fonts::ui (10.5f, true));
        g.drawText (txt, juce::Rectangle<float> (60, 14).withCentre (p), juce::Justification::centred);
    };
    label (0.f, horaText (0.f, lang).substring (0, horaText (0.f, lang).length() - 3) + "h", col::dim);
    label (1.f, horaText (1.f, lang).substring (0, horaText (1.f, lang).length() - 3) + "h", col::dim);
    // punt de l'agulla
    const auto tip = juce::Point<float> (c.x + ringR * std::sin (a), c.y - ringR * std::cos (a));
    g.setColour (col::ink.withAlpha (0.25f)); g.fillEllipse (juce::Rectangle<float> (th * 2.6f, th * 2.6f).withCentre (tip));
    g.setColour (col::ink); g.fillEllipse (juce::Rectangle<float> (th * 1.5f, th * 1.5f).withCentre (tip));
    // disc central
    const float kr = r * 0.6f;
    auto disc = juce::Rectangle<float> (kr * 2, kr * 2).withCentre (c);
    g.setGradientFill (juce::ColourGradient (Colour (0xffffffff), c.x, disc.getY(), Colour (0xffe6e2d2), c.x, disc.getBottom(), false));
    g.fillEllipse (disc);
    g.setColour (col::ink.withAlpha (0.12f)); g.drawEllipse (disc.reduced (0.5f), 1.f);
    const int era = eraOf (s.getProperties()["hval"], mon);
    const juce::String time = mon ? trS (lang, S::dayMon) + " 08:30" : horaText ((float) (double) s.getProperties()["hval"], lang);
    g.setColour (col::ink);
    g.setFont (fonts::ui (kr * 0.32f, true));
    g.drawText (time, juce::Rectangle<float> (kr * 1.8f, kr * 0.42f).withCentre ({ c.x, c.y - kr * 0.16f }), juce::Justification::centred);
    drawNeon (g, eraName (era, lang), juce::Rectangle<float> (kr * 1.8f, kr * 0.4f).withCentre ({ c.x, c.y + kr * 0.3f }),
              fonts::serif (era == 3 ? kr * 0.22f : kr * 0.28f, true), eraCol[era], juce::Justification::centred);
}

void BacallaLook::drawButtonBackground (Graphics& g, juce::Button& b, const Colour&, bool over, bool)
{
    if (b.getProperties()["flat"]) return;
    auto r = b.getLocalBounds().toFloat().reduced (1.f);
    const bool on = b.getToggleState();
    const float rr = r.getHeight() * 0.5f;
    const Colour accent = Colour ((juce::uint32) (juce::int64) b.getProperties().getWithDefault ("col", (juce::int64) col::lime.getARGB()));
    const bool dawn = b.getProperties()["dawn"];
    if (b.getProperties()["led"])
    {
        const Colour base = dawn ? Colour (0x22ffffff) : col::panel2;
        g.setColour (on ? accent.withAlpha (dawn ? 0.5f : 0.14f) : (over ? base.brighter (0.15f) : base));
        g.fillRoundedRectangle (r, rr);
        g.setColour (on ? accent.withAlpha (0.8f) : (dawn ? col::dawnInk.withAlpha (0.25f) : col::line));
        g.drawRoundedRectangle (r, rr, 1.f);
        const auto led = juce::Rectangle<float> (10.f, 10.f).withCentre ({ r.getX() + 16.f, r.getCentreY() });
        if (on) { g.setColour (accent.withAlpha (0.35f)); g.fillEllipse (led.expanded (4.f)); }
        g.setColour (on ? (dawn ? col::dawnInk : accent) : (dawn ? col::dawnInk.withAlpha (0.3f) : col::line.brighter (0.2f)));
        g.fillEllipse (led);
        return;
    }
    g.setColour (on ? accent : (over ? col::panel2.brighter (0.15f) : col::panel2));
    g.fillRoundedRectangle (r, rr);
    g.setColour (on ? accent : col::line);
    g.drawRoundedRectangle (r, rr, 1.f);
}

void BacallaLook::drawButtonText (Graphics& g, juce::TextButton& b, bool, bool)
{
    if (b.getProperties()["flat"]) { champin::Look::drawButtonText (g, b, false, false); return; }
    const bool on = b.getToggleState();
    const bool led = b.getProperties()["led"];
    const bool dawn = b.getProperties()["dawn"];
    g.setFont (fonts::ui (led ? 13.f : 13.f, true));
    if (led) g.setColour (dawn ? col::dawnInk : (on ? col::ink : col::dim));
    else g.setColour (on ? col::bg : col::ink);
    auto r = b.getLocalBounds();
    if (led) r.removeFromLeft (28);
    g.drawText (b.getButtonText(), r, led ? juce::Justification::centredLeft : juce::Justification::centred);
}

void BacallaLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    const bool dawn = box.getProperties()["dawn"];
    g.setColour (dawn ? Colour (0x26ffffff) : col::panel2);
    g.fillRoundedRectangle (r, 8.f);
    g.setColour (box.isMouseOver (true) ? (dawn ? col::dawnInk.withAlpha (0.5f) : col::dim) : (dawn ? col::dawnInk.withAlpha (0.22f) : col::line));
    g.drawRoundedRectangle (r, 8.f, 1.f);
    juce::Path arrow;
    const float ax = (float) w - 14.f, ay = (float) h * 0.5f;
    arrow.startNewSubPath (ax - 4, ay - 2); arrow.lineTo (ax, ay + 2); arrow.lineTo (ax + 4, ay - 2);
    g.setColour (dawn ? col::dawnInk : col::dim);
    g.strokePath (arrow, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void BacallaLook::positionComboBoxText (juce::ComboBox& box, juce::Label& l)
{
    l.setBounds (8, 0, box.getWidth() - 28, box.getHeight());
    l.setFont (getComboBoxFont (box));
    l.setColour (juce::Label::textColourId, box.getProperties()["dawn"] ? col::dawnInk : col::ink);
}

void BacallaLook::drawPopupMenuSectionHeader (Graphics& g, const juce::Rectangle<int>& area, const juce::String& name)
{
    g.setColour (col::lime);
    drawTracked (g, name.toUpperCase(), area.reduced (12, 0).toFloat(), fonts::ui (11.f, true), 0.2f, juce::Justification::bottomLeft);
}

// ===================================================================== Llums
void StepLeds::paint (Graphics& g)
{
    const int n = juce::jlimit (1, 32, length);
    const float gap = 3.f;
    const float w = (getWidth() - gap * (n - 1)) / (float) n;
    for (int i = 0; i < n; ++i)
    {
        auto r = juce::Rectangle<float> (i * (w + gap), 0, w, (float) getHeight());
        const bool on = i == cur;
        if (on) { g.setColour (colour.withAlpha (0.3f)); g.fillRoundedRectangle (r.expanded (1.5f), 3.f); }
        g.setColour (on ? colour : ((i % 4) == 0 ? col::line.brighter (0.25f) : col::line));
        g.fillRoundedRectangle (r, 2.f);
    }
}

// ===================================================================== Editor
BacallaEditor::Knob& BacallaEditor::knob (const char* id, S label, Colour c, const juce::String& suffix, S tip)
{
    auto k = std::make_unique<Knob>();
    k->key = label;
    k->s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 16);
    k->s.getProperties().set ("col", (juce::int64) c.getARGB());
    k->s.setTextValueSuffix (suffix);
    k->s.setPopupDisplayEnabled (false, false, nullptr);
    k->s.setDoubleClickReturnValue (true, proc.apvts.getParameter (id)->convertFrom0to1 (proc.apvts.getParameter (id)->getDefaultValue()));
    if (tip != S::count) k->s.setTooltip (trS (lang, tip));
    k->s.getProperties().set ("tip", (int) tip);
    k->l.setJustificationType (juce::Justification::centred);
    k->l.setFont (fonts::ui (12.5f, true));
    k->l.setColour (juce::Label::textColourId, col::ink);
    k->l.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (k->s); addAndMakeVisible (k->l);
    k->a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k->s);
    auto& ref = *k;
    knobs[id] = std::move (k);
    return ref;
}

BacallaEditor::Knob* BacallaEditor::find (const char* id)
{
    auto it = knobs.find (id);
    return it == knobs.end() ? nullptr : it->second.get();
}

BacallaEditor::Combo& BacallaEditor::combo (const char* id, std::function<juce::StringArray (int)> opts)
{
    auto c = std::make_unique<Combo>();
    c->paramId = id; c->opts = std::move (opts);
    c->box.addItemList (c->opts (lang), 1);
    addAndMakeVisible (c->box);
    c->a = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, c->box);
    auto& ref = *c;
    combos[id] = std::move (c);
    return ref;
}

BacallaEditor::Toggle& BacallaEditor::toggle (const char* id, S label, Colour c, S tip)
{
    auto t = std::make_unique<Toggle>();
    t->key = label;
    t->b.setClickingTogglesState (true);
    t->b.getProperties().set ("led", true);
    t->b.getProperties().set ("col", (juce::int64) c.getARGB());
    t->b.getProperties().set ("tip", (int) tip);
    if (tip != S::count) t->b.setTooltip (trS (lang, tip));
    addAndMakeVisible (t->b);
    t->a = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, t->b);
    auto& ref = *t;
    toggles[id] = std::move (t);
    return ref;
}

BacallaEditor::BacallaEditor (BacallaProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);
    lang = proc.getLanguage();

    // Hora de la Ruta
    hora.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    hora.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    hora.getProperties().set ("hora", true);
    hora.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    hora.setMouseDragSensitivity (320);
    hora.setDoubleClickReturnValue (true, 0.45);
    addAndMakeVisible (hora);
    horaAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "hora", hora);
    hora.getProperties().set ("hval", proc.apvts.getRawParameterValue ("hora")->load());
    monOn = proc.apvts.getRawParameterValue ("dilluns")->load() > 0.5f;
    hora.getProperties().set ("mon", monOn);

    // Motors
    for (int e = 0; e < kNumEngines; ++e)
    {
        knob (lvIds[e], S::level, engineCol[e], " %");
        knob (chIds[e], engineChar[e], engineCol[e], " %", e == eAsp ? S::tipAsp : S::count);
    }
    combo ("estocTipus", [] (int l) { return optEstoc (l); });
    combo ("acord", [] (int l) { return optChord (l); }).box.setTooltip (trS (lang, S::tipChord));
    combos["acord"]->box.getProperties().set ("small", true);
    combos["estocTipus"]->box.getProperties().set ("small", true);

    // Filtre i envolupant
    knob ("cutoff", S::cutoff, col::lime, " Hz");
    knob ("reso", S::reso, col::lime, " %");
    knob ("envAmt", S::envAmt, col::lime, " %");
    knob ("fDecay", S::fDecay, col::lime, " ms");
    knob ("accent", S::accent, col::lime, " %", S::tipAccent);
    knob ("attack", S::attack, col::yellow, " ms");
    knob ("decay", S::decay, col::yellow, " ms");
    knob ("sustain", S::sustain, col::yellow, " %");
    knob ("release", S::release, col::yellow, " ms");
    knob ("glide", S::glide, col::yellow, " ms", S::tipGlide);
    toggle ("mono", S::mono, col::lime, S::tipMono);
    combo ("octava", [] (int) { return juce::StringArray { "-2", "-1", "0", "+1", "+2" }; });

    // Efectes
    knob ("bits", S::bits, col::cyan, " %", S::tipBits);
    knob ("pa", S::pa, col::cyan, " %", S::tipPa);
    knob ("chorus", S::chorus, col::cyan, " %");
    knob ("delay", S::delay, col::cyan, " %");
    knob ("bombeig", S::pump, col::cyan, " %", S::tipPump);
    knob ("salaMix", S::roomMix, col::cyan, " %");
    combo ("sala", [] (int l) { return optRoom (l); });
    knob ("vol", S::volume, col::ink, " dB");

    // Ruta
    toggle ("ruta", S::rutaOn, col::pink, S::tipRuta);
    toggle ("exta", S::ritmeOn, col::orange, S::ritmeHint);
    for (auto [id, key] : { std::pair<const char*, S> { "mBrill", S::mBrill }, { "mPes", S::mPes }, { "mBrut", S::mBrut }, { "mEspai", S::mEspai } })
        knob (id, key, col::lime, " %").l.setFont (fonts::ui (15.f, true));
    moreBtn.setClickingTogglesState (false);
    moreBtn.onClick = [this] { simple = ! simple; proc.apvts.state.setProperty ("simple", simple, nullptr); applyLanguage(); resized(); repaint(); };
    simple = (bool) proc.apvts.state.getProperty ("simple", true);
    addAndMakeVisible (moreBtn);
    toggle ("latch", S::latch, col::pink, S::tipLatch);
    knob ("split", S::split, col::pink, {}, S::tipSplit);
    knob ("gate", S::gate, col::pink, " %");
    combo ("rutaOct", [] (int) { return juce::StringArray { "-1", "0", "+1" }; });
    addAndMakeVisible (riffLeds);

    // Ritme

    // Dilluns
    toggle ("dilluns", S::dillunsOn, col::dawnInk, S::tipDilluns).b.getProperties().set ("dawn", true);
    knob ("ressaca", S::ressaca, col::dawnInk, " %", S::tipRessaca);
    knob ("boira", S::boira, col::dawnInk, " %", S::tipBoira);
    {
        auto& c = combo ("lentitud", [] (int l) { return optLent (l); });
        c.box.getProperties().set ("dawn", true);
        c.box.setColour (juce::ComboBox::textColourId, col::dawnInk);
        c.box.setTooltip (trS (lang, S::tipLent));
    }
    for (auto* id : { "ressaca", "boira" })
    {
        auto* k = find (id);
        k->l.setColour (juce::Label::textColourId, col::dawnInk);
        k->s.setColour (juce::Slider::textBoxTextColourId, col::dawnInk.withAlpha (0.7f));
    }

    // Presets
    presetBox.setJustificationType (juce::Justification::centredLeft);
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0 && id - 1 != proc.currentPreset()) proc.applyPreset (id - 1);
    };
    addAndMakeVisible (presetBox);
    auto step = [this] (int d)
    {
        const int n = proc.getNumPrograms();
        proc.applyPreset ((proc.currentPreset() + d + n) % n);
    };
    prevBtn.onClick = [step] { step (-1); };
    nextBtn.onClick = [step] { step (1); };
    addAndMakeVisible (prevBtn); addAndMakeVisible (nextBtn);

    const char* langs[3] = { "CA", "ES", "EN" };
    for (int i = 0; i < 3; ++i)
    {
        langBtn[i].setButtonText (langs[i]);
        langBtn[i].setClickingTogglesState (true);
        langBtn[i].getProperties().set ("flat", true);
        langBtn[i].setRadioGroupId (77);
        langBtn[i].onClick = [this, i] { if (langBtn[i].getToggleState()) { proc.setLanguage (i); lang = i; applyLanguage(); } };
        addAndMakeVisible (langBtn[i]);
    }
    langBtn[juce::jlimit (0, 2, lang)].setToggleState (true, juce::dontSendNotification);

    setSize (1180, 800);
    sendLookAndFeelChange();
    applyLanguage();
    startTimerHz (30);
}

BacallaEditor::~BacallaEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BacallaEditor::fillPresets()
{
    presetBox.clear (juce::dontSendNotification);
    const auto cats = presetCategories (lang);
    const auto& all = presets();
    for (int c = 0; c < cats.size(); ++c)
    {
        bool any = false;
        for (int i = 0; i < (int) all.size(); ++i)
            if (all[(size_t) i].category == c)
            {
                if (! any) { presetBox.addSectionHeading (cats[c]); any = true; }
                presetBox.addItem (juce::String::fromUTF8 (all[(size_t) i].name), i + 1);
            }
    }
    presetBox.setSelectedId (proc.currentPreset() + 1, juce::dontSendNotification);
    shownPreset = proc.currentPreset();
}

void BacallaEditor::applyLanguage()
{
    moreBtn.setButtonText (trS (lang, simple ? S::more : S::less));
    for (auto& [id, k] : knobs)
    {
        k->l.setText (trS (lang, k->key), juce::dontSendNotification);
        const int tip = (int) k->s.getProperties()["tip"];
        if (tip >= 0 && tip < (int) S::count) k->s.setTooltip (trS (lang, (S) tip));
    }
    for (auto& [id, t] : toggles)
    {
        t->b.setButtonText (trS (lang, t->key));
        const int tip = (int) t->b.getProperties()["tip"];
        if (tip >= 0 && tip < (int) S::count) t->b.setTooltip (trS (lang, (S) tip));
    }
    for (auto& [id, c] : combos)
    {
        auto* prm = proc.apvts.getParameter (c->paramId);
        const int sel = (int) std::lround (prm->convertFrom0to1 (prm->getValue()));
        c->box.clear (juce::dontSendNotification);
        c->box.addItemList (c->opts (lang), 1);
        c->box.setSelectedItemIndex (sel, juce::dontSendNotification);
    }
    combos["acord"]->box.setTooltip (trS (lang, S::tipChord));
    combos["lentitud"]->box.setTooltip (trS (lang, S::tipLent));
    hora.setTooltip (trS (lang, S::tipHora));
    hora.getProperties().set ("lang", lang);
    if (auto* k = find ("split"))
    {
        const int l = lang;
        k->s.textFromValueFunction = [l] (double v) { return noteName ((int) std::lround (v), l); };
        k->s.updateText();
    }
    fillPresets();
    shownRiff = -2; shownRoot = -1;
    repaint();
}

void BacallaEditor::placeKnob (Knob& k, juce::Rectangle<int> cell, int size)
{
    k.l.setBounds (cell.removeFromTop (15));
    auto s = cell.withSizeKeepingCentre (std::max (size, cell.getWidth()), size + 17);
    k.s.setBounds (s.withX (cell.getX()).withWidth (cell.getWidth()));
}

void BacallaEditor::resized()
{
    // capçalera
    for (int i = 0; i < 3; ++i) langBtn[i].setBounds (getWidth() - 20 - (3 - i) * 48 + 4, 22, 42, 30);
    const int presetRight = getWidth() - 20 - 3 * 44 - 70;
    nextBtn.setBounds (presetRight - 30, 24, 30, 26);
    presetBox.setBounds (presetRight - 30 - 4 - 290, 24, 290, 26);
    prevBtn.setBounds (presetBox.getX() - 34, 24, 30, 26);
    moreBtn.setBounds (prevBtn.getX() - 14 - 130, 24, 130, 26);
    if (auto* v = find ("vol")) { v->l.setBounds (getWidth() - 20 - 3 * 44 - 62, 8, 56, 14); v->s.setBounds (getWidth() - 20 - 3 * 44 - 58, 20, 48, 50); v->s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0); }

    // vista simple o completa
    {
        auto isMacro = [] (const juce::String& id) { return id == "mBrill" || id == "mPes" || id == "mBrut" || id == "mEspai"; };
        for (auto& [id, k] : knobs) { const bool vis = id == "vol" || (simple ? isMacro (id) : ! isMacro (id)); k->s.setVisible (vis); k->l.setVisible (vis); }
        for (auto& [id, c] : combos) c->box.setVisible (! simple);
        for (auto& [id, t] : toggles) t->b.setVisible (! simple || id == "ruta" || id == "exta" || id == "dilluns");
        riffLeds.setVisible (! simple);
    }
    if (simple)
    {
        horaCard = { 16, 84, 420, 676 };
        charCard = { 448, 84, 716, 400 };
        actCard  = { 448, 496, 716, 264 };
        hora.setBounds (horaCard.withTrimmedTop (34).reduced (20).withSizeKeepingCentre (360, 360));
        auto area = charCard.reduced (20, 0).withTrimmedTop (80).withTrimmedBottom (40);
        const int cw = area.getWidth() / 4;
        for (auto* id : { "mBrill", "mPes", "mBrut", "mEspai" }) placeKnob (*find (id), area.removeFromLeft (cw).withSizeKeepingCentre (cw, 180), 110);
        auto row = actCard.reduced (20, 0).withTrimmedTop (56).removeFromTop (44);
        const int bw = row.getWidth() / 3;
        for (auto* id : { "ruta", "exta", "dilluns" }) toggles[id]->b.setBounds (row.removeFromLeft (bw).reduced (8, 0));
        return;
    }

    horaCard   = { 16, 84, 300, 248 };
    motorCard  = { 328, 84, 836, 248 };
    filterCard = { 16, 344, 568, 190 };
    fxCard     = { 596, 344, 568, 190 };
    rutaCard   = { 16, 546, 372, 228 };
    ritmeCard  = { 400, 546, 412, 228 };
    monCard    = { 824, 546, 340, 228 };

    hora.setBounds (horaCard.reduced (40, 0).withTrimmedTop (34).withTrimmedBottom (6).withSizeKeepingCentre (212, 212).translated (0, 8));

    // motors: 6 columnes
    {
        auto area = motorCard.reduced (14, 0).withTrimmedTop (34).withTrimmedBottom (10);
        const int cw = area.getWidth() / kNumEngines;
        for (int e = 0; e < kNumEngines; ++e)
        {
            auto colR = juce::Rectangle<int> (area.getX() + e * cw, area.getY(), cw, area.getHeight());
            engineCols[(size_t) e] = colR;
            auto inner = colR.reduced (6, 0).withTrimmedTop (24);
            placeKnob (*find (lvIds[e]), inner.removeFromTop (92), 64);
            inner.removeFromTop (6);
            if (e == eEstoc)
            {
                auto row = inner.removeFromTop (82);
                placeKnob (*find (chIds[e]), row.removeFromLeft (50), 42);
                row.removeFromLeft (2);
                combos["estocTipus"]->box.setBounds (row.removeFromTop (40).withSizeKeepingCentre (row.getWidth(), 24).translated (0, 8));
                combos["acord"]->box.setBounds (row.withSizeKeepingCentre (row.getWidth(), 24));
            }
            else placeKnob (*find (chIds[e]), inner.removeFromTop (82), 46);
        }
    }

    // filtre
    {
        auto area = filterCard.reduced (14, 0).withTrimmedTop (32).withTrimmedBottom (8);
        auto side = area.removeFromRight (116);
        const char* r1[] = { "cutoff", "reso", "envAmt", "fDecay", "accent" };
        const char* r2[] = { "attack", "decay", "sustain", "release", "glide" };
        const int cw = area.getWidth() / 5;
        auto row1 = area.removeFromTop (area.getHeight() / 2), row2 = area;
        for (int i = 0; i < 5; ++i) { placeKnob (*find (r1[i]), row1.removeFromLeft (cw).reduced (2, 0), 44); placeKnob (*find (r2[i]), row2.removeFromLeft (cw).reduced (2, 0), 44); }
        side.removeFromTop (18);
        toggles["mono"]->b.setBounds (side.removeFromTop (32).reduced (4, 2));
        side.removeFromTop (26);
        combos["octava"]->box.setBounds (side.removeFromTop (28).reduced (4, 1));
    }

    // efectes
    {
        auto area = fxCard.reduced (14, 0).withTrimmedTop (32).withTrimmedBottom (8);
        auto row1 = area.removeFromTop (area.getHeight() / 2), row2 = area;
        const char* r1[] = { "bits", "pa", "chorus", "delay", "bombeig" };
        const int cw = row1.getWidth() / 5;
        for (int i = 0; i < 5; ++i) placeKnob (*find (r1[i]), row1.removeFromLeft (cw).reduced (2, 0), 44);
        auto salaArea = row2.removeFromLeft (cw * 2);
        combos["sala"]->box.setBounds (salaArea.withSizeKeepingCentre (salaArea.getWidth() - 16, 28).translated (0, 6));
        placeKnob (*find ("salaMix"), row2.removeFromLeft (cw).reduced (2, 0), 44);
    }

    // ruta
    {
        auto area = rutaCard.reduced (14, 0).withTrimmedTop (34).withTrimmedBottom (10);
        auto top = area.removeFromTop (30);
        toggles["ruta"]->b.setBounds (top.removeFromLeft (110).reduced (0, 1));
        top.removeFromLeft (8);
        toggles["latch"]->b.setBounds (top.removeFromLeft (110).reduced (0, 1));
        top.removeFromLeft (8);
        combos["rutaOct"]->box.setBounds (top.reduced (0, 2));
        area.removeFromTop (6);
        auto mid = area.removeFromTop (84);
        placeKnob (*find ("split"), mid.removeFromLeft (84), 42);
        placeKnob (*find ("gate"), mid.removeFromLeft (84), 42);
        rutaDisplay = mid.reduced (6, 4);
        area.removeFromTop (6);
        riffLeds.setBounds (area.removeFromTop (12));
    }

    // exta
    {
        auto area = ritmeCard.reduced (14, 0).withTrimmedTop (34).withTrimmedBottom (10);
        toggles["exta"]->b.setBounds (area.removeFromTop (30).removeFromLeft (150).reduced (0, 1));
    }

    // dilluns
    {
        auto area = monCard.reduced (14, 0).withTrimmedTop (34).withTrimmedBottom (10);
        auto top = area.removeFromTop (30);
        toggles["dilluns"]->b.setBounds (top.removeFromLeft (124).reduced (0, 1));
        top.removeFromLeft (8);
        combos["lentitud"]->box.setBounds (top.removeFromLeft (84).reduced (0, 2));
        area.removeFromTop (6);
        auto mid = area.removeFromTop (84);
        placeKnob (*find ("ressaca"), mid.removeFromLeft (84), 42);
        placeKnob (*find ("boira"), mid.removeFromLeft (84), 42);
    }
}

void BacallaEditor::drawPanel (Graphics& g, juce::Rectangle<int> r, const juce::String& title, Colour accent, bool dawn)
{
    auto f = r.toFloat();
    if (dawn)
    {
        juce::ColourGradient grad (col::dawn1, f.getX(), f.getBottom(), col::dawn2, f.getRight(), f.getY(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (f, 14.f);
    }
    else
    {
        g.setGradientFill (juce::ColourGradient (col::panel, f.getX(), f.getY(), col::bg2, f.getX(), f.getBottom(), false));
        g.fillRoundedRectangle (f, 14.f);
        g.setColour (col::line);
        g.drawRoundedRectangle (f.reduced (0.5f), 14.f, 1.f);
    }
    auto t = f.reduced (16, 0).withHeight (30).withY (f.getY() + 6);
    g.setColour (dawn ? col::dawnInk : accent);
    g.fillEllipse (t.getX(), t.getCentreY() - 3.5f, 7, 7);
    g.setColour (dawn ? col::dawnInk : col::ink);
    drawTracked (g, title.toUpperCase(), t.withTrimmedLeft (14), fonts::ui (11.f, true), 0.24f, juce::Justification::centredLeft);
}

// Segell: un bacallà estilitzat dins d'un cercle de neó
void BacallaEditor::drawLogo (Graphics& g, juce::Point<float> c, float r)
{
    // Xampinyó: anella de potenciòmetre (lime), tap de cava (groc) i tres punts d'indicador
    g.setColour (col::bg); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (col::lime.withAlpha (0.18f)); g.fillEllipse (c.x - r - 4, c.y - r - 4, (r + 4) * 2, (r + 4) * 2);
    g.setColour (col::lime); g.drawEllipse (c.x - r + 1, c.y - r + 1, (r - 1) * 2, (r - 1) * 2, 1.6f);
    if (logoR != r || logoC != c)
    {
        logoFish.clear();
        logoFish.addEllipse (c.x - r * 0.52f, c.y - r * 0.30f, r * 1.04f, r * 0.62f);          // capell
        logoFish.addRectangle (c.x - r * 0.12f, c.y + r * 0.22f, r * 0.24f, r * 0.34f);       // peu
        logoC = c; logoR = r;
    }
    g.setColour (col::yellow);
    g.fillPath (logoFish);
    g.setColour (col::lime);
    for (const float dx : { -0.46f, 0.f, 0.46f })
        g.fillEllipse (c.x + dx * r - r * 0.07f, c.y - r * (dx == 0.f ? 0.80f : 0.62f) - r * 0.07f, r * 0.14f, r * 0.14f);
}

void BacallaEditor::paint (Graphics& g)
{
    auto b = getLocalBounds();
    g.setGradientFill (juce::ColourGradient (col::bg2, 0, 0, col::bg, 0, (float) b.getHeight(), false));
    g.fillAll();
    // trama de flyer: punts
    g.setColour (col::ink.withAlpha (0.03f));
    for (int y = 6; y < b.getHeight(); y += 12)
        for (int x = (y / 12) % 2 ? 6 : 12; x < b.getWidth(); x += 12)
            g.fillEllipse ((float) x, (float) y, 1.6f, 1.6f);

    // capçalera
    const juce::Font tfont = fonts::serif (46.f);
    const juce::String title = juce::String::fromUTF8 (u8"bacallà");
    drawNeon (g, title, { 24, 10, 220, 60 }, tfont, col::lime, juce::Justification::centredLeft);
    const float tw = juce::GlyphArrangement::getStringWidth (tfont, title);
    g.setColour (col::pink);
    g.fillEllipse (24 + tw + 3, 47, 9, 9);
    const float sx = 24 + tw + 28;
    g.setColour (col::ink.withAlpha (0.14f)); g.fillRect (sx - 12, 22.f, 1.f, 34.f);
    g.setColour (col::ink);
    g.setFont (fonts::serif (18.f, true));
    g.drawText (trS (lang, S::subtitle), juce::Rectangle<float> (sx, 16, 330, 24), juce::Justification::centredLeft);
    g.setColour (col::dim);
    drawTracked (g, juce::String::fromUTF8 (u8"CHAMPINAUDIO  ·  DANI TEJEDOR"), { sx + 1, 40, 330, 14 }, fonts::ui (10.f, true), 0.28f, juce::Justification::centredLeft);

    if (simple)
    {
        drawPanel (g, horaCard, trS (lang, S::secHora), col::pink);
        drawPanel (g, charCard, trS (lang, S::secChar), col::lime);
        drawPanel (g, actCard, trS (lang, S::secAct), col::orange);
        g.setColour (col::dim);
        g.setFont (fonts::ui (13.f));
        g.drawFittedText (trS (lang, S::simpleHint), actCard.reduced (28, 0).withTrimmedTop (124).withHeight (60), juce::Justification::topLeft, 3);
        g.setFont (fonts::ui (11.f));
        g.drawText (trS (lang, S::credits), b.withTrimmedLeft (20).removeFromBottom (24), juce::Justification::centredLeft);
        return;
    }
    drawPanel (g, horaCard, trS (lang, S::secHora), col::pink);
    drawPanel (g, motorCard, trS (lang, S::secMotors), col::lime);
    drawPanel (g, filterCard, trS (lang, S::secFilter), col::lime);
    drawPanel (g, fxCard, trS (lang, S::secFx), col::cyan);
    drawPanel (g, rutaCard, trS (lang, S::secRuta), col::pink);
    drawPanel (g, ritmeCard, trS (lang, S::secRitme), col::orange);
    drawPanel (g, monCard, trS (lang, S::secDilluns), col::dawnInk, true);

    // noms dels motors amb barra de nivell
    for (int e = 0; e < kNumEngines; ++e)
    {
        auto r = engineCols[(size_t) e].reduced (6, 0).removeFromTop (20).toFloat();
        const float lv = proc.apvts.getRawParameterValue (lvIds[e])->load();
        g.setColour (lv > 0.001f ? engineCol[e] : col::dim);
        g.setFont (fonts::ui (13.5f, true));
        g.drawText (trS (lang, engineName[e]), r, juce::Justification::centred);
        auto bar = juce::Rectangle<float> (r.getCentreX() - 18, r.getBottom() + 1, 36, 2.5f);
        g.setColour (col::line); g.fillRoundedRectangle (bar, 1.2f);
        g.setColour (engineCol[e]); g.fillRoundedRectangle (bar.withWidth (36 * lv), 1.2f);
        if (e > 0)
        {
            g.setColour (col::line.withAlpha (0.6f));
            g.fillRect ((float) engineCols[(size_t) e].getX(), r.getY() + 4, 1.f, (float) engineCols[(size_t) e].getHeight() - 14);
        }
    }

    // etiquetes petites
    g.setColour (col::dim);
    g.setFont (fonts::ui (11.f, true));
    {
        auto oc = combos["octava"]->box.getBounds().translated (0, -18).withHeight (16);
        g.drawText (trS (lang, S::octave), oc, juce::Justification::centredLeft);
        auto sc = combos["sala"]->box.getBounds().translated (0, -18).withHeight (16);
        g.drawText (trS (lang, S::room), sc, juce::Justification::centredLeft);
    }

    // pantalla de la Ruta
    {
        auto d = rutaDisplay.toFloat();
        g.setColour (col::bg.withAlpha (0.7f)); g.fillRoundedRectangle (d, 10.f);
        g.setColour (col::line); g.drawRoundedRectangle (d.reduced (0.5f), 10.f, 1.f);
        auto in = d.reduced (10, 6);
        const int riff = proc.uiRiff.load();
        const bool rutaOn = proc.apvts.getRawParameterValue ("ruta")->load() > 0.5f;
        const juce::String chord = pcName (proc.uiRoot.load(), lang) + " " + trS (lang, proc.uiMajor.load() ? S::major : S::minor);
        g.setColour (col::pink);
        drawTracked (g, chord.toUpperCase(), in.removeFromTop (14), fonts::ui (10.5f, true), 0.2f, juce::Justification::centredLeft);
        g.setColour (riff >= 0 ? col::ink : col::dim);
        g.setFont (fonts::serif (riff >= 0 ? 19.f : 15.f, riff < 0));
        g.drawFittedText (riff >= 0 ? riffs()[(size_t) riff].name : trS (lang, rutaOn ? S::rutaIdle : S::rutaHint),
                          in.removeFromTop (30).toNearestInt(), juce::Justification::centredLeft, 2);
        g.setColour (col::dim);
        g.setFont (fonts::ui (12.f));
        g.drawText (trS (lang, S::rutaHint), in, juce::Justification::centredLeft);
    }

    // exta: ajuda
    {
        auto r = ritmeCard.reduced (14, 0).withTrimmedTop (74).withTrimmedBottom (10).toFloat();
        g.setColour (col::dim);
        g.setFont (fonts::ui (12.5f));
        g.drawFittedText (trS (lang, S::ritmeHint), r.toNearestInt(), juce::Justification::topLeft, 4);
    }

    // dilluns: el sol que surt i la frase
    {
        auto m = monCard.toFloat();
        const juce::Point<float> sun (m.getRight() - 64, m.getBottom() - 50);
        g.setColour (Colour (0xfffff1d6).withAlpha (monOn ? 0.95f : 0.55f));
        const juce::Rectangle<float> sb (sun.x - 34, sun.y - 34, 68, 68);
        if (sb != sunBox)
        {
            sunHalf.clear();
            sunHalf.addPieSegment (sb.getX(), sb.getY(), sb.getWidth(), sb.getHeight(), -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, 0.f);
            sunBox = sb;
        }
        g.fillPath (sunHalf);
        // ulleres de sol
        g.setColour (col::dawnInk.withAlpha (0.85f));
        g.fillRoundedRectangle (sun.x - 22, sun.y - 20, 18, 10, 4.f);
        g.fillRoundedRectangle (sun.x + 4, sun.y - 20, 18, 10, 4.f);
        g.fillRect (sun.x - 4, sun.y - 17, 8.f, 2.f);
        g.setColour (col::dawnInk.withAlpha (0.35f));
        for (int i = 0; i < 3; ++i) g.fillRect (m.getRight() - 120 + i * 6.f, sun.y + 2 + i * 7.f, 104.f - i * 12.f, 2.f);
        g.setColour (col::dawnInk);
        g.setFont (fonts::serif (16.f, true));
        g.drawFittedText (trS (lang, S::dillunsText), juce::Rectangle<int> ((int) m.getX() + 186, (int) m.getY() + 80, (int) m.getWidth() - 200, 60),
                          juce::Justification::topLeft, 3);
    }

    // peu
    g.setColour (col::dim);
    g.setFont (fonts::ui (11.f));
    g.drawText (trS (lang, S::credits), b.withTrimmedLeft (20).removeFromBottom (24), juce::Justification::centredLeft);
}

void BacallaEditor::paintOverChildren (Graphics& g)
{
    { juce::Button* lb[] = { &langBtn[0], &langBtn[1], &langBtn[2] }; champin::card::paintLangDots (g, lb, 3, look.pal); }
    // De dilluns al matí, tot queda una mica rentat pel sol
    if (monOn)
    {
        auto b = getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient (col::dawn1.withAlpha (0.07f), b.getRight(), b.getBottom(), col::dawn2.withAlpha (0.03f), 0, 0, true));
        g.fillAll();
    }
}

void BacallaEditor::timerCallback()
{
    const bool mon = proc.apvts.getRawParameterValue ("dilluns")->load() > 0.5f;
    const float hv = proc.apvts.getRawParameterValue ("hora")->load();
    if (mon != monOn || (double) hora.getProperties()["hval"] != (double) hv)
    {
        monOn = mon;
        hora.getProperties().set ("mon", mon);
        hora.getProperties().set ("hval", hv);
        hora.repaint();
        repaint (monCard); repaint();
    }
    const int riff = proc.uiRiff.load(), root = proc.uiRoot.load(), maj = proc.uiMajor.load();
    if (riff != shownRiff || root != shownRoot || maj != shownMajor)
    {
        shownRiff = riff; shownRoot = root; shownMajor = maj;
        repaint (rutaDisplay);
    }
    riffLeds.set (riff >= 0 ? proc.uiRiffStep.load() : -1, riff >= 0 ? proc.uiRiffLen.load() : 16, col::pink);
    if (proc.currentPreset() != shownPreset)
    {
        shownPreset = proc.currentPreset();
        presetBox.setSelectedId (shownPreset + 1, juce::dontSendNotification);
    }
    // els noms dels motors s'il·luminen segons el nivell
    static float lastLv[kNumEngines] {};
    for (int e = 0; e < kNumEngines; ++e)
    {
        const float lv = proc.apvts.getRawParameterValue (lvIds[e])->load();
        if (std::abs (lv - lastLv[e]) > 0.005f) { lastLv[e] = lv; repaint (engineCols[(size_t) e].withHeight (30)); }
    }
}
} // namespace bacalla
