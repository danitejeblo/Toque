// ChampinAudio Paella — interfície
#include "PluginEditor.h"
#include "BinaryData.h"

namespace paella
{
using juce::Graphics; using juce::Colour;
constexpr float kA0 = juce::MathConstants<float>::pi * 1.25f;
constexpr float kA1 = juce::MathConstants<float>::pi * 2.75f;

// ===================================================================== Fonts i utilitats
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
    juce::String num (double v, int dec) { return juce::String (v, dec).replaceCharacter ('.', ','); }
    juce::String minusNum (double v, int dec) { return (v < 0 ? juce::String::fromUTF8 (u8"−") : juce::String()) + num (std::abs (v), dec); }
    juce::Point<float> onCircle (juce::Point<float> c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }

    const double kTargets[] = { -14.0, -16.0, -14.0, -10.0 };
}

juce::Font fonts::serif (float h, bool italic) { return juce::Font (juce::FontOptions (italic ? serifItTf() : serifTf()).withHeight (h)); }
juce::Font fonts::ui (float h, bool bold)      { return juce::Font (juce::FontOptions (bold ? uiBoldTf() : uiTf()).withHeight (h)); }

// ===================================================================== Look
// ===================================================================== Interruptor
SegSwitch::SegSwitch (juce::RangedAudioParameter& p, int numOptions, bool vertical)
    : att (p, [this] (float v) { value = (int) std::lround (v); repaint(); }), n (numOptions), vert (vertical)
{
    att.sendInitialUpdate();
}

juce::Rectangle<float> SegSwitch::seg (int i) const
{
    auto r = getLocalBounds().toFloat().reduced (3.f);
    if (vert) { const float hh = r.getHeight() / n; return { r.getX(), r.getY() + i * hh, r.getWidth(), hh }; }
    const float ww = r.getWidth() / n; return { r.getX() + i * ww, r.getY(), ww, r.getHeight() };
}

void SegSwitch::mouseUp (const juce::MouseEvent& e)
{
    for (int i = 0; i < n; ++i)
        if (seg (i).expanded (3.f).contains (e.position)) { att.setValueAsCompleteGesture ((float) i); value = i; repaint(); return; }
}

void SegSwitch::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const float rr = vert ? 14.f : r.getHeight() * 0.5f;
    g.setColour (night::card); g.fillRoundedRectangle (r, rr);
    auto s = seg (juce::jlimit (0, n - 1, value));
    const float sr = vert ? 11.f : s.getHeight() * 0.5f;
    { juce::Path sh; sh.addRoundedRectangle (s, sr); juce::DropShadow (col::shadow.withAlpha (0.15f), 6, { 0, 2 }).drawForPath (g, sh); }
    g.setColour (night::saffron); g.fillRoundedRectangle (s, sr);
    for (int i = 0; i < n && i < labels.size(); ++i)
    {
        g.setColour (i == value ? juce::Colour (0xff231204) : night::dim);
        g.setFont (fonts::ui (12.5f, i == value));
        g.drawFittedText (labels[i], seg (i).toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }
}

// ===================================================================== La paella
namespace
{
    constexpr float kPi2 = juce::MathConstants<float>::twoPi;
    constexpr int kScale = 2;   // les imatges es pinten al doble perquè es vegin nítides a pantalla retina

    // una flama: llàgrima amb capes transparents perquè la vora quedi suau
    juce::Image makeFlame (Colour outer, Colour mid, Colour tip)
    {
        juce::Image im (juce::Image::ARGB, 96, 192, true);
        Graphics g (im);
        for (int i = 0; i < 6; ++i)
        {
            const float s = 1.0f - i * 0.11f, w = 40.0f * s, hh = 180.0f * s, cx = 48.0f, base = 184.0f;
            juce::Path p;
            p.startNewSubPath (cx, base);
            p.cubicTo (cx - w * 1.25f, base - hh * 0.02f, cx - w * 0.75f, base - hh * 0.45f, cx - w * 0.12f, base - hh * 0.66f);
            p.cubicTo (cx + w * 0.10f, base - hh * 0.78f, cx - w * 0.12f, base - hh * 0.92f, cx + w * 0.10f, base - hh);
            p.cubicTo (cx + w * 0.14f, base - hh * 0.72f, cx + w * 1.05f, base - hh * 0.46f, cx + w * 0.92f, base - hh * 0.22f);
            p.cubicTo (cx + w * 0.85f, base - hh * 0.04f, cx + w * 0.4f, base, cx, base);
            p.closeSubPath();
            juce::ColourGradient gr (mid.withAlpha (0.42f), cx, base, tip.withAlpha (0.0f), cx, base - hh, false);
            gr.addColour (0.55, outer.withAlpha (0.40f));
            g.setGradientFill (gr); g.fillPath (p);
        }
        return im;
    }

    juce::Image makeRadial (int size, Colour c)
    {
        juce::Image im (juce::Image::ARGB, size, size, true);
        Graphics g (im);
        const float r = size * 0.5f;
        juce::ColourGradient gr (c, r, r, c.withAlpha (0.0f), r, 0.0f, true);
        gr.addColour (0.45, c.withMultipliedAlpha (0.45f));
        g.setGradientFill (gr); g.fillEllipse (0, 0, (float) size, (float) size);
        return im;
    }

    void softShadow (Graphics& g, const juce::Path& p, float alpha, int radius, juce::Point<int> off)
    { juce::DropShadow (juce::Colours::black.withAlpha (alpha), radius, off).drawForPath (g, p); }

    // tros irregular (pollastre, conill): taca arrodonida amb volum i marques de daurat
    void piece (Graphics& g, juce::Random& r, juce::Point<float> c, float sz, Colour base)
    {
        juce::Path p;
        const int n = 9;
        std::vector<juce::Point<float>> pt;
        const float rot = r.nextFloat() * kPi2;
        for (int i = 0; i < n; ++i)
        {
            const float a = kPi2 * i / n, rr = sz * (0.70f + 0.50f * r.nextFloat());
            const float x = rr * 1.28f * std::cos (a), y = rr * 0.72f * std::sin (a);
            pt.push_back ({ c.x + x * std::cos (rot) - y * std::sin (rot), c.y + x * std::sin (rot) + y * std::cos (rot) });
        }
        p.startNewSubPath ((pt[n - 1] + pt[0]) * 0.5f);
        for (int i = 0; i < n; ++i) p.quadraticTo (pt[(size_t) i], (pt[(size_t) i] + pt[(size_t) ((i + 1) % n)]) * 0.5f);
        p.closeSubPath();
        softShadow (g, p, 0.45f, 10, { 2, 5 });
        g.setGradientFill (juce::ColourGradient (base.brighter (0.45f), c.x - sz * 0.5f, c.y - sz * 0.6f, base.darker (0.55f), c.x + sz * 0.6f, c.y + sz * 0.7f, true));
        g.fillPath (p);
        g.saveState(); g.reduceClipRegion (p);
        for (int i = 0; i < 26; ++i)
        {
            g.setColour ((i % 3 == 0 ? Colour (0xff4a2008) : Colour (0xffffd489)).withAlpha (0.18f + 0.22f * r.nextFloat()));
            const float d = sz * (0.08f + 0.22f * r.nextFloat());
            g.fillEllipse (c.x + (r.nextFloat() - 0.5f) * sz * 1.7f, c.y + (r.nextFloat() - 0.5f) * sz * 1.3f, d, d * 0.7f);
        }
        g.restoreState();
    }

    // forma allargada i corbada (bajoqueta, pebrot)
    void bean (Graphics& g, juce::Point<float> c, float len, float thick, float ang, Colour col, float bend)
    {
        juce::Path p;
        p.startNewSubPath (-len * 0.5f, 0);
        p.quadraticTo (0, len * bend, len * 0.5f, 0);
        juce::Path s;
        juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (s, p, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
        softShadow (g, s, 0.4f, 8, { 1, 4 });
        g.setColour (col); g.fillPath (s);
        g.setColour (col.brighter (0.5f).withAlpha (0.55f));
        g.strokePath (p, juce::PathStrokeType (thick * 0.22f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                      juce::AffineTransform::translation (0, -thick * 0.18f).rotated (ang).translated (c.x, c.y));
    }
}

PaellaView::PaellaView (PaellaProcessor& p)
    : att (*p.apvts.getParameter ("coccio"), [this] (float v) { value = v; repaint(); })
{
    att.sendInitialUpdate();
}

juce::Point<float> PaellaView::centre() const { return { getWidth() * 0.5f, getHeight() * 0.5f }; }
float PaellaView::radius() const { return getHeight() * 0.335f; }
float PaellaView::angleFor (float v) const { return kA0 + juce::jlimit (0.f, 100.f, v) / 100.f * (kA1 - kA0); }

float PaellaView::valueForPoint (juce::Point<float> pt) const
{
    const auto c = centre();
    float a = std::atan2 (pt.x - c.x, -(pt.y - c.y));
    if (a < 0) a += kPi2;
    const float pi = juce::MathConstants<float>::pi;
    if (a <= 0.75f * pi) a += kPi2;
    else if (a < 1.25f * pi) return a < pi ? 100.f : 0.f;
    return juce::jlimit (0.f, 100.f, (a - kA0) / (kA1 - kA0) * 100.f);
}

void PaellaView::resized() { renderImages(); }

void PaellaView::renderImages()
{
    const float R = radius();
    if (R < 20) return;
    juce::Random r (1979);
    flameImg = makeFlame (Colour (0xffff3d0c), Colour (0xffff9d1c), Colour (0xffd21a05));
    coreImg  = makeFlame (Colour (0xffffb21f), Colour (0xfffff2ae), Colour (0xffff6a10));
    steamImg = makeRadial (128, Colour (0xfffff6e6).withAlpha (0.5f));

    // ---- llits de llenya: troncs que ixen per davall de la paella
    {
        const int S = juce::roundToInt (R * 3.0f);
        bedImg = juce::Image (juce::Image::ARGB, S * kScale, S * kScale, true);
        Graphics g (bedImg); g.addTransform (juce::AffineTransform::scale ((float) kScale));
        const float cx = S * 0.5f, cy = S * 0.5f;
        const float angles[] = { 0.55f, 2.45f, 3.75f, 5.75f, 1.35f, 4.85f };
        for (int i = 0; i < 6; ++i)
        {
            const float len = R * (i < 4 ? 0.60f : 0.45f), th = R * (i < 4 ? 0.17f : 0.13f);
            const auto t = juce::AffineTransform::rotation (angles[i]).translated (cx, cy);
            juce::Path log; log.addRoundedRectangle (-th * 0.5f, -(R * 0.82f + len), th, len, th * 0.35f);
            juce::Path lt = log; lt.applyTransform (t);
            softShadow (g, lt, 0.5f, 12, { 0, 4 });
            g.saveState(); g.addTransform (t);
            g.setGradientFill (juce::ColourGradient (Colour (0xff7a4a26), -th * 0.5f, 0, Colour (0xff2c170a), th * 0.5f, 0, false));
            g.fillPath (log);
            for (int k = 0; k < 9; ++k)
            {
                const float x = (r.nextFloat() - 0.5f) * th * 0.75f, y = -(R * 0.82f + len * r.nextFloat());
                g.setColour (Colour (0xff1c0e05).withAlpha (0.6f)); g.drawLine (x, y, x, y + len * 0.16f, 1.2f);
            }
            g.setColour (Colour (0xffd9a566)); g.fillEllipse (-th * 0.5f, -(R * 0.82f + len) - th * 0.16f, th, th * 0.42f);
            g.setColour (Colour (0xff7a4a26)); g.drawEllipse (-th * 0.27f, -(R * 0.82f + len) - th * 0.07f, th * 0.54f, th * 0.22f, 1.0f);
            g.setGradientFill (juce::ColourGradient (Colour (0x00ff6a14), 0, -(R * 0.82f + len * 0.7f), Colour (0xccff6a14), 0, -R * 0.82f, false));
            g.fillPath (log);
            g.restoreState();
        }
    }

    // ---- la paella de ferro amb les dues anses
    {
        const int S = juce::roundToInt (R * 3.0f);
        panImg = juce::Image (juce::Image::ARGB, S * kScale, S * kScale, true);
        Graphics g (panImg); g.addTransform (juce::AffineTransform::scale ((float) kScale));
        const float cx = S * 0.5f, cy = S * 0.5f;
        for (int side : { -1, 1 })
        {
            juce::Path h;
            h.startNewSubPath (cx + side * R * 0.95f, cy - R * 0.24f);
            h.cubicTo (cx + side * R * 1.26f, cy - R * 0.27f, cx + side * R * 1.26f, cy + R * 0.27f, cx + side * R * 0.95f, cy + R * 0.24f);
            juce::Path s; juce::PathStrokeType (R * 0.085f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (s, h);
            softShadow (g, s, 0.55f, 14, { 0, 7 });
            g.setGradientFill (juce::ColourGradient (Colour (0xffc8ccc9), cx, cy - R * 0.3f, Colour (0xff4a4d4c), cx, cy + R * 0.3f, false));
            g.fillPath (s);
        }
        juce::Path disc; disc.addEllipse (cx - R, cy - R, R * 2, R * 2);
        softShadow (g, disc, 0.7f, 28, { 0, 12 });
        juce::ColourGradient steel (Colour (0xffdfe2de), cx - R * 0.7f, cy - R * 0.7f, Colour (0xff3c3d3c), cx + R * 0.7f, cy + R * 0.7f, false);
        steel.addColour (0.45, Colour (0xff7d807d)); steel.addColour (0.75, Colour (0xff595b59));
        g.setGradientFill (steel); g.fillPath (disc);
        g.setColour (juce::Colours::white.withAlpha (0.4f)); g.drawEllipse (cx - R + 2, cy - R + 2, R * 2 - 4, R * 2 - 4, 1.5f);
        const float Ri = R * 0.91f;
        g.setColour (Colour (0xff1d1a17)); g.fillEllipse (cx - Ri, cy - Ri, Ri * 2, Ri * 2);
    }

    // ---- l'arròs i el que hi va: bajoqueta, garrofó, pollastre i conill, tomaca, romaní i vaquetes
    const float Ri = R * 0.885f;
    const int S = juce::roundToInt (Ri * 2.0f) + 4;
    const float cx = S * 0.5f, cy = S * 0.5f;
    auto spot = [&] (float maxR) { const float rr = std::sqrt (r.nextFloat()) * maxR, th = r.nextFloat() * kPi2; return juce::Point<float> (cx + rr * std::cos (th), cy + rr * std::sin (th)); };
    auto grain = [&] (Graphics& g, juce::Point<float> at, float l, float t, Colour col)
    {
        juce::Path p; p.addEllipse (-l * 0.5f, -t * 0.5f, l, t);
        g.setColour (col); g.fillPath (p, juce::AffineTransform::rotation (r.nextFloat() * kPi2).translated (at.x, at.y));
    };
    {
        riceImg = juce::Image (juce::Image::ARGB, S * kScale, S * kScale, true);
        Graphics g (riceImg); g.addTransform (juce::AffineTransform::scale ((float) kScale));
        juce::Path disc; disc.addEllipse (cx - Ri, cy - Ri, Ri * 2, Ri * 2);
        g.reduceClipRegion (disc);
        juce::ColourGradient base (Colour (0xfff7b51f), cx - Ri * 0.3f, cy - Ri * 0.35f, Colour (0xffc9770d), cx + Ri, cy + Ri * 0.6f, true);
        g.setGradientFill (base); g.fillPath (disc);
        const Colour rice[] = { Colour (0xffffd24a), Colour (0xffffc12e), Colour (0xffeea21a), Colour (0xffffe08a), Colour (0xffd98a12) };
        const float gl = R * 0.043f;
        for (int i = 0; i < 6500; ++i)
        {
            const auto at = spot (Ri);
            grain (g, at.translated (0.8f, 1.0f), gl, gl * 0.46f, Colour (0x55703a00));
            grain (g, at, gl, gl * 0.46f, rice[r.nextInt (5)]);
        }
        // bombolles d'oli i taques de sofregit
        for (int i = 0; i < 90; ++i)
        {
            const auto at = spot (Ri * 0.92f); const float d = R * (0.012f + 0.03f * r.nextFloat());
            g.setColour (Colour (i % 4 == 0 ? 0x66b8300a : 0x40a85a00)); g.fillEllipse (at.x, at.y, d, d * 0.8f);
        }
        auto ring = [&] (float frac, float a) { return juce::Point<float> (cx + Ri * frac * std::sin (a), cy - Ri * frac * std::cos (a)); };
        // bajoquetes
        const float ba[][3] = { { .42f, .3f, .5f }, { .62f, 2.2f, 2.0f }, { .50f, 4.1f, 1.1f }, { .70f, 5.4f, -.6f }, { .22f, 3.0f, -1.2f }, { .72f, 1.1f, .2f }, { .66f, 3.55f, 2.6f }, { .30f, 5.9f, 1.9f } };
        for (const auto& b : ba) bean (g, ring (b[0], b[1]), R * 0.27f, R * 0.052f, b[2], Colour (0xff4f7d25), 0.13f);
        // pollastre i conill
        const float pc[][3] = { { .55f, .95f, .150f }, { .58f, 2.75f, .130f }, { .34f, 4.6f, .140f }, { .66f, 4.55f, .105f }, { .60f, 6.0f, .125f }, { .12f, 1.6f, .115f } };
        for (const auto& q : pc) {
            const auto at = ring (q[0], q[1]);
            if (q[2] > 0.128f)   // cuixetes: l'os que ix
            {
                const float a = q[1] * 2.3f, len = R * q[2] * 1.9f;
                const juce::Point<float> end (at.x + len * std::cos (a), at.y + len * std::sin (a));
                g.setColour (Colour (0xffead9b4)); g.drawLine ({ at, end }, R * 0.034f);
                g.fillEllipse (juce::Rectangle<float> (R * 0.052f, R * 0.052f).withCentre (end));
            }
            piece (g, r, at, R * q[2], Colour (0xffc26d1c));
        }
        // tires de pebrot roig
        const float pe[][3] = { { .30f, .75f, -.5f }, { .40f, 2.55f, .9f }, { .74f, 5.0f, 2.4f } };
        for (const auto& b : pe) bean (g, ring (b[0], b[1]), R * 0.24f, R * 0.045f, b[2], Colour (0xffc62a0f), 0.10f);
        // garrofó
        const float ga[][2] = { { .76f, .55f }, { .36f, 1.9f }, { .78f, 2.55f }, { .20f, 4.9f }, { .55f, 3.35f }, { .80f, 3.95f }, { .45f, 5.6f }, { .73f, 6.15f }, { .10f, .2f } };
        for (const auto& q : ga) bean (g, ring (q[0], q[1]), R * 0.055f, R * 0.075f, r.nextFloat() * kPi2, Colour (0xffefe2b4), 0.3f);
        // vaquetes (caragols)
        const float vq[][2] = { { .80f, 1.6f }, { .48f, 5.05f }, { .76f, 4.25f } };
        for (const auto& q : vq)
        {
            const auto at = ring (q[0], q[1]); const float d = R * 0.11f;
            juce::Path e; e.addEllipse (at.x - d * .5f, at.y - d * .5f, d, d);
            softShadow (g, e, 0.45f, 7, { 1, 3 });
            g.setColour (Colour (0xff8d7458)); g.fillPath (e);
            juce::Path sp; sp.startNewSubPath (at);
            for (int k = 1; k <= 40; ++k) { const float t = k / 40.0f, a = t * 4.2f * juce::MathConstants<float>::pi; sp.lineTo (at.x + std::cos (a) * d * 0.46f * t, at.y + std::sin (a) * d * 0.46f * t); }
            g.setColour (Colour (0xff3d2a1a)); g.strokePath (sp, juce::PathStrokeType (1.3f));
        }
        // brancó de romaní
        {
            const auto a0 = ring (0.62f, 5.15f), a1 = ring (0.12f, 0.0f);
            const auto ctl = (a0 + a1) * 0.5f + juce::Point<float> (-R * 0.14f, -R * 0.06f);
            juce::Path st; st.startNewSubPath (a0); st.quadraticTo (ctl, a1);
            g.setColour (Colour (0xff4a3a18)); g.strokePath (st, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            const float L = st.getLength();
            for (float d = 6; d < L; d += R * 0.030f)
            {
                const auto p = st.getPointAlongPath (d), q = st.getPointAlongPath (juce::jmin (L, d + 3.0f));
                const float dir = std::atan2 (q.y - p.y, q.x - p.x);
                for (int sgn : { -1, 1 })
                {
                    const float a = dir + sgn * (0.75f + 0.3f * r.nextFloat()), ln = R * 0.085f * (1.0f - 0.45f * d / L);
                    g.setColour (Colour (r.nextBool() ? 0xff2f5a2a : 0xff497a3a));
                    g.drawLine (p.x, p.y, p.x + std::cos (a) * ln, p.y + std::sin (a) * ln, 2.3f);
                }
            }
        }
        // brins de safrà
        for (int i = 0; i < 60; ++i)
        {
            const auto at = spot (Ri * 0.9f); const float a = r.nextFloat() * kPi2;
            g.setColour (Colour (0xffc01c06).withAlpha (0.85f)); g.drawLine (at.x, at.y, at.x + std::cos (a) * R * 0.03f, at.y + std::sin (a) * R * 0.03f, 1.2f);
        }
        // ombra interior de la vora
        juce::ColourGradient sh (juce::Colours::transparentBlack, cx, cy, Colour (0xa0301000), cx, cy - Ri, true);
        sh.addColour (0.82, juce::Colours::transparentBlack);
        g.setGradientFill (sh); g.fillEllipse (cx - Ri, cy - Ri, Ri * 2, Ri * 2);
    }
    // ---- el socarrat: vora i clapes torrades, que apareixen amb la cocció
    {
        toastImg = juce::Image (juce::Image::ARGB, S * kScale, S * kScale, true);
        Graphics g (toastImg); g.addTransform (juce::AffineTransform::scale ((float) kScale));
        juce::Path disc; disc.addEllipse (cx - Ri, cy - Ri, Ri * 2, Ri * 2);
        g.reduceClipRegion (disc);
        g.setColour (Colour (0x445a2200)); g.fillPath (disc);
        for (int i = 0; i < 2600; ++i)
        {
            const float rr = Ri * (1.0f - 0.34f * r.nextFloat() * r.nextFloat()), th = r.nextFloat() * kPi2;
            grain (g, { cx + rr * std::cos (th), cy + rr * std::sin (th) }, R * 0.055f, R * 0.028f,
                   Colour (r.nextBool() ? 0xff4a1c02 : 0xff231004).withAlpha (0.35f + 0.5f * r.nextFloat()));
        }
        for (int i = 0; i < 34; ++i)
        {
            const auto at = spot (Ri * 0.85f); const float d = R * (0.10f + 0.20f * r.nextFloat());
            g.setGradientFill (juce::ColourGradient (Colour (0x885a2303), at.x, at.y, Colour (0x005a2303), at.x + d * 0.5f, at.y, true));
            g.fillEllipse (at.x - d * 0.5f, at.y - d * 0.5f, d, d);
        }
    }
    // ---- afegits: xoriço (la recepta prohibida) i llimona
    xoricoImg = juce::Image (juce::Image::ARGB, S * kScale, S * kScale, true);
    {
        Graphics g (xoricoImg); g.addTransform (juce::AffineTransform::scale ((float) kScale));
        for (int i = 0; i < 9; ++i)
        {
            const auto at = spot (Ri * 0.75f); const float d = R * 0.15f;
            juce::Path e; e.addEllipse (at.x - d * .5f, at.y - d * .5f, d, d * 0.9f);
            softShadow (g, e, 0.5f, 8, { 1, 4 });
            g.setColour (Colour (0xffa81708)); g.fillPath (e);
            for (int k = 0; k < 7; ++k) { g.setColour (Colour (0xffe8b8a0)); g.fillEllipse (at.x + (r.nextFloat() - .5f) * d * .7f, at.y + (r.nextFloat() - .5f) * d * .6f, d * .09f, d * .09f); }
        }
    }
    lemonImg = juce::Image (juce::Image::ARGB, S * kScale, S * kScale, true);
    {
        Graphics g (lemonImg); g.addTransform (juce::AffineTransform::scale ((float) kScale));
        for (float a : { 0.78f, 2.35f, 3.93f, 5.50f })
        {
            const float d = R * 0.34f;
            juce::Path w; w.addCentredArc (0, 0, d * 0.5f, d * 0.5f, 0, -1.57f, 1.57f, true); w.closeSubPath();
            w.applyTransform (juce::AffineTransform::rotation (a + 3.14f).translated (cx + Ri * 0.74f * std::sin (a), cy - Ri * 0.74f * std::cos (a)));
            softShadow (g, w, 0.5f, 9, { 1, 5 });
            g.setColour (Colour (0xfffff08a)); g.fillPath (w);
            g.setColour (Colour (0xffe6b800)); g.strokePath (w, juce::PathStrokeType (3.0f));
        }
    }

    const auto c = centre();
    ringTrack.clear();
    ringTrack.addCentredArc (c.x, c.y, R + 13, R + 13, 0, kA0, kA1, true);
}

void PaellaView::setLive (const Live& l)
{
    live = l;
    const float target = juce::jlimit (0.0f, 1.0f, value / 100.0f * 0.95f + 0.12f * l.color + 0.02f * juce::jmin (6.0f, l.limGr));
    cook += (target - cook) * 0.12f;
    const float loud = juce::jlimit (0.0f, 1.0f, (l.level + 36.0f) / 34.0f);
    const float want = l.off ? 0.0f : juce::jlimit (0.0f, 1.0f, l.llenya);
    fire += (want - fire) * 0.15f;
    const float hit = l.off ? 0.0f : juce::jlimit (0.0f, 1.0f, l.punch / 3.5f) * loud;
    kick = juce::jmax (hit, kick * 0.80f);
    phase += 0.033;

    const auto c = centre(); const float R = radius();
    for (auto& s : sparks)
    {
        if (s.life > 0)
        {
            s.x += s.vx; s.y += s.vy; s.vy -= 0.05f; s.vx += (rnd.nextFloat() - 0.5f) * 0.5f; s.life -= 0.035f;
        }
        else if (rnd.nextFloat() < fire * (0.006f + 0.16f * kick))
        {
            const float a = rnd.nextFloat() * kPi2, v = 1.0f + 2.5f * rnd.nextFloat() + 2.0f * kick;
            s = { c.x + R * 1.03f * std::sin (a), c.y - R * 1.03f * std::cos (a), std::sin (a) * v, -std::cos (a) * v - 0.6f, 1.0f };
        }
    }
    repaint();
}

void PaellaView::drawFlames (Graphics& g, int count, float r0, float len, float width, const juce::Image& im, float alpha, float speed, float offset)
{
    const auto c = centre();
    for (int i = 0; i < count; ++i)
    {
        const float a = kPi2 * (i + offset) / count;
        const float wob = 0.55f * std::sin ((float) phase * speed + i * 2.39f) + 0.45f * std::sin ((float) phase * speed * 1.73f + i * 5.11f);
        const float l = len * (0.78f + 0.34f * wob + 0.25f * std::sin (i * 7.7f));
        const float w = width * (1.0f - 0.18f * wob);
        g.setOpacity (alpha);
        g.drawImageTransformed (im, juce::AffineTransform::translation (-48.0f, -184.0f)
                                        .scaled (w / 80.0f, l / 180.0f)
                                        .rotated (a + 0.10f * std::sin ((float) phase * speed * 0.8f + i))
                                        .translated (c.x + r0 * std::sin (a), c.y - r0 * std::cos (a)));
    }
}

void PaellaView::drawMeter (Graphics& g, float x, float gr, const juce::String& name)
{
    const auto c = centre(); const float R = radius();
    const auto bar = juce::Rectangle<float> (x - 5, c.y - R * 0.66f, 10, R * 1.32f);
    g.setColour (juce::Colour (0x66000000)); g.fillRoundedRectangle (bar, 5.0f);
    const float f = juce::jlimit (0.f, 1.f, gr / 12.f);
    if (f > 0.004f)
    {
        g.setColour (gr < 3 ? night::saffron : (gr < 6 ? night::ember : night::flame));
        g.fillRoundedRectangle (bar.withHeight (juce::jmax (6.0f, bar.getHeight() * f)), 5.0f);
    }
    g.setColour (night::dim);
    drawTracked (g, name, { x - 55, bar.getY() - 24, 110, 14 }, fonts::ui (10.5f, true), 0.2f, juce::Justification::centred);
    g.setColour (night::ink); g.setFont (fonts::ui (15.f, true));
    g.drawText (gr > 0.05f ? minusNum (-gr, 1) + " dB" : juce::String ("0 dB"), juce::Rectangle<float> (x - 45, bar.getBottom() + 7, 90, 18), juce::Justification::centred);
}

void PaellaView::paint (Graphics& g)
{
    const auto c = centre(); const float R = radius();
    if (! riceImg.isValid()) return;
    auto place = [&] (const juce::Image& im, float alpha)
    {
        g.setOpacity (alpha);
        g.drawImageTransformed (im, juce::AffineTransform::translation (-im.getWidth() * 0.5f, -im.getHeight() * 0.5f)
                                        .scaled (1.0f / kScale).translated (c.x, c.y));
    };
    // resplendor del foc
    const float gs = R * (3.0f + 0.9f * fire + 0.45f * kick);
    g.setImageResamplingQuality (Graphics::lowResamplingQuality);   // resplendor i flames són difuses: així costen molt menys
    {
        const float ga = juce::jlimit (0.0f, 1.0f, 0.10f + 0.42f * fire + 0.16f * kick);
        const float rg = juce::jmin (gs * 0.5f, getHeight() * 0.5f);
        juce::ColourGradient gr (juce::Colour (0xffff6a14).withAlpha (ga), c.x, c.y, juce::Colour (0x00ff6a14), c.x + rg, c.y, true);
        gr.addColour (0.55, juce::Colour (0xffff6a14).withAlpha (ga * 0.45f));
        g.setGradientFill (gr); g.fillEllipse (c.x - rg, c.y - rg, rg * 2, rg * 2);
    }
    place (bedImg, 1.0f);

    // flames: llengües llargues darrere de la paella i una corona més viva a la vora
    if (fire > 0.01f)
    {
        const float len = R * (0.20f + 0.40f * fire + 0.16f * kick);
        drawFlames (g, 19, R * 0.95f, len * 1.20f, R * 0.35f, flameImg, 1.0f, 5.3f, 0.0f);
        drawFlames (g, 17, R * 0.95f, len * 0.95f, R * 0.31f, flameImg, 0.9f, 6.4f, 0.5f);
        drawFlames (g, 27, R * 0.97f, len * 0.66f, R * 0.18f, coreImg, 1.0f, 7.9f, 0.37f);
    }
    g.setImageResamplingQuality (Graphics::mediumResamplingQuality);
    place (panImg, 1.0f);
    place (riceImg, 1.0f);
    place (toastImg, juce::jlimit (0.0f, 1.0f, (cook - 0.25f) * 1.45f));
    if (value < 25.f) // cru: l'arròs blanqueja
    {
        g.setColour (juce::Colour (0xfffff6dc).withAlpha ((25.f - value) / 25.f * 0.5f));
        g.fillEllipse (c.x - R * 0.885f, c.y - R * 0.885f, R * 1.77f, R * 1.77f);
    }
    if (live.xorico) place (xoricoImg, 1.0f);
    if (live.llimona) place (lemonImg, 1.0f);

    // fum
    for (int i = 0; i < 7; ++i)
    {
        const float t = std::fmod ((float) phase * 0.16f + i * 0.143f, 1.0f);
        const float x = c.x + R * 0.55f * std::sin (i * 2.7f) + 16.0f * std::sin ((float) phase * 0.9f + i);
        const float y = c.y + R * 0.35f * std::cos (i * 1.9f) - t * R * 0.95f;
        const float d = R * (0.25f + 0.55f * t);
        g.setOpacity ((live.off ? 0.06f : 0.10f + 0.16f * fire + (live.cremat ? 0.25f : 0.0f)) * std::sin (t * juce::MathConstants<float>::pi));
        g.drawImage (steamImg, juce::Rectangle<float> (d, d).withCentre ({ x, y }));
    }
    // espurnes
    for (const auto& s : sparks)
        if (s.life > 0)
        {
            g.setColour (night::ember.interpolatedWith (juce::Colour (0xffffe9a0), s.life).withAlpha (juce::jmin (1.0f, s.life * 1.3f)));
            g.fillEllipse (s.x - 1.8f, s.y - 1.8f, 3.6f, 3.6f);
        }

    // l'arc de la Cocció
    g.setColour (juce::Colour (0x99000000));
    g.strokePath (ringTrack, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float a = angleFor (value);
    {
        // trams curts per no crear paths a cada fotograma
        const int n = juce::jmax (1, (int) (value * 0.9f));
        for (int i = 0; i < n; ++i)
        {
            const float a1 = kA0 + (a - kA0) * i / n, a2 = kA0 + (a - kA0) * (i + 1) / n;
            g.setColour (night::saffron.interpolatedWith (night::flame, (float) i / 90.0f));
            g.drawLine (c.x + (R + 13) * std::sin (a1), c.y - (R + 13) * std::cos (a1), c.x + (R + 13) * std::sin (a2), c.y - (R + 13) * std::cos (a2), 5.0f);
        }
    }
    const juce::Point<float> dot (c.x + (R + 13) * std::sin (a), c.y - (R + 13) * std::cos (a));
    g.setColour (night::ink); g.fillEllipse (juce::Rectangle<float> (17, 17).withCentre (dot));
    g.setColour (night::flame); g.drawEllipse (juce::Rectangle<float> (17, 17).withCentre (dot), 3.0f);

    drawMeter (g, 74.0f, live.brouGr, "BROU");
    drawMeter (g, getWidth() - 74.0f, live.limGr, lang == 2 ? "LIMITER" : "LIMITADOR");

    if (live.xorico || live.cremat)
    {
        g.setColour (live.xorico ? juce::Colour (0xffff8a70) : night::saffron); g.setFont (fonts::serif (19.f, true));
        const char* t = live.xorico ? u8"Això no és paella…" : (lang == 0 ? u8"Fa olor de cremat…" : lang == 1 ? u8"Huele a quemado…" : u8"Something's burning…");
        g.drawText (juce::String::fromUTF8 (t), juce::Rectangle<float> (getWidth() - 270.0f, getHeight() - 30.0f, 246.0f, 24.0f), juce::Justification::centredRight);
    }
}

void PaellaView::mouseDown (const juce::MouseEvent& e)
{
    const float d = e.position.getDistanceFrom (centre()), R = radius();
    ringDrag = d > R - 10 && d < R + 34;
    dragStart = value;
    att.beginGesture();
    if (ringDrag) att.setValueAsPartOfGesture (valueForPoint (e.position));
}

void PaellaView::mouseDrag (const juce::MouseEvent& e)
{
    if (ringDrag) att.setValueAsPartOfGesture (valueForPoint (e.position));
    else
    {
        const float speed = e.mods.isShiftDown() ? 0.08f : 0.35f;
        att.setValueAsPartOfGesture (juce::jlimit (0.f, 100.f, dragStart - e.getDistanceFromDragStartY() * speed));
    }
}

void PaellaView::mouseUp (const juce::MouseEvent&) { att.endGesture(); }
void PaellaView::mouseDoubleClick (const juce::MouseEvent&) { att.setValueAsCompleteGesture (45.f); }

// ===================================================================== Editor
PaellaEditor::PaellaEditor (PaellaProcessor& p)
    : AudioProcessorEditor (p), proc (p), pan (p),
      charSw (*p.apvts.getParameter ("socChar"), 2, true)
{
    champin::Fonts::get().load (BinaryData::DMSerifDisplayRegular_ttf, BinaryData::DMSerifDisplayRegular_ttfSize, BinaryData::FiraSansRegular_ttf, BinaryData::FiraSansRegular_ttfSize,
                                BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
    setLookAndFeel (&look);
    lang = proc.getLanguage();
    openedAt = juce::Time::getMillisecondCounterHiRes();
    loadMsg = juce::Random::getSystemRandom().nextInt (3);

    addAndMakeVisible (pan);
    addAndMakeVisible (charSw);

    struct K { juce::Slider* s; juce::Label* l; const char* id; double def; };
    const K knobs[] = {
        { &kLlenya, &lLlenya, "llenya", 45 },
        { &kHpf, &lHpf, "hpf", 20 }, { &kTilt, &lTilt, "tilt", 0 }, { &kBrou, &lBrou, "brou", 40 }, { &kRatio, &lRatio, "ratio", 1 },
        { &kAttack, &lAttack, "attack", 10 }, { &kSc, &lSc, "sc", 90 }, { &kMix, &lMix, "mix", 100 }, { &kSoc, &lSoc, "soc", 25 },
        { &kSocHz, &lSocHz, "socHz", 160 }, { &kSafra, &lSafra, "safra", 15 }, { &kSafraHz, &lSafraHz, "safraHz", 8000 },
        { &kWidth, &lWidth, "width", 100 }, { &kMono, &lMono, "mono", 120 }, { &kEmpenta, &lEmpenta, "empenta", 0 },
        { &kCeiling, &lCeiling, "ceiling", -1 }, { &kReposar, &lReposar, "reposar", 300 }, { &kOut, &lOut, "out", 0 } };
    setupKnob (kCoccio, lCoccio, 45);
    sliderAtts.push_back (std::make_unique<SA> (proc.apvts, "coccio", kCoccio));
    for (const auto& k : knobs)
    {
        setupKnob (*k.s, *k.l, k.def);
        sliderAtts.push_back (std::make_unique<SA> (proc.apvts, k.id, *k.s));
    }

    for (auto* b : { &autoBtn, &diumengeBtn, &llimonaBtn, &focBtn }) setupLed (*b);
    buttonAtts.push_back (std::make_unique<BA> (proc.apvts, "reposarAuto", autoBtn));
    buttonAtts.push_back (std::make_unique<BA> (proc.apvts, "diumenge", diumengeBtn));
    buttonAtts.push_back (std::make_unique<BA> (proc.apvts, "llimona", llimonaBtn));
    buttonAtts.push_back (std::make_unique<BA> (proc.apvts, "foc", focBtn));

    tastarBtn.getProperties().set ("accent", true);
    tastarBtn.onClick = [this] { proc.startTasting(); };
    addAndMakeVisible (tastarBtn);

    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("objectiu"))) targetBox.addItemList (c->choices, 1);
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("quality")))  qualityBox.addItemList (c->choices, 1);
    targetAtt  = std::make_unique<CA> (proc.apvts, "objectiu", targetBox);
    qualityAtt = std::make_unique<CA> (proc.apvts, "quality", qualityBox);
    addAndMakeVisible (targetBox);
    addAndMakeVisible (qualityBox);

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.onChange = [this]
    {
        const int i = presetBox.getSelectedId() - 1;
        if (i >= 0 && i != proc.getCurrentProgram()) proc.setCurrentProgram (i);
        else if (i >= 0) proc.setCurrentProgram (i); // tornar a carregar la mateixa recepta
        shownProgram = i;
    };
    addAndMakeVisible (presetBox);

    abBtn.getProperties().set ("solid", true); addAndMakeVisible (abBtn);
    presetBox.getProperties().set ("big", true);
    tabMes.getProperties().set ("flat", true);
    const char* langs[] = { "CA", "ES", "EN" };
    for (int i = 0; i < 3; ++i)
    {
        langBtn[i].setButtonText (langs[i]);
        langBtn[i].getProperties().set ("flat", true);
        langBtn[i].onClick = [this, i] { lang = i; proc.setLanguage (i); applyLanguage(); };
        addAndMakeVisible (langBtn[i]);
    }
    addAndMakeVisible (tabMes);
    tabMes.setClickingTogglesState (true);
    tabMes.onClick = [this] { tab = tabMes.getToggleState() ? 1 : 0; applyLanguage(); resized(); repaint(); };
    abBtn.onClick = [this]
    {
        auto cur = proc.apvts.copyState();
        if (abOther.isValid()) proc.apvts.replaceState (abOther);
        abOther = cur;
    };

    shownProgram = proc.getCurrentProgram();
    presetBox.setSelectedId (shownProgram + 1, juce::dontSendNotification);
    kLlenya.getProperties().set ("acc", (juce::int64) night::ember.getARGB());
    applyLanguage();
    sendLookAndFeelChange(); // les caixes de valor dels knobs es tornen a crear amb el nostre aspecte
    applyLanguage();
    setSize (920, 700);
    startTimerHz (30);
}

PaellaEditor::~PaellaEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PaellaEditor::setupKnob (juce::Slider& k, juce::Label& l, double defaultValue)
{
    k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k.setPopupDisplayEnabled (true, true, this);
    k.setRotaryParameters (kA0, kA1, true);
    k.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    k.setDoubleClickReturnValue (true, defaultValue);
    addAndMakeVisible (k);
    l.setJustificationType (juce::Justification::centred);
    l.setFont (fonts::ui (14.f));
    l.setColour (juce::Label::textColourId, night::ink);
    l.setMinimumHorizontalScale (0.8f);
    l.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (l);
}

void PaellaEditor::setupLed (juce::TextButton& b)
{
    b.setClickingTogglesState (true);
    b.getProperties().set ("led", true);
    addAndMakeVisible (b);
}

void PaellaEditor::applyLanguage()
{
    pan.lang = lang;
    struct L { juce::Label* l; juce::Slider* k; S name; S tip; };
    const L ls[] = {
        { &lHpf, &kHpf, S::kHpf, S::tipHpf }, { &lTilt, &kTilt, S::kTilt, S::tipTilt }, { &lBrou, &kBrou, S::kAmount, S::tipAmount },
        { &lRatio, &kRatio, S::kRatio, S::tipRatio }, { &lAttack, &kAttack, S::kAttack, S::tipAttack }, { &lSc, &kSc, S::kSc, S::tipSc },
        { &lMix, &kMix, S::kMix, S::tipMix }, { &lSoc, &kSoc, S::kAmount, S::tipSoc }, { &lSocHz, &kSocHz, S::kBottom, S::tipBottom },
        { &lSafra, &kSafra, S::kAmount, S::tipSafra }, { &lSafraHz, &kSafraHz, S::kFreq, S::tipSafraF }, { &lWidth, &kWidth, S::kWidth, S::tipWidth },
        { &lMono, &kMono, S::kMono, S::tipMono }, { &lEmpenta, &kEmpenta, S::kEmpenta, S::tipEmpenta }, { &lCeiling, &kCeiling, S::kCeiling, S::tipCeiling },
        { &lReposar, &kReposar, S::kReposar, S::tipReposar }, { &lOut, &kOut, S::kOut, S::tipOut } };
    for (const auto& x : ls) { x.l->setText (trS (lang, x.name), juce::dontSendNotification); x.k->setTooltip (trS (lang, x.tip)); }

    charSw.setLabels ({ trS (lang, S::bTape), trS (lang, S::bTube) });
    charSw.setTooltip (trS (lang, S::tipChar));
    autoBtn.setButtonText (trS (lang, S::bAuto));       autoBtn.setTooltip (trS (lang, S::tipAuto));
    diumengeBtn.setButtonText (trS (lang, S::bDiumenge)); diumengeBtn.setTooltip (trS (lang, S::tipDiumenge));
    llimonaBtn.setButtonText (trS (lang, S::bLlimona));   llimonaBtn.setTooltip (trS (lang, S::tipLlimona));
    focBtn.setButtonText (trS (lang, S::bFoc));           focBtn.setTooltip (trS (lang, S::tipFoc));
    tastarBtn.setButtonText (trS (lang, S::bTastar));     tastarBtn.setTooltip (trS (lang, S::tipTastar));
    targetBox.setTooltip (trS (lang, S::target));
    qualityBox.setTooltip (trS (lang, S::tipQuality));
    presetBox.setTooltip (trS (lang, S::presets));
    pan.setTooltip (trS (lang, S::tipCoccio));
    for (int i = 0; i < 3; ++i) langBtn[i].setToggleState (i == lang, juce::dontSendNotification);
    lCoccio.setText (trS (lang, S::coccio), juce::dontSendNotification); kCoccio.setTooltip (trS (lang, S::tipCoccio));
    lHpf.setText ("Sofregit", juce::dontSendNotification);
    tabMes.setButtonText (tab == 0 ? juce::String::fromUTF8 (lang == 2 ? u8"More" : u8"Més") : juce::String::fromUTF8 (lang == 0 ? u8"Tornar" : lang == 1 ? u8"Volver" : u8"Back"));
    lBrou.setText ("Brou", juce::dontSendNotification);
    lSoc.setText ("Socarrat", juce::dontSendNotification);
    lLlenya.setText (juce::String::fromUTF8 (lang == 0 ? u8"LLENYA" : lang == 1 ? u8"LEÑA" : u8"FIREWOOD"), juce::dontSendNotification);
    kLlenya.setTooltip (juce::String::fromUTF8 (lang == 0 ? u8"La màgia: més cop, més detall i més obertura, sense apujar el volum d'entrada. A 0 no fa res. Compara amb Mode Diumenge."
                                              : lang == 1 ? u8"La magia: más pegada, más detalle y más apertura. En 0 no hace nada. Compara con Modo Domingo."
                                                          : u8"The magic: more punch, more detail and more openness. At 0 it does nothing. Compare with Sunday Mode."));
    lSafra.setText (juce::String::fromUTF8 (u8"Safrà"), juce::dontSendNotification);
    lSocHz.setText (juce::String::fromUTF8 (lang == 0 ? u8"Fons socarrat" : lang == 1 ? u8"Fondo socarrat" : u8"Socarrat low"), juce::dontSendNotification);
    lSafraHz.setText (juce::String::fromUTF8 (lang == 0 ? u8"Freq. safrà" : lang == 1 ? u8"Frec. azafrán" : u8"Saffron freq."), juce::dontSendNotification);
    repaint();
}

juce::String PaellaEditor::statusText (Colour& c) const
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const auto st = proc.tasteState();
    const double since = now - proc.tasteChangedAt();
    c = night::dim;
    if (st == PaellaProcessor::Taste::tasting)
        { c = col::accent2; return trS (lang, S::tastando) + "  " + juce::String (juce::roundToInt (proc.tasteProgress() * 100)) + " %"; }
    if (st == PaellaProcessor::Taste::done && since < 8000)
        { c = col::good; return trS (lang, S::tastarDone) + " " + minusNum (proc.tasteResult(), 1) + " LUFS"; }
    if (st == PaellaProcessor::Taste::noFit && since < 10000) { c = col::bad; return trS (lang, S::tastarNoFit); }
    if (st == PaellaProcessor::Taste::noTarget && since < 4000) { c = col::bad; return trS (lang, S::tastarOff); }
    if (now - openedAt < 7000) return trS (lang, (S) ((int) S::load0 + loadMsg));
    return {};
}

void PaellaEditor::timerCallback()
{
    auto& e = proc.engine;
    const auto heat = Heat::from (proc.apvts.getRawParameterValue ("coccio")->load() / 100.0);
    PaellaView::Live l;
    l.brouGr = e.mBrouGr.load();
    l.limGr  = e.mLimGr.load();
    l.color  = e.mColor.load();
    l.heat   = (float) heat.h;
    l.llenya = proc.apvts.getRawParameterValue ("llenya")->load() / 100.0f;
    l.punch  = e.mPunch.load();
    l.lift   = e.mLift.load();
    l.level  = e.mLevel.load();
    l.off    = proc.apvts.getRawParameterValue ("foc")->load() > 0.5f;
    punchHold = juce::jmax (l.off ? 0.0f : l.punch, punchHold * 0.93f);
    limAvg  += (l.limGr - limAvg) * 0.033f;
    l.cremat = pan.coccioValue() > 80.f || limAvg > 4.f;
    l.llimona = proc.apvts.getRawParameterValue ("llimona")->load() > 0.5f;
    l.xorico = proc.isXorico();
    pan.setLive (l);

    lufsI = e.mLufsI.load(); lufsS = e.mLufsS.load(); tp = e.mTp.load();
    repaint (footer);
    repaint (statusArea);
    repaint (punchArea);

    if (proc.getCurrentProgram() != shownProgram || l.xorico != shownXorico)
    {
        shownProgram = proc.getCurrentProgram(); shownXorico = l.xorico;
        presetBox.setSelectedId (shownProgram + 1, juce::dontSendNotification);
    }
    const bool tasting = proc.tasteState() == PaellaProcessor::Taste::tasting;
    tastarBtn.setButtonText (tasting ? juce::String (juce::roundToInt (proc.tasteProgress() * 100)) + " %" : trS (lang, S::bTastar));
    kReposar.setEnabled (! autoBtn.getToggleState());
}

void PaellaEditor::paint (Graphics& g)
{
    const int W = getWidth(), H = getHeight();
    g.setGradientFill (juce::ColourGradient (night::bg, 0, 0, night::bg2, 0, (float) H, false));
    g.fillAll();

    // nom
    g.setFont (champin::serif (54.0f)); g.setColour (night::ink);
    g.drawText ("paella", juce::Rectangle<float> (34, 10, 190, 62), juce::Justification::centredLeft, false);
    g.setColour (night::saffron); g.fillEllipse (34.0f + nameWidth + 3.0f, 50.0f, 10.0f, 10.0f);
    g.setColour (night::dim); g.setFont (champin::ui (14.0f));
    g.drawText (trS (lang, S::subtitle), 36, 66, 200, 18, juce::Justification::centredLeft);
    juce::Button* lb[] = { &langBtn[0], &langBtn[1], &langBtn[2] };
    champin::card::paintLangDots (g, lb, 3, nightPalette());

    // peu: mesures i estat
    g.setColour (night::line); g.fillRect (0, H - 58, W, 1);
    const int ti = (int) std::lround (proc.apvts.getRawParameterValue ("objectiu")->load());
    const double ceil = proc.apvts.getRawParameterValue ("ceiling")->load();
    const Colour good (0xff9fd67a), bad (0xffff6a55);
    const Colour iCol = (ti < 4 && lufsI > -90 && std::abs (lufsI - kTargets[ti]) <= 1.0) ? good : night::ink;
    const Colour tCol = tp > ceil + 0.05 ? bad : night::ink;
    auto m = meterArea.toFloat(); const float mw = m.getWidth() / 3.f;
    struct M { const char* k; float v; Colour c; };
    const M ms[] = { { "LUFS", lufsI, iCol }, { lang == 2 ? "SHORT" : "CURT", lufsS, night::ink }, { "TRUE PEAK", tp, tCol } };
    for (int i = 0; i < 3; ++i)
    {
        auto cell = juce::Rectangle<float> (m.getX() + i * mw, m.getY(), mw, m.getHeight());
        g.setColour (night::dim); g.setFont (champin::ui (10.5f, true));
        g.drawText (ms[i].k, cell.removeFromTop (14), juce::Justification::centredLeft);
        g.setColour (ms[i].c); g.setFont (champin::ui (19.f, true));
        g.drawText (ms[i].v > -90 ? minusNum (ms[i].v, 1) : juce::String::fromUTF8 (u8"—"), cell, juce::Justification::centredLeft);
    }
    g.setColour (night::dim);
    g.setFont (champin::ui (12.0f, true).withExtraKerningFactor (0.2f));
    g.drawText ("CHAMPINAUDIO", juce::Rectangle<int> (W - 214, H - 58, 180, 58), juce::Justification::centredRight, false);
    Colour sc; const auto st = statusText (sc);
    if (st.isNotEmpty())
    {
        g.setColour (night::saffron); g.setFont (champin::ui (13.5f));
        g.drawFittedText (st, statusArea, juce::Justification::centredLeft, 2, 0.85f);
    }

    // el que està fent la llenya ara mateix
    if (tab == 0)
    {
        g.setColour (punchHold > 0.3f ? night::saffron : night::dim); g.setFont (champin::ui (13.0f, true));
        const auto word = juce::String (lang == 0 ? "cop" : lang == 1 ? "pegada" : "punch");
        g.drawText (punchHold > 0.05f ? "+" + num (punchHold, 1) + " dB de " + word : juce::String::fromUTF8 (lang == 0 ? u8"cop · detall · obertura" : lang == 1 ? u8"pegada · detalle · apertura" : u8"punch · detail · width"),
                    punchArea, juce::Justification::centred);
    }
}

void PaellaEditor::layoutKnobs (juce::Rectangle<int> area, std::initializer_list<juce::Slider*> ks, std::initializer_list<juce::Label*> ls)
{
    const int n = (int) ks.size();
    const int kw = area.getWidth() / std::max (1, n);
    auto li = ls.begin();
    for (auto* k : ks)
    {
        auto cell = area.removeFromLeft (kw);
        (*li)->setBounds (cell.removeFromTop (16));
        k->setBounds (cell.reduced (4, 0));
        ++li;
    }
}

void PaellaEditor::resized()
{
    const int W = getWidth(), H = getHeight();
    nameWidth = juce::GlyphArrangement::getStringWidth (champin::serif (54.0f), "paella");
    {
        auto lr = juce::Rectangle<int> (W - 34 - 132, 28, 132, 30);
        for (int i = 0; i < 3; ++i) langBtn[i].setBounds (lr.removeFromLeft (44));
        abBtn.setBounds (W - 34 - 132 - 84, 24, 68, 38);
        presetBox.setBounds (254, 22, 330 + 90, 42);
    }
    tabMes.setBounds (W / 2 - 60, H - 44, 120, 30);
    meterArea = { 34, H - 48, 240, 40 };
    statusArea = { W / 2 + 76, H - 52, 190, 46 };
    footer = { 0, H - 58, 290, 58 };

    const bool ess = tab == 0;
    punchArea = {};
    if (ess)
    {
        pan.setBounds (0, 86, W, 440);
        // fila de controls: la llenya al centre, més gran
        struct C { juce::Slider* k; juce::Label* l; int cx, size; };
        const C cs[] = { { &kCoccio, &lCoccio, 105, 76 }, { &kBrou, &lBrou, 262, 76 }, { &kLlenya, &lLlenya, W / 2, 112 },
                         { &kSoc, &lSoc, W - 262, 76 }, { &kSafra, &lSafra, W - 105, 76 } };
        for (const auto& x : cs)
        {
            const bool big = x.size > 80;
            x.k->setBounds (x.cx - x.size / 2, big ? 498 : 524, x.size, x.size);
            x.l->setBounds (x.cx - 70, big ? 608 : 602, 140, 20);
            x.l->setFont (champin::ui (big ? 17.f : 15.f, big));
        }
        lLlenya.setColour (juce::Label::textColourId, night::saffron);
        punchArea = { W / 2 - 120, 625, 240, 15 };
    }
    else
    {
        juce::Slider* ks[] = { &kHpf, &kTilt, &kRatio, &kAttack, &kSc, &kMix, &kSocHz,
                               &kSafraHz, &kWidth, &kMono, &kEmpenta, &kCeiling, &kReposar, &kOut };
        juce::Label* ls[] = { &lHpf, &lTilt, &lRatio, &lAttack, &lSc, &lMix, &lSocHz,
                              &lSafraHz, &lWidth, &lMono, &lEmpenta, &lCeiling, &lReposar, &lOut };
        auto a = juce::Rectangle<int> (34, 112, W - 68, 500);
        const int cols = 7, cw = a.getWidth() / cols, ch = 130;
        for (int i = 0; i < 14; ++i)
        {
            auto cell = juce::Rectangle<int> (a.getX() + (i % cols) * cw, a.getY() + (i / cols) * ch, cw, ch);
            ls[i]->setBounds (cell.removeFromBottom (26));
            ls[i]->setFont (champin::ui (13.f, true));
            const int sz = juce::jmin (cell.getWidth() - 8, cell.getHeight() - 6, 86);
            ks[i]->setBounds (cell.withSizeKeepingCentre (sz, sz));
        }
        auto row = juce::Rectangle<int> (a.getX(), a.getY() + 2 * ch + 30, a.getWidth(), 38);
        const int bw = (row.getWidth() - 3 * 12) / 4;
        for (auto* bt : { &autoBtn, &diumengeBtn, &llimonaBtn, &focBtn }) { bt->setBounds (row.removeFromLeft (bw)); row.removeFromLeft (12); }
        auto r2 = juce::Rectangle<int> (a.getX(), a.getY() + 2 * ch + 90, a.getWidth(), 70);
        charSw.setBounds (r2.removeFromLeft (100));
        auto r3 = r2.withSizeKeepingCentre (r2.getWidth(), 36);
        tastarBtn.setBounds (r3.removeFromRight (120)); r3.removeFromRight (12);
        targetBox.setBounds (r3.removeFromRight (170)); r3.removeFromRight (12);
        qualityBox.setBounds (r3.removeFromRight (90));
    }
    pan.setVisible (ess);
    for (auto* c : std::initializer_list<juce::Component*> { &kCoccio, &lCoccio, &kBrou, &lBrou, &kLlenya, &lLlenya, &kSoc, &lSoc, &kSafra, &lSafra }) c->setVisible (ess);
    for (auto* c : std::initializer_list<juce::Component*> { &kHpf, &lHpf, &kTilt, &lTilt, &kRatio, &lRatio, &kAttack, &lAttack, &kSc, &lSc, &kMix, &lMix,
                                                             &kSocHz, &lSocHz, &kSafraHz, &lSafraHz, &kWidth, &lWidth,
                                                             &kMono, &lMono, &kEmpenta, &lEmpenta, &kCeiling, &lCeiling, &kReposar, &lReposar,
                                                             &kOut, &lOut, &charSw, &autoBtn, &diumengeBtn, &llimonaBtn, &focBtn,
                                                             &qualityBox, &targetBox, &tastarBtn }) c->setVisible (! ess);
    tabEss.setVisible (false);
}

void PaellaEditor::mouseUp (const juce::MouseEvent& e)
{
    if (meterArea.contains (e.getPosition())) proc.requestMeterReset();
}
} // namespace paella
