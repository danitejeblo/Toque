// ChampinAudio Traca - interfaz
#include "PluginEditor.h"

using namespace traca;

// ============================================================== LookAndFeel
TracaLook::TracaLook()
{
    setColour (juce::ComboBox::backgroundColourId, col::panel);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::outlineColourId, col::line);
    setColour (juce::ComboBox::arrowColourId, col::gold);
    setColour (juce::PopupMenu::backgroundColourId, col::panel);
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::gold.withAlpha (0.25f));
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::TextButton::textColourOffId, col::dim);
    setColour (juce::TextButton::textColourOnId, col::bg);
    setColour (juce::ToggleButton::textColourId, col::dim);
    setColour (juce::ToggleButton::tickColourId, col::gold);
    setColour (juce::ToggleButton::tickDisabledColourId, col::dim);
}

void TracaLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float thick = juce::jmax (3.0f, r * 0.12f);
    const float ang = a0 + pos * (a1 - a0);
    const bool big = r > 40;

    juce::Path track; track.addCentredArc (c.x, c.y, r - thick, r - thick, 0, a0, a1, true);
    g.setColour (col::line); g.strokePath (track, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val; val.addCentredArc (c.x, c.y, r - thick, r - thick, 0, a0, ang, true);
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    g.setColour (accent); g.strokePath (val, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float ir = r - thick * 2.4f;
    g.setColour (col::panel.brighter (0.06f)); g.fillEllipse (c.x - ir, c.y - ir, ir * 2, ir * 2);
    g.setColour (col::line); g.drawEllipse (c.x - ir, c.y - ir, ir * 2, ir * 2, 1.0f);

    juce::Point<float> p1 = c.getPointOnCircumference (ir * 0.35f, ang), p2 = c.getPointOnCircumference (ir * 0.85f, ang);
    g.setColour (col::text); g.drawLine ({ p1, p2 }, big ? 3.0f : 2.0f);

    if (big)
    {
        g.setColour (col::dim); g.setFont (juce::FontOptions (13.0f));
        g.drawText (juce::String (juce::roundToInt (pos * 100)), b.withTrimmedTop (b.getHeight() * 0.62f).toNearestInt(), juce::Justification::centredTop);
    }
}

void TracaLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? b.findColour (juce::TextButton::buttonOnColourId) : col::panel.brighter (over ? 0.08f : 0.0f));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (on ? juce::Colours::transparentBlack : col::line);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    juce::ignoreUnused (down);
}

void TracaLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (col::panel); g.fillRoundedRectangle (r, 5.0f);
    g.setColour (col::line); g.drawRoundedRectangle (r, 5.0f, 1.0f);
    juce::Path tri; const float cx = (float) w - 14, cy = h * 0.5f;
    tri.addTriangle (cx - 5, cy - 2, cx + 5, cy - 2, cx, cy + 4);
    g.setColour (col::gold); g.fillPath (tri);
}

// ============================================================== Editor
TracaEditor::TracaEditor (TracaProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);
    lang = proc.language.load();

    const char* macroIds[4] = { id::cos, id::brillo, id::moviment, id::espai };
    const juce::Colour macroCol[4] = { col::gold, juce::Colour (0xfff2e3b3), col::coral, col::zoneDir };
    for (int i = 0; i < 4; ++i)
    {
        macro[i].setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        macro[i].setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        macro[i].setColour (juce::Slider::rotarySliderFillColourId, macroCol[i]);
        macro[i].setDoubleClickReturnValue (true, 0.5);
        addAndMakeVisible (macro[i]);
        macroAtt[i] = std::make_unique<SA> (proc.apvts, macroIds[i], macro[i]);
        macroLabel[i].setJustificationType (juce::Justification::centred);
        macroLabel[i].setFont (juce::FontOptions (17.0f, juce::Font::bold));
        addAndMakeVisible (macroLabel[i]);
    }
    for (auto* s : { &swing, &volume })
    {
        s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s->setColour (juce::Slider::rotarySliderFillColourId, col::gold);
        addAndMakeVisible (*s);
    }
    swingAtt = std::make_unique<SA> (proc.apvts, id::swing, swing);
    volumeAtt = std::make_unique<SA> (proc.apvts, id::level, volume);
    for (auto* l : { &swingLabel, &volumeLabel, &presetLabel, &styleLabel })
    {
        l->setFont (juce::FontOptions (12.0f)); l->setColour (juce::Label::textColourId, col::dim);
        l->setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (*l);
    }
    swingLabel.setJustificationType (juce::Justification::centred);
    volumeLabel.setJustificationType (juce::Justification::centred);

    const auto& P = presets();
    for (int i = 0; i < (int) P.size(); ++i) presetBox.addItem (juce::String::fromUTF8 (P[(size_t) i].name), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    for (int i = 0; i < (int) bank().styleNames.size(); ++i)
        styleBox.addItem (juce::String::fromUTF8 (bank().styleNames[(size_t) i].c_str()), i + 1);
    addAndMakeVisible (styleBox);
    styleAtt = std::make_unique<CA> (proc.apvts, id::style, styleBox);

    langBox.addItem (juce::String::fromUTF8 ("Catal\xc3\xa0"), 1);
    langBox.addItem ("Castellano", 2);
    langBox.addItem ("English", 3);
    langBox.setSelectedId (lang + 1, juce::dontSendNotification);
    langBox.onChange = [this] { lang = langBox.getSelectedId() - 1; proc.language = lang; refreshTexts(); repaint(); };
    addAndMakeVisible (langBox);

    for (int i = 0; i < 4; ++i)
    {
        energyBtn[i].setClickingTogglesState (false);
        energyBtn[i].setColour (juce::TextButton::buttonOnColourId, col::zoneChar.withMultipliedBrightness (1.1f));
        energyBtn[i].setColour (juce::TextButton::textColourOnId, col::text);
        energyBtn[i].onClick = [this, i] { proc.uiPadRequest = 100 + i; };
        addAndMakeVisible (energyBtn[i]);
    }
    latchBtn.setColour (juce::TextButton::buttonOnColourId, col::gold);
    latchBtn.onClick = [this] { proc.uiPadRequest = 50; };
    addAndMakeVisible (latchBtn);

    addAndMakeVisible (keysToggle);
    keysAtt = std::make_unique<BA> (proc.apvts, id::phraseKeys, keysToggle);

    refreshTexts();
    setSize (1060, 700);
    startTimerHz (30);
}

TracaEditor::~TracaEditor() { stopTimer(); setLookAndFeel (nullptr); }

void TracaEditor::refreshTexts()
{
    const T m[4] = { T::Body, T::Bright, T::Motion, T::Space };
    for (int i = 0; i < 4; ++i) macroLabel[i].setText (tr (m[i], lang), juce::dontSendNotification);
    const T e[4] = { T::Soft, T::Base, T::Full, T::Climax };
    for (int i = 0; i < 4; ++i) energyBtn[i].setButtonText (tr (e[i], lang));
    latchBtn.setButtonText (tr (T::Latch, lang));
    swingLabel.setText (tr (T::Swing, lang), juce::dontSendNotification);
    volumeLabel.setText (tr (T::Volume, lang), juce::dontSendNotification);
    presetLabel.setText (tr (T::Preset, lang), juce::dontSendNotification);
    styleLabel.setText (tr (T::Style, lang), juce::dontSendNotification);
    keysToggle.setButtonText (tr (T::PhraseKeys, lang));
}

void TracaEditor::resized()
{
    // cabecera
    presetLabel.setBounds (330, 14, 160, 14);
    presetBox.setBounds (330, 30, 230, 30);
    styleLabel.setBounds (575, 14, 160, 14);
    styleBox.setBounds (575, 30, 200, 30);
    langBox.setBounds (getWidth() - 140, 30, 120, 30);

    // panel izquierdo
    chordArea = { 20, 84, 250, 120 };
    for (int i = 0; i < 4; ++i) energyBtn[i].setBounds (20 + (i % 2) * 126, 236 + (i / 2) * 40, 122, 34);
    latchBtn.setBounds (20, 322, 122, 34);
    keysToggle.setBounds (146, 322, 130, 34);
    swing.setBounds (30, 366, 70, 70);   swingLabel.setBounds (30, 434, 70, 16);
    volume.setBounds (150, 366, 70, 70); volumeLabel.setBounds (150, 434, 70, 16);

    // macros
    const int mx = 300, mw = 180;
    for (int i = 0; i < 4; ++i)
    {
        macro[i].setBounds (mx + i * mw, 80, mw - 20, mw - 20);
        macroLabel[i].setBounds (mx + i * mw, 80 + mw - 22, mw - 20, 22);
    }

    padArea = { 300, 290, 740, 150 };
    phraseArea = { 20, 470, 1020, 110 };
    keyArea = { 20, 600, 1020, 84 };
}

juce::Rectangle<int> TracaEditor::padRect (int i) const
{
    const int pw = padArea.getWidth() / 8, ph = padArea.getHeight() / 2;
    return { padArea.getX() + (i % 8) * pw, padArea.getY() + (i / 8) * ph, pw, ph };
}

void TracaEditor::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);

    // logo
    g.setColour (col::gold);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("CHAMPINAUDIO", 22, 14, 200, 14, juce::Justification::left);
    g.setColour (col::text);
    g.setFont (juce::FontOptions (40.0f, juce::Font::bold));
    g.drawText ("TRACA", 20, 24, 200, 44, juce::Justification::left);
    g.setColour (col::coral);
    for (int i = 0; i < 5; ++i) g.fillEllipse (150.0f + i * 13.0f, 50.0f - (i % 2) * 6.0f, 6.0f, 6.0f); // petardos

    g.setColour (col::line); g.drawHorizontalLine (72, 20.0f, (float) getWidth() - 20.0f);

    // acorde
    g.setColour (col::panel); g.fillRoundedRectangle (chordArea.toFloat(), 8.0f);
    g.setColour (col::dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText (tr (T::Chord, lang), chordArea.reduced (12, 8), juce::Justification::topLeft);
    Chord c; c.valid = proc.phrases.uiChordValid.load();
    c.root = proc.phrases.uiChordRoot; c.quality = proc.phrases.uiChordQuality; c.bass = proc.phrases.uiChordBass;
    g.setColour (proc.phrases.uiActive ? col::gold : col::text);
    if (c.valid) { g.setFont (juce::FontOptions (52.0f, juce::Font::bold)); g.drawText (juce::String (chordName (c)), chordArea.reduced (12, 10), juce::Justification::centred); }
    else { g.setColour (col::dim); g.setFont (juce::FontOptions (18.0f)); g.drawText (tr (T::Waiting, lang), chordArea, juce::Justification::centred); }

    g.setColour (col::dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText (tr (T::Character, lang), 20, 214, 200, 16, juce::Justification::left);

    drawPads (g);
    drawPhrase (g);
    drawKeyboard (g);

    g.setColour (col::dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText (tr (T::Hint, lang), 300, 446, 740, 16, juce::Justification::left);
}

void TracaEditor::drawPads (juce::Graphics& g)
{
    const auto& B = bank();
    const int style = (int) proc.apvts.getRawParameterValue (id::style)->load();
    const auto& st = B.styles[(size_t) juce::jlimit (0, (int) B.styles.size() - 1, style)];
    const int cur = proc.phrases.uiPhrase, kind = proc.phrases.uiKind, fill = proc.phrases.uiFill;
    const bool activ = proc.phrases.uiActive;
    const int lastPad = proc.phrases.lastPad;
    const bool flash = juce::Time::getMillisecondCounter() - proc.phrases.lastPadTime.load() < 150;

    for (int i = 0; i < 16; ++i)
    {
        auto r = padRect (i).reduced (4).toFloat();
        juce::String label; juce::Colour accent = col::coral;
        bool lit = false;
        if (i < 8) { label = juce::String::fromUTF8 (st[(size_t) i].name.c_str()); lit = (i == cur && kind == 0); }
        else if (i < 12) { label = juce::String::fromUTF8 (B.fills[(size_t) (i - 8)].name.c_str()); accent = col::gold; lit = (kind == 1 && fill == i - 8); }
        else if (i == 12) { label = tr (T::Break, lang); accent = col::zoneDir; lit = kind == 2; }
        else if (i == 13) { label = tr (T::Stop, lang); accent = col::dim; }
        else if (i == 14) { label = tr (T::Latch, lang); accent = col::gold; lit = proc.phrases.latch.load(); }
        else { label = tr (T::CharUp, lang); accent = col::zoneChar; }

        g.setColour (lit ? accent.withAlpha (activ || i == 14 ? 0.9f : 0.45f) : col::panel);
        g.fillRoundedRectangle (r, 6.0f);
        if (flash && lastPad == i) { g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillRoundedRectangle (r, 6.0f); }
        g.setColour (lit ? accent : col::line); g.drawRoundedRectangle (r, 6.0f, 1.2f);
        g.setColour (lit ? col::bg : col::text);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawFittedText (label, r.reduced (6).toNearestInt(), juce::Justification::centred, 2);
        g.setColour ((lit ? col::bg : col::dim).withAlpha (0.7f));
        g.setFont (juce::FontOptions (10.0f));
        g.drawText (juce::String (i + 1), r.reduced (6, 4).toNearestInt(), juce::Justification::topLeft);
    }
}

void TracaEditor::drawPhrase (juce::Graphics& g)
{
    const auto& B = bank();
    const int style = (int) proc.apvts.getRawParameterValue (id::style)->load();
    const auto& st = B.styles[(size_t) juce::jlimit (0, (int) B.styles.size() - 1, style)];
    const int kind = proc.phrases.uiKind;
    const Phrase& ph = kind == 1 ? B.fills[(size_t) juce::jlimit (0, 3, proc.phrases.uiFill.load())]
                     : kind == 2 ? B.breakPhrase
                     : st[(size_t) juce::jlimit (0, 7, proc.phrases.uiPhrase.load())];
    const int step = proc.phrases.uiStep;
    const int energy = proc.phrases.uiEnergy;

    auto area = phraseArea.toFloat();
    g.setColour (col::panel); g.fillRoundedRectangle (area, 8.0f);
    g.setColour (col::text); g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText (juce::String::fromUTF8 (ph.name.c_str()), phraseArea.reduced (12, 6).removeFromTop (18), juce::Justification::left);

    auto grid = area.reduced (12.0f).withTrimmedTop (22.0f).withTrimmedLeft (40.0f);
    const int nl = (int) ph.lanes.size();
    const float lh = grid.getHeight() / (float) juce::jmax (1, nl);
    const float sw = grid.getWidth() / (float) ph.length;

    for (int li = 0; li < nl; ++li)
    {
        const auto& ln = ph.lanes[(size_t) li];
        const bool on = energy >= ln.minE;
        const juce::Colour lc = ln.target == 'B' ? col::zoneDir : ln.target == 'C' ? col::gold : col::coral;
        g.setColour (col::dim); g.setFont (juce::FontOptions (11.0f));
        const char* nm = ln.target == 'B' ? "Baix" : ln.target == 'C' ? "Acord" : ln.target == 'P' ? "Power" : "Notes";
        g.drawText (nm, (int) area.getX() + 10, (int) (grid.getY() + li * lh), 40, (int) lh, juce::Justification::centredLeft);
        for (int s = 0; s < ph.length; ++s)
        {
            const char c = ln.steps[(size_t) s];
            juce::Rectangle<float> cell (grid.getX() + s * sw + 1, grid.getY() + li * lh + 2, sw - 2, lh - 4);
            g.setColour (s % 4 == 0 ? col::line.brighter (0.1f) : col::line.withAlpha (0.6f));
            g.fillRect (cell);
            if (c != '.')
            {
                float a = c == '-' ? 0.35f : (c == 'o' ? 0.5f : 1.0f);
                if (! on) a *= 0.25f;
                g.setColour (lc.withAlpha (a));
                g.fillRect (c == '-' ? cell.reduced (0, cell.getHeight() * 0.3f) : cell);
            }
        }
    }
    if (step >= 0 && proc.phrases.uiActive)
    {
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.fillRect (grid.getX() + step * sw, grid.getY(), sw, grid.getHeight());
    }
}

void TracaEditor::drawKeyboard (juce::Graphics& g)
{
    const int lo = 36, hi = 96;
    const bool keysMode = proc.apvts.getRawParameterValue (id::phraseKeys)->load() > 0.5f;
    const auto held = std::pair<juce::uint64, juce::uint64> { proc.heldKeysLo.load(), proc.heldKeysHi.load() };
    auto isHeld = [&] (int n) { return ((n < 64 ? held.first : held.second) >> (n & 63)) & 1; };
    auto zoneCol = [&] (int n)
    {
        if (n <= 47) return col::zoneChar;
        if (n <= 71) return col::zoneChord;
        if (keysMode && n <= 83) return col::zonePhr;
        return col::zoneDir;
    };
    auto isBlack = [] (int n) { const int p = n % 12; return p == 1 || p == 3 || p == 6 || p == 8 || p == 10; };

    int whites = 0; for (int n = lo; n <= hi; ++n) if (! isBlack (n)) ++whites;
    auto area = keyArea.toFloat();
    const float ww = area.getWidth() / whites;

    // franjas de zona
    int wi = 0;
    for (int n = lo; n <= hi; ++n)
    {
        if (isBlack (n)) continue;
        juce::Rectangle<float> r (area.getX() + wi * ww, area.getY(), ww, area.getHeight());
        g.setColour (isHeld (n) ? zoneCol (n) : juce::Colour (0xffd8d5ce));
        g.fillRect (r.reduced (0.5f, 0).withTrimmedTop (6));
        g.setColour (zoneCol (n)); g.fillRect (r.withHeight (5.0f));
        if (n % 12 == 0)
        {
            g.setColour (col::bg.withAlpha (0.6f)); g.setFont (juce::FontOptions (10.0f));
            g.drawText ("C" + juce::String (n / 12 - 2), r.removeFromBottom (16), juce::Justification::centred);
        }
        ++wi;
    }
    wi = 0;
    for (int n = lo; n <= hi; ++n)
    {
        if (! isBlack (n)) { ++wi; continue; }
        juce::Rectangle<float> r (area.getX() + wi * ww - ww * 0.32f, area.getY() + 6, ww * 0.64f, area.getHeight() * 0.58f);
        g.setColour (isHeld (n) ? zoneCol (n) : juce::Colour (0xff1c1c20));
        g.fillRect (r);
    }

    // leyenda de zonas
    g.setFont (juce::FontOptions (11.0f));
    struct Z { T t; juce::Colour c; };
    const Z zs[4] = { { T::ZoneChar, col::zoneChar }, { T::ZoneChords, col::zoneChord }, { T::ZonePhrases, col::zonePhr }, { T::ZoneDirect, col::zoneDir } };
    int x = 20;
    for (int i = 0; i < 4; ++i)
    {
        if (i == 2 && ! keysMode) continue;
        g.setColour (zs[i].c); g.fillRect ((float) x, 588.0f, 10.0f, 10.0f);
        g.setColour (col::dim); g.drawText (tr (zs[i].t, lang), x + 14, 584, 100, 18, juce::Justification::left);
        x += 110;
    }
}

void TracaEditor::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < 16; ++i)
        if (padRect (i).contains (e.getPosition())) { proc.uiPadRequest = i; return; }
}

void TracaEditor::timerCallback()
{
    const int e = proc.phrases.uiEnergy;
    for (int i = 0; i < 4; ++i) energyBtn[i].setToggleState (i == e, juce::dontSendNotification);
    latchBtn.setToggleState (proc.phrases.latch.load(), juce::dontSendNotification);
    if (proc.programChanged.load() != lastProgramChange)
    {
        lastProgramChange = proc.programChanged.load();
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
        if (proc.language.load() != lang) { lang = proc.language.load(); langBox.setSelectedId (lang + 1, juce::dontSendNotification); refreshTexts(); }
    }
    repaint();
}
