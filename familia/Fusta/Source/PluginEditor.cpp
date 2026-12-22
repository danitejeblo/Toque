// ChampinAudio Fusta 2 — interfície
#include "PluginEditor.h"
#include "FustaFonts.h"

namespace fusta
{
using juce::Colour;
using juce::Graphics;

// ===================================================================== Look
FustaLook::FustaLook() : champin::CardLook (champin::palettes::fusta())
{
    setColour (juce::ComboBox::textColourId, col::cream);
    setColour (juce::PopupMenu::backgroundColourId, col::card);
    setColour (juce::PopupMenu::textColourId, col::cream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::wood.withAlpha (0.22f));
    setColour (juce::PopupMenu::highlightedTextColourId, col::cream);
    setColour (juce::Label::textColourId, col::cream);
    setColour (juce::Slider::textBoxTextColourId, col::cream);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TooltipWindow::backgroundColourId, col::card);
    setColour (juce::TooltipWindow::textColourId, col::cream);
    setColour (juce::TooltipWindow::outlineColourId, col::line);
    setColour (juce::TextEditor::backgroundColourId, col::card2);
    setColour (juce::TextEditor::highlightColourId, col::wood.withAlpha (0.35f));
    setColour (juce::CaretComponent::caretColourId, col::wood);
}

// ===================================================================== ESCOLTA
void ListenButton::paint (Graphics& g)
{
    // Botó principal: una píndola d'ambre que s'omple mentre escolta
    auto r = getLocalBounds().toFloat().reduced (1, 2);
    const float rr = r.getHeight() * 0.5f;
    { juce::Path sh; sh.addRoundedRectangle (r, rr); juce::DropShadow (Colour (0xff6b4a2a).withAlpha (0.22f), 10, { 0, 3 }).drawForPath (g, sh); }
    if (listening)
    {
        g.setColour (col::card2); g.fillRoundedRectangle (r, rr);
        auto fillR = r.withWidth (juce::jmax (r.getHeight(), r.getWidth() * progress));
        g.setGradientFill (juce::ColourGradient (col::wood.brighter (0.1f), r.getX(), r.getY(), col::wood2, r.getRight(), r.getBottom(), false));
        g.fillRoundedRectangle (fillR, rr);
        g.setColour (col::wood); g.drawRoundedRectangle (r, rr, 1.2f);
    }
    else
    {
        const Colour a = done ? col::green.brighter (0.15f) : col::wood.brighter (hover ? 0.18f : 0.08f);
        const Colour b = done ? col::green.darker (0.1f) : col::wood2;
        juce::ignoreUnused (b);
        g.setColour (a.darker (0.08f));
        g.fillRoundedRectangle (r, rr);
    }
    // icona: ona sonora
    const Colour ink = listening && progress < 0.35f ? col::cream : juce::Colours::white;
    auto ic = r.withWidth (r.getHeight()).reduced (r.getHeight() * 0.28f).translated (8, 0);
    g.setColour (ink);
    const float bars[] = { 0.35f, 0.7f, 1.f, 0.6f, 0.3f };
    for (int i = 0; i < 5; ++i)
    {
        const float bh = ic.getHeight() * bars[i], bx = ic.getX() + i * ic.getWidth() / 5.f;
        g.fillRoundedRectangle (bx, ic.getCentreY() - bh * 0.5f, ic.getWidth() / 8.f, bh, 1.5f);
    }
    juce::Font f = fonts::ui (14.5f, true); f.setExtraKerningFactor (0.1f);
    g.setFont (f);
    g.drawText (text, r.withTrimmedLeft (r.getHeight() + 2).withTrimmedRight (14), juce::Justification::centredLeft);
}

// ===================================================================== Display
Display::Display (FustaProcessor& p) : proc (p)
{
    window.resize ((size_t) kFft);
    for (int i = 0; i < kFft; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (2.f * juce::MathConstants<float>::pi * i / (kFft - 1));
    work.resize ((size_t) kFft * 2);
    sIn.fill (-120.f); sOut.fill (-120.f);
}

void Display::analyse (const std::array<float, FustaProcessor::kScope>& src, int w, std::array<float, kPoints>& dst)
{
    float peak = 0;
    for (int i = 0; i < kFft; ++i)
    {
        const float v = src[(size_t) ((w - kFft + i) & (FustaProcessor::kScope - 1))];
        peak = std::max (peak, std::abs (v));
        work[(size_t) i] = v * window[(size_t) i];
    }
    std::fill (work.begin() + kFft, work.end(), 0.f);
    fft.performFrequencyOnlyForwardTransform (work.data());
    const double fs = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    std::array<float, kPoints> raw {};
    for (int i = 0; i < kPoints; ++i)
    {
        const double f = 30.0 * std::pow (600.0, i / (double) (kPoints - 1)), f2 = 30.0 * std::pow (600.0, (i + 1) / (double) (kPoints - 1));
        int b0 = juce::jlimit (1, kFft / 2 - 1, (int) (f / fs * kFft)), b1 = juce::jlimit (b0 + 1, kFft / 2, (int) std::ceil (f2 / fs * kFft));
        float m = 0; for (int b = b0; b < b1; ++b) m = std::max (m, work[(size_t) b]);
        raw[(size_t) i] = juce::Decibels::gainToDecibels (m * 4.f / kFft, -120.f) + 4.5f * std::log2 ((float) f / 1000.f);
    }
    for (int pass = 0; pass < 3; ++pass)
    {
        auto t = raw;
        for (int i = 1; i < kPoints - 1; ++i) raw[(size_t) i] = 0.25f * t[(size_t) i - 1] + 0.5f * t[(size_t) i] + 0.25f * t[(size_t) i + 1];
    }
    for (int i = 0; i < kPoints; ++i)
    {
        float& s = dst[(size_t) i];
        if (s <= -119.f) s = raw[(size_t) i];
        else s += (raw[(size_t) i] > s ? 0.5f : 0.1f) * (raw[(size_t) i] - s);
    }
    if (peak > 1e-5f) active = true;
}

void Display::update()
{
    active = false;
    const int w = proc.scopeWrite.load (std::memory_order_acquire);
    analyse (proc.scopeIn, w, sIn);
    analyse (proc.scopeOut, w, sOut);
    const auto& ch = proc.getChannel();
    for (int i = 0; i < kPoints; ++i)
        eqDb[(size_t) i] = (float) ch.responseDb (30.0 * std::pow (600.0, i / (double) (kPoints - 1)));
    for (int i = 0; i < 10; ++i) { tamCut[(size_t) i] = ch.getTamer().cutAt (i); tamF[(size_t) i] = ch.getTamer().freqAt (i); }
    repaint();
}

void Display::paint (Graphics& g)
{
    // Element viu de la targeta: la corba de correcció sobre la línia plana de la presa original
    const auto pf = champin::palettes::fusta();
    auto b = getLocalBounds().toFloat();
    auto plot = b.reduced (12.f, 22.f);
    auto xAt = [&] (float f) { return plot.getX() + plot.getWidth() * std::log (f / 30.f) / std::log (600.f); };
    const float range = 12.f;
    auto yEq = [&] (float db) { return plot.getCentreY() - juce::jlimit (-range, range, db) / range * plot.getHeight() * 0.5f; };
    auto ySp = [&] (float db) { return plot.getY() + juce::jlimit (0.f, 1.f, -db / 72.f) * plot.getHeight(); };
    auto pathOf = [&] (const std::array<float, kPoints>& d, std::function<float (float)> y)
    {
        juce::Path p;
        for (int i = 0; i < kPoints; ++i)
        {
            const float x = plot.getX() + plot.getWidth() * i / (float) (kPoints - 1);
            if (i == 0) p.startNewSubPath (x, y (d[(size_t) i])); else p.lineTo (x, y (d[(size_t) i]));
        }
        return p;
    };
    if (active)
    {
        auto pout = pathOf (sOut, ySp);
        juce::Path fill (pout);
        fill.lineTo (plot.getRight(), b.getBottom()); fill.lineTo (plot.getX(), b.getBottom()); fill.closeSubPath();
        g.setColour (pf.accent2.withAlpha (0.10f));
        g.fillPath (fill);
    }
    g.setColour (pf.accent2);
    g.drawLine (plot.getX(), plot.getCentreY(), plot.getRight(), plot.getCentreY(), 2.2f);
    auto pe = pathOf (eqDb, yEq);
    g.setColour (pf.accent);
    g.strokePath (pe, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    for (int i = 0; i < 10; ++i)
        if (tamCut[(size_t) i] > 0.3f)
        {
            const float x = xAt (tamF[(size_t) i]), y = yEq (-tamCut[(size_t) i]);
            g.setColour (col::red);
            g.fillEllipse (x - 3.f, y - 3.f, 6, 6);
        }
}

// ===================================================================== Editor
FustaEditor::FustaEditor (FustaProcessor& p) : AudioProcessorEditor (p), proc (p), display (p)
{
    setLookAndFeel (&look);
    lang = proc.language;

    listen.onClick = [this] { proc.startListening(); };
    addAndMakeVisible (listen);
    addAndMakeVisible (display);
    presetBox.setName ("preset");
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0) { proc.setCurrentProgram (id - 1); proc.updateHostDisplay(); shownPreset = id - 1; }
    };
    addAndMakeVisible (presetBox);
    abBtn.setClickingTogglesState (true);
    abBtn.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    abBtn.setColour (juce::TextButton::textColourOffId, col::cream);
    abBtn.getProperties().set ("solid", true);
    presetBox.getProperties().set ("big", true);
    moreBtn.getProperties().set ("flat", true);
    abBtn.onClick = [this] { proc.original = abBtn.getToggleState(); applyLanguage(); };
    addAndMakeVisible (abBtn);

    setupKnob (greus, greusL, true); setupKnob (correccio, correccioL, true); setupKnob (brillantor, brillantorL, true);
    setupKnob (calidesa, calidesaL, true); setupKnob (control, controlL, true);
    {
        juce::Slider* ks[] = { &correccio, &greus, &calidesa, &brillantor, &control };
        juce::Label* ls[] = { &correccioL, &greusL, &calidesaL, &brillantorL, &controlL };
        for (int i = 0; i < 5; ++i)
        {
            ks[i]->getProperties().set ("acc", (juce::int64) col::knobAcc[i].getARGB());
            ks[i]->setColour (juce::Slider::textBoxTextColourId, col::knobAcc[i].darker (0.45f));
            ls[i]->setColour (juce::Label::textColourId, col::knobAcc[i].darker (0.35f));
            ls[i]->setFont (champin::ui (19.f));
            ls[i]->setColour (juce::Label::textColourId, champin::palettes::fusta().ink);
        }
    }
    brillantor.getProperties().set ("bip", true);
    controlL.setFont (champin::ui (13.f, true)); controlL.setColour (juce::Label::textColourId, col::dim);
    setupKnob (amplada, ampladaL, false); setupKnob (lowcut, lowcutL, false); setupKnob (mescla, mesclaL, false); setupKnob (sortida, sortidaL, false);

    for (auto* cb : { &font, &hum }) addAndMakeVisible (*cb);
    for (auto* l : { &fontL, &humL })
    {
        l->setFont (fonts::ui (11.f, true));
        l->setColour (juce::Label::textColourId, col::dim);
        l->setJustificationType (juce::Justification::centred);
        addAndMakeVisible (*l);
    }
    autoBtn.setClickingTogglesState (true);
    autoBtn.getProperties().set ("led", true);
    addAndMakeVisible (autoBtn);
    moreBtn.onClick = [this] { moreOpen = ! moreOpen; applyLanguage(); resized(); repaint(); };
    addAndMakeVisible (moreBtn);

    const char* langs[] = { "CA", "ES", "EN" };
    for (int i = 0; i < 3; ++i)
    {
        langBtn[i].setButtonText (langs[i]);
        langBtn[i].getProperties().set ("flat", true);
        langBtn[i].onClick = [this, i] { lang = i; proc.language = i; applyLanguage(); };
        addAndMakeVisible (langBtn[i]);
    }
    applyLanguage();

    auto& s = proc.apvts;
    const std::pair<juce::Slider*, const char*> att[] = {
        { &greus, "greus" }, { &correccio, "correccio" }, { &brillantor, "brillantor" }, { &calidesa, "calidesa" },
        { &control, "control" }, { &amplada, "amplada" }, { &lowcut, "lowcut" }, { &mescla, "mescla" }, { &sortida, "sortida" } };
    for (auto& a : att) sAtt.push_back (std::make_unique<SA> (s, a.second, *a.first));
    fontAtt = std::make_unique<CA> (s, "font", font);
    humAtt  = std::make_unique<CA> (s, "hum", hum);
    autoAtt = std::make_unique<BA> (s, "autogain", autoBtn);

    greus.setDoubleClickReturnValue (true, 30); correccio.setDoubleClickReturnValue (true, 70); brillantor.setDoubleClickReturnValue (true, 50);
    calidesa.setDoubleClickReturnValue (true, 0); control.setDoubleClickReturnValue (true, 20);
    amplada.setDoubleClickReturnValue (true, 0); lowcut.setDoubleClickReturnValue (true, 0); mescla.setDoubleClickReturnValue (true, 100);
    sortida.setDoubleClickReturnValue (true, 0);

    setSize (920, 680);
    startTimerHz (30);
    timerCallback();
}

FustaEditor::~FustaEditor() { stopTimer(); setLookAndFeel (nullptr); }

void FustaEditor::setupKnob (juce::Slider& k, juce::Label& l, bool big)
{
    k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k.setPopupDisplayEnabled (true, true, this);
    k.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.setColour (juce::Slider::textBoxTextColourId, col::wood2.darker (0.25f));
    k.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (k);
    l.setJustificationType (juce::Justification::centred);
    l.setFont (champin::ui (big ? 19.f : 13.f, ! big));
    l.setColour (juce::Label::textColourId, big ? col::wood : col::dim);
    addAndMakeVisible (l);
}

void FustaEditor::applyLanguage()
{
    display.lang = lang;
    auto setL = [this] (juce::Label& l, const Tr& t) { l.setText (tr (t, lang), juce::dontSendNotification); };
    setL (greusL, txt::greus); setL (correccioL, txt::correccio); setL (brillantorL, txt::brillantor);
    setL (calidesaL, txt::calidesa); setL (controlL, txt::control);
    setL (ampladaL, txt::amplada); setL (lowcutL, txt::tallaGreus); setL (mesclaL, txt::mescla); setL (sortidaL, txt::sortida);
    setL (fontL, txt::font); setL (humL, txt::brunzit);
    greus.setTooltip (tr (txt::tGreus, lang)); correccio.setTooltip (tr (txt::tCorreccio, lang)); brillantor.setTooltip (tr (txt::tBrillantor, lang));
    calidesa.setTooltip (tr (txt::tCalidesa, lang)); control.setTooltip (tr (txt::tControl, lang));
    amplada.setTooltip (tr (txt::tAmplada, lang)); autoBtn.setTooltip (tr (txt::tAutog, lang));
    autoBtn.setButtonText (tr (txt::autog, lang));
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < kNumPresets; ++i) presetBox.addItem (tr (kPresets[i].name, lang), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    {
        static const Tr after  { u8"Abans · DESPRÉS", u8"Antes · DESPUÉS", u8"Before · AFTER" };
        static const Tr before { u8"ABANS · després", u8"ANTES · después", u8"BEFORE · after" };
        juce::ignoreUnused (before, after);
        abBtn.setButtonText ("A/B");
        static const Tr tip { u8"Compara amb la presa original, amb el mateix volum", u8"Compara con la toma original", u8"Compare with the original take" };
        abBtn.setTooltip (tr (tip, lang));
    }
    listen.text = tr (txt::escolta, lang);
    moreBtn.setButtonText (juce::String::fromUTF8 (moreOpen ? (lang == 0 ? u8"Tanca ▴" : lang == 1 ? u8"Cerrar ▴" : u8"Close ▴")
                                                            : (lang == 0 ? u8"Més ▾" : lang == 1 ? u8"Más ▾" : u8"More ▾")));

    auto fill = [] (juce::ComboBox& cb, juce::StringArray items)
    {
        const int sel = cb.getSelectedId();
        cb.clear (juce::dontSendNotification);
        for (int i = 0; i < items.size(); ++i) cb.addItem (items[i], i + 1);
        if (sel > 0) cb.setSelectedId (sel, juce::dontSendNotification);
    };
    fill (font, { tr (txt::fMic, lang), tr (txt::fPhone, lang), tr (txt::fPiezo, lang) });
    fill (hum, { tr (txt::no, lang), "50 Hz", "60 Hz" });
    for (int i = 0; i < 3; ++i) langBtn[i].setToggleState (i == lang, juce::dontSendNotification);
    timerCallback();
    repaint();
}

void FustaEditor::timerCallback()
{
    display.update();
    if (proc.getCurrentProgram() != shownPreset)
    {
        shownPreset = proc.getCurrentProgram();
        presetBox.setSelectedId (shownPreset + 1, juce::dontSendNotification);
    }
    const int st = proc.getListenState();
    listen.listening = st == FustaProcessor::Listening;
    listen.done = st == FustaProcessor::Done;
    listen.progress = proc.getListenProgress();
    listen.repaint();

    juce::String s = st == FustaProcessor::Listening ? tr (txt::escoltant, lang)
                   : st == FustaProcessor::Done ? tr (txt::fet, lang)
                   : (proc.getDiagnosis().valid ? tr (txt::aprenent, lang) : tr (txt::prem, lang));
    juce::StringArray f;
    const auto d = proc.getDiagnosis();
    if (d.valid)
    {
        const bool phone = d.lowCutHz > 0 && d.topCutHz > 0 && d.topCutHz < 13500;
        if (phone) f.add (tr (txt::dPhone, lang));
        else if (d.quack > 2.f) f.add (tr (txt::dPiezo, lang));
        if (d.boomExcess > 2.f) f.add (tr (txt::dBoom, lang) + " (~" + juce::String (juce::roundToInt (d.boomFreq)) + " Hz)");
        if (d.boxExcess > 1.5f) f.add (tr (txt::dBox, lang) + " (~" + juce::String (juce::roundToInt (d.boxFreq)) + " Hz)");
        if (d.thinness > 3.f) f.add (tr (txt::dThin, lang));
        if (d.presenceDeficit > 2.f) f.add (tr (txt::dPres, lang));
        if (d.airDeficit > 2.5f) f.add (tr (txt::dDull, lang));
        if (f.isEmpty()) f.add (tr (txt::dGood, lang));
    }
    const float gr = proc.compGr.load();
    if (s != status || f != findings || std::abs (gr - shownGr) > 0.1f)
    {
        status = s; findings = f; shownGr = gr;
        repaint (descBand);
    }
}

void FustaEditor::drawCard (Graphics& g, juce::Rectangle<int> r)
{
    auto f = r.toFloat();
    { juce::Path sh; sh.addRoundedRectangle (f, 14.f); juce::DropShadow (Colour (0xff6b4a2a).withAlpha (0.08f), 22, { 0, 6 }).drawForPath (g, sh); }
    g.setColour (col::card);
    g.fillRoundedRectangle (f, 14.f);
    g.setColour (col::line.withAlpha (0.7f));
    g.drawRoundedRectangle (f.reduced (0.5f), 14.f, 1.f);
}

void FustaEditor::drawLogo (Graphics& g, juce::Point<float> c, float r)
{
    g.setColour (col::wood.withAlpha (0.15f));
    g.fillEllipse (juce::Rectangle<float> (r * 2.6f, r * 2.6f).withCentre (c));
    g.setGradientFill (juce::ColourGradient (col::wood, c.x, c.y - r, col::wood2, c.x, c.y + r, false));
    g.drawEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (c), 2.2f);
    juce::Path cap;
    cap.addCentredArc (c.x, c.y + r * 0.15f, r * 0.62f, r * 0.5f, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
    cap.closeSubPath();
    g.fillPath (cap);
    g.fillRoundedRectangle (juce::Rectangle<float> (r * 0.36f, r * 0.42f).withCentre ({ c.x, c.y + r * 0.36f }), 2.f);
    g.setColour (col::bgBot);
    g.drawLine (c.x, c.y + r * 0.1f, c.x + r * 0.32f, c.y - r * 0.22f, 2.f);
    g.setColour (col::wood);
    for (int i = -1; i <= 1; ++i)
        g.fillEllipse (juce::Rectangle<float> (3.2f, 3.2f).withCentre ({ c.x + i * r * 0.34f, c.y - r * 0.68f + std::abs (i) * 2.f }));
}

juce::Image FustaEditor::makeWood (int w, int h)
{
    // tapa d'avet: clara, de veta recta i suau
    juce::Image img (juce::Image::RGB, w, h, true);
    Graphics g (img);
    g.setGradientFill (juce::ColourGradient (col::bgTop, 0, 0, col::bgBot, 0, (float) h, false));
    g.fillAll();
    juce::Random rng (2026);
    for (int i = 0; i < 70; ++i)
    {
        const float y0 = rng.nextFloat() * h;
        juce::Path v; v.startNewSubPath (-10, y0);
        float y = y0;
        for (float x = 0; x <= w + 40; x += 40) { y += rng.nextFloat() * 1.6f - 0.8f; v.lineTo (x, y); }
        g.setColour (col::wood2.withAlpha (0.015f + 0.025f * rng.nextFloat()));
        g.strokePath (v, juce::PathStrokeType (0.6f + rng.nextFloat() * 1.2f));
    }
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.35f), w * 0.3f, 0, juce::Colours::transparentWhite, w * 0.6f, h * 0.7f, true));
    g.fillAll();
    return img;
}

void FustaEditor::paint (Graphics& g)
{
    const auto pf = champin::palettes::fusta();
    champin::card::Bands bd { header, liveBand, descBand, footBand };
    champin::card::paint (g, bd, pf, "fusta", tr (txt::subtitle, lang), "#8A4F1F");
    juce::Button* lb[] = { &langBtn[0], &langBtn[1], &langBtn[2] };
    champin::card::paintLangDots (g, lb, 3, pf);

    // descripció: què fa / què ha trobat
    auto sa = statusArea;
    g.setColour (pf.ink);
    g.setFont (champin::ui (19.f));
    g.drawFittedText (status, findings.isEmpty() ? sa : sa.removeFromTop (sa.getHeight() / 2 + 4), juce::Justification::centredLeft, 2);
    if (! findings.isEmpty())
    {
        g.setColour (pf.ink.withAlpha (0.62f));
        g.setFont (champin::ui (15.f));
        g.drawFittedText (findings.joinIntoString (juce::String::fromUTF8 (u8" · ")), sa, juce::Justification::centredLeft, 1);
    }
    if (moreOpen)
    {
        g.setColour (pf.ink.withAlpha (0.05f));
        g.fillRect (liveBand);
    }
}

void FustaEditor::resized()
{
    const int px = 40;
    auto b = getLocalBounds();
    cardArea = b;
    header = b.removeFromTop (190);
    footBand = b.removeFromBottom (50);
    liveBand = b.removeFromTop (200);
    descBand = b;
    presetBand = {}; listenCard = {}; bottomCard = {}; findingsArea = {}; grArea = {};

    {
        auto lr = juce::Rectangle<int> (getWidth() - px - 156, 40, 156, 30);
        for (int i = 0; i < 3; ++i) langBtn[i].setBounds (lr.removeFromLeft (52));
        auto pr = juce::Rectangle<int> (px, 134, getWidth() - 2 * px, 46);
        abBtn.setBounds (pr.removeFromRight (78)); pr.removeFromRight (14);
        presetBox.setBounds (pr);
    }
    moreBtn.setBounds (footBand.withSizeKeepingCentre (120, 30));

    {
        auto d = descBand.reduced (px, 0);
        d.removeFromTop (16);
        auto row = d.removeFromTop (58);
        listen.setBounds (row.removeFromRight (210).withSizeKeepingCentre (210, 44));
        row.removeFromRight (18);
        statusArea = row;
        d.removeFromTop (6); d.removeFromBottom (10);
        knobsCard = d;
        juce::Slider* ks[] = { &correccio, &greus, &calidesa, &brillantor };
        juce::Label* ls[] = { &correccioL, &greusL, &calidesaL, &brillantorL };
        const int kw = d.getWidth() / 4;
        for (int i = 0; i < 4; ++i)
        {
            auto cell = d.removeFromLeft (kw);
            auto lab = cell.removeFromBottom (30);
            const int ks2 = juce::jmin (cell.getWidth(), cell.getHeight(), 112);
            ks[i]->setBounds (cell.withSizeKeepingCentre (ks2, ks2));
            ls[i]->setBounds (lab);
        }
    }

    // «Més»: la resta de controls ocupen la banda de l'element viu
    const bool show = moreOpen;
    display.setVisible (! show);
    display.setBounds (liveBand.reduced (px - 12, 6));
    for (auto* cmp : { (juce::Component*) &control, (juce::Component*) &controlL, (juce::Component*) &font, (juce::Component*) &fontL,
                       (juce::Component*) &amplada, (juce::Component*) &ampladaL, (juce::Component*) &lowcut, (juce::Component*) &lowcutL,
                       (juce::Component*) &hum, (juce::Component*) &humL, (juce::Component*) &mescla, (juce::Component*) &mesclaL,
                       (juce::Component*) &sortida, (juce::Component*) &sortidaL, (juce::Component*) &autoBtn })
        cmp->setVisible (show);
    if (! show) return;

    auto bc = liveBand.reduced (px, 22);
    const int cw = bc.getWidth() / 8;
    auto knob = [&] (juce::Slider& s, juce::Label& l)
    {
        auto a = bc.removeFromLeft (cw);
        l.setBounds (a.removeFromTop (24));
        const int sz = juce::jmin (a.getWidth() - 8, a.getHeight() - 6, 92);
        s.setBounds (a.withSizeKeepingCentre (sz, sz));
    };
    auto combo = [&] (juce::ComboBox& cb, juce::Label& l)
    {
        auto a = bc.removeFromLeft (cw);
        l.setBounds (a.removeFromTop (24));
        cb.setBounds (a.withSizeKeepingCentre (cw - 10, 34));
    };
    knob (control, controlL);
    combo (font, fontL);
    knob (amplada, ampladaL);
    knob (lowcut, lowcutL);
    combo (hum, humL);
    knob (mescla, mesclaL);
    knob (sortida, sortidaL);
    autoBtn.setBounds (bc.withSizeKeepingCentre (cw - 8, 36).translated (0, 12));
    for (auto* c : { (juce::Component*) &control, (juce::Component*) &font, (juce::Component*) &amplada, (juce::Component*) &lowcut,
                     (juce::Component*) &hum, (juce::Component*) &mescla, (juce::Component*) &sortida, (juce::Component*) &autoBtn,
                     (juce::Component*) &controlL, (juce::Component*) &fontL, (juce::Component*) &ampladaL, (juce::Component*) &lowcutL,
                     (juce::Component*) &humL, (juce::Component*) &mesclaL, (juce::Component*) &sortidaL })
        c->toFront (false);
}
} // namespace fusta
