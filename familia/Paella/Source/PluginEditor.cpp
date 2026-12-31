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
    // què fa cada recepta (mateix ordre que els presets): CA, ES, EN
    const char* const kRecipeInfo[][3] = {
        { u8"El punt de partida: una mica de tot, equilibrat.", u8"El punto de partida: un poco de todo, equilibrado.", u8"The starting point: a bit of everything." },
        { u8"Molt suau, quasi no toca: per a mescles delicades.", u8"Muy suave, casi no toca: para mezclas delicadas.", u8"Very gentle: for delicate mixes." },
        { u8"Més fosc i gros: socarrat de vàlvula i greu centrat.", u8"Más oscuro y gordo: socarrat de válvula y grave centrado.", u8"Darker and fatter: tube socarrat, centred lows." },
        { u8"Més brillant: més safrà i aguts, estèreo més estret.", u8"Más brillante: más azafrán y agudos, estéreo más estrecho.", u8"Brighter: more saffron and highs, narrower stereo." },
        { u8"Compressió suau i en paral·lel. Objectiu −16 LUFS.", u8"Compresión suave y en paralelo. Objetivo −16 LUFS.", u8"Gentle parallel compression. Target −16 LUFS." },
        { u8"Compressió forta i molta llenya: agafat però amb cop.", u8"Compresión fuerte y mucha leña: sujeto pero con pegada.", u8"Firm compression, lots of firewood: tight and punchy." },
        { u8"Molta cocció, per a un màster fort. Objectiu −10 LUFS.", u8"Mucha cocción, para un máster fuerte. Objetivo −10 LUFS.", u8"Well cooked, for a loud master. Target −10 LUFS." },
        { u8"Calent i potent: socarrat de cinta i molta llenya.", u8"Cálido y potente: socarrat de cinta y mucha leña.", u8"Warm and powerful: tape socarrat, lots of firewood." },
        { u8"Una broma: apaga el plugin i el so passa tal qual.", u8"Una broma: apaga el plugin y el sonido pasa tal cual.", u8"A joke: switches the plugin off." },
        { u8"Equilibrada, amb un poc més de cocció i de safrà.", u8"Equilibrada, con algo más de cocción y azafrán.", u8"Balanced, a touch more cooking and saffron." },
    };

    // versió curta per al desplegable
    const char* const kRecipeShort[][3] = {
        { u8"Equilibrada", u8"Equilibrada", u8"Balanced" },
        { u8"Molt suau", u8"Muy suave", u8"Very gentle" },
        { u8"Fosca i grossa", u8"Oscura y gorda", u8"Dark and fat" },
        { u8"Brillant", u8"Brillante", u8"Bright" },
        { u8"Suau, en paral·lel", u8"Suave, en paralelo", u8"Gentle, parallel" },
        { u8"Forta, amb cop", u8"Fuerte, con pegada", u8"Firm, punchy" },
        { u8"Màster fort", u8"Máster fuerte", u8"Loud master" },
        { u8"Calenta i potent", u8"Cálida y potente", u8"Warm, powerful" },
        { u8"Broma: apaga-ho", u8"Broma: apaga", u8"Joke: off" },
        { u8"Una mica més", u8"Un poco más", u8"A touch more" },
    };

    // flama plana: una llàgrima que apunta cap amunt, base a (0,0), alçada 1
    juce::Path teardrop()
    {
        juce::Path p;
        p.startNewSubPath (0, 0);
        p.cubicTo (-0.55f, 0.0f, -0.45f, -0.45f, 0.0f, -1.0f);
        p.cubicTo (0.45f, -0.45f, 0.55f, 0.0f, 0, 0);
        p.closeSubPath();
        return p;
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

void PaellaView::resized() { buildShapes(); }

void PaellaView::buildShapes()
{
    const float R = radius();
    if (R < 20) return;
    const auto c = centre();
    const float Ri = R - 9.0f;
    juce::Random r (1979);
    auto at = [&] (float frac, float a) { return juce::Point<float> (c.x + Ri * frac * std::sin (a), c.y - Ri * frac * std::cos (a)); };
    for (auto* p : { &grains, &beans, &chicken, &peppers, &garrofo, &xorico, &lemons, &rimHandles, &ringTrack }) p->clear();
    flameOut = teardrop(); flameIn = teardrop();

    for (int side : { -1, 1 })
    {
        juce::Path h;
        h.startNewSubPath (c.x + side * R * 0.97f, c.y - R * 0.17f);
        h.cubicTo (c.x + side * R * 1.24f, c.y - R * 0.19f, c.x + side * R * 1.24f, c.y + R * 0.19f, c.x + side * R * 0.97f, c.y + R * 0.17f);
        juce::Path s;
        juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (s, h);
        rimHandles.addPath (s);
    }
    for (int i = 0; i < 150; ++i)
    {
        juce::Path gr; gr.addEllipse (-4.0f, -1.6f, 8.0f, 3.2f);
        const auto q = at (std::sqrt (r.nextFloat()) * 0.82f, r.nextFloat() * kPi2);
        grains.addPath (gr, juce::AffineTransform::rotation (r.nextFloat() * kPi2).translated (q.x, q.y));
    }
    const float be[][3] = { { .52f, .25f, .5f }, { .60f, 2.15f, 2.3f }, { .46f, 3.9f, 1.0f }, { .62f, 5.25f, -.7f }, { .10f, 2.9f, -.3f } };
    for (const auto& b : be)
    {
        juce::Path l, s; const float len = R * 0.30f;
        l.startNewSubPath (-len * 0.5f, 0); l.quadraticTo (0, len * 0.28f, len * 0.5f, 0);
        juce::PathStrokeType (R * 0.058f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (s, l);
        const auto q = at (b[0], b[1]);
        beans.addPath (s, juce::AffineTransform::rotation (b[2]).translated (q.x, q.y));
    }
    const float ch[][3] = { { .50f, 1.15f, .4f }, { .48f, 3.0f, 2.1f }, { .50f, 4.75f, -.9f }, { .40f, 5.95f, .9f } };
    for (const auto& k : ch)
    {
        const float w = R * 0.25f, hh = R * 0.17f; juce::Path q;
        q.addRoundedRectangle (-w * 0.5f, -hh * 0.5f, w, hh, hh * 0.48f);
        const auto o = at (k[0], k[1]);
        chicken.addPath (q, juce::AffineTransform::rotation (k[2]).translated (o.x, o.y));
    }
    const float pe[][3] = { { .24f, .7f, -.5f }, { .30f, 4.3f, 1.3f }, { .70f, 3.5f, .2f } };
    for (const auto& b : pe)
    {
        juce::Path l, s; const float len = R * 0.24f;
        l.startNewSubPath (-len * 0.5f, 0); l.quadraticTo (0, -len * 0.18f, len * 0.5f, 0);
        juce::PathStrokeType (R * 0.048f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (s, l);
        const auto q = at (b[0], b[1]);
        peppers.addPath (s, juce::AffineTransform::rotation (b[2]).translated (q.x, q.y));
    }
    const float ga[][2] = { { .74f, .75f }, { .30f, 1.9f }, { .76f, 2.65f }, { .22f, 5.3f }, { .74f, 4.35f }, { .72f, 5.95f } };
    for (const auto& k : ga)
    {
        juce::Path q; q.addEllipse (-R * 0.055f, -R * 0.038f, R * 0.11f, R * 0.076f);
        const auto o = at (k[0], k[1]);
        garrofo.addPath (q, juce::AffineTransform::rotation (r.nextFloat() * kPi2).translated (o.x, o.y));
    }
    for (int i = 0; i < 7; ++i)
        xorico.addEllipse (juce::Rectangle<float> (R * 0.15f, R * 0.15f).withCentre (at (0.62f, i * kPi2 / 7.0f + 0.2f)));
    for (float a : { 0.78f, 2.35f, 3.93f, 5.50f })
    {
        juce::Path w; w.addCentredArc (0, 0, R * 0.15f, R * 0.15f, 0, -1.57f, 1.57f, true); w.closeSubPath();
        const auto o = at (0.84f, a);
        lemons.addPath (w, juce::AffineTransform::rotation (a + 3.14f).translated (o.x, o.y));
    }
    ringTrack.addCentredArc (c.x, c.y, R - 4.5f, R - 4.5f, 0, kA0, kA1, true);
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
    repaint();
}

void PaellaView::drawMeter (Graphics& g, float x, float gr, const juce::String& name)
{
    const auto c = centre(); const float R = radius();
    const auto bar = juce::Rectangle<float> (x - 5, c.y - R * 0.66f, 10, R * 1.32f);
    g.setColour (night::line); g.fillRoundedRectangle (bar, 5.0f);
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
    if (R < 20) return;
    const auto disc = [&] (float rad) { return juce::Rectangle<float> (rad * 2, rad * 2).withCentre (c); };

    // flames: tantes i tan altes com Llenya; el cop les fa saltar un poc
    if (fire > 0.01f)
    {
        constexpr int n = 24;
        for (int i = 0; i < n; ++i)
        {
            const float a = kPi2 * (i + 0.5f) / n;
            if (std::abs (std::cos (a)) < 0.2f) continue;   // on van les anses
            const float wob = std::sin ((float) phase * 5.0f + i * 2.4f);
            const float len = (7.0f + 27.0f * fire + 8.0f * kick) * (0.88f + 0.12f * wob) * (i % 2 == 0 ? 1.0f : 0.65f);
            const auto place = juce::AffineTransform::translation (c.x, c.y - (R + 10)).rotated (a, c.x, c.y);
            g.setColour (night::ember.withAlpha (0.9f));
            g.fillPath (flameOut, juce::AffineTransform::scale (15.0f, len).followedBy (place));
            g.setColour (night::saffron);
            g.fillPath (flameIn, juce::AffineTransform::scale (8.0f, len * 0.55f).followedBy (place));
        }
    }

    // la paella: anses, vora i arròs
    g.setColour (night::ink);
    g.fillPath (rimHandles);
    g.fillEllipse (disc (R));
    const float Ri = R - 9.0f;
    const auto rice = juce::Colour (0xfff6e4a6).interpolatedWith (juce::Colour (0xfff2b21f), juce::jlimit (0.0f, 1.0f, cook * 2.0f));
    g.setColour (rice); g.fillEllipse (disc (Ri));
    g.setColour (juce::Colours::white.withAlpha (0.45f)); g.fillPath (grains);

    // el socarrat: una vora torrada que creix amb la Cocció
    const float toast = juce::jlimit (0.0f, 1.0f, (cook - 0.2f) * 1.3f);
    if (toast > 0.01f)
    {
        const float t = 3.0f + R * 0.14f * toast;
        g.setColour (juce::Colour (0xffb86a12).interpolatedWith (juce::Colour (0xff4a2408), toast));
        g.drawEllipse (disc (Ri - t * 0.5f), t);
    }

    g.setColour (juce::Colour (0xffa9551d)); g.fillPath (chicken);
    g.setColour (juce::Colour (0xff5f8f4e)); g.fillPath (beans);
    g.setColour (juce::Colour (0xffc4381c)); g.fillPath (peppers);
    g.setColour (juce::Colour (0xfffff7e0)); g.fillPath (garrofo);
    if (live.xorico)  { g.setColour (juce::Colour (0xff9e1b10)); g.fillPath (xorico); }
    if (live.llimona) { g.setColour (juce::Colour (0xfffff27a)); g.fillPath (lemons); g.setColour (night::ink); g.strokePath (lemons, juce::PathStrokeType (1.5f)); }

    // l'arc de la Cocció
    g.setColour (juce::Colour (0xff6b5744));
    g.strokePath (ringTrack, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float a = angleFor (value);
    g.setColour (night::saffron.brighter (0.25f));
    const int n = juce::jmax (1, (int) (value * 0.9f));
    for (int i = 0; i < n; ++i)
    {
        const float a1 = kA0 + (a - kA0) * i / n, a2 = kA0 + (a - kA0) * (i + 1) / n;
        g.drawLine (c.x + (R - 4.5f) * std::sin (a1), c.y - (R - 4.5f) * std::cos (a1), c.x + (R - 4.5f) * std::sin (a2), c.y - (R - 4.5f) * std::cos (a2), 5.0f);
    }
    const juce::Point<float> dot (c.x + (R - 4.5f) * std::sin (a), c.y - (R - 4.5f) * std::cos (a));
    g.setColour (night::card); g.fillEllipse (juce::Rectangle<float> (16, 16).withCentre (dot));
    g.setColour (night::ink); g.drawEllipse (juce::Rectangle<float> (16, 16).withCentre (dot), 3.0f);

    drawMeter (g, 74.0f, live.brouGr, "BROU");
    drawMeter (g, getWidth() - 74.0f, live.limGr, lang == 2 ? "LIMITER" : "LIMITADOR");

    if (live.xorico || live.cremat)
    {
        g.setColour (live.xorico ? night::flame : night::ember); g.setFont (fonts::serif (19.f, true));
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

    presetBox.onChange = [this]
    {
        const int i = presetBox.getSelectedId() - 1;
        if (i >= 0 && i != proc.getCurrentProgram()) proc.setCurrentProgram (i);
        else if (i >= 0) proc.setCurrentProgram (i); // tornar a carregar la mateixa recepta
        shownProgram = i;
        repaint();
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
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < proc.getNumPrograms(); ++i)
    {
        juce::PopupMenu::Item item (proc.getProgramName (i));
        item.itemID = i + 1;
        if (i < juce::numElementsInArray (kRecipeShort)) item.shortcutKeyDescription = juce::String::fromUTF8 (kRecipeShort[i][lang]);
        presetBox.getRootMenu()->addItem (std::move (item));
    }
    presetBox.setSelectedId (shownProgram + 1, juce::dontSendNotification);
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
        repaint();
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

    if (shownProgram >= 0 && shownProgram < juce::numElementsInArray (kRecipeInfo))
    {
        g.setColour (night::dim); g.setFont (champin::ui (13.0f));
        g.drawFittedText (juce::String::fromUTF8 (kRecipeInfo[shownProgram][lang]), 270, 67, 420, 18, juce::Justification::centredLeft, 1, 0.85f);
    }

    // peu: mesures i estat
    g.setColour (night::line); g.fillRect (0, H - 58, W, 1);
    const int ti = (int) std::lround (proc.apvts.getRawParameterValue ("objectiu")->load());
    const double ceil = proc.apvts.getRawParameterValue ("ceiling")->load();
    const Colour good (0xff5f8f4e), bad (0xffd2402f);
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
        g.setColour (night::ember); g.setFont (champin::ui (13.5f));
        g.drawFittedText (st, statusArea, juce::Justification::centredLeft, 2, 0.85f);
    }

    // el que està fent la llenya ara mateix
    if (tab == 0)
    {
        g.setColour (punchHold > 0.3f ? night::ember : night::dim); g.setFont (champin::ui (13.0f, true));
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
        lLlenya.setColour (juce::Label::textColourId, night::ember);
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
