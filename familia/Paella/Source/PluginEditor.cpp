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
    g.setColour (col::bg2); g.fillRoundedRectangle (r, rr);
    auto s = seg (juce::jlimit (0, n - 1, value));
    const float sr = vert ? 11.f : s.getHeight() * 0.5f;
    { juce::Path sh; sh.addRoundedRectangle (s, sr); juce::DropShadow (col::shadow.withAlpha (0.15f), 6, { 0, 2 }).drawForPath (g, sh); }
    g.setColour (col::card); g.fillRoundedRectangle (s, sr);
    for (int i = 0; i < n && i < labels.size(); ++i)
    {
        g.setColour (i == value ? col::ink : col::dim);
        g.setFont (fonts::ui (12.5f, i == value));
        g.drawFittedText (labels[i], seg (i).toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }
}

// ===================================================================== La paella
PaellaView::PaellaView (PaellaProcessor& p)
    : att (*p.apvts.getParameter ("coccio"), [this] (float v) { value = v; repaint(); })
{
    att.sendInitialUpdate();
    juce::Random rnd (1979);
    grains.reserve (1300);
    for (int i = 0; i < 1300; ++i)
    {
        const float rr = std::sqrt (rnd.nextFloat()) * 0.98f, th = rnd.nextFloat() * juce::MathConstants<float>::twoPi;
        grains.push_back ({ rr * std::cos (th), rr * std::sin (th), rnd.nextFloat() * juce::MathConstants<float>::pi, rnd.nextFloat() * 2.f - 1.f });
    }
    const int kinds[] = { 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3 };
    for (int k : kinds)
    {
        const float rr = 0.15f + 0.7f * std::sqrt (rnd.nextFloat()), th = rnd.nextFloat() * juce::MathConstants<float>::twoPi;
        bits.push_back ({ rr * std::cos (th), rr * std::sin (th), rnd.nextFloat() * juce::MathConstants<float>::twoPi, k });
    }
}

void PaellaView::setLive (const Live& l)
{
    live = l;
    const float target = 0.3f * l.heat + 0.25f * std::min (1.f, l.brouGr / 6.f) + 0.25f * std::min (1.f, l.limGr / 6.f) + 0.25f * l.color;
    cook += (target - cook) * (target > cook ? 0.18f : 0.05f);
    phase += 0.033;
    repaint();
}

juce::Point<float> PaellaView::centre() const { return { getWidth() * 0.5f, getHeight() * 0.5f }; }
float PaellaView::radius() const { return getHeight() * 0.38f; }
float PaellaView::angleFor (float v) const { return kA0 + juce::jlimit (0.f, 100.f, v) / 100.f * (kA1 - kA0); }

float PaellaView::valueForPoint (juce::Point<float> pt) const
{
    const auto c = centre();
    float a = std::atan2 (pt.x - c.x, -(pt.y - c.y));
    if (a < 0) a += juce::MathConstants<float>::twoPi;
    const float pi = juce::MathConstants<float>::pi;
    if (a <= 0.75f * pi) a += juce::MathConstants<float>::twoPi;
    else if (a < 1.25f * pi) return a < pi ? 100.f : 0.f;
    return juce::jlimit (0.f, 100.f, (a - kA0) / (kA1 - kA0) * 100.f);
}

juce::Colour PaellaView::riceColour (float k)
{
    struct Stop { float at; Colour c; };
    static const Stop stops[] = { { 0.0f, Colour (0xfff6eedb) }, { 0.45f, Colour (0xffefcf7c) }, { 0.75f, Colour (0xffe1a84a) },
                                  { 1.0f, Colour (0xffbd7a35) }, { 1.25f, Colour (0xff6e4122) }, { 1.5f, Colour (0xff35231a) } };
    if (k <= stops[0].at) return stops[0].c;
    for (size_t i = 1; i < std::size (stops); ++i)
        if (k <= stops[i].at)
            return stops[i - 1].c.interpolatedWith (stops[i].c, (k - stops[i - 1].at) / (stops[i].at - stops[i - 1].at));
    return stops[std::size (stops) - 1].c;
}

void PaellaView::drawHandle (Graphics& g, juce::Point<float> c, float R, int side, float gr, const juce::String& name)
{
    juce::ignoreUnused (name);
    const float x0 = side < 0 ? c.x - R - 54 : c.x + R - 8, w = 62, h = 38;
    auto outer = juce::Rectangle<float> (x0, c.y - h * 0.5f, w, h);
    auto hole = outer.reduced (8.f, 8.f);
    g.setColour (col::iron);
    juce::Path ring; ring.addRoundedRectangle (outer, 18.f);
    juce::Path in;   in.addRoundedRectangle (hole, 10.f);
    ring.setUsingNonZeroWinding (false); ring.addPath (in);
    { juce::DropShadow (col::shadow.withAlpha (0.25f), 10, { 0, 4 }).drawForPath (g, ring); }
    g.setGradientFill (juce::ColourGradient (col::iron2, outer.getX(), outer.getY(), col::iron, outer.getX(), outer.getBottom(), false));
    g.fillPath (ring);
    // mesurador dins de la nansa
    const float f = juce::jlimit (0.f, 1.f, gr / 12.f);
    g.setColour (col::bg2.withAlpha (0.9f)); g.fillRoundedRectangle (hole.reduced (2.f), 7.f);
    if (f > 0.002f)
    {
        auto m = hole.reduced (2.f);
        const float mw = m.getWidth() * f;
        m = side < 0 ? m.withLeft (m.getRight() - mw) : m.withWidth (mw);
        g.setColour (gr < 3 ? col::accent : (gr < 6 ? col::accent2 : col::bad));
        g.fillRoundedRectangle (m, 6.f);
    }
}

void PaellaView::drawHandleLabel (Graphics& g, juce::Point<float> c, float R, int side, float gr, const juce::String& name)
{
    // a sota de la nansa, arrambat a l'exterior perquè no toqui la paella
    const float w = 84, y = c.y + 40;
    auto lab = side < 0 ? juce::Rectangle<float> (c.x - R - 78, y, w, 14) : juce::Rectangle<float> (c.x + R + 78 - w, y, w, 14);
    const auto j = side < 0 ? juce::Justification::centredLeft : juce::Justification::centredRight;
    g.setColour (col::dim);
    drawTracked (g, name.toUpperCase(), lab, fonts::ui (9.5f, true), 0.22f, j);
    g.setColour (col::ink);
    g.setFont (fonts::ui (13.f, true));
    g.drawText (gr > 0.05f ? minusNum (-gr, 1) + " dB" : juce::String ("0 dB"), lab.translated (0, 15), j);
}

void PaellaView::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const auto c = centre(); const float R = radius();
    g.setColour (col::accent2); g.drawLine (c.x + R, c.y, c.x + R + R * 1.6f, c.y, 2.f);
    g.setColour (col::accent);
    g.drawEllipse (c.x - R, c.y - R, R * 2, R * 2, 3.f);
    const float Ri = R * 0.79f;
    g.drawEllipse (c.x - Ri, c.y - Ri, Ri * 2, Ri * 2, 3.f);
    const float k = juce::jlimit (0.f, 1.f, cook);
    const int n = 50 + (int) (90 * juce::jlimit (0.f, 1.f, value / 100.f));
    g.setColour (col::accent2.interpolatedWith (col::shadow, 0.5f * k));
    for (int i = 0; i < std::min (n, (int) grains.size()); ++i)
    {
        const auto& gr = grains[(size_t) i];
        const float x = c.x + gr.x * Ri * 0.85f, y = c.y + gr.y * Ri * 0.85f, l = R * 0.035f;
        g.drawLine (x - l, y - l * 0.35f, x + l, y + l * 0.35f, 1.6f);
    }
    if (live.xorico)
    {
        g.setColour (col::bad); g.setFont (fonts::serif (16.f));
        g.drawText (juce::String::fromUTF8 (u8"Això no és paella…"), b.reduced (16.f, 10.f).removeFromTop (20.f), juce::Justification::centredRight);
    }
}

void PaellaView::mouseDown (const juce::MouseEvent& e)
{
    const float d = e.position.getDistanceFrom (centre()), R = radius();
    ringDrag = d > R - 44 && d < R + 34;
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

    applyLanguage();
    sendLookAndFeelChange(); // les caixes de valor dels knobs es tornen a crear amb el nostre aspecte
    applyLanguage();
    setSize (920, 680);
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
    l.setColour (juce::Label::textColourId, col::ink);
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
    c = col::dim;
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
    l.soc    = (float) clampd (proc.apvts.getRawParameterValue ("soc")->load() / 100.0 * heat.h, 0, 1);
    l.saf    = (float) clampd (proc.apvts.getRawParameterValue ("safra")->load() / 100.0 * heat.h, 0, 1);
    limAvg  += (l.limGr - limAvg) * 0.033f;
    l.cremat = pan.coccioValue() > 80.f || limAvg > 4.f;
    l.llimona = proc.apvts.getRawParameterValue ("llimona")->load() > 0.5f;
    l.xorico = proc.isXorico();
    pan.setLive (l);

    lufsI = e.mLufsI.load(); lufsS = e.mLufsS.load(); tp = e.mTp.load();
    repaint (footer);
    repaint (statusArea);

    if (proc.getCurrentProgram() != shownProgram || l.xorico != shownXorico)
    {
        shownProgram = proc.getCurrentProgram(); shownXorico = l.xorico;
        presetBox.setSelectedId (shownProgram + 1, juce::dontSendNotification);
    }
    const bool tasting = proc.tasteState() == PaellaProcessor::Taste::tasting;
    tastarBtn.setButtonText (tasting ? juce::String (juce::roundToInt (proc.tasteProgress() * 100)) + " %" : trS (lang, S::bTastar));
    kReposar.setEnabled (! autoBtn.getToggleState());
}

void PaellaEditor::drawCard (Graphics& g, juce::Rectangle<int> r, S title, S desc)
{
    auto f = r.toFloat();
    g.setColour (col::card); g.fillRoundedRectangle (f, 8.f);
    g.setColour (col::line); g.drawRoundedRectangle (f.reduced (0.5f), 8.f, 1.f);
    g.setColour (col::ink);
    const auto tfnt = fonts::serif (19.f);
    g.setFont (tfnt);
    const auto t = trS (lang, title);
    g.drawText (t, juce::Rectangle<float> (f.getX() + 16, f.getY() + 8, 220, 30), juce::Justification::centredLeft);
    const float tw = juce::GlyphArrangement::getStringWidth (tfnt, t);
    g.setColour (col::dim);
    g.setFont (fonts::ui (11.5f));
    g.drawText (trS (lang, desc), juce::Rectangle<float> (f.getX() + 24 + tw, f.getY() + 11, f.getWidth() - tw - 40, 26), juce::Justification::centredLeft);
}

// Segell: una paella petita dins d'un cercle de safrà
void PaellaEditor::drawLogo (Graphics& g, juce::Point<float> c, float r)
{
    g.setGradientFill (juce::ColourGradient (col::accent, c.x - r, c.y - r, col::accent2, c.x + r, c.y + r, false));
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (juce::Colours::white);
    const float pr = r * 0.46f;
    g.drawEllipse (c.x - pr, c.y - pr, pr * 2, pr * 2, r * 0.11f);
    g.drawLine (c.x - pr - r * 0.30f, c.y, c.x - pr, c.y, r * 0.11f);
    g.drawLine (c.x + pr, c.y, c.x + pr + r * 0.30f, c.y, r * 0.11f);
    g.fillEllipse (juce::Rectangle<float> (r * 0.16f, r * 0.16f).withCentre ({ c.x - r * 0.12f, c.y - r * 0.08f }));
    g.fillEllipse (juce::Rectangle<float> (r * 0.13f, r * 0.13f).withCentre ({ c.x + r * 0.14f, c.y + r * 0.10f }));
}

void PaellaEditor::paint (Graphics& g)
{
    const auto pf = champin::palettes::paella();
    champin::card::Bands bd { headBand, liveBand, descBand, footBand };
    champin::card::paint (g, bd, pf, "paella", trS (lang, S::subtitle), "#D88A07");
    juce::Button* lb[] = { &langBtn[0], &langBtn[1], &langBtn[2] };
    champin::card::paintLangDots (g, lb, 3, pf);
    if (tab == 0)
    {
        static const char* desc[] = { u8"El màster final, a l’ordre de la recepta: sofregit, brou, socarrat, safrà i al punt.",
                                      u8"El máster final, en el orden de la receta: sofrito, caldo, socarrat, azafrán y al punto.",
                                      u8"The final master, in recipe order: sofrito, stock, socarrat, saffron and al punto." };
        g.setColour (pf.ink); g.setFont (champin::ui (19.f));
        g.drawFittedText (juce::String::fromUTF8 (desc[juce::jlimit (0, 2, lang)]), descArea, juce::Justification::centredLeft, 2);
    }
    else
    {
        g.setColour (champin::card::liveColour (pf)); g.fillRect (descBand);
        const int ti = (int) std::lround (proc.apvts.getRawParameterValue ("objectiu")->load());
        const double ceil = proc.apvts.getRawParameterValue ("ceiling")->load();
        const Colour iCol = (ti < 4 && lufsI > -90 && std::abs (lufsI - kTargets[ti]) <= 1.0) ? col::good : pf.ink;
        const Colour tCol = tp > ceil + 0.05 ? col::bad : pf.ink;
        auto m = meterArea.toFloat(); const float mw = m.getWidth() / 3.f;
        struct M { const char* k; float v; Colour c; };
        const M ms[] = { { "LUFS", lufsI, iCol }, { "CURT TERMINI", lufsS, pf.ink }, { "TRUE PEAK", tp, tCol } };
        for (int i = 0; i < 3; ++i)
        {
            auto cell = juce::Rectangle<float> (m.getX() + i * mw, m.getY(), mw, m.getHeight());
            g.setColour (pf.ink.withAlpha (0.6f)); g.setFont (champin::ui (12.f, true));
            g.drawText (ms[i].k, cell.removeFromTop (16), juce::Justification::centredLeft);
            g.setColour (ms[i].c); g.setFont (champin::ui (24.f, true));
            g.drawText (ms[i].v > -90 ? minusNum (ms[i].v, 1) : juce::String::fromUTF8 (u8"—"), cell, juce::Justification::centredLeft);
        }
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
    const int px = 40, W = getWidth();
    auto b = getLocalBounds();
    headBand = b.removeFromTop (190);
    footBand = b.removeFromBottom (50);
    liveBand = b.removeFromTop (200);
    descBand = b;
    {
        auto lr = juce::Rectangle<int> (W - px - 156, 40, 156, 30);
        for (int i = 0; i < 3; ++i) langBtn[i].setBounds (lr.removeFromLeft (52));
        auto pr = juce::Rectangle<int> (px, 134, W - 2 * px, 46);
        abBtn.setBounds (pr.removeFromRight (78)); pr.removeFromRight (14);
        presetBox.setBounds (pr);
    }
    tabMes.setBounds (footBand.withSizeKeepingCentre (120, 30));

    const bool ess = tab == 0;
    if (ess)
    {
        pan.setBounds (liveBand);
        auto d = descBand.reduced (px, 0);
        d.removeFromTop (16);
        descArea = d.removeFromTop (58);
        d.removeFromTop (6); d.removeFromBottom (10);
        juce::Slider* ks[] = { &kCoccio, &kBrou, &kSoc, &kSafra };
        juce::Label* ls[] = { &lCoccio, &lBrou, &lSoc, &lSafra };
        const int kw = d.getWidth() / 4;
        for (int i = 0; i < 4; ++i)
        {
            auto cell = d.removeFromLeft (kw);
            auto lab = cell.removeFromBottom (30);
            const int sz = juce::jmin (cell.getWidth(), cell.getHeight(), 112);
            ks[i]->setBounds (cell.withSizeKeepingCentre (sz, sz));
            ls[i]->setBounds (lab);
            ls[i]->setFont (champin::ui (19.f));
        }
    }
    else
    {
        juce::Slider* ks[] = { &kHpf, &kTilt, &kRatio, &kAttack, &kSc, &kMix, &kSocHz,
                               &kSafraHz, &kWidth, &kMono, &kEmpenta, &kCeiling, &kReposar, &kOut };
        juce::Label* ls[] = { &lHpf, &lTilt, &lRatio, &lAttack, &lSc, &lMix, &lSocHz,
                              &lSafraHz, &lWidth, &lMono, &lEmpenta, &lCeiling, &lReposar, &lOut };
        auto a = liveBand.getUnion (descBand).reduced (px, 18);
        const int cols = 7, cw = a.getWidth() / cols, ch = 108;
        for (int i = 0; i < 14; ++i)
        {
            auto cell = juce::Rectangle<int> (a.getX() + (i % cols) * cw, a.getY() + (i / cols) * ch, cw, ch);
            ls[i]->setBounds (cell.removeFromBottom (24));
            ls[i]->setFont (champin::ui (13.f, true));
            const int sz = juce::jmin (cell.getWidth() - 8, cell.getHeight() - 4, 80);
            ks[i]->setBounds (cell.withSizeKeepingCentre (sz, sz));
        }
        auto row = juce::Rectangle<int> (a.getX(), a.getY() + 2 * ch + 12, a.getWidth(), 34);
        const int bw = (row.getWidth() - 3 * 12) / 4;
        for (auto* bt : { &autoBtn, &diumengeBtn, &llimonaBtn, &focBtn }) { bt->setBounds (row.removeFromLeft (bw)); row.removeFromLeft (12); }
        auto r2 = juce::Rectangle<int> (a.getX(), a.getY() + 2 * ch + 60, a.getWidth(), 62);
        charSw.setBounds (r2.removeFromLeft (80));
        r2.removeFromLeft (20);
        meterArea = r2.removeFromLeft (340).withTrimmedTop (6);
        auto r3 = r2.withSizeKeepingCentre (r2.getWidth(), 34);
        tastarBtn.setBounds (r3.removeFromRight (100)); r3.removeFromRight (10);
        targetBox.setBounds (r3.removeFromRight (150)); r3.removeFromRight (10);
        qualityBox.setBounds (r3.removeFromRight (80));
    }
    pan.setVisible (ess);
    for (auto* c : std::initializer_list<juce::Component*> { &kCoccio, &lCoccio, &kBrou, &lBrou, &kSoc, &lSoc, &kSafra, &lSafra }) c->setVisible (ess);
    for (auto* c : std::initializer_list<juce::Component*> { &kHpf, &lHpf, &kTilt, &lTilt, &kRatio, &lRatio, &kAttack, &lAttack, &kSc, &lSc, &kMix, &lMix,
                                                             &kSocHz, &lSocHz, &kSafraHz, &lSafraHz, &kWidth, &lWidth,
                                                             &kMono, &lMono, &kEmpenta, &lEmpenta, &kCeiling, &lCeiling, &kReposar, &lReposar,
                                                             &kOut, &lOut, &charSw, &autoBtn, &diumengeBtn, &llimonaBtn, &focBtn,
                                                             &qualityBox, &targetBox, &tastarBtn }) c->setVisible (! ess);
    tabEss.setVisible (false);
    footer = meterArea;
    statusArea = {};
}

void PaellaEditor::mouseUp (const juce::MouseEvent& e)
{
    if (meterArea.contains (e.getPosition())) proc.requestMeterReset();
}
} // namespace paella
