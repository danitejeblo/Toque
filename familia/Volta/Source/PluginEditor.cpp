#include "PluginEditor.h"
#include "BinaryData.h"

using namespace volta;

// ═════════════════════════════════ tipografia ═════════════════════════════════
juce::Font volta::serif (float h, bool bold, bool italic)
{
    // Rètols grans: DM Serif Display (incrustada). Text petit: una serif de lectura del sistema.
    static auto dmR = juce::Typeface::createSystemTypefaceFor (BinaryData::DMSerifDisplayRegular_ttf, (size_t) BinaryData::DMSerifDisplayRegular_ttfSize);
    static auto dmI = juce::Typeface::createSystemTypefaceFor (BinaryData::DMSerifDisplayItalic_ttf, (size_t) BinaryData::DMSerifDisplayItalic_ttfSize);
    if (h >= 17.0f) return juce::Font (juce::FontOptions (italic ? dmI : dmR).withHeight (h));
    int style = juce::Font::plain;
    if (bold)   style |= juce::Font::bold;
    if (italic) style |= juce::Font::italic;
    static const juce::String family = []
    {
        const auto names = juce::Font::findAllTypefaceNames();
        for (auto* n : { "Georgia", "Baskerville", "Palatino", "Times New Roman", "DejaVu Serif" })
            if (names.contains (n)) return juce::String (n);
        return juce::Font::getDefaultSerifFontName();
    }();
    return juce::Font (juce::FontOptions (family, h, style));
}

juce::Font volta::sans (float h, bool bold)
{
    static auto r = juce::Typeface::createSystemTypefaceFor (BinaryData::FiraSansRegular_ttf, (size_t) BinaryData::FiraSansRegular_ttfSize);
    static auto b = juce::Typeface::createSystemTypefaceFor (BinaryData::FiraSansSemiBold_ttf, (size_t) BinaryData::FiraSansSemiBold_ttfSize);
    return juce::Font (juce::FontOptions (bold ? b : r).withHeight (h));
}

// ═════════════════════════════════ LookAndFeel ═════════════════════════════════
VoltaLookAndFeel::VoltaLookAndFeel() : champin::Look (champin::palettes::volta())
{
    setColour (juce::Slider::textBoxTextColourId, col::ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, col::gold.withAlpha (0.5f));
    setColour (juce::Label::textColourId, col::ink);
    setColour (juce::ComboBox::textColourId, col::ink);
    setColour (juce::ComboBox::backgroundColourId, col::paper);
    setColour (juce::ComboBox::outlineColourId, col::inkSoft.withAlpha (0.45f));
    setColour (juce::ComboBox::arrowColourId, col::bakelite);
    setColour (juce::PopupMenu::backgroundColourId, col::paper);
    setColour (juce::PopupMenu::textColourId, col::ink);
    setColour (juce::PopupMenu::headerTextColourId, col::orange);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::bakelite);
    setColour (juce::PopupMenu::highlightedTextColourId, col::ivory);
    setColour (juce::TextButton::buttonColourId, col::paper);
    setColour (juce::TextButton::buttonOnColourId, col::orange);
    setColour (juce::TextButton::textColourOffId, col::ink);
    setColour (juce::TextButton::textColourOnId, col::paper);
    setColour (juce::TextButton::textColourOnId, col::ivory);
    setColour (juce::ToggleButton::textColourId, col::ink);
    setColour (juce::TextEditor::backgroundColourId, col::paper);
    setColour (juce::TextEditor::textColourId, col::ink);
    setColour (juce::CaretComponent::caretColourId, col::ink);
}

void VoltaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float a0, float a1, juce::Slider& s)
{
    // Pom de porcellana blanca amb un arc de cobalt: net, llegible i amb pes
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float r = std::min (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float alpha = s.isEnabled() ? 1.0f : 0.35f;
    const float ringR = r * 0.92f, th = 3.0f;

    juce::Path track; track.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, a0, a1, true);
    g.setColour (col::ivoryDk.withAlpha (alpha));
    g.strokePath (track, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float a = a0 + pos * (a1 - a0);
    const bool bip = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bip ? (a0 + a1) * 0.5f : a0;
    if (std::abs (a - from) > 0.002f)
    {
        juce::Path val; val.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, std::min (from, a), std::max (from, a), true);
        g.setColour (col::cobalt.withAlpha (alpha));
        g.strokePath (val, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // pom
    const float kr = r * 0.66f;
    auto knob = juce::Rectangle<float> (kr * 2, kr * 2).withCentre (c);
    { juce::Path sh; sh.addEllipse (knob); juce::DropShadow (col::cobaltDk.withAlpha (0.22f * alpha), 9, { 0, 3 }).drawForPath (g, sh); }
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (alpha), c.x, knob.getY(), juce::Colour (0xFFEDEAE3).withAlpha (alpha), c.x, knob.getBottom(), false));
    g.fillEllipse (knob);
    g.setColour (col::ink.withAlpha (0.10f * alpha)); g.drawEllipse (knob.reduced (0.5f), 1.0f);
    // indicador: una línia de tinta i el punt terracota a la punta
    const float r1 = kr * 0.30f, r2 = kr * 0.78f;
    g.setColour (col::ink.withAlpha (alpha));
    g.drawLine (c.x + r1 * std::sin (a), c.y - r1 * std::cos (a), c.x + r2 * std::sin (a), c.y - r2 * std::cos (a), 2.6f);
    g.setColour (col::orange.withAlpha (alpha));
    g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ c.x + ringR * std::sin (a), c.y - ringR * std::cos (a) }));
}

void VoltaLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto b = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    if (box.getName() == "sala")
    {
        // la sala és un títol, no un altre menú: sense caixa, només una línia fina i la fletxa
        if (box.isMouseOver (true)) { g.setColour (col::paper.withAlpha (0.7f)); g.fillRoundedRectangle (b, 8.0f); }
        g.setColour (col::inkSoft.withAlpha (0.25f));
        g.fillRect (b.getX() + 10.0f, b.getBottom() - 1.0f, b.getWidth() - 20.0f, 1.0f);
        juce::Path chev;
        const float tw = juce::GlyphArrangement::getStringWidth (getComboBoxFont (box), box.getText());
        const float ax = juce::jmin ((float) w - 16.0f, 10.0f + tw + 16.0f), ay = (float) h * 0.5f + 1.0f;
        chev.startNewSubPath (ax - 5.0f, ay - 2.5f); chev.lineTo (ax, ay + 2.5f); chev.lineTo (ax + 5.0f, ay - 2.5f);
        g.setColour (col::orange);
        g.strokePath (chev, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        return;
    }
    g.setColour (box.isEnabled() ? col::paper : col::ivoryDk);
    g.fillRoundedRectangle (b, 8.0f);
    g.setColour (col::inkSoft.withAlpha (box.isEnabled() ? 0.40f : 0.18f));
    g.drawRoundedRectangle (b, 8.0f, 1.0f);
    juce::Path chev;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    chev.startNewSubPath (ax - 4.5f, ay - 2.0f); chev.lineTo (ax, ay + 2.5f); chev.lineTo (ax + 4.5f, ay - 2.0f);
    g.setColour (col::orange);
    g.strokePath (chev, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void VoltaLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (box.getName() == "sala" ? 10 : 6, 1, box.getWidth() - 30, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void VoltaLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    // interruptor de palanca vintage
    auto r = b.getLocalBounds().toFloat();
    auto sw = r.removeFromLeft (34.0f).withSizeKeepingCentre (30.0f, 16.0f);
    g.setColour (col::bakelite);
    g.fillRoundedRectangle (sw, 8.0f);
    const bool on = b.getToggleState();
    auto knob = on ? sw.removeFromRight (16.0f) : sw.removeFromLeft (16.0f);
    g.setColour (on ? col::orange : col::ivoryDk);
    g.fillEllipse (knob.reduced (2.0f));
    g.setColour (col::ink);
    g.setFont (serif (13.0f));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (4), juce::Justification::centredLeft);
}

void VoltaLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hl, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    auto base = on ? col::orange : col::paper;
    if (hl) base = on ? base.brighter (0.12f) : base.darker (0.04f);
    if (down) base = base.darker (0.12f);
    g.setColour (base);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (on ? col::orange.darker (0.2f) : col::ink.withAlpha (hl ? 0.6f : 0.35f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
}

void VoltaLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& text)
{
    g.setColour (col::orange);
    g.setFont (serif (13.0f, true));
    g.drawFittedText (text.toUpperCase(), area.reduced (10, 0), juce::Justification::bottomLeft, 1);
}

// ═════════════════════════════════ VU ═════════════════════════════════
void VuMeter::setLevel (float db)
{
    const float target = juce::jlimit (-25.0f, 3.5f, db + 18.0f);   // -18 dBFS RMS = 0 VU
    needleDb += (target - needleDb) * 0.28f;
    repaint();
}

void VuMeter::paint (juce::Graphics& g)
{
    // VU modern: esfera blanca, escala de tinta, zona vermella de terracota, agulla de cobalt
    auto b = getLocalBounds().toFloat();
    auto face = b.reduced (1.0f);
    g.setColour (col::paper); g.fillRoundedRectangle (face, 12.0f);
    g.setColour (col::ink.withAlpha (0.12f)); g.drawRoundedRectangle (face.reduced (0.5f), 12.0f, 1.0f);

    const float rad = face.getWidth() * 0.50f;
    const juce::Point<float> pivot (face.getCentreX(), face.getY() + face.getHeight() * 0.30f + rad);
    const float maxA = 0.82f;
    auto posFor = [] (float vu) { const float a = std::pow (10.0f, vu / 20.0f); return (a - 0.1f) / (std::pow (10.0f, 3.0f / 20.0f) - 0.1f); };
    auto angleFor = [&] (float vu) { return -maxA + 2.0f * maxA * juce::jlimit (0.0f, 1.0f, posFor (vu)); };

    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (face.toNearestInt());
    juce::Path arc; arc.addCentredArc (pivot.x, pivot.y, rad, rad, 0.0f, angleFor (-20.0f), angleFor (0.0f), true);
    g.setColour (col::ink.withAlpha (0.8f)); g.strokePath (arc, juce::PathStrokeType (1.0f));
    juce::Path red; red.addCentredArc (pivot.x, pivot.y, rad, rad, 0.0f, angleFor (0.0f), angleFor (3.0f), true);
    g.setColour (col::orange); g.strokePath (red, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    const float marks[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
    g.setFont (sans (10.5f, true));
    for (float m : marks)
    {
        const float an = angleFor (m);
        const bool hot = m > 0.0f;
        g.setColour (hot ? col::orange : col::ink);
        g.drawLine (pivot.x + rad * std::sin (an), pivot.y - rad * std::cos (an), pivot.x + rad * 1.06f * std::sin (an), pivot.y - rad * 1.06f * std::cos (an), 1.2f);
        if (m == -7.0f || m == -2.0f) continue;
        const float rt = rad * 1.15f;
        const juce::String txt = m > 0 ? "+" + juce::String ((int) m) : juce::String ((int) m);
        g.setColour (hot ? col::orange : col::inkSoft);
        g.drawText (txt, juce::Rectangle<float> (pivot.x + rt * std::sin (an) - 13, pivot.y - rt * std::cos (an) - 7, 26, 14), juce::Justification::centred);
    }
    { juce::Font f = sans (10.0f, true); f.setExtraKerningFactor (0.3f); g.setFont (f); }
    g.setColour (col::inkSoft);
    g.drawText ("VU", juce::Rectangle<float> (face.getRight() - 54, face.getBottom() - 22, 40, 14), juce::Justification::centredRight);
    const float an = angleFor (needleDb);
    g.setColour (col::cobalt);
    g.drawLine (pivot.x, pivot.y, pivot.x + rad * 1.08f * std::sin (an), pivot.y - rad * 1.08f * std::cos (an), 2.0f);
}

juce::Rectangle<float> PlanView::roomRect() const
{
    const SpaceDef& sp = getSpaces()[(int) proc.getParam (ids::sala)];
    auto area = getLocalBounds().toFloat().reduced (34.0f, 30.0f);
    area.removeFromBottom (18.0f);
    const bool open = sp.shape == Shape::Trees || sp.shape == Shape::Water || sp.shape == Shape::Open || sp.shape == Shape::Rock;
    if (open) return area;
    const float aspect = sp.L / sp.W;
    float w = area.getWidth(), h = area.getHeight();
    if (w / h > aspect) w = h * aspect; else h = w / aspect;
    w = std::max (w, area.getWidth() * 0.32f);
    h = std::max (h, area.getHeight() * 0.32f);
    return juce::Rectangle<float> (w, h).withCentre (area.getCentre());
}

juce::Point<float> PlanView::toScreen (float nx, float ny) const
{
    auto r = roomRect();
    return { r.getX() + nx * r.getWidth(), r.getY() + ny * r.getHeight() };
}

bool PlanView::needsRepaint()
{
    const float now[6] = { proc.getParam (ids::spkX), proc.getParam (ids::spkY), proc.getParam (ids::micX),
                           proc.getParam (ids::micY), proc.getParam (ids::sala), proc.getParam (ids::porta) };
    bool changed = false;
    for (int i = 0; i < 6; ++i) if (std::abs (now[i] - last[i]) > 1e-4f) { changed = true; last[i] = now[i]; }
    return changed;
}

void PlanView::drawRoom (juce::Graphics& g, const SpaceDef& sp, juce::Rectangle<float> r)
{
    const juce::Colour stone (0xFFE7D9BC), stoneDk (0xFFCDB993);
    juce::Random rng ((juce::int64) (std::hash<std::string>{} (sp.name) & 0x7fffffff));
    const float pxPerM = r.getWidth() / sp.L;
    const float wall = 4.0f;

    auto inkPen = [&] (float t) { g.setColour (col::ink); return juce::PathStrokeType (t, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };

    switch (sp.shape)
    {
        case Shape::Rect:
        case Shape::Hut:
        {
            g.setColour (stone); g.fillRect (r);
            if (sp.shape == Shape::Hut)
            {
                g.saveState();
                g.reduceClipRegion (r.toNearestInt());
                g.setColour (stoneDk.withAlpha (0.6f));
                for (float t = -r.getHeight(); t < r.getWidth(); t += 9.0f)
                    g.drawLine (r.getX() + t, r.getBottom(), r.getX() + t + r.getHeight(), r.getY(), 1.0f);
                g.restoreState();
            }
            g.setColour (col::ink);
            g.drawRect (r, sp.shape == Shape::Hut ? 6.0f : wall);
            if (sp.shape == Shape::Hut)
            {
                g.setColour (stone);
                g.fillRect (juce::Rectangle<float> (r.getWidth() * 0.18f, 8.0f).withCentre ({ r.getCentreX(), r.getBottom() }));
            }
            if (sp.jitter > 0.3f)
            {
                g.setColour (stoneDk);
                for (int i = 0; i < 40; ++i)
                {
                    const float px = r.getX() + rng.nextFloat() * r.getWidth(), py = rng.nextBool() ? r.getY() + 3 : r.getBottom() - 9;
                    g.fillEllipse (px, py, 6 + rng.nextFloat() * 6, 5);
                }
            }
            break;
        }
        case Shape::Octagon:
        case Shape::Circle:
        case Shape::Dome:
        {
            juce::Path p;
            if (sp.shape == Shape::Octagon)
            {
                const auto c = r.getCentre(); const float rr = std::min (r.getWidth(), r.getHeight()) * 0.5f;
                for (int i = 0; i < 8; ++i)
                {
                    const float a = kPi / 8.0f + (float) i * kPi / 4.0f;
                    const juce::Point<float> q (c.x + rr * std::cos (a), c.y + rr * std::sin (a));
                    if (i == 0) p.startNewSubPath (q); else p.lineTo (q);
                }
                p.closeSubPath();
            }
            else if (sp.shape == Shape::Circle)
                p.addEllipse (r.withSizeKeepingCentre (std::min (r.getWidth(), r.getHeight()), std::min (r.getWidth(), r.getHeight())));
            else
                p.addRectangle (r);
            g.setColour (stone); g.fillPath (p);
            g.strokePath (p, inkPen (wall));
            if (sp.shape == Shape::Dome || sp.shape == Shape::Circle)
            {
                const float d = std::min (r.getWidth(), r.getHeight()) * (sp.shape == Shape::Dome ? 0.78f : 0.6f);
                juce::Path dome; dome.addEllipse (r.withSizeKeepingCentre (d, d));
                juce::Path dashed; const float dash[] = { 5.0f, 5.0f };
                juce::PathStrokeType (1.2f).createDashedStroke (dashed, dome, dash, 2);
                g.setColour (col::inkSoft); g.fillPath (dashed);
                if (sp.shape == Shape::Dome)
                {
                    g.drawLine (r.getCentreX() - d * 0.5f, r.getCentreY(), r.getCentreX() + d * 0.5f, r.getCentreY(), 0.8f);
                    g.drawLine (r.getCentreX(), r.getCentreY() - d * 0.5f, r.getCentreX(), r.getCentreY() + d * 0.5f, 0.8f);
                }
            }
            if (sp.bells > 0.0f)
            {
                // campanes vistes des de dalt
                const auto c = r.getCentre(); const float rr = std::min (r.getWidth(), r.getHeight()) * 0.34f;
                g.setColour (col::gold.darker (0.2f));
                for (int i = 0; i < 4; ++i)
                {
                    const float a = (float) i * kPi * 0.5f + kPi * 0.25f;
                    g.fillEllipse (c.x + rr * std::cos (a) - 9, c.y + rr * std::sin (a) - 9, 18, 18);
                    g.setColour (col::ink); g.drawEllipse (c.x + rr * std::cos (a) - 9, c.y + rr * std::sin (a) - 9, 18, 18, 1.0f);
                    g.setColour (col::gold.darker (0.2f));
                }
            }
            break;
        }
        case Shape::Arches:
        {
            g.setColour (stone); g.fillRect (r);
            const float spacingM = std::max (0.6f, sp.archMs * 0.001f * kSoundSpeed * 0.5f);
            const float step = std::max (8.0f, spacingM * pxPerM);
            g.setColour (col::bakeLt.withAlpha (0.8f));
            for (float x = r.getX() + step; x < r.getRight() - 2; x += step)
            {
                juce::Path a;
                a.startNewSubPath (x, r.getY());
                a.quadraticTo (x - step * 0.45f, r.getCentreY(), x, r.getBottom());
                g.strokePath (a, juce::PathStrokeType (1.6f));
            }
            g.setColour (col::ink); g.drawRect (r, wall);
            break;
        }
        case Shape::Nave:
        {
            juce::Path p;
            const float apse = std::min (r.getHeight() * 0.35f, r.getWidth() * 0.15f);
            auto body = r.withTrimmedLeft (apse);
            p.addRectangle (body);
            p.addEllipse (body.getX() - apse, body.getCentreY() - apse, apse * 2, apse * 2);
            g.setColour (stone); g.fillPath (p);
            juce::Path outline;
            outline.startNewSubPath (body.getX(), body.getCentreY() - apse);
            outline.lineTo (body.getX(), body.getY());
            outline.lineTo (body.getRight(), body.getY());
            outline.lineTo (body.getRight(), body.getBottom());
            outline.lineTo (body.getX(), body.getBottom());
            outline.lineTo (body.getX(), body.getCentreY() + apse);
            outline.addCentredArc (body.getX(), body.getCentreY(), apse, apse, 0.0f, kPi, 2.0f * kPi, false);
            g.strokePath (outline, inkPen (wall));
            // columnes
            const int ncol = juce::jlimit (3, 12, (int) (sp.L / 7.0f));
            g.setColour (col::ink);
            for (int i = 1; i <= ncol; ++i)
            {
                const float x = body.getX() + body.getWidth() * (float) i / (float) (ncol + 1);
                for (float fy : { 0.3f, 0.7f })
                    g.fillEllipse (x - 4, body.getY() + body.getHeight() * fy - 4, 8, 8);
            }
            break;
        }
        case Shape::Cave:
        {
            juce::Path p;
            const auto c = r.getCentre();
            const int npts = 28;
            for (int i = 0; i < npts; ++i)
            {
                const float a = (float) i * kTwoPi / (float) npts;
                const float k = 0.82f + 0.18f * rng.nextFloat();
                const juce::Point<float> q (c.x + r.getWidth() * 0.5f * k * std::cos (a), c.y + r.getHeight() * 0.5f * k * std::sin (a));
                if (i == 0) p.startNewSubPath (q); else p.lineTo (q);
            }
            p.closeSubPath();
            p = p.createPathWithRoundedCorners (14.0f);
            g.setColour (stoneDk); g.fillPath (p);
            if (sp.rFloor >= 0.88f)
            {
                juce::Path lake; lake.addEllipse (r.reduced (r.getWidth() * 0.18f, r.getHeight() * 0.22f));
                g.setColour (col::water.withAlpha (0.45f)); g.fillPath (lake);
            }
            g.strokePath (p, inkPen (wall));
            g.setColour (col::ink.withAlpha (0.6f));
            for (int i = 0; i < 30; ++i)
            {
                const float px = r.getX() + r.getWidth() * (0.15f + 0.7f * rng.nextFloat());
                const float py = r.getY() + r.getHeight() * (0.15f + 0.7f * rng.nextFloat());
                g.fillEllipse (px, py, 3, 3);
            }
            break;
        }
        case Shape::Trees:
        {
            g.setColour (juce::Colour (0xFFE5E0BE)); g.fillRect (r);
            // paret del mas/alqueria
            g.setColour (col::ink);
            g.fillRect (r.getX() + r.getWidth() * 0.25f, r.getY(), r.getWidth() * 0.5f, 6.0f);
            for (int i = 0; i < 26; ++i)
            {
                const float px = r.getX() + 20 + rng.nextFloat() * (r.getWidth() - 40);
                const float py = r.getY() + 26 + rng.nextFloat() * (r.getHeight() - 50);
                const float d = 16 + rng.nextFloat() * 18;
                g.setColour (col::leaf.withAlpha (0.55f)); g.fillEllipse (px - d / 2, py - d / 2, d, d);
                g.setColour (col::leaf.darker (0.5f)); g.drawEllipse (px - d / 2, py - d / 2, d, d, 1.0f);
                if (sp.hf > 0.7f) { g.setColour (col::orange); g.fillEllipse (px - 2, py - 3, 5, 5); }   // taronges!
            }
            break;
        }
        case Shape::Water:
        {
            g.setColour (col::water.withAlpha (0.22f)); g.fillRect (r);
            g.setColour (col::water.withAlpha (0.7f));
            for (float y = r.getY() + 14; y < r.getBottom(); y += 16)
            {
                juce::Path wv; wv.startNewSubPath (r.getX(), y);
                for (float x = r.getX(); x < r.getRight(); x += 12) wv.quadraticTo (x + 3, y - 4, x + 6, y), wv.quadraticTo (x + 9, y + 4, x + 12, y);
                g.strokePath (wv, juce::PathStrokeType (0.9f));
            }
            if (sp.echoMs[0] > 0 && sp.scatterMax > 100)   // Albufera: canyar
            {
                g.setColour (col::leaf.darker (0.3f));
                for (float x = r.getX(); x < r.getRight(); x += 5)
                    g.drawLine (x, r.getY(), x + 2, r.getY() + 10 + rng.nextFloat() * 14, 1.0f);
            }
            else   // port: moll i barques
            {
                g.setColour (col::ink); g.fillRect (r.getX(), r.getY(), r.getWidth(), 9.0f);
                for (int i = 0; i < 6; ++i)
                {
                    const float px = r.getX() + 30 + (float) i * (r.getWidth() - 60) / 6.0f, py = r.getY() + 40 + rng.nextFloat() * 40;
                    juce::Path hull; hull.addEllipse (px, py, 22, 60);
                    g.setColour (col::bakeLt.withAlpha (0.8f)); g.fillPath (hull);
                    g.setColour (col::ink); g.strokePath (hull, juce::PathStrokeType (1.0f));
                }
            }
            break;
        }
        case Shape::Rock:
        case Shape::Open:
        {
            g.setColour (juce::Colour (0xFFE8DDBF)); g.fillRect (r);
            if (sp.shape == Shape::Rock)
            {
                juce::Path rock; rock.startNewSubPath (r.getX(), r.getY());
                for (float x = r.getX(); x <= r.getRight(); x += 14) rock.lineTo (x, r.getY() + 12 + rng.nextFloat() * 16);
                rock.lineTo (r.getRight(), r.getY()); rock.closeSubPath();
                g.setColour (stoneDk); g.fillPath (rock);
                g.setColour (col::ink); g.strokePath (rock, juce::PathStrokeType (2.5f));
                // pintures rupestres
                g.setColour (col::orange.darker (0.3f));
                for (int i = 0; i < 4; ++i) g.drawText ("Y", juce::Rectangle<float> (r.getX() + 40 + (float) i * 30, r.getY() + 14, 14, 14), juce::Justification::centred);
                // l'altra banda del barranc
                g.setColour (col::inkSoft);
                juce::Path far; far.startNewSubPath (r.getX(), r.getBottom() - 6);
                for (float x = r.getX(); x <= r.getRight(); x += 20) far.lineTo (x, r.getBottom() - 6 - rng.nextFloat() * 10);
                g.strokePath (far, juce::PathStrokeType (2.0f));
            }
            else
            {
                g.setColour (col::inkSoft.withAlpha (0.6f));
                const auto c = juce::Point<float> (r.getRight() - r.getWidth() * 0.15f, r.getY() + r.getHeight() * 0.2f);
                for (int k = 1; k <= 9; ++k)
                {
                    juce::Path ct;
                    const float rr = (float) k * r.getWidth() * 0.09f;
                    for (int i = 0; i <= 40; ++i)
                    {
                        const float a = (float) i * kTwoPi / 40.0f;
                        const float kk = 1.0f + 0.07f * std::sin (a * 3.0f + (float) k);
                        const juce::Point<float> q (c.x + rr * kk * std::cos (a), c.y + rr * 0.7f * kk * std::sin (a));
                        if (i == 0) ct.startNewSubPath (q); else ct.lineTo (q);
                    }
                    g.strokePath (ct, juce::PathStrokeType (0.9f));
                }
            }
            break;
        }
    }
}

namespace
{
    // Converteix un dibuix de tinta sobre paper en una cianotípia: el paper es torna cobalt i la tinta, blanca.
    // Els colors saturats (aigua, vegetació, accents) es conserven perquè el plànol no perdi informació.
    void toBlueprint (juce::Image& img)
    {
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::readWrite);
        const juce::Colour base (0xFF1E3F8F), deep (0xFF17337A);
        for (int y = 0; y < bd.height; ++y)
            for (int x = 0; x < bd.width; ++x)
            {
                const auto c = bd.getPixelColour (x, y);
                if (c.getAlpha() == 0) continue;
                const float r = c.getFloatRed(), gg = c.getFloatGreen(), bb = c.getFloatBlue();
                const float L = 0.3f * r + 0.59f * gg + 0.11f * bb;
                const float sat = std::max (r, std::max (gg, bb)) - std::min (r, std::min (gg, bb));
                const float vig = 1.0f - 0.10f * (float) y / (float) bd.height;
                const juce::Colour bg = deep.interpolatedWith (base, vig);
                if (sat > 0.28f) { bd.setPixelColour (x, y, c.interpolatedWith (juce::Colours::white, 0.15f).withAlpha (c.getAlpha())); continue; }
                const float t = juce::jlimit (0.0f, 1.0f, (1.0f - L) * 1.35f);
                bd.setPixelColour (x, y, bg.interpolatedWith (juce::Colour (0xFFF4F7FF), t).withAlpha (c.getAlpha()));
            }
    }
}

void volta::toBlueprintImage (juce::Image& img) { toBlueprint (img); }

void PlanView::drawSpeaker (juce::Graphics& g, juce::Point<float> p, bool hot)
{
    auto b = juce::Rectangle<float> (24, 24).withCentre (p);
    g.setColour (juce::Colours::black.withAlpha (0.22f)); g.fillRoundedRectangle (b.translated (0, 2.5f), 6.0f);
    g.setColour (juce::Colours::white); g.fillRoundedRectangle (b, 6.0f);
    g.setColour (col::cobalt); g.fillEllipse (b.reduced (6.0f));
    g.setColour (juce::Colours::white); g.fillEllipse (b.reduced (10.5f));
    if (hot) { g.setColour (col::orange); g.drawRoundedRectangle (b.expanded (3.5f), 8.0f, 2.0f); }
}

void PlanView::drawMic (juce::Graphics& g, juce::Point<float> p, bool hot)
{
    auto b = juce::Rectangle<float> (20, 20).withCentre (p);
    g.setColour (juce::Colours::black.withAlpha (0.22f)); g.fillEllipse (b.translated (0, 2.5f));
    g.setColour (col::orange); g.fillEllipse (b);
    g.setColour (juce::Colours::white.withAlpha (0.85f));
    for (int i = -1; i <= 1; ++i) g.drawLine (b.getX() + 5, p.y + (float) i * 3.5f, b.getRight() - 5, p.y + (float) i * 3.5f, 1.0f);
    if (hot) { g.setColour (juce::Colours::white); g.drawEllipse (b.expanded (3.5f), 2.0f); }
}

void PlanView::tick (float levelDb)
{
    const float target = juce::jlimit (0.0f, 1.0f, juce::Decibels::decibelsToGain (levelDb) * 1.8f);
    lvl += (target - lvl) * (target > lvl ? 0.6f : 0.15f);
    const SpaceDef& sp = getSpaces()[juce::jlimit (0, kNumSpaces - 1, (int) proc.getParam (ids::sala))];
    const float life = juce::jlimit (0.7f, 3.2f, sp.rt * proc.getParam (ids::durada) * 0.55f);
    for (auto& o : ones) o.age += 1.0f / (30.0f * life);
    ones.erase (std::remove_if (ones.begin(), ones.end(), [] (const Ona& o) { return o.age >= 1.0f; }), ones.end());
    spawnAcc += lvl * 0.12f;
    const bool onset = lvl > 0.12f && lvl > prevLvl * 1.25f + 0.04f;
    if ((onset || spawnAcc > 1.0f) && lvl > 0.05f && ones.size() < 10)
    {
        spawnAcc = 0.0f;
        ones.push_back ({ 0.0f, proc.getParam (ids::spkX), proc.getParam (ids::spkY) });
    }
    prevLvl = lvl;
    if (needsRepaint() || ! ones.empty()) repaint();
}

void PlanView::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const int sala = (int) proc.getParam (ids::sala);
    const SpaceDef& sp = getSpaces()[sala];
    const auto r = roomRect();
    const bool open = sp.shape == Shape::Trees || sp.shape == Shape::Water || sp.shape == Shape::Open || sp.shape == Shape::Rock;

    juce::Path card; card.addRoundedRectangle (bounds, 12.0f);
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (card);

    // fons: plànol de tinta renderitzat una vegada i passat a cianotípia
    const juce::String key = juce::String (sala) + "/" + juce::String (getWidth()) + "x" + juce::String (getHeight());
    if (cache.isNull() || key != cacheKey)
    {
        cache = juce::Image (juce::Image::ARGB, getWidth(), getHeight(), true);
        juce::Graphics gi (cache);
        gi.fillAll (juce::Colours::white);
        gi.setColour (col::ink.withAlpha (0.06f));
        for (float x = 0; x < bounds.getWidth(); x += 16) gi.drawVerticalLine ((int) x, 0, bounds.getHeight());
        for (float y = 0; y < bounds.getHeight(); y += 16) gi.drawHorizontalLine ((int) y, 0, bounds.getHeight() > 0 ? bounds.getWidth() : 0);
        gi.setColour (col::ink.withAlpha (0.12f));
        for (float x = 0; x < bounds.getWidth(); x += 80) gi.drawVerticalLine ((int) x, 0, bounds.getHeight());
        for (float y = 0; y < bounds.getHeight(); y += 80) gi.drawHorizontalLine ((int) y, 0, bounds.getWidth());
        drawRoom (gi, sp, r);
        toBlueprint (cache);
        cacheKey = key;
    }
    g.drawImageAt (cache, 0, 0);
    const juce::Colour wht (0xFFF4F7FF);

    const auto ps = toScreen (proc.getParam (ids::spkX), proc.getParam (ids::spkY));
    const auto pm = toScreen (proc.getParam (ids::micX), proc.getParam (ids::micY));

    // fronts d'ona: el directe des de l'altaveu i els primers rebots en les quatre parets
    if (! ones.empty())
    {
        juce::Graphics::ScopedSaveState s2 (g);
        if (! open) g.reduceClipRegion (r.toNearestInt());
        const float maxR = std::hypot (r.getWidth(), r.getHeight()) * 1.4f;
        for (auto& o : ones)
        {
            const auto src = toScreen (o.sx, o.sy);
            const float rad = 6.0f + o.age * maxR;
            const float fade = std::pow (1.0f - o.age, 1.6f);
            g.setColour (wht.withAlpha (0.75f * fade));
            g.drawEllipse (juce::Rectangle<float> (rad * 2, rad * 2).withCentre (src), 1.8f);
            if (! open)
            {
                const juce::Point<float> imgs[4] = { { 2 * r.getX() - src.x, src.y }, { 2 * r.getRight() - src.x, src.y },
                                                     { src.x, 2 * r.getY() - src.y }, { src.x, 2 * r.getBottom() - src.y } };
                g.setColour (col::gold.withAlpha (0.55f * fade));
                for (auto& q : imgs) g.drawEllipse (juce::Rectangle<float> (rad * 2, rad * 2).withCentre (q), 1.1f);
            }
        }
    }

    // la Porta
    {
        const float pv = proc.getParam (ids::porta);
        const float doorH = std::min (36.0f, r.getHeight() * 0.25f);
        const juce::Point<float> hinge (r.getRight(), r.getCentreY() - doorH * 0.5f);
        g.setColour (col::cobalt);
        g.fillRect (juce::Rectangle<float> (8.0f, doorH).withCentre ({ r.getRight(), r.getCentreY() }));
        const float a = pv * 1.35f;
        g.setColour (col::orange);
        g.drawLine (hinge.x, hinge.y, hinge.x + doorH * std::sin (a), hinge.y + doorH * std::cos (a), 3.0f);
        juce::Path swing; swing.addCentredArc (hinge.x, hinge.y, doorH, doorH, 0.0f, kPi, kPi - a, true);
        g.setColour (col::orange.withAlpha (0.6f)); g.strokePath (swing, juce::PathStrokeType (1.0f));
        g.setColour (wht.withAlpha (0.75f));
        g.setFont (serif (12.0f, false, true));
        const juce::String txt = juce::String (juce::CharPointer_UTF8 ("\xe2\x86\x92 ")) + U (sp.portaName[lang]);
        if (bounds.getRight() - r.getRight() > 130)
            g.drawFittedText (txt, juce::Rectangle<float> (r.getRight() + 8, r.getCentreY() + doorH * 0.5f + 2, bounds.getRight() - r.getRight() - 12, 32).toNearestInt(), juce::Justification::topLeft, 2);
        else
            g.drawText (txt, juce::Rectangle<float> (r.getRight() - 16 - 220, r.getCentreY() - doorH * 0.5f - 20, 220, 16), juce::Justification::centredRight);
    }

    // escala gràfica i mides
    {
        const float pxPerM = r.getWidth() / sp.L;
        const float nice[] = { 1, 2, 5, 10, 20, 50 };
        float meters = 1;
        for (float n : nice) if (n * pxPerM <= 110.0f) meters = n;
        const float len = meters * pxPerM;
        const float x0 = 16, y0 = bounds.getBottom() - 16;
        g.setColour (wht);
        g.fillRect (x0, y0 - 1.0f, len * 0.5f, 3.0f);
        g.drawRect (x0, y0 - 1.0f, len, 3.0f, 1.0f);
        g.setFont (sans (10.5f, true));
        g.drawText (juce::String ((int) meters) + " m", juce::Rectangle<float> (x0 + len + 8, y0 - 7, 60, 14), juce::Justification::centredLeft);
        g.drawText (juce::String (sp.L, 0) + juce::String::fromUTF8 (u8" × ") + juce::String (sp.W, 0) + " m", juce::Rectangle<float> (bounds.getRight() - 140, y0 - 7, 124, 14), juce::Justification::centredRight);
    }
    // nord
    {
        const juce::Point<float> c (bounds.getRight() - 24, 24);
        g.setColour (wht.withAlpha (0.35f)); g.drawEllipse (juce::Rectangle<float> (26, 26).withCentre (c), 1.0f);
        juce::Path n; n.addTriangle (c.x, c.y - 10, c.x - 4, c.y + 4, c.x + 4, c.y + 4);
        g.setColour (col::orange); g.fillPath (n);
    }

    // altaveu i micro
    {
        juce::Path line; line.startNewSubPath (ps); line.lineTo (pm);
        juce::Path dashed; const float dash[] = { 3.0f, 5.0f };
        juce::PathStrokeType (1.2f).createDashedStroke (dashed, line, dash, 2);
        g.setColour (wht.withAlpha (0.6f)); g.fillPath (dashed);
    }
    drawSpeaker (g, ps, dragging == 1 || hover == 1);
    drawMic (g, pm, dragging == 2 || hover == 2);
    g.setColour (wht); g.setFont (sans (10.5f, true));
    g.drawText (tr (T_Speaker, lang).toUpperCase(), juce::Rectangle<float> (ps.x - 50, ps.y + 15, 100, 14), juce::Justification::centred);
    g.drawText (tr (T_Mic, lang).toUpperCase(),     juce::Rectangle<float> (pm.x - 50, pm.y + 14, 100, 14), juce::Justification::centred);
}

void PlanView::mouseMove (const juce::MouseEvent& e)
{
    const auto ps = toScreen (proc.getParam (ids::spkX), proc.getParam (ids::spkY));
    const auto pm = toScreen (proc.getParam (ids::micX), proc.getParam (ids::micY));
    const int h = e.position.getDistanceFrom (ps) < 18 ? 1 : (e.position.getDistanceFrom (pm) < 18 ? 2 : 0);
    if (h != hover) { hover = h; setMouseCursor (h ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); repaint(); }
}

void PlanView::mouseDown (const juce::MouseEvent& e)
{
    const auto ps = toScreen (proc.getParam (ids::spkX), proc.getParam (ids::spkY));
    const auto pm = toScreen (proc.getParam (ids::micX), proc.getParam (ids::micY));
    const float ds = e.position.getDistanceFrom (ps), dm = e.position.getDistanceFrom (pm);
    dragging = (ds < 22 && ds <= dm) ? 1 : (dm < 22 ? 2 : 0);
    if (dragging)
    {
        const char* ix = dragging == 1 ? ids::spkX : ids::micX;
        const char* iy = dragging == 1 ? ids::spkY : ids::micY;
        proc.apvts.getParameter (ix)->beginChangeGesture();
        proc.apvts.getParameter (iy)->beginChangeGesture();
    }
}

void PlanView::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    auto r = roomRect();
    const float nx = juce::jlimit (0.04f, 0.96f, (e.position.x - r.getX()) / r.getWidth());
    const float ny = juce::jlimit (0.04f, 0.96f, (e.position.y - r.getY()) / r.getHeight());
    auto* px = proc.apvts.getParameter (dragging == 1 ? ids::spkX : ids::micX);
    auto* py = proc.apvts.getParameter (dragging == 1 ? ids::spkY : ids::micY);
    px->setValueNotifyingHost (px->convertTo0to1 (nx));
    py->setValueNotifyingHost (py->convertTo0to1 (ny));
    repaint();
}

void PlanView::mouseUp (const juce::MouseEvent&)
{
    if (dragging)
    {
        proc.apvts.getParameter (dragging == 1 ? ids::spkX : ids::micX)->endChangeGesture();
        proc.apvts.getParameter (dragging == 1 ? ids::spkY : ids::micY)->endChangeGesture();
    }
    dragging = 0;
    repaint();
}

// ═════════════════════════════════ editor ═════════════════════════════════
VoltaEditor::VoltaEditor (VoltaProcessor& p)
    : AudioProcessorEditor (&p), proc (p), plan (p)
{
    setLookAndFeel (&lnf);
    lang = VoltaProcessor::getLanguage();

    setupKnob (kPredelay, ids::predelay);
    setupKnob (kDurada,   ids::durada);
    setupKnob (kMida,     ids::mida);
    setupKnob (kPorta,    ids::porta);
    setupKnob (kRess,     ids::ress);
    setupKnob (kCinta,    ids::cinta);
    setupKnob (kWow,      ids::wow);
    setupKnob (kValvula,  ids::valvula);
    setupKnob (kGreus,    ids::greus);
    setupKnob (kAguts,    ids::aguts);
    setupKnob (kEdat,     ids::edat);
    setupKnob (kMix,      ids::mix);
    setupKnob (kSortida,  ids::sortida);
    kPredelay.slider.setDoubleClickReturnValue (true, 20.0);
    kDurada.slider.setDoubleClickReturnValue (true, 1.0);
    kMida.slider.setDoubleClickReturnValue (true, 1.0);
    kGreus.slider.setDoubleClickReturnValue (true, 0.0);
    kAguts.slider.setDoubleClickReturnValue (true, 0.0);
    kSortida.slider.setDoubleClickReturnValue (true, 0.0);

    addAndMakeVisible (arcada);
    for (auto* b : { &salaBox, &presetBox, &altaveuBox, &microBox, &notaBox }) addAndMakeVisible (*b);
    salaBox.setName ("sala");
    salaBox.setRepaintsOnMouseActivity (true);
    for (auto* l : { &altaveuLbl, &microLbl, &notaLbl })
    {
        l->setFont (serif (13.0f));
        l->setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (*l);
    }

    salaBox.onChange = [this]
    {
        if (salaBox.getSelectedId() > 0)
        {
            const int idx = (salaBox.getSelectedId() - 1) % 1000;
            proc.selectSala (idx);
            showSalaName();
            presetBox.setText (tr (T_Custom, lang), juce::dontSendNotification);
        }
    };
    presetBox.onChange = [this]
    {
        if (presetBox.getSelectedId() > 0)
        {
            proc.setCurrentProgram (presetBox.getSelectedId() - 1);
            proc.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
            showPresetName();
        }
    };
    altaveuBox.onChange = [this] { if (altaveuBox.getSelectedId() > 0) proc.setParam (ids::altaveu, (float) (altaveuBox.getSelectedId() - 1)); };
    microBox.onChange   = [this] { if (microBox.getSelectedId() > 0)   proc.setParam (ids::micro,   (float) (microBox.getSelectedId() - 1)); };
    notaBox.onChange    = [this] { if (notaBox.getSelectedId() > 0)    proc.setParam (ids::nota,    (float) (notaBox.getSelectedId() - 1)); };

    auto step = [this] (int d)
    {
        const int n = proc.getNumPrograms();
        const int next = (proc.getCurrentProgram() + d + n) % n;
        proc.setCurrentProgram (next);
        proc.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
        showPresetName();
    };
    prevBtn.onClick = [step] { step (-1); };
    nextBtn.onClick = [step] { step (+1); };
    addAndMakeVisible (prevBtn);
    addAndMakeVisible (nextBtn);

    const char* langNames[3] = { "CA", "ES", "EN" };
    for (int i = 0; i < 3; ++i)
    {
        langBtn[i].setButtonText (langNames[i]);
        langBtn[i].setClickingTogglesState (false);
        langBtn[i].onClick = [this, i]
        {
            lang = i;
            VoltaProcessor::setLanguage (i);
            refreshTexts();
            proc.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
        };
        addAndMakeVisible (langBtn[i]);
    }

    ambientAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ids::ambient, ambientBtn);
    addAndMakeVisible (ambientBtn);
    addAndMakeVisible (plan);
    addAndMakeVisible (vu);

    setSize (1100, 700);
    refreshTexts();
    startTimerHz (30);
}

VoltaEditor::~VoltaEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VoltaEditor::setupKnob (Knob& k, const char* paramId)
{
    k.slider.setColour (juce::Slider::textBoxTextColourId, col::ink);
    k.slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 16);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, k.slider);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (serif (13.5f, true));
    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);
}

void VoltaEditor::placeKnob (Knob& k, int x, int y, int w)
{
    k.label.setBounds (x, y, w, 16);
    k.slider.setBounds (x, y + 16, w, 86);
}

void VoltaEditor::buildSalaMenu()
{
    // Dues maneres de trobar una cambra: pel so que fa (de la més seca a la més llarga)
    // o pel lloc on és. Cada entrada mostra la durada de la cua.
    salaBox.clear (juce::dontSendNotification);
    auto* root = salaBox.getRootMenu();
    auto label = [this] (const SpaceDef& sp)
    {
        juce::String rt = juce::String (sp.rt, 1);
        if (lang != EN) rt = rt.replaceCharacter ('.', ',');
        return U (sp.name) + U ("   \u00b7  ") + rt + " s";
    };
    auto byRt = [] (std::vector<int>& v) { std::stable_sort (v.begin(), v.end(), [] (int a, int b) { return getSpaces()[a].rt < getSpaces()[b].rt; }); };

    // Els ids de la llista "per tipus" són 1..N; els de "per lloc" són 1001..1000+N (la mateixa cambra)
    root->addSectionHeader (U (menuPerTipus (lang)));
    for (int k = 0; k < NumKinds; ++k)
    {
        std::vector<int> idx;
        for (int i = 0; i < kNumSpaces; ++i) if (kindOf (getSpaces()[i]) == k) idx.push_back (i);
        if (idx.empty()) continue;
        byRt (idx);
        juce::PopupMenu sub;
        for (int i : idx) sub.addItem (i + 1, label (getSpaces()[i]));
        root->addSubMenu (U (kindName (k, lang)), sub);
    }
    root->addSectionHeader (U (menuPerLloc (lang)));
    for (int r = 0; r < NumRegions; ++r)
    {
        std::vector<int> idx;
        for (int i = 0; i < kNumSpaces; ++i) if (getSpaces()[i].region == r) idx.push_back (i);
        if (idx.empty()) continue;
        byRt (idx);
        juce::PopupMenu sub;
        for (int i : idx) sub.addItem (1001 + i, label (getSpaces()[i]));
        root->addSubMenu (U (regionName (r, lang)), sub);
    }
    showSalaName();
}

void VoltaEditor::showSalaName()
{
    const int i = juce::jlimit (0, kNumSpaces - 1, (int) proc.getParam (ids::sala));
    salaBox.setText (U (getSpaces()[i].name), juce::dontSendNotification);
}

void VoltaEditor::buildPresetMenu()
{
    // Un sol menú, ordenat igual que la llista de presets de Logic:
    // Inici, i després regió → cambra → (★ destacat, Veu, Percussió, Ambient). Cada preset surt una vegada.
    presetBox.clear (juce::dontSendNotification);
    auto* root = presetBox.getRootMenu();
    const auto& list = getPresets();

    root->addItem (1, U (list.front().item[lang].c_str()));
    // regió per regió (les cambres noves són al final de la llista, però al menú van al seu lloc)
    for (int r = 0; r < NumRegions; ++r)
    for (int s = 0; s < kNumSpaces; ++s)
    {
        const SpaceDef& sp = getSpaces()[s];
        if (sp.region != r) continue;
        bool first = true;
        for (int q = 0; q < s; ++q) if (getSpaces()[q].region == r) { first = false; break; }
        if (first) root->addSectionHeader (U (regionName (r, lang)));
        juce::PopupMenu sub;
        for (int i = 1; i < (int) list.size(); ++i)
            if (list[(size_t) i].sala == s)
            {
                if (! list[(size_t) i].featured && i > 0 && list[(size_t) (i - 1)].featured) sub.addSeparator();
                sub.addItem (i + 1, U (list[(size_t) i].item[lang].c_str()));
            }
        root->addSubMenu (U (sp.name), sub);
    }
    showPresetName();
}

void VoltaEditor::showPresetName()
{
    shownPreset = proc.getCurrentProgram();
    const auto& list = getPresets();
    if (shownPreset >= 0 && shownPreset < (int) list.size())
    {
        // la sala ja surt en gran a l'esquerra: aquí només el nom del preset
        juce::String n = U (list[(size_t) shownPreset].name[lang].c_str());
        const juce::String salaPrefix = U (getSpaces()[juce::jlimit (0, kNumSpaces - 1, list[(size_t) shownPreset].sala)].name) + U (" \u00b7 ");
        if (n.startsWith (salaPrefix)) n = n.fromFirstOccurrenceOf (salaPrefix, false, false);
        presetBox.setText (n, juce::dontSendNotification);
    }
}

void VoltaEditor::buildChoiceMenus()
{
    altaveuBox.clear (juce::dontSendNotification);
    altaveuBox.addItem (tr (T_SpkRadio, lang), 1);
    altaveuBox.addItem (tr (T_SpkBotzina, lang), 2);
    altaveuBox.addItem (tr (T_SpkCinema, lang), 3);
    microBox.clear (juce::dontSendNotification);
    microBox.addItem (tr (T_MicCinta, lang), 1);
    microBox.addItem (tr (T_MicValvules, lang), 2);
    microBox.addItem (tr (T_MicDinamic, lang), 3);
    notaBox.clear (juce::dontSendNotification);
    for (int i = 0; i < 12; ++i) notaBox.addItem (noteName (i, lang), i + 1);
    syncCombo (altaveuBox, ids::altaveu);
    syncCombo (microBox, ids::micro);
    syncCombo (notaBox, ids::nota);
}

void VoltaEditor::refreshTexts()
{
    for (int i = 0; i < 3; ++i) langBtn[i].setToggleState (i == lang, juce::dontSendNotification);
    arcada.lang = lang; arcada.repaint();

    kPredelay.label.setText (tr (T_Predelay, lang), juce::dontSendNotification);
    kDurada.label.setText   (tr (T_Durada, lang), juce::dontSendNotification);
    kMida.label.setText     (tr (T_Mida, lang), juce::dontSendNotification);
    kPorta.label.setText    (tr (T_Porta, lang), juce::dontSendNotification);
    kRess.label.setText     (tr (T_Ressonancia, lang), juce::dontSendNotification);
    kCinta.label.setText    (tr (T_Cinta, lang), juce::dontSendNotification);
    kWow.label.setText      (tr (T_Wow, lang), juce::dontSendNotification);
    kValvula.label.setText  (tr (T_Valvula, lang), juce::dontSendNotification);
    kGreus.label.setText    (tr (T_Greus, lang), juce::dontSendNotification);
    kAguts.label.setText    (tr (T_Aguts, lang), juce::dontSendNotification);
    kEdat.label.setText     (tr (T_Edat, lang), juce::dontSendNotification);
    kMix.label.setText      (tr (T_Mix, lang), juce::dontSendNotification);
    kSortida.label.setText  (tr (T_Sortida, lang), juce::dontSendNotification);
    altaveuLbl.setText (tr (T_Altaveu, lang), juce::dontSendNotification);
    microLbl.setText   (tr (T_Micro, lang), juce::dontSendNotification);
    notaLbl.setText    (tr (T_Nota, lang), juce::dontSendNotification);
    ambientBtn.setButtonText (tr (T_Ambient, lang));
    hintText = tr (T_PlanHint, lang);

    buildSalaMenu();
    buildPresetMenu();
    buildChoiceMenus();
    plan.setLanguage (lang);
    shownSala = -1;
    updateInfo();
    repaint();
}

void VoltaEditor::updateInfo()
{
    const int sala = (int) proc.getParam (ids::sala);
    if (sala == shownSala) return;
    shownSala = sala;
    const SpaceDef& sp = getSpaces()[sala];
    placeText = U (sp.place);
    calibText = tr ((TextKey) (T_Calib0 + juce::jlimit (0, 3, sp.calib)), lang);
    calibLevel = sp.calib;
    descText  = U (sp.desc[lang]);
    portaText = tr (T_PortaTo, lang) + ": " + U (sp.portaName[lang]);
    const bool hasBells = sp.bells > 0.0f;
    notaBox.setVisible (hasBells);   // la Nota només existeix a les cambres amb campanes
    notaLbl.setVisible (hasBells);
    kRess.slider.setEnabled (hasBells || sp.modeGain > 0.0f);
    kRess.label.setAlpha (kRess.slider.isEnabled() ? 1.0f : 0.4f);
    repaint (infoArea);
    repaint (sectionArea);
}

void VoltaEditor::syncCombo (juce::ComboBox& box, const char* id, int idOffset)
{
    const int want = (int) std::lround (proc.getParam (id)) + idOffset;
    if (box.getSelectedId() != want) box.setSelectedId (want, juce::dontSendNotification);
}

void VoltaEditor::timerCallback()
{
    vu.setLevel (proc.getVuLevelDb());
    arcada.tick (proc.getVuLevelDb());
    if (std::abs (proc.getParam (ids::durada) - shownRt) > 0.004f || std::abs (proc.getParam (ids::mida) - shownMida) > 0.004f)
    {
        shownRt = proc.getParam (ids::durada); shownMida = proc.getParam (ids::mida);
        repaint (sectionArea);
    }
    if ((int) std::lround (proc.getParam (ids::sala)) != shownSalaLabel) { shownSalaLabel = (int) std::lround (proc.getParam (ids::sala)); showSalaName(); }
    syncCombo (altaveuBox, ids::altaveu);
    syncCombo (microBox, ids::micro);
    syncCombo (notaBox, ids::nota);
    if (proc.getCurrentProgram() != shownPreset)
        showPresetName();
    updateInfo();
    plan.tick (proc.getVuLevelDb());
}

// ═════════════════════════════════ ARCADA ═════════════════════════════════
namespace
{
    constexpr float kArcW = 46.0f, kArcTop = 14.0f;
}

void volta::Arcada::tick (float) {}

void volta::Arcada::paint (juce::Graphics& g)
{
    // Capçalera de calç: el nom en gran, tot el pes a la tipografia
    auto b = getLocalBounds().toFloat();
    g.setColour (col::paper); g.fillRect (b);
    juce::Font tf = serif (46.0f); tf.setExtraKerningFactor (-0.01f);
    g.setFont (tf);
    g.setColour (col::cobalt);
    g.drawText ("volta", juce::Rectangle<float> (24, 2, 160, 56), juce::Justification::centredLeft);
    const float tw = juce::GlyphArrangement::getStringWidth (tf, "volta");
    g.setColour (col::orange);
    g.fillEllipse (24 + tw + 3, 39, 7, 7);
    const float sx = 24 + tw + 26;
    g.setColour (col::ink.withAlpha (0.12f)); g.fillRect (sx - 12, 16.0f, 1.0f, 30.0f);
    g.setColour (col::ink);
    g.setFont (serif (17.0f, false, true));
    g.drawText (tr (T_Subtitle, lang), juce::Rectangle<float> (sx, 12, 320, 22), juce::Justification::centredLeft);
    juce::Font f = sans (10.0f, true); f.setExtraKerningFactor (0.28f);
    g.setFont (f);
    g.setColour (col::inkSoft);
    g.drawText (juce::String::fromUTF8 (u8"CHAMPINAUDIO  ·  DANI TEJEDOR"), juce::Rectangle<float> (sx + 1, 34, 320, 14), juce::Justification::centredLeft);
}

void VoltaEditor::paint (juce::Graphics& g)
{
    auto b = getLocalBounds();

    // fons de marfil amb gra
    g.setGradientFill (juce::ColourGradient (col::ivory.brighter (0.03f), 0, 0, col::ivory.darker (0.02f), 0, (float) b.getHeight(), false));
    g.fillAll();

    auto head = b.removeFromTop (62).toFloat();   // la pinta l'Arcada
    juce::ignoreUnused (head);
    // franja d'enrajolat: un sol blau, dibuix fi
    {
        auto band = juce::Rectangle<float> (0, head.getBottom(), (float) getWidth(), 17.0f);
        g.setColour (col::paper); g.fillRect (band);
        for (float x = 0; x < band.getRight(); x += 17.0f)
        {
            const juce::Point<float> c (x + 8.5f, band.getCentreY());
            juce::Path d; d.addPolygon (c, 4, 5.5f, 0.0f);
            g.setColour (col::cobalt); g.fillPath (d);
            g.setColour (col::paper); g.fillEllipse (c.x - 1.6f, c.y - 1.6f, 3.2f, 3.2f);
            juce::Path q; q.addPolygon ({ x, band.getCentreY() }, 4, 2.2f, 0.0f);
            g.setColour (col::cobalt.withAlpha (0.45f)); g.fillPath (q);
        }
        g.setColour (col::cobalt); g.fillRect (band.withY (band.getBottom() - 1.5f).withHeight (1.5f));
    }

    // seccions gravades
    auto section = [&] (juce::Rectangle<int> r, const juce::String& title)
    {
        auto rf = r.toFloat();
        // targeta neta: fons de paper, vora d'un píxel, sense cargols ni filets
        g.setColour (juce::Colours::black.withAlpha (0.035f)); g.fillRoundedRectangle (rf.translated (0, 2), 10.0f);
        g.setColour (col::paper); g.fillRoundedRectangle (rf, 10.0f);
        g.setColour (col::inkSoft.withAlpha (0.22f)); g.drawRoundedRectangle (rf.reduced (0.5f), 10.0f, 1.0f);
        juce::Font f = sans (10.5f, true); f.setExtraKerningFactor (0.24f);
        g.setFont (f);
        auto tr2 = rf.reduced (16, 6).withHeight (16);
        g.setColour (col::orange); g.fillEllipse (tr2.getX(), tr2.getCentreY() - 2.5f, 5.0f, 5.0f);
        g.setColour (col::inkSoft);
        g.drawText (title.toUpperCase(), tr2.withTrimmedLeft (12), juce::Justification::centredLeft);
    };
    section (secCambra, tr (T_SecCambra, lang));
    section (secCadena, tr (T_SecCadena, lang));
    section (secRetorn, tr (T_SecRetorn, lang));

    // informació de la cambra
    auto info = infoArea.toFloat();
    g.setColour (col::orange);
    g.setFont (serif (14.0f, false, true));
    {
        auto row = info.removeFromTop (20);
        g.drawText (placeText, row, juce::Justification::centredLeft);
        // segell de calibratge
        const juce::Colour sealCol = calibLevel == 0 ? juce::Colour (0xFF3E7D4A) : (calibLevel == 1 ? col::gold.darker (0.35f) : col::inkSoft);
        g.setFont (serif (11.0f, false, true));
        const float tw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), calibText) + 22.0f;
        auto seal = row.removeFromRight (tw).reduced (0, 1);
        g.setColour (sealCol.withAlpha (0.12f)); g.fillRoundedRectangle (seal, 8.0f);
        g.setColour (sealCol); g.drawRoundedRectangle (seal, 8.0f, 1.0f);
        g.fillEllipse (seal.getX() + 7, seal.getCentreY() - 2.5f, 5, 5);
        g.drawText (calibText, seal.withTrimmedLeft (14), juce::Justification::centred);
    }
    g.setColour (col::ink);
    g.setFont (serif (14.5f));
    g.drawFittedText (descText, info.removeFromTop (38).toNearestInt(), juce::Justification::topLeft, 2);
    g.setColour (col::inkSoft);
    g.setFont (serif (12.5f, false, true));
    g.drawText (portaText, info.removeFromTop (18), juce::Justification::centredLeft);

    drawSection (g, sectionArea.toFloat());

    // pista del plànol
    g.setColour (col::inkSoft);
    g.setFont (serif (12.0f, false, true));
    g.drawText (hintText, juce::Rectangle<int> (planArea.getX(), planArea.getBottom() + 4, planArea.getWidth(), 18), juce::Justification::centred);
}

// Tall arquitectònic de la cambra (amplada x alçada, amb una persona per escala) i la cua de la reverb
void VoltaEditor::drawSection (juce::Graphics& g, juce::Rectangle<float> area)
{
    // el tall es dibuixa amb tinta i es passa a cianotípia, com el plànol
    juce::Image img (juce::Image::ARGB, (int) area.getWidth(), (int) area.getHeight(), true);
    {
        juce::Graphics gi (img);
        gi.fillAll (juce::Colours::white);
        drawSectionInk (gi, area.withPosition (0, 0));
    }
    toBlueprintImage (img);
    juce::Graphics::ScopedSaveState ss (g);
    juce::Path card; card.addRoundedRectangle (area, 12.0f);
    g.reduceClipRegion (card);
    g.drawImageAt (img, (int) area.getX(), (int) area.getY());
}

void VoltaEditor::drawSectionInk (juce::Graphics& g, juce::Rectangle<float> area)
{
    const int sala = juce::jlimit (0, kNumSpaces - 1, (int) std::lround (proc.getParam (ids::sala)));
    const SpaceDef& sp = getSpaces()[sala];
    const float mida = juce::jlimit (0.3f, 3.0f, proc.getParam (ids::mida));
    const float rt = sp.rt * juce::jlimit (0.1f, 4.0f, proc.getParam (ids::durada));
    const float Wm = sp.W * mida, Hm = sp.H * mida;


    auto a = area.reduced (12, 8);
    auto title = a.removeFromTop (14);
    {
        juce::Font f = sans (10.0f, true); f.setExtraKerningFactor (0.2f); g.setFont (f);
        g.setColour (col::inkSoft);
        const char* sec[3] = { "SECCI\xc3\x93", "SECCI\xc3\x93N", "SECTION" };
        const char* cua[3] = { "LA CUA", "LA COLA", "THE TAIL" };
        g.drawText (juce::String::fromUTF8 (sec[lang]), title.withWidth (300), juce::Justification::left);
        g.drawText (cua[lang], title.withTrimmedLeft (318), juce::Justification::left);
    }
    auto left = a.removeFromLeft (300);
    a.removeFromLeft (18);
    auto right = a;

    // ---------------- secció
    const bool outdoor = sp.shape == Shape::Trees || sp.shape == Shape::Water || sp.shape == Shape::Rock || sp.shape == Shape::Open;
    const float ground = left.getBottom() - 18.0f;
    const float availW = left.getWidth() - 60.0f, availH = ground - left.getY() - 6.0f;
    const float sc = juce::jmin (availW / juce::jmax (1.0f, Wm), availH / juce::jmax (1.0f, Hm));
    const float w = Wm * sc, h = Hm * sc;
    const float cx = left.getX() + 16.0f + availW * 0.5f;
    const float xl = cx - w * 0.5f, xr = cx + w * 0.5f, top = ground - h;
    const juce::Colour stone (0xFFD9C9A8);

    juce::Path inner;
    const float t = 6.0f;
    auto stoneShell = [&] (const juce::Path& in)
    {
        juce::Path outer;
        juce::PathStrokeType (t * 2.0f, juce::PathStrokeType::mitered).createStrokedPath (outer, in);
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (juce::Rectangle<int> ((int) left.getX(), (int) left.getY(), (int) left.getWidth(), (int) (ground - left.getY())));
        g.setColour (stone); g.fillPath (outer);
        g.reduceClipRegion (outer);
        g.setColour (col::inkSoft.withAlpha (0.45f));
        for (float x = left.getX() - 140; x < left.getRight() + 20; x += 5.0f) g.drawLine (x, ground + 4, x + 120, ground - 120 + 4, 0.7f);
        g.setColour (col::ink); g.strokePath (outer, juce::PathStrokeType (1.0f));
        g.setColour (col::ivory.brighter (0.1f)); g.fillPath (in);
        g.setColour (col::ink); g.strokePath (in, juce::PathStrokeType (1.8f));
    };

    if (! outdoor)
    {
        switch (sp.shape)
        {
            case Shape::Nave: case Shape::Arches:
            {
                const float yw = ground - h * 0.6f;
                inner.startNewSubPath (xl, ground); inner.lineTo (xl, yw);
                inner.cubicTo (xl, yw - (yw - top) * 0.55f, cx - w * 0.18f, top + (yw - top) * 0.12f, cx, top);
                inner.cubicTo (cx + w * 0.18f, top + (yw - top) * 0.12f, xr, yw - (yw - top) * 0.55f, xr, yw);
                inner.lineTo (xr, ground); inner.closeSubPath();
                break;
            }
            case Shape::Dome: case Shape::Octagon: case Shape::Circle:
            {
                const float rise = juce::jmin (w * 0.5f, h * 0.55f);
                const float yw = top + rise;
                inner.startNewSubPath (xl, ground); inner.lineTo (xl, yw);
                inner.cubicTo (xl, yw - rise * 0.55f, cx - w * 0.28f, top, cx, top);
                inner.cubicTo (cx + w * 0.28f, top, xr, yw - rise * 0.55f, xr, yw);
                inner.lineTo (xr, ground); inner.closeSubPath();
                break;
            }
            case Shape::Hut:
            {
                const float yw = ground - h * 0.65f;
                inner.startNewSubPath (xl, ground); inner.lineTo (xl, yw); inner.lineTo (cx, top); inner.lineTo (xr, yw); inner.lineTo (xr, ground); inner.closeSubPath();
                break;
            }
            case Shape::Cave:
            {
                juce::Random rng (sala * 7919 + 3);
                const int n = 26;
                for (int i = 0; i <= n; ++i)
                {
                    const float ang = juce::MathConstants<float>::pi * (1.0f - i / (float) n);
                    const float jr = 1.0f + (rng.nextFloat() - 0.5f) * 0.16f;
                    const float x = cx + std::cos (ang) * w * 0.5f * jr, y = ground - std::sin (ang) * h * jr;
                    if (i == 0) inner.startNewSubPath (x, ground); else inner.lineTo (x, juce::jmin (ground, y));
                }
                inner.lineTo (xr, ground); inner.closeSubPath();
                break;
            }
            default:
            {
                inner.addRectangle (xl, top, w, h);
                break;
            }
        }
        stoneShell (inner);
        if (sp.shape == Shape::Rect)   // bigues
            for (int i = 1; i < 6; ++i)
            {
                g.setColour (col::bakeLt);
                g.fillRect (xl + w * i / 6.0f - 3.0f, top, 6.0f, 6.0f);
            }
        if (sp.shape == Shape::Arches || sp.shape == Shape::Nave)   // finestral
        {
            g.setColour (col::water.withAlpha (0.35f));
            g.fillRoundedRectangle (cx - 4, top + h * 0.28f, 8, h * 0.18f, 4.0f);
        }
    }
    else
    {
        g.setColour (col::ivory.brighter (0.1f)); g.fillRect (left.withBottom (ground));
        juce::Random rng (sala * 31 + 5);
        if (sp.shape == Shape::Open)   // graderia
        {
            juce::Path p; p.startNewSubPath (xl, ground);
            const int steps = 6;
            for (int i = 0; i < steps; ++i)
            {
                const float x = xl + (w * 0.55f) * i / steps, y = ground - h * (i + 1) / steps;
                p.lineTo (x, y); p.lineTo (x + w * 0.55f / steps, y);
            }
            p.lineTo (xl + w * 0.55f, ground); p.closeSubPath();
            g.setColour (stone); g.fillPath (p); g.setColour (col::ink); g.strokePath (p, juce::PathStrokeType (1.4f));
            g.drawLine (xr - 6, ground, xr - 6, ground - h * 0.35f, 2.0f);   // escena
        }
        else if (sp.shape == Shape::Trees)
        {
            for (int i = 0; i < 7; ++i)
            {
                const float x = xl + w * (i + 0.5f) / 7.0f, th = h * (0.6f + 0.4f * rng.nextFloat());
                g.setColour (col::bakeLt); g.drawLine (x, ground, x, ground - th * 0.45f, 2.0f);
                g.setColour (col::leaf.withAlpha (0.8f)); g.fillEllipse (x - th * 0.2f, ground - th, th * 0.4f, th * 0.62f);
            }
        }
        else   // roca o aigua: penya-segats
        {
            juce::Path p; p.startNewSubPath (xl - 10, ground); p.lineTo (xl - 10, top);
            for (int i = 0; i < 8; ++i) p.lineTo (xl + rng.nextFloat() * 12.0f, top + h * i / 8.0f);
            p.lineTo (xl + 6, ground); p.closeSubPath();
            g.setColour (stone); g.fillPath (p); g.setColour (col::ink); g.strokePath (p, juce::PathStrokeType (1.4f));
            if (sp.shape == Shape::Water)
            {
                juce::Path wv; wv.startNewSubPath (xl + 6, ground - 3);
                for (float x = xl + 6; x < xr; x += 8) wv.quadraticTo (x + 4, ground - 7, x + 8, ground - 3);
                g.setColour (col::water); g.strokePath (wv, juce::PathStrokeType (1.6f));
            }
        }
    }
    // terra
    g.setColour (col::ink); g.drawLine (left.getX(), ground, left.getRight(), ground, 1.4f);
    for (float x = left.getX() + 2; x < left.getRight(); x += 6.0f) g.drawLine (x, ground + 1, x - 3, ground + 4, 0.6f);
    // persona per escala (1,70 m)
    {
        const float ph = juce::jmax (6.0f, 1.7f * sc), px = xl + juce::jmax (8.0f, w * 0.2f);
        g.setColour (col::orange);
        g.fillEllipse (px - ph * 0.09f, ground - ph, ph * 0.18f, ph * 0.18f);
        g.drawLine (px, ground - ph * 0.8f, px, ground - ph * 0.38f, juce::jmax (1.2f, ph * 0.1f));
        g.drawLine (px, ground - ph * 0.38f, px - ph * 0.1f, ground, juce::jmax (1.0f, ph * 0.07f));
        g.drawLine (px, ground - ph * 0.38f, px + ph * 0.1f, ground, juce::jmax (1.0f, ph * 0.07f));
    }
    // cotes
    g.setColour (col::inkSoft);
    g.setFont (serif (11.5f, false, true));
    {
        const float x = juce::jmin (left.getRight() - 4.0f, xr + 16.0f);
        g.drawLine (x, top, x, ground, 0.8f);
        g.drawLine (x - 3, top, x + 3, top, 0.8f); g.drawLine (x - 3, ground, x + 3, ground, 0.8f);
        g.drawText (juce::String (Hm, Hm < 10 ? 1 : 0) + " m", juce::Rectangle<float> (x + 4, top + (ground - top) * 0.5f - 8, 44, 16), juce::Justification::centredLeft);
        g.drawText (juce::String (Wm, Wm < 10 ? 1 : 0) + " m", juce::Rectangle<float> (xl - 20, ground + 6, w + 40, 13), juce::Justification::centred);
    }

    // ---------------- cua: envolupant de l'eco en el temps
    {
        auto plot = right.withTrimmedBottom (14).withTrimmedLeft (24);
        const float tMax = juce::jmax (1.0f, rt * 1.15f);
        auto xAt = [&] (float s) { return plot.getX() + plot.getWidth() * s / tMax; };
        auto yAt = [&] (float db) { return plot.getY() + plot.getHeight() * juce::jlimit (0.0f, 1.0f, -db / 60.0f); };
        g.setColour (col::inkSoft.withAlpha (0.12f));
        for (float db : { -20.0f, -40.0f }) g.drawLine (plot.getX(), yAt (db), plot.getRight(), yAt (db), 0.7f);
        juce::Random rng (sala + 11);
        juce::Path wave;
        const int n = 160;
        const float mid = plot.getY();
        for (int i = 0; i <= n; ++i)
        {
            const float s = tMax * i / n;
            const float env = juce::jmax (0.0f, 1.0f - (s / rt));
            const float a = (plot.getHeight()) * env * env * (0.55f + 0.45f * rng.nextFloat());
            const float x = xAt (s);
            if (i == 0) wave.startNewSubPath (x, mid + plot.getHeight() - a * 0.0f);
            wave.lineTo (x, plot.getBottom() - a);
            wave.lineTo (x + plot.getWidth() / n * 0.5f, plot.getBottom());
        }
        g.setGradientFill (juce::ColourGradient (col::orange.withAlpha (0.9f), plot.getX(), 0, col::gold.withAlpha (0.6f), plot.getRight(), 0, false));
        g.strokePath (wave, juce::PathStrokeType (1.0f));
        juce::Path line; line.startNewSubPath (xAt (0), yAt (0)); line.lineTo (xAt (rt), yAt (-60));
        g.setColour (col::ink);
        const float dash[] = { 4.0f, 3.0f };
        juce::PathStrokeType (1.2f).createDashedStroke (line, line, dash, 2);
        g.fillPath (line);
        g.setColour (col::ink); g.drawLine (plot.getX(), plot.getBottom(), plot.getRight(), plot.getBottom(), 1.0f);
        g.setFont (sans (10.0f));
        g.setColour (col::inkSoft);
        for (float s = 0; s <= tMax + 0.001f; s += (tMax > 6 ? 2.0f : (tMax > 3 ? 1.0f : 0.5f)))
            g.drawText (juce::String (s, s == (int) s ? 0 : 1) + "s", juce::Rectangle<float> (xAt (s) - 16, plot.getBottom() + 1, 32, 12), juce::Justification::centred);
        g.drawText ("0", juce::Rectangle<float> (right.getX(), yAt (0) - 6, 20, 12), juce::Justification::centredRight);
        g.drawText ("-60", juce::Rectangle<float> (right.getX(), yAt (-60) - 12, 22, 12), juce::Justification::centredRight);
        g.setColour (col::ink);
        g.setFont (serif (24.0f));
        const juce::String rtS = juce::String (rt, rt < 10 ? 1 : 0) + " s";
        g.drawText (rtS, plot.withTrimmedLeft (plot.getWidth() * 0.45f).withHeight (28), juce::Justification::centredRight);
        g.setColour (col::inkSoft); g.setFont (sans (10.0f, true));
        g.drawText ("RT60", plot.withTrimmedLeft (plot.getWidth() * 0.45f).withTrimmedTop (28).withHeight (12), juce::Justification::centredRight);
    }
}

void VoltaEditor::resized()
{
    // capçalera
    arcada.setBounds (0, 0, getWidth(), 62);
    arcada.toBack();
    prevBtn.setBounds (520, 17, 30, 30);
    presetBox.setBounds (554, 17, 330, 30);
    nextBtn.setBounds (888, 17, 30, 30);
    for (int i = 0; i < 3; ++i) langBtn[i].setBounds (938 + i * 48, 17, 42, 30);

    // columna esquerra
    salaBox.setBounds (24, 86, 560, 42);
    infoArea = { 26, 134, 556, 74 };
    planArea = { 24, 210, 560, 330 };
    sectionArea = { 24, 566, 560, 122 };
    plan.setBounds (planArea);

    // columna dreta: tres seccions amb el mateix ritme; el VU va al Retorn (és el nivell que torna)
    const int X = 604, Wd = 472;
    secCambra = { X, 86, Wd, 196 };
    secCadena = { X, 290, Wd, 150 };
    secRetorn = { X, 448, Wd, 240 };

    // LA CAMBRA
    placeKnob (kPredelay, X + 14,  110);
    placeKnob (kDurada,   X + 104, 110);
    placeKnob (kMida,     X + 194, 110);
    placeKnob (kPorta,    X + 284, 110);
    placeKnob (kRess,     X + 374, 110);
    ambientBtn.setBounds (X + 18, 238, 160, 26);
    notaLbl.setBounds    (X + 300, 240, 56, 22);
    notaBox.setBounds    (X + 356, 238, 100, 28);

    // LA CADENA
    altaveuLbl.setBounds (X + 16, 314, 120, 18);
    altaveuBox.setBounds (X + 16, 334, 150, 28);
    microLbl.setBounds   (X + 16, 370, 120, 18);
    microBox.setBounds   (X + 16, 390, 150, 28);
    placeKnob (kCinta,   X + 196, 314);
    placeKnob (kWow,     X + 286, 314);
    placeKnob (kValvula, X + 376, 314);

    // EL RETORN
    placeKnob (kGreus,   X + 14,  472);
    placeKnob (kAguts,   X + 104, 472);
    placeKnob (kEdat,    X + 194, 472);
    placeKnob (kMix,     X + 284, 472);
    placeKnob (kSortida, X + 374, 472);
    vu.setBounds (X + (Wd - 300) / 2, 584, 300, 96);
}
