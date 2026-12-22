#include "PluginEditor.h"
#include "BinaryData.h"

using namespace genet;

//==============================================================================
GenetLookAndFeel::GenetLookAndFeel() : champin::Look (champin::palettes::genet()) {}

void GenetLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hl, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1);
    const bool on = b.getToggleState();
    g.setColour (on ? col::leather : col::panel.brighter (hl ? 0.1f : 0.f));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (col::line); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.f);
    g.setColour (on ? juce::Colours::white : col::cream);
    g.setFont (champin::ui (12.f, true));
    g.drawFittedText (b.getButtonText(), r.toNearestInt(), juce::Justification::centred, 1);
}

//==============================================================================
void TimelineView::resized()
{
    auto area = getLocalBounds().toFloat().reduced (10, 8);
    area.removeFromTop (16);                     // llegenda
    gainArea = area.removeFromBottom (92);
    area.removeFromBottom (6);
    lvArea = area;
}

static constexpr float kGainScale = 18.f;

float TimelineView::gainToY (float db) const
{
    return gainArea.getCentreY() - juce::jlimit (-kGainScale, kGainScale, db) / kGainScale * (gainArea.getHeight() * 0.5f - 3);
}

float TimelineView::yToGain (float y) const
{
    return juce::jlimit (-kGainScale, kGainScale, (gainArea.getCentreY() - y) / (gainArea.getHeight() * 0.5f - 3) * kGainScale);
}

float TimelineView::baseGain (int f) const
{
    if (f < 0 || f >= kMaxFrames) return 0.f;
    const float g = proc.engine.store.gain[f].load (std::memory_order_relaxed);
    return g > kUnknown + 1 ? g : 0.f;
}

static bool speechish (uint8_t c) { return c == cVoice || c == cConsonant || c == cSibilant; }

// una "frase": veu amb buits de menys de 250 ms
bool TimelineView::phraseAt (int f, int& lo, int& hi) const
{
    auto& st = proc.engine.store;
    auto cl = [&] (int i) -> uint8_t { return (i >= 0 && i < kMaxFrames) ? st.cls[i].load (std::memory_order_relaxed) : (uint8_t) cUnknown; };
    int c = -1;
    for (int d = 0; d <= 4 && c < 0; ++d)
    {
        if (speechish (cl (f - d))) c = f - d;
        else if (speechish (cl (f + d))) c = f + d;
    }
    if (c < 0) return false;
    lo = hi = c;
    for (int i = c - 1, gap = 0; i >= 0 && gap < 25; --i)
    {
        const auto k = cl (i);
        if (k == cUnknown) break;
        if (speechish (k)) { lo = i; gap = 0; } else ++gap;
    }
    for (int i = c + 1, gap = 0; i < kMaxFrames && gap < 25; ++i)
    {
        const auto k = cl (i);
        if (k == cUnknown) break;
        if (speechish (k)) { hi = i; gap = 0; } else ++gap;
    }
    lo = std::max (0, lo - 3); hi = std::min (kMaxFrames - 1, hi + 3);
    return true;
}

void TimelineView::touchEdit (int f, float db)
{
    if (f < 0 || f >= kMaxFrames) return;
    auto& st = proc.engine.store;
    if (record.find (f) == record.end()) record[f] = st.getEdit (f);
    st.setEdit (f, juce::jlimit (-30.f, 30.f, db));
}

void TimelineView::finishRecord()
{
    if (record.empty()) return;
    GenetProcessor::EditRecord r (record.begin(), record.end());
    proc.pushUndo (std::move (r));
    record.clear();
}

void TimelineView::mouseDown (const juce::MouseEvent& e)
{
    interacted();
    const auto p = e.position;
    finishRecord(); wheelLo = -1;
    if (gainArea.contains (p))
    {
        drag = (e.mods.isAltDown() || e.mods.isRightButtonDown()) ? erase : draw;
        lastF = (int) std::floor (frameAtX (p.x));
        lastDb = yToGain (p.y);
        touchEdit (lastF, drag == erase ? 0.f : lastDb - baseGain (lastF));
    }
    else
    {
        drag = pan; panStartView = viewStart; panStartX = p.x;
    }
    repaint();
}

void TimelineView::mouseDrag (const juce::MouseEvent& e)
{
    interacted();
    const auto p = e.position;
    if (drag == pan)
    {
        viewStart = panStartView - (p.x - panStartX) / std::max (1.f, lvArea.getWidth()) * span;
    }
    else if (drag == draw || drag == erase)
    {
        const int f = (int) std::floor (frameAtX (p.x));
        const float db = yToGain (p.y);
        const int a = std::min (lastF, f), b = std::max (lastF, f);
        for (int i = a; i <= b; ++i)
        {
            const float t = b == a ? 1.f : (float) (i - lastF) / (float) (f - lastF);
            const float target = lastDb + (db - lastDb) * juce::jlimit (0.f, 1.f, t);
            touchEdit (i, drag == erase ? 0.f : target - baseGain (i));
        }
        lastF = f; lastDb = db;
        hoverF = f; hoverY = p.y;
    }
    repaint();
}

void TimelineView::mouseUp (const juce::MouseEvent&)
{
    finishRecord();
    drag = none;
    repaint();
}

void TimelineView::mouseMove (const juce::MouseEvent& e)
{
    hoverF = (int) std::floor (frameAtX (e.position.x));
    hoverY = e.position.y;
}

void TimelineView::mouseDoubleClick (const juce::MouseEvent& e)
{
    // doble clic: torna la frase al que ha calculat Genet
    record.clear();
    int lo, hi;
    if (phraseAt ((int) std::floor (frameAtX (e.position.x)), lo, hi))
        for (int f = lo; f <= hi; ++f) if (proc.engine.store.getEdit (f) != 0.f) touchEdit (f, 0.f);
    finishRecord();
    repaint();
}

void TimelineView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    interacted();
    const float x = e.position.x;
    if (e.mods.isCommandDown())
    {
        const double anchor = frameAtX (x);
        const double factor = w.deltaY > 0 ? 0.85 : 1.0 / 0.85;
        span = juce::jlimit (150.0, 4000.0, span * factor);
        viewStart = anchor - (x - lvArea.getX()) / std::max (1.f, lvArea.getWidth()) * span;
    }
    else if (e.mods.isShiftDown() || std::abs (w.deltaX) > std::abs (w.deltaY))
    {
        const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY;
        viewStart -= d * span * 0.25;
    }
    else
    {
        int lo, hi;
        if (! phraseAt ((int) std::floor (frameAtX (x)), lo, hi)) return;
        const auto now = juce::Time::getMillisecondCounter();
        if (lo != wheelLo || hi != wheelHi || now - wheelMs > 1500) { finishRecord(); wheelAcc = 0; }
        wheelLo = lo; wheelHi = hi; wheelMs = now;
        wheelAcc += w.deltaY;
        const float step = 0.5f;
        while (std::abs (wheelAcc) >= 0.08f)
        {
            const float d = wheelAcc > 0 ? step : -step;
            wheelAcc -= wheelAcc > 0 ? 0.08f : -0.08f;
            for (int f = lo; f <= hi; ++f) touchEdit (f, proc.engine.store.getEdit (f) + d);
        }
    }
    repaint();
}

void TimelineView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (col::panel); g.fillRoundedRectangle (bounds, 8.f);

    auto& st = proc.engine.store;
    const int cf = proc.engine.curFrame.load();
    const bool playing = proc.engine.playingNow.load() && cf >= 0;
    if (! viewInit)
    {
        const int start = cf >= 0 ? cf : (st.minF.load() == INT_MAX ? 0 : st.minF.load());
        viewStart = start - span * 0.35; viewInit = true;
    }
    const bool follow = playing && juce::Time::getMillisecondCounter() - lastInteractMs > 2500 && drag == none;
    if (follow) viewStart = cf - span * 0.35;

    const float W = lvArea.getWidth();
    const float lo = -72.f, hi = 0.f;
    auto yOf = [&] (float db) { return lvArea.getBottom() - (juce::jlimit (lo, hi, db) - lo) / (hi - lo) * lvArea.getHeight(); };

    // graella
    g.setColour (col::line.withAlpha (0.6f));
    for (float db : { -60.f, -48.f, -36.f, -24.f, -12.f })
        g.drawHorizontalLine ((int) yOf (db), lvArea.getX(), lvArea.getRight());
    g.setColour (col::bg.withAlpha (0.5f)); g.fillRoundedRectangle (gainArea, 5.f);
    g.setColour (col::line);
    g.drawHorizontalLine ((int) gainToY (0), gainArea.getX(), gainArea.getRight());
    g.setColour (col::line.withAlpha (0.4f));
    for (float db : { -12.f, -6.f, 6.f, 12.f }) g.drawHorizontalLine ((int) gainToY (db), gainArea.getX(), gainArea.getRight());

    g.setFont (juce::FontOptions (10.f));
    g.setColour (col::dim.withAlpha (0.7f));
    for (float db : { -48.f, -24.f, -12.f })
        g.drawText (juce::String ((int) db), (int) lvArea.getX() + 2, (int) yOf (db) - 11, 30, 10, juce::Justification::left);
    for (float db : { 12.f, 0.f, -12.f })
        g.drawText ((db > 0 ? "+" : "") + juce::String ((int) db), (int) gainArea.getX() + 3, (int) gainToY (db) - 11, 30, 10, juce::Justification::left);

    // frase sota el ratolí
    int plo = -1, phi = -1;
    if (hoverF >= 0 && lvArea.contains (lvArea.getX() + 1, hoverY) && drag == none && phraseAt (hoverF, plo, phi))
    {
        g.setColour (col::amber.withAlpha (0.08f));
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (xAtFrame (plo), lvArea.getY(), xAtFrame (phi + 1), lvArea.getBottom()));
    }

    juce::Path outPath, basePath, finalPath;
    bool outOn = false, baseOn = false, finOn = false, anyUnknown = false;
    for (int px = 0; px < (int) W; ++px)
    {
        const int f0 = (int) std::floor (viewStart + (double) px * span / W);
        const int f1 = std::max (f0 + 1, (int) std::floor (viewStart + (double) (px + 1) * span / W));
        float mx = -200.f, gsum = 0, esum = 0; int gk = 0, ek = 0, cnt[6] = {}; bool edited = false;
        for (int f = f0; f < f1; ++f)
        {
            if (f < 0 || f >= kMaxFrames) continue;
            const float ev = st.edit[f].load (std::memory_order_relaxed);
            esum += ev; ++ek; edited |= ev != 0.f;
            const float lv = st.level[f].load (std::memory_order_relaxed);
            if (lv <= kUnknown + 1) { cnt[cUnknown]++; continue; }
            mx = std::max (mx, lv);
            cnt[st.cls[f].load (std::memory_order_relaxed)]++;
            const float gn = st.gain[f].load (std::memory_order_relaxed);
            if (gn > kUnknown + 1) { gsum += gn; ++gk; }
        }
        const float x = lvArea.getX() + (float) px;
        const float e = ek ? esum / ek : 0.f;
        if (edited) { g.setColour (col::amber.withAlpha (0.10f)); g.fillRect (x, gainArea.getY(), 1.f, gainArea.getHeight()); }

        if (mx < -150.f)
        {
            anyUnknown = true;
            if ((px / 4) % 2 == 0) { g.setColour (col::line.withAlpha (0.25f)); g.fillRect (x, lvArea.getY(), 1.f, lvArea.getHeight()); }
            outOn = baseOn = false;
            if (edited || finOn) { const float y = gainToY (e); if (! finOn) { finalPath.startNewSubPath (x, y); finOn = true; } else finalPath.lineTo (x, y); }
            continue;
        }
        int c = cVoice;
        if (cnt[cVoice] + cnt[cConsonant] == 0)
            c = cnt[cSibilant] ? cSibilant : (cnt[cBreath] ? cBreath : cSilence);
        const juce::Colour cc = c == cBreath ? col::breath : c == cSibilant ? col::sib : c == cSilence ? col::sil : col::voice;
        g.setColour (cc.withAlpha (c == cVoice ? 0.45f : 0.75f));
        g.fillRect (x, yOf (mx), 1.f, lvArea.getBottom() - yOf (mx));

        const float base = gk ? gsum / gk : 0.f;
        const float fin = base + e;
        const float oy = yOf (mx + fin);
        if (! outOn) { outPath.startNewSubPath (x, oy); outOn = true; } else outPath.lineTo (x, oy);
        if (gk)
        {
            if (! baseOn) { basePath.startNewSubPath (x, gainToY (base)); baseOn = true; } else basePath.lineTo (x, gainToY (base));
        }
        else baseOn = false;
        if (! finOn) { finalPath.startNewSubPath (x, gainToY (fin)); finOn = true; } else finalPath.lineTo (x, gainToY (fin));
    }
    g.setColour (col::amber.withAlpha (0.8f)); g.strokePath (outPath, juce::PathStrokeType (1.3f));
    g.setColour (col::cream.withAlpha (0.35f)); g.strokePath (basePath, juce::PathStrokeType (1.f));
    g.setColour (col::amber); g.strokePath (finalPath, juce::PathStrokeType (2.f));

    // capçal
    if (cf >= 0 || proc.engine.store.maxF.load() >= 0)
    {
        const int phf = cf >= 0 ? cf : (int) (viewStart + span * 0.35);
        if (cf >= 0)
        {
            const float phx = xAtFrame (phf);
            if (phx >= lvArea.getX() && phx <= lvArea.getRight())
            {
                g.setColour (col::cream.withAlpha (0.9f));
                g.fillRect (phx, bounds.getY() + 4, 1.5f, bounds.getHeight() - 8);
            }
        }
    }

    // temps a l'eix (segons de timeline)
    {
        g.setFont (juce::FontOptions (10.f)); g.setColour (col::dim.withAlpha (0.6f));
        const double secSpan = span / 100.0;
        const int stepS = secSpan > 20 ? 5 : (secSpan > 8 ? 2 : 1);
        for (int s0 = (int) std::ceil (viewStart / 100.0 / stepS) * stepS; s0 * 100 < viewStart + span; s0 += stepS)
        {
            if (s0 < 0) continue;
            const float x = xAtFrame (s0 * 100.0);
            g.fillRect (x, lvArea.getBottom() - 4, 1.f, 4.f);
            g.drawText (juce::String (s0 / 60) + ":" + juce::String (s0 % 60).paddedLeft ('0', 2), (int) x + 2, (int) lvArea.getBottom() - 12, 40, 10, juce::Justification::left);
        }
    }

    // llegenda
    g.setFont (juce::FontOptions (11.f));
    float lx = bounds.getRight() - 14;
    const float ly = bounds.getY() + 7;
    auto leg = [&] (const Tr& t, juce::Colour c)
    {
        const auto s = tr (t, lang);
        const float tw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), s) + 4;
        lx -= tw;
        g.setColour (col::dim); g.drawText (s, (int) lx, (int) ly, (int) tw, 14, juce::Justification::left);
        lx -= 12; g.setColour (c); g.fillRoundedRectangle (lx, ly + 3.5f, 8, 8, 2);
        lx -= 8;
    };
    leg (txt::legGain, col::amber); leg (txt::legSil, col::sil); leg (txt::legSib, col::sib);
    leg (txt::legBreath, col::breath); leg (txt::legVoice, col::voice);

    if (anyUnknown)
    {
        g.setColour (col::dim.withAlpha (0.8f)); g.setFont (juce::FontOptions (11.f));
        g.drawText (tr (txt::unknownZone, lang), (int) lvArea.getX() + 4, (int) bounds.getY() + 6, 200, 14, juce::Justification::left);
    }

    // valor sota el ratolí
    if (hoverF >= 0 && hoverF < kMaxFrames && (gainArea.contains (gainArea.getX() + 1, hoverY) || drag == draw))
    {
        const float fin = baseGain (hoverF) + st.getEdit (hoverF);
        const float ev = st.getEdit (hoverF);
        juce::String t = (fin >= 0 ? "+" : "") + juce::String (fin, 1) + " dB";
        if (ev != 0.f) t << "  (" << (ev > 0 ? "+" : "") << juce::String (ev, 1) << ")";
        const float x = xAtFrame (hoverF);
        g.setColour (col::cream); g.setFont (juce::FontOptions (12.f, juce::Font::bold));
        g.drawText (t, (int) juce::jmin (x + 8, gainArea.getRight() - 130), (int) gainArea.getY() + 2, 130, 14, juce::Justification::left);
    }
    else if (hoverF >= 0 && plo >= 0)
    {
        const float ev = st.getEdit ((plo + phi) / 2);
        g.setColour (col::cream); g.setFont (juce::FontOptions (12.f, juce::Font::bold));
        g.drawText (tr (txt::retocada, lang) + " " + (ev >= 0 ? "+" : "") + juce::String (ev, 1) + " dB",
                    (int) juce::jmin (xAtFrame (plo), lvArea.getRight() - 120), (int) lvArea.getY() + 2, 120, 14, juce::Justification::left);
    }

    // ajuda
    g.setColour (col::dim.withAlpha (0.55f)); g.setFont (champin::ui (10.5f));
    g.drawText (tr (txt::hint, lang), gainArea.reduced (6, 2).toNearestInt(), juce::Justification::bottomRight);
}

//==============================================================================
GenetEditor::GenetEditor (GenetProcessor& p)
    : AudioProcessorEditor (&p), proc (p), timeline (p)
{
    champin::Fonts::get().load (BinaryData::DMSerifDisplayRegular_ttf, BinaryData::DMSerifDisplayRegular_ttfSize, BinaryData::FiraSansRegular_ttf, BinaryData::FiraSansRegular_ttfSize,
                                BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
    setLookAndFeel (&lnf);
    addAndMakeVisible (header);
    header.presets.setVisible (false); header.ab.setVisible (false);
    header.setLanguage ((champin::Lang) proc.lang.load());
    header.onLanguage = [this] (champin::Lang l) { proc.lang = (int) l; retranslate(); };

    addAndMakeVisible (timeline);
    addAndMakeVisible (status);
    status.setFont (juce::FontOptions (13.f));
    status.setColour (juce::Label::textColourId, col::dim);

    addAndMakeVisible (gainReadout);
    gainReadout.setFont (juce::FontOptions (26.f, juce::Font::bold));
    gainReadout.setJustificationType (juce::Justification::centredRight);
    gainReadout.setColour (juce::Label::textColourId, col::amber);
    addAndMakeVisible (sibReadout);
    sibReadout.setFont (juce::FontOptions (12.f));
    sibReadout.setJustificationType (juce::Justification::centredRight);
    sibReadout.setColour (juce::Label::textColourId, col::sib);


    addAndMakeVisible (modeBox);
    modeBox.addItemList ({ "1", "2", "3", "4" }, 1);
    modeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "mode", modeBox);

    addAndMakeVisible (autoBtn);
    autoAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "targetAuto", autoBtn);
    autoBtn.onStateChange = [this] { knobs[0].slider.setEnabled (! autoBtn.getToggleState()); };

    addAndMakeVisible (forgetBtn);
    forgetBtn.onClick = [this] { proc.engine.requestClear(); };
    addAndMakeVisible (undoBtn);
    undoBtn.onClick = [this] { proc.undo(); timeline.repaint(); };
    addAndMakeVisible (clearEditsBtn);
    clearEditsBtn.onClick = [this] { proc.clearEditsWithUndo(); timeline.repaint(); };

    setupKnob (knobs[0], "target",  txt::objectiu);
    setupKnob (knobs[1], "range",   txt::rang);
    setupKnob (knobs[2], "speed",   txt::suavitat);
    setupKnob (knobs[3], "breath",  txt::alens);
    setupKnob (knobs[4], "gate",    txt::porta);
    setupKnob (knobs[5], "sens",    txt::llindar);
    setupKnob (knobs[6], "sib",     txt::sib);
    setupKnob (knobs[7], "sibFreq", txt::sibFreq);
    setupKnob (knobs[8], "output",  txt::sortida);
    knobs[0].slider.setEnabled (! autoBtn.getToggleState());

    retranslate();
    setSize (920, 640);
    startTimerHz (30);
}

GenetEditor::~GenetEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void GenetEditor::setupKnob (Knob& k, const char* id, const Tr& name)
{
    k.name = &name;
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    lnf.styleSlider (k.slider);
    addAndMakeVisible (k.slider);
    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::FontOptions (13.f, juce::Font::bold));
    k.label.setColour (juce::Label::textColourId, col::dim);
    addAndMakeVisible (k.label);
}

void GenetEditor::retranslate()
{
    const int l = proc.lang.load();
    timeline.lang = l;
    header.setSubtitle (tr (txt::subtitle, l));
    for (auto& k : knobs) k.label.setText (tr (*k.name, l), juce::dontSendNotification);
    autoBtn.setButtonText (tr (txt::autoT, l));
    forgetBtn.setButtonText (tr (txt::oblida, l));
    undoBtn.setButtonText (tr (txt::desfes, l));
    clearEditsBtn.setButtonText (tr (txt::esborra, l));
    const Tr* modes[] = { &txt::mAuto, &txt::mFreeze, &txt::mWrite, &txt::mRead };
    for (int i = 0; i < 4; ++i) modeBox.changeItemText (i + 1, tr (*modes[i], l));
    modeBox.setText (tr (*modes[std::max (0, modeBox.getSelectedItemIndex())], l), juce::dontSendNotification);
    repaint();
}

void GenetEditor::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    g.setColour (col::line);
    g.drawHorizontalLine (timeline.getBottom() + 52, 24.f, (float) getWidth() - 24.f);
}

void GenetEditor::resized()
{
    header.setBounds (0, 0, getWidth(), 84);
    modeBox.setBounds (getWidth() - 24 - 3 * 50 - 16 - 240, 20, 240, 28);   // al lloc del menú de presets, sense tapar CA · ES · EN
    auto r = getLocalBounds().reduced (24, 0);
    r.removeFromTop (96);

    timeline.setBounds (r.removeFromTop (290));
    r.removeFromTop (6);
    auto row = r.removeFromTop (40);
    forgetBtn.setBounds (row.removeFromRight (78).withSizeKeepingCentre (78, 26));
    row.removeFromRight (6);
    clearEditsBtn.setBounds (row.removeFromRight (118).withSizeKeepingCentre (118, 26));
    row.removeFromRight (6);
    undoBtn.setBounds (row.removeFromRight (78).withSizeKeepingCentre (78, 26));
    row.removeFromRight (10);
    auto rd = row.removeFromRight (120);
    gainReadout.setBounds (rd.removeFromTop (28));
    sibReadout.setBounds (rd);
    status.setBounds (row);

    r.removeFromTop (12);
    auto kr = r.removeFromTop (150);
    const int kw = kr.getWidth() / (int) knobs.size();
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto c = kr.removeFromLeft (kw);
        knobs[i].label.setBounds (c.removeFromTop (18));
        if (i == 0) autoBtn.setBounds (c.removeFromBottom (22).withSizeKeepingCentre (52, 20));
        knobs[i].slider.setBounds (c.reduced (4, 0));
    }
}

void GenetEditor::timerCallback()
{
    timeline.repaint();
    undoBtn.setEnabled (proc.canUndo());
    clearEditsBtn.setEnabled (proc.engine.store.hasEdits());
    const int l = proc.lang.load();
    auto& e = proc.engine;
    const int mode = (int) proc.apvts.getRawParameterValue ("mode")->load();

    const float gdb = e.curGainDb.load();
    gainReadout.setText ((gdb >= 0 ? "+" : "") + juce::String (gdb, 1) + " dB", juce::dontSendNotification);
    const float gr = proc.sibGr.load();
    sibReadout.setText (gr > 0.2f ? tr (txt::deEss, l) + "-" + juce::String (gr, 1) + " dB" : juce::String(), juce::dontSendNotification);

    juce::String s;
    const bool playing = e.playingNow.load();
    if (mode == mRead) s = tr (txt::stRead, l);
    else if (mode == mWrite && playing) s = tr (txt::stWrite, l);
    else if (mode == mFreeze) s = tr (txt::stFreeze, l);
    else if (playing) s = tr (e.curLearned.load() ? txt::stApplied : txt::stLearning, l);
    else if (e.store.voiceFrames.load() > 50)
    {
        const int secs = e.store.voiceFrames.load() / 100;
        s = tr (txt::stReady, l) + juce::String (secs / 60) + ":" + juce::String (secs % 60).paddedLeft ('0', 2);
    }
    else s = tr (txt::stEmpty, l);
    status.setText (s, juce::dontSendNotification);
}
