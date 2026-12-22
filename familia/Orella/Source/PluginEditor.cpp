// ChampinAudio Orella — interfície
#include "PluginEditor.h"
#include "BinaryData.h"

namespace orella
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

    // Dibuix d'auricular: de diadema, de botó, o "cap"
    void drawHeadphone (Graphics& g, juce::Rectangle<float> r, int kind, Colour c)
    {
        const float s = std::min (r.getWidth(), r.getHeight());
        auto b = juce::Rectangle<float> (s, s).withCentre (r.getCentre());
        g.setColour (c);
        if (kind == 0)
        {
            juce::Path band;
            band.addCentredArc (b.getCentreX(), b.getCentreY() + s * 0.06f, s * 0.36f, s * 0.38f, 0.f,
                                -juce::MathConstants<float>::halfPi * 1.05f, juce::MathConstants<float>::halfPi * 1.05f, true);
            g.strokePath (band, juce::PathStrokeType (s * 0.075f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            const float cw = s * 0.2f, ch = s * 0.34f, cy = b.getCentreY() + s * 0.18f;
            g.fillRoundedRectangle (juce::Rectangle<float> (cw, ch).withCentre ({ b.getCentreX() - s * 0.36f, cy }), cw * 0.45f);
            g.fillRoundedRectangle (juce::Rectangle<float> (cw, ch).withCentre ({ b.getCentreX() + s * 0.36f, cy }), cw * 0.45f);
        }
        else if (kind == 1)
        {
            for (int side = -1; side <= 1; side += 2)
            {
                const juce::Point<float> c0 (b.getCentreX() + side * s * 0.2f, b.getCentreY() - s * 0.06f);
                g.fillEllipse (juce::Rectangle<float> (s * 0.3f, s * 0.3f).withCentre (c0));
                juce::Path stem;
                stem.addRoundedRectangle (c0.x - s * 0.045f, c0.y, s * 0.09f, s * 0.36f, s * 0.045f);
                g.fillPath (stem, juce::AffineTransform::rotation (side * 0.25f, c0.x, c0.y));
                g.setColour (juce::Colours::white.withAlpha (0.55f));
                g.fillEllipse (juce::Rectangle<float> (s * 0.1f, s * 0.1f).withCentre (c0.translated (-s * 0.04f, -s * 0.04f)));
                g.setColour (c);
            }
        }
        else
        {
            g.drawEllipse (b.reduced (s * 0.22f), s * 0.07f);
            g.drawLine (b.getX() + s * 0.32f, b.getBottom() - s * 0.32f, b.getRight() - s * 0.32f, b.getY() + s * 0.32f, s * 0.07f);
        }
    }
}

juce::Font fonts::serif (float h, bool italic) { return juce::Font (juce::FontOptions (italic ? serifItTf() : serifTf()).withHeight (h)); }
juce::Font fonts::ui (float h, bool bold)      { return juce::Font (juce::FontOptions (bold ? uiBoldTf() : uiTf()).withHeight (h)); }

// ===================================================================== Look
OrellaLook::OrellaLook() : champin::Look (champin::palettes::orella())
{
    setColour (juce::Slider::textBoxTextColourId, col::ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, col::ink);
    setColour (juce::TooltipWindow::backgroundColourId, col::ink);
    setColour (juce::TooltipWindow::textColourId, juce::Colours::white);
    setColour (juce::TooltipWindow::outlineColourId, juce::Colours::transparentBlack);
}

juce::Label* OrellaLook::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (fonts::ui (14.f, true));
    l->setColour (juce::Label::textColourId, col::ink);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    return l;
}

void OrellaLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    champin::Look::drawRotarySlider (g, x, y, w, h, pos, a0, a1, s); return;
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.f);
    const float r = std::min (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float alpha = s.isEnabled() ? 1.f : 0.35f;
    const float ringR = r * 0.92f, th = 3.2f;

    juce::Path track; track.addCentredArc (c.x, c.y, ringR, ringR, 0.f, a0, a1, true);
    g.setColour (col::line.withAlpha (alpha));
    g.strokePath (track, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float a = a0 + pos * (a1 - a0);
    const bool bip = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bip ? (a0 + a1) * 0.5f : a0;
    if (std::abs (a - from) > 0.002f)
    {
        juce::Path val; val.addCentredArc (c.x, c.y, ringR, ringR, 0.f, std::min (from, a), std::max (from, a), true);
        g.setGradientFill (juce::ColourGradient (col::accent.withAlpha (alpha), c.x - r, c.y, col::accent2.withAlpha (alpha), c.x + r, c.y, false));
        g.strokePath (val, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const float kr = r * 0.66f;
    auto knob = juce::Rectangle<float> (kr * 2, kr * 2).withCentre (c);
    { juce::Path sh; sh.addEllipse (knob); juce::DropShadow (col::shadow.withAlpha (0.20f * alpha), 10, { 0, 4 }).drawForPath (g, sh); }
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (alpha), c.x, knob.getY(), col::knobLo.withAlpha (alpha), c.x, knob.getBottom(), false));
    g.fillEllipse (knob);
    g.setColour (col::ink.withAlpha (0.08f * alpha)); g.drawEllipse (knob.reduced (0.5f), 1.f);
    const float r1 = kr * 0.28f, r2 = kr * 0.76f;
    g.setColour (col::ink.withAlpha (alpha));
    g.drawLine (c.x + r1 * std::sin (a), c.y - r1 * std::cos (a), c.x + r2 * std::sin (a), c.y - r2 * std::cos (a), 2.6f);
    g.setColour (col::accent.withAlpha (alpha));
    g.fillEllipse (juce::Rectangle<float> (6.5f, 6.5f).withCentre ({ c.x + ringR * std::sin (a), c.y - ringR * std::cos (a) }));
}

// Botons: interruptors en forma de píndola (amb "led" = interruptor amb bola), o píndoles simples
void OrellaLook::drawButtonBackground (Graphics& g, juce::Button& b, const Colour&, bool over, bool down)
{
    if (b.getProperties()["flat"]) return;
    auto r = b.getLocalBounds().toFloat().reduced (1.f);
    const bool on = b.getToggleState();
    const float rr = r.getHeight() * 0.5f;
    if (b.getProperties()["led"])
    {
        g.setColour (on ? col::accent.withAlpha (0.10f) : (over ? col::bg2.brighter (0.3f) : col::card));
        g.fillRoundedRectangle (r, rr);
        g.setColour (on ? col::accent.withAlpha (0.55f) : col::line);
        g.drawRoundedRectangle (r, rr, 1.f);
        // interruptor
        auto sw = juce::Rectangle<float> (30.f, 16.f).withCentre ({ r.getX() + 24.f, r.getCentreY() });
        g.setColour (on ? col::accent : col::line.darker (0.08f));
        g.fillRoundedRectangle (sw, 8.f);
        g.setColour (juce::Colours::white);
        g.fillEllipse (juce::Rectangle<float> (12.f, 12.f).withCentre ({ on ? sw.getRight() - 8.f : sw.getX() + 8.f, sw.getCentreY() }));
        return;
    }
    g.setColour (on ? col::ink : (over ? col::bg2 : col::card));
    g.fillRoundedRectangle (r, rr);
    g.setColour (on ? col::ink : col::line);
    g.drawRoundedRectangle (r, rr, 1.f);
    juce::ignoreUnused (down);
}

void OrellaLook::drawButtonText (Graphics& g, juce::TextButton& b, bool, bool)
{
    if (b.getProperties()["flat"]) { champin::Look::drawButtonText (g, b, false, false); return; }
    const bool on = b.getToggleState();
    const bool led = b.getProperties()["led"];
    g.setFont (fonts::ui (led ? 13.f : 12.5f, true));
    g.setColour (led ? (on ? col::ink : col::dim) : (on ? juce::Colours::white : col::ink));
    auto r = b.getLocalBounds();
    if (led) r.removeFromLeft (46);
    g.drawText (b.getButtonText(), r, led ? juce::Justification::centredLeft : juce::Justification::centred);
}

// ===================================================================== Targetes d'auricular
// 1.2: cinc targetes. Les quatre primeres són els auriculars propis i «Cap» (índexs 0–3);
// la cinquena, «Més models», obre un menú per marques amb els estàndards d'estudi (índex 4…).
HeadphoneCards::HeadphoneCards (juce::RangedAudioParameter& p)
    : att (p, [this] (float v) { selected = (int) std::lround (v); repaint(); })
{
    att.sendInitialUpdate();
}

juce::Rectangle<float> HeadphoneCards::cardRect (int slot) const
{
    const float gap = 12.f, w = (getWidth() - gap * (kSlots - 1)) / (float) kSlots;
    return { slot * (w + gap), 0.f, w, (float) getHeight() };
}

int HeadphoneCards::hit (juce::Point<float> p) const
{
    for (int i = 0; i < kSlots; ++i) if (cardRect (i).contains (p)) return i;
    return -1;
}

void HeadphoneCards::mouseMove (const juce::MouseEvent& e) { const int h = hit (e.position); if (h != hover) { hover = h; repaint(); } }
void HeadphoneCards::mouseExit (const juce::MouseEvent&)    { hover = -1; repaint(); }
void HeadphoneCards::mouseUp (const juce::MouseEvent& e)
{
    const int h = hit (e.position);
    if (h < 0) return;
    if (h < kMoreSlot) { choose (h); return; }
    showMenu();
}

void HeadphoneCards::choose (int index)
{
    att.setValueAsCompleteGesture ((float) index);
    selected = index;
    repaint();
}

void HeadphoneCards::showMenu()
{
    const auto& list = headphones();
    juce::PopupMenu menu;
    juce::StringArray brands; // per ordre d'aparició, encara que un model nou quedi al final de la llista
    for (int i = kFirstExtra; i < (int) list.size(); ++i) brands.addIfNotAlreadyThere (list[(size_t) i].brand);
    for (const auto& brand : brands)
    {
        juce::PopupMenu sub;
        bool hasSel = false;
        for (int i = kFirstExtra; i < (int) list.size(); ++i)
            if (brand == list[(size_t) i].brand) { sub.addItem (i + 1, modelName (i), true, i == selected); hasSel |= i == selected; }
        menu.addSubMenu (brand, sub, true, nullptr, hasSel);
    }
    juce::Component::SafePointer<HeadphoneCards> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this)
                            .withTargetScreenArea (localAreaToGlobal (cardRect (kMoreSlot).toNearestInt()))
                            .withMinimumWidth (220),
                        [safe] (int r) { if (safe != nullptr && r > 0) safe->choose (r - 1); });
}

juce::String HeadphoneCards::modelName (int index)
{
    const auto& hp = headphones()[(size_t) index];
    const juce::String name (hp.name), brand (hp.brand);
    if (brand.isNotEmpty() && name.startsWith (brand + " ")) return name.fromFirstOccurrenceOf (brand + " ", false, false);
    return name;
}

void HeadphoneCards::paint (Graphics& g)
{
    const auto& list = headphones();
    const int selSlot = selected >= kFirstExtra ? kMoreSlot : selected;
    for (int slot = 0; slot < kSlots; ++slot)
    {
        auto r = cardRect (slot).reduced (0.5f);
        const bool sel = slot == selSlot, hov = slot == hover;
        { juce::Path sh; sh.addRoundedRectangle (r, 14.f); juce::DropShadow (col::shadow.withAlpha (sel ? 0.16f : 0.07f), sel ? 18 : 12, { 0, 4 }).drawForPath (g, sh); }
        g.setColour (sel ? col::selFill : (hov ? col::hovFill : col::card));
        g.fillRoundedRectangle (r, 14.f);
        g.setColour (sel ? col::accent : col::line);
        g.drawRoundedRectangle (r, 14.f, sel ? 2.f : 1.f);

        const bool more = slot == kMoreSlot;
        const int idx = more ? (selected >= kFirstExtra ? selected : -1) : slot;
        const bool none = ! more && list[(size_t) slot].numBands == 0;
        const int kind = none ? 2 : (idx >= 0 && list[(size_t) idx].inEar ? 1 : 0);

        auto icon = juce::Rectangle<float> (r.getX() + 10, r.getY() + 14, 38, r.getHeight() - 28);
        g.setColour (sel ? col::accent.withAlpha (0.10f) : col::bg);
        g.fillEllipse (juce::Rectangle<float> (40, 40).withCentre (icon.getCentre()));
        drawHeadphone (g, icon.reduced (7.f), kind, sel ? col::accent : (none || (more && idx < 0) ? col::dim : col::ink));

        auto t = r.withTrimmedLeft (54).reduced (4, 14);
        juce::String name, line1, line2;
        if (more && idx < 0)
        {
            name  = trS (lang, S::moreModels);
            line1 = trS (lang, S::moreSub);
            line2 = juce::String ((int) list.size() - kFirstExtra) + (lang == 2 ? " models" : (lang == 1 ? " modelos" : " models"));
        }
        else if (more)
        {
            name  = modelName (idx);
            line1 = list[(size_t) idx].brand;
            line2 = trS (lang, S::measuredBy) + " " + list[(size_t) idx].source;
        }
        else if (none)
        {
            name = trS (lang, S::hpNone).upToFirstOccurrenceOf (" (", false, false);
            auto sub = trS (lang, S::hpNone).fromFirstOccurrenceOf ("(", false, false).upToFirstOccurrenceOf (")", false, false);
            line1 = sub.substring (0, 1).toUpperCase() + sub.substring (1);
        }
        else
        {
            const auto& hp = list[(size_t) slot];
            name = slot == 1 ? juce::String ("Slate VSX") : juce::String (hp.name);
            line1 = trS (lang, hp.inEar ? S::inEar : S::overEar);
            line2 = trS (lang, S::measuredBy) + " " + hp.source;
        }
        g.setColour (col::ink);
        g.setFont (fonts::ui (14.f, true));
        g.drawFittedText (name, t.removeFromTop (38).toNearestInt(), juce::Justification::bottomLeft, 2, 0.85f);
        t.removeFromTop (4);
        g.setColour (col::dim);
        g.setFont (fonts::ui (11.f));
        if (line1.isNotEmpty()) g.drawFittedText (line1, t.removeFromTop (15).toNearestInt(), juce::Justification::topLeft, 1, 0.75f);
        if (line2.isNotEmpty()) g.drawFittedText (line2, t.removeFromTop (15).toNearestInt(), juce::Justification::topLeft, 1, 0.75f);

        if (more)
        {   // fletxa del menú
            const juce::Point<float> c (r.getRight() - 16, r.getBottom() - 16);
            juce::Path ch; ch.startNewSubPath (c.x - 4, c.y - 2); ch.lineTo (c.x, c.y + 2); ch.lineTo (c.x + 4, c.y - 2);
            g.setColour (sel || hov ? col::accent : col::dim);
            g.strokePath (ch, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        if (sel)
        {
            const juce::Point<float> c (r.getRight() - 16, r.getY() + 16);
            g.setColour (col::accent); g.fillEllipse (juce::Rectangle<float> (16, 16).withCentre (c));
            juce::Path tick; tick.startNewSubPath (c.x - 4, c.y); tick.lineTo (c.x - 1, c.y + 3); tick.lineTo (c.x + 4.5f, c.y - 3.5f);
            g.setColour (juce::Colours::white); g.strokePath (tick, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
}

// ===================================================================== Objectiu
TargetSwitch::TargetSwitch (juce::RangedAudioParameter& p)
    : att (p, [this] (float v) { value = (int) std::lround (v); repaint(); })
{
    att.sendInitialUpdate();
}

void TargetSwitch::mouseUp (const juce::MouseEvent& e)
{
    const int v = e.position.x < getWidth() * 0.5f ? 0 : 1;
    att.setValueAsCompleteGesture ((float) v); value = v; repaint();
}

void TargetSwitch::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const float rr = r.getHeight() * 0.5f;
    g.setColour (col::bg2); g.fillRoundedRectangle (r, rr);
    auto half = r.withWidth (r.getWidth() * 0.5f).reduced (3.f);
    if (value == 1) half = half.withX (r.getCentreX() + 3.f - 0.f);
    { juce::Path sh; sh.addRoundedRectangle (half, half.getHeight() * 0.5f); juce::DropShadow (col::shadow.withAlpha (0.15f), 6, { 0, 2 }).drawForPath (g, sh); }
    g.setColour (col::card); g.fillRoundedRectangle (half, half.getHeight() * 0.5f);
    const S keys[2] = { S::tHarman, S::tStudio };
    for (int i = 0; i < 2; ++i)
    {
        auto t = r.withWidth (r.getWidth() * 0.5f).withX (r.getX() + i * r.getWidth() * 0.5f);
        g.setColour (i == value ? col::ink : col::dim);
        g.setFont (fonts::ui (13.5f, i == value));
        g.drawText (trS (lang, keys[i]), t, juce::Justification::centred);
        if (i == value) { g.setColour (col::accent); g.fillEllipse (juce::Rectangle<float> (6, 6).withCentre ({ t.getCentreX() - 34.f, t.getCentreY() })); }
    }
    setTooltip (trS (lang, S::tipHarman) + "\n" + trS (lang, S::tipStudio));
}

// ===================================================================== Corba
CurveView::CurveView (OrellaProcessor& p) : proc (p)
{
    window.resize ((size_t) kFft);
    for (int i = 0; i < kFft; ++i)
        window[(size_t) i] = 0.5f - 0.5f * std::cos (2.f * juce::MathConstants<float>::pi * i / (kFft - 1));
    work.resize ((size_t) kFft * 2);
    spec.fill (-120.f);
    setOpaque (false);
}

float CurveView::xFor (float f, float w)
{
    return w * (float) (std::log (f / 20.0) / std::log (1000.0)); // 20 Hz – 20 kHz
}

void CurveView::setSettings (const Settings& s, bool hasHeadphone)
{
    Settings full = s; full.amount = 1.0; full.bassDb = 0; full.trebleDb = 0;
    showRaw = hasHeadphone;
    for (int i = 0; i < kPoints; ++i)
    {
        const double f = 20.0 * std::pow (1000.0, i / (double) (kPoints - 1));
        corr[(size_t) i] = (float) responseDb (s, f);
        rawResp[(size_t) i] = hasHeadphone ? (float) -responseDb (full, f) : 0.f;
    }
    repaint();
}

void CurveView::updateSpectrum()
{
    const int w = proc.scopeWrite.load (std::memory_order_acquire);
    float peak = 0;
    for (int i = 0; i < kFft; ++i)
    {
        const float v = proc.scope[(size_t) ((w - kFft + i) & (OrellaProcessor::kScopeSize - 1))];
        peak = std::max (peak, std::abs (v));
        work[(size_t) i] = v * window[(size_t) i];
    }
    std::fill (work.begin() + kFft, work.end(), 0.f);
    fft.performFrequencyOnlyForwardTransform (work.data());

    const double fs = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    const float norm = 2.f / (kFft * 0.5f);
    std::array<float, kPoints> raw {};
    for (int i = 0; i < kPoints; ++i)
    {
        const double f = 20.0 * std::pow (1000.0, i / (double) (kPoints - 1));
        // agafa el màxim dels bins que cauen en aquest punt (suavitza els aguts)
        const double f2 = 20.0 * std::pow (1000.0, (i + 1) / (double) (kPoints - 1));
        int b0 = (int) std::floor (f / fs * kFft), b1 = (int) std::ceil (f2 / fs * kFft);
        b0 = juce::jlimit (1, kFft / 2 - 1, b0); b1 = juce::jlimit (b0 + 1, kFft / 2, b1);
        float m = 0;
        for (int b = b0; b < b1; ++b) m = std::max (m, work[(size_t) b]);
        raw[(size_t) i] = juce::Decibels::gainToDecibels (m * norm, -120.f) + 4.5f * std::log2 ((float) f / 1000.f); // pendent +4,5 dB/oct
    }
    // suavitzat entre punts veïns perquè no es vegi nerviós
    for (int pass = 0; pass < 3; ++pass)
    {
        auto tmp = raw;
        for (int i = 1; i < kPoints - 1; ++i)
            raw[(size_t) i] = 0.25f * tmp[(size_t) i - 1] + 0.5f * tmp[(size_t) i] + 0.25f * tmp[(size_t) i + 1];
    }
    bool any = false;
    for (int i = 0; i < kPoints; ++i)
    {
        const float db = raw[(size_t) i];
        float& s = spec[(size_t) i];
        if (s <= -119.f) s = db;
        else s = db > s ? s + (db - s) * 0.6f : s + (db - s) * 0.12f;
        if (s > -100.f) any = true;
    }
    specActive = any && peak > 1e-5f;
    repaint();
}

void CurveView::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    auto plot = b.withTrimmedLeft (36).withTrimmedRight (14).withTrimmedTop (22).withTrimmedBottom (20);
    const float range = 12.f;
    auto yFor = [&] (float db) { return plot.getCentreY() - db / range * plot.getHeight() * 0.5f; };
    auto xAt = [&] (float f) { return plot.getX() + xFor (f, plot.getWidth()); };

    // zones
    struct Zone { float f0, f1; S key; };
    const Zone zones[] = { { 20, 60, S::bandSub }, { 60, 250, S::bandLow }, { 250, 4000, S::bandMid }, { 4000, 20000, S::bandHigh } };
    for (int i = 0; i < 4; ++i)
    {
        const float x0 = xAt (zones[i].f0), x1 = xAt (zones[i].f1);
        if (i % 2 == 1) { g.setColour (col::bg.withAlpha (0.7f)); g.fillRect (juce::Rectangle<float> (x0, plot.getY(), x1 - x0, plot.getHeight())); }
        g.setColour (col::dim.withAlpha (0.8f));
        drawTracked (g, trS (lang, zones[i].key), { x0, b.getY() + 3, x1 - x0, 14 }, fonts::ui (9.5f, true), 0.25f, juce::Justification::centred);
    }
    // graella
    for (float db : { -12.f, -6.f, 0.f, 6.f, 12.f })
    {
        const float y = yFor (db);
        g.setColour (db == 0 ? col::ink.withAlpha (0.22f) : col::ink.withAlpha (0.06f));
        g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
        g.setColour (col::dim);
        g.setFont (fonts::ui (10.5f));
        g.drawText ((db > 0 ? "+" : "") + juce::String ((int) db), (int) b.getX(), (int) y - 7, 28, 14, juce::Justification::centredRight);
    }
    for (float f : { 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f })
    {
        const float x = xAt (f);
        g.setColour (col::ink.withAlpha (0.05f));
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        g.setColour (col::dim);
        g.setFont (fonts::ui (10.5f));
        const juce::String t = f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f);
        g.drawText (t, (int) x - 20, (int) plot.getBottom() + 4, 40, 14, juce::Justification::centred);
    }

    auto pathOf = [&] (const std::array<float, kPoints>& d, float lo, float hi, std::function<float (float)> y)
    {
        juce::Path p;
        for (int i = 0; i < kPoints; ++i)
        {
            const float x = plot.getX() + plot.getWidth() * i / (float) (kPoints - 1);
            const float yy = y (juce::jlimit (lo, hi, d[(size_t) i]));
            if (i == 0) p.startNewSubPath (x, yy); else p.lineTo (x, yy);
        }
        return p;
    };

    if (specActive)
    {
        auto ySpec = [&] (float db) { return plot.getY() + (-db / 72.f) * plot.getHeight(); };
        auto sp = pathOf (spec, -72.f, 0.f, ySpec);
        juce::Path fill (sp);
        fill.lineTo (plot.getRight(), plot.getBottom()); fill.lineTo (plot.getX(), plot.getBottom()); fill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (col::live.withAlpha (0.20f), 0, plot.getY(), col::live.withAlpha (0.03f), 0, plot.getBottom(), false));
        g.fillPath (fill);
        g.setColour (col::live.withAlpha (0.45f));
        g.strokePath (sp, juce::PathStrokeType (1.f));
    }
    if (showRaw)
    {
        juce::Path dashed; const float dashes[] = { 5.f, 4.f };
        juce::PathStrokeType (1.6f).createDashedStroke (dashed, pathOf (rawResp, -range, range, yFor), dashes, 2);
        g.setColour (col::raw); g.fillPath (dashed);
    }
    auto pc = pathOf (corr, -range, range, yFor);
    {
        juce::Path fill (pc);
        fill.lineTo (plot.getRight(), yFor (0)); fill.lineTo (plot.getX(), yFor (0)); fill.closeSubPath();
        g.setColour (col::accent.withAlpha (0.10f));
        g.fillPath (fill);
    }
    g.setColour (juce::Colours::white);
    g.strokePath (pc, juce::PathStrokeType (6.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setGradientFill (juce::ColourGradient (col::accent, plot.getX(), 0, col::accent2, plot.getRight(), 0, false));
    g.strokePath (pc, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// ===================================================================== Editor
OrellaEditor::OrellaEditor (OrellaProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      cards (*p.apvts.getParameter ("hp")), targetSw (*p.apvts.getParameter ("target")), curve (p)
{
    setLookAndFeel (&look);
    lang = proc.getLanguage();

    addAndMakeVisible (cards);
    addAndMakeVisible (targetSw);
    noteLabel.setFont (fonts::ui (12.5f));
    noteLabel.setColour (juce::Label::textColourId, col::dim);
    noteLabel.setJustificationType (juce::Justification::centredLeft);
    noteLabel.setMinimumHorizontalScale (0.9f);
    addAndMakeVisible (noteLabel);
    addAndMakeVisible (curve);

    setupKnob (amountKnob, amountLbl);
    setupKnob (bassKnob, bassLbl);
    setupKnob (trebleKnob, trebleLbl);
    setupKnob (xfeedKnob, xfeedLbl);
    amountKnob.setTextValueSuffix (" %");
    xfeedKnob.setTextValueSuffix (" %");
    bassKnob.setTextValueSuffix (" dB");
    trebleKnob.setTextValueSuffix (" dB");
    bassKnob.setDoubleClickReturnValue (true, 0.0);
    trebleKnob.setDoubleClickReturnValue (true, 0.0);
    amountKnob.setDoubleClickReturnValue (true, 100.0);
    xfeedKnob.setDoubleClickReturnValue (true, 30.0);

    for (auto* b : { &matchBtn, &monoBtn, &bypassBtn, &renderBtn })
    {
        b->setClickingTogglesState (true);
        b->getProperties().set ("led", true);
        addAndMakeVisible (*b);
    }
    const char* langs[] = { "CA", "ES", "EN" };
    for (int i = 0; i < 3; ++i)
    {
        langBtn[i].setButtonText (langs[i]);
        langBtn[i].setClickingTogglesState (false);
        langBtn[i].getProperties().set ("flat", true);
        langBtn[i].onClick = [this, i] { lang = i; proc.setLanguage (i); applyLanguage(); };
        addAndMakeVisible (langBtn[i]);
    }

    auto& s = proc.apvts;
    amountAtt = std::make_unique<SA> (s, "amount", amountKnob);
    bassAtt   = std::make_unique<SA> (s, "bass", bassKnob);
    trebleAtt = std::make_unique<SA> (s, "treble", trebleKnob);
    xfeedAtt  = std::make_unique<SA> (s, "xfeed", xfeedKnob);
    matchAtt  = std::make_unique<BA> (s, "match", matchBtn);
    monoAtt   = std::make_unique<BA> (s, "mono", monoBtn);
    bypassAtt = std::make_unique<BA> (s, "bypass", bypassBtn);
    renderAtt = std::make_unique<BA> (s, "renderBypass", renderBtn);

    applyLanguage();
    setSize (860, 584);
    startTimerHz (30);
    timerCallback();
}

OrellaEditor::~OrellaEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void OrellaEditor::setupKnob (juce::Slider& k, juce::Label& l)
{
    k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    k.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (k);
    l.setJustificationType (juce::Justification::centred);
    l.setFont (fonts::ui (13.f, true));
    l.setColour (juce::Label::textColourId, col::ink);
    addAndMakeVisible (l);
}

void OrellaEditor::applyLanguage()
{
    curve.lang = lang; cards.lang = lang; targetSw.lang = lang;
    amountLbl.setText (trS (lang, S::amount), juce::dontSendNotification);
    bassLbl.setText (trS (lang, S::bass), juce::dontSendNotification);
    trebleLbl.setText (trS (lang, S::treble), juce::dontSendNotification);
    xfeedLbl.setText (trS (lang, S::xfeed), juce::dontSendNotification);
    amountKnob.setTooltip (trS (lang, S::tipAmount));
    bassKnob.setTooltip (trS (lang, S::tipBass));
    trebleKnob.setTooltip (trS (lang, S::tipTreble));
    xfeedKnob.setTooltip (trS (lang, S::tipXfeed));
    matchBtn.setButtonText (trS (lang, S::match));
    monoBtn.setButtonText (trS (lang, S::mono));
    bypassBtn.setButtonText (trS (lang, S::bypass));
    renderBtn.setButtonText (trS (lang, S::renderBypass));
    matchBtn.setTooltip (trS (lang, S::tipMatch));
    renderBtn.setTooltip (trS (lang, S::tipRender));
    for (int i = 0; i < 3; ++i) langBtn[i].setToggleState (i == lang, juce::dontSendNotification);
    lastSettings.headphone = -1;
    cards.repaint(); targetSw.repaint(); curve.repaint();
    timerCallback();
    repaint();
}

void OrellaEditor::timerCallback()
{
    const auto s = proc.currentSettings();
    const bool m = proc.levelMatchOn();
    if (s.headphone != lastSettings.headphone || s.amount != lastSettings.amount || s.target != lastSettings.target
        || s.bassDb != lastSettings.bassDb || s.trebleDb != lastSettings.trebleDb || m != lastMatch)
    {
        const auto& list = headphones();
        const int h = juce::jlimit (0, (int) list.size() - 1, s.headphone);
        const bool hasHp = list[(size_t) h].numBands > 0;
        noteLabel.setText (trS (lang, (S) ((int) S::note0 + list[(size_t) h].noteKey)) + "  "
                           + trS (lang, s.target == 1 ? S::tipStudio : S::tipHarman), juce::dontSendNotification);
        amountKnob.setEnabled (hasHp);
        targetSw.setEnabled (hasHp);
        targetSw.setAlpha (hasHp ? 1.f : 0.45f);
        curve.setSettings (s, hasHp);
        shownGain = outputGainDb (s, m);
        lastSettings = s; lastMatch = m;
        repaint (statusArea);
    }
    curve.updateSpectrum();
    const bool lim = proc.limiting.load();
    if (lim != limitingShown) { limitingShown = lim; repaint (statusArea); }
}

void OrellaEditor::drawCard (Graphics& g, juce::Rectangle<int> r)
{
    auto f = r.toFloat();
    { juce::Path sh; sh.addRoundedRectangle (f, 16.f); juce::DropShadow (col::shadow.withAlpha (0.07f), 22, { 0, 6 }).drawForPath (g, sh); }
    g.setColour (col::card); g.fillRoundedRectangle (f, 16.f);
    g.setColour (col::line); g.drawRoundedRectangle (f.reduced (0.5f), 16.f, 1.f);
}

// Segell: una orella estilitzada dins d'un cercle de corall
void OrellaEditor::drawLogo (Graphics& g, juce::Point<float> c, float r)
{
    g.setGradientFill (juce::ColourGradient (col::accent2, c.x - r, c.y - r, col::accent, c.x + r, c.y + r, false));
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    juce::Path ear;
    ear.startNewSubPath (c.x - r * 0.28f, c.y + r * 0.42f);
    ear.cubicTo (c.x - r * 0.05f, c.y + r * 0.62f, c.x + r * 0.30f, c.y + r * 0.30f, c.x + r * 0.30f, c.y - r * 0.05f);
    ear.cubicTo (c.x + r * 0.30f, c.y - r * 0.50f, c.x - r * 0.40f, c.y - r * 0.58f, c.x - r * 0.40f, c.y - r * 0.08f);
    juce::Path inner;
    inner.startNewSubPath (c.x - r * 0.14f, c.y + r * 0.10f);
    inner.cubicTo (c.x - r * 0.18f, c.y - r * 0.22f, c.x + r * 0.12f, c.y - r * 0.26f, c.x + r * 0.10f, c.y + r * 0.02f);
    g.setColour (juce::Colours::white);
    g.strokePath (ear, juce::PathStrokeType (r * 0.13f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.strokePath (inner, juce::PathStrokeType (r * 0.10f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void OrellaEditor::paint (Graphics& g)
{
    auto b = getLocalBounds();
    g.setGradientFill (juce::ColourGradient (col::bg, 0, 0, col::bg2, 0, (float) b.getHeight(), false));
    g.fillAll();
    // capçalera
    g.setColour (col::ink);
    const juce::Font tf = fonts::serif (44.f);
    g.setFont (tf);
    g.drawText ("orella", 24, 8, 160, 56, juce::Justification::centredLeft);
    const float tw = juce::GlyphArrangement::getStringWidth (tf, "orella");
    g.setColour (col::accent);
    g.fillEllipse (24 + tw + 2, 42, 8, 8);
    const float sx = 24 + tw + 26;
    g.setColour (col::ink.withAlpha (0.12f)); g.fillRect (sx - 12, 20.f, 1.f, 30.f);
    g.setColour (col::ink);
    g.setFont (fonts::serif (17.f, true));
    g.drawText (trS (lang, S::subtitle), juce::Rectangle<float> (sx, 14, 360, 22), juce::Justification::centredLeft);
    g.setColour (col::dim);
    drawTracked (g, juce::String::fromUTF8 (u8"CHAMPINAUDIO  ·  DANI TEJEDOR"), { sx + 1, 36, 360, 14 }, fonts::ui (10.f, true), 0.28f, juce::Justification::centredLeft);

    // objectiu
    g.setColour (col::dim);
    drawTracked (g, trS (lang, S::target).toUpperCase(), { 22.f, 194.f, 80.f, 14.f }, fonts::ui (10.f, true), 0.25f, juce::Justification::centredLeft);

    drawCard (g, curveCard);
    drawCard (g, ctrlCard);
    // títol i llegenda de la corba
    {
        auto t = curveCard.reduced (18, 12).removeFromTop (16).toFloat();
        g.setColour (col::ink);
        drawTracked (g, trS (lang, S::curve), t, fonts::ui (10.5f, true), 0.25f, juce::Justification::centredLeft);
        struct L { Colour c; S key; int style; };
        const L leg[] = { { col::accent, S::legCorr, 0 }, { col::raw, S::legRaw, 1 }, { col::live, S::legLive, 2 } };
        float x = t.getRight();
        g.setFont (fonts::ui (11.5f));
        for (int i = 2; i >= 0; --i)
        {
            const auto s = trS (lang, leg[i].key);
            const float w = juce::GlyphArrangement::getStringWidth (fonts::ui (11.5f), s) + 34;
            x -= w;
            auto lr = juce::Rectangle<float> (x, t.getY(), w, t.getHeight());
            g.setColour (leg[i].c);
            if (leg[i].style == 0) g.fillRoundedRectangle (lr.getX(), lr.getCentreY() - 1.5f, 18, 3, 1.5f);
            else if (leg[i].style == 1) for (int k = 0; k < 3; ++k) g.fillRect (lr.getX() + k * 7.f, lr.getCentreY() - 1, 4.f, 2.f);
            else { g.setColour (leg[i].c.withAlpha (0.4f)); g.fillRoundedRectangle (lr.getX(), lr.getCentreY() - 5, 18, 10, 3); }
            g.setColour (col::dim);
            g.drawText (s, lr.withTrimmedLeft (24), juce::Justification::centredLeft);
            x -= 14;
        }
    }
    // estat de sortida
    {
        auto st = statusArea.toFloat();
        g.setFont (fonts::ui (12.f));
        g.setColour (col::dim);
        const juce::String txt = trS (lang, S::gainOut) + "  " + (shownGain >= 0 ? "+" : "") + juce::String (shownGain, 1) + " dB";
        g.drawText (txt, st, juce::Justification::centredRight);
        if (limitingShown)
        {
            auto chip = juce::Rectangle<float> (86, 20).withCentre ({ st.getX() + 50, st.getCentreY() });
            g.setColour (col::bad); g.fillRoundedRectangle (chip, 10);
            g.setColour (juce::Colours::white);
            drawTracked (g, trS (lang, S::limiting), chip, fonts::ui (10.f, true), 0.2f, juce::Justification::centred);
        }
    }
    // peu
    g.setColour (col::dim);
    g.setFont (fonts::ui (11.f));
    g.drawText (trS (lang, S::credits), b.withTrimmedLeft (22).removeFromBottom (24), juce::Justification::centredLeft);
    g.drawText (juce::String::fromUTF8 (u8"ChampinAudio Devices · Orella 1.1"), b.withTrimmedRight (22).removeFromBottom (24), juce::Justification::centredRight);
}

void OrellaEditor::resized()
{
    for (int i = 0; i < 3; ++i) langBtn[i].setBounds (getWidth() - 24 - (3 - i) * 50 + 6, 20, 44, 30);
    cards.setBounds (20, 78, getWidth() - 40, 100);
    targetSw.setBounds (90, 186, 220, 32);
    noteLabel.setBounds (324, 184, getWidth() - 344, 36);
    curveCard = { 20, 230, getWidth() - 40, 200 };
    curve.setBounds (curveCard.reduced (14, 10).withTrimmedTop (22));
    ctrlCard = { 20, 444, getWidth() - 40, 112 };
    auto c = ctrlCard.reduced (16, 10);
    auto knobs = c.removeFromLeft (440);
    juce::Slider* ks[] = { &amountKnob, &bassKnob, &trebleKnob, &xfeedKnob };
    juce::Label* ls[] = { &amountLbl, &bassLbl, &trebleLbl, &xfeedLbl };
    const int kw = knobs.getWidth() / 4;
    for (int i = 0; i < 4; ++i)
    {
        auto k = knobs.removeFromLeft (kw);
        ls[i]->setBounds (k.removeFromTop (16));
        ks[i]->setBounds (k.reduced (8, 0));
    }
    c.removeFromLeft (16);
    auto rows = c;
    statusArea = rows.removeFromBottom (20);
    auto r1 = rows.removeFromTop (rows.getHeight() / 2).reduced (0, 4);
    auto r2 = rows.reduced (0, 4);
    matchBtn.setBounds (r1.removeFromLeft (r1.getWidth() / 2).reduced (4, 0));
    monoBtn.setBounds (r1.reduced (4, 0));
    renderBtn.setBounds (r2.removeFromLeft (r2.getWidth() / 2).reduced (4, 0));
    bypassBtn.setBounds (r2.reduced (4, 0));
}
} // namespace orella
