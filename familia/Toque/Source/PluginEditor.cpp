#include "PluginEditor.h"

using namespace toque;

namespace
{
const juce::Colour bg        (0xff120f0e);
const juce::Colour panel     (0xff1c1817);
const juce::Colour panelEdge (0xff2c2624);
const juce::Colour cream     (0xffede3d1);
const juce::Colour dimText   (0xff9a8f80);
const juce::Colour gold      (0xffd4a84b);

constexpr int W = 970, H = 548;
} // namespace

juce::Colour toque::moduleColour (int m)
{
    static const juce::uint32 c[8] = { 0xffc0392b, 0xffe8c26a, 0xffe67e22, 0xffa93226, 0xfff1c40f, 0xff1abc9c, 0xff5dade2, 0xffd4a84b };
    return juce::Colour (c[juce::jlimit (0, 7, m)]);
}

// ============================================================================
//  LookAndFeel
// ============================================================================
ToqueLookAndFeel::ToqueLookAndFeel() : champin::Look (champin::palettes::toque())
{
    setColour (juce::Slider::textBoxTextColourId, cream);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, panel);
    setColour (juce::ComboBox::textColourId, cream);
    setColour (juce::ComboBox::outlineColourId, panelEdge);
    setColour (juce::ComboBox::arrowColourId, gold);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1f1a18));
    setColour (juce::PopupMenu::textColourId, cream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, gold.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, cream);
    setColour (juce::Label::textColourId, cream);
    setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::outlineWhenEditingColourId, gold.withAlpha (0.5f));
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff241f1d));
    setColour (juce::TextEditor::textColourId, cream);
    setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::focusedOutlineColourId, gold.withAlpha (0.5f));
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff241f1d));
    setColour (juce::TooltipWindow::textColourId, cream);
    setColour (juce::TooltipWindow::outlineColourId, gold.withAlpha (0.4f));
}

void ToqueLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float start, float end, juce::Slider& s)
{
    champin::Look::drawRotarySlider (g, x, y, w, h, pos, start, end, s); return;
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float size = (float) juce::jmin (w, h) - 4.0f;
    const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = size * 0.5f;
    const float ang = start + pos * (end - start);

    // pista
    juce::Path track;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, start, end, true);
    g.setColour (panelEdge.brighter (0.15f));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // valor (bipolar si el rango cruza el cero)
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float zeroPos = bipolar ? (float) s.valueToProportionOfLength (0.0) : 0.0f;
    const float a0 = start + zeroPos * (end - start);
    juce::Path val;
    val.addCentredArc (c.x, c.y, r, r, 0.0f, juce::jmin (a0, ang), juce::jmax (a0, ang), true);
    g.setColour (accent);
    g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // pomo
    const float kr = r - 6.0f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3330), c.x, c.y - kr,
                                             juce::Colour (0xff171313), c.x, c.y + kr, false));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);

    juce::Path tick;
    tick.addRoundedRectangle (-1.2f, -kr + 2.0f, 2.4f, kr * 0.55f, 1.0f);
    g.setColour (cream);
    g.fillPath (tick, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
}

void ToqueLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);

    juce::Path arrow;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.fillPath (arrow);
}

juce::Font ToqueLookAndFeel::getComboBoxFont (juce::ComboBox&) { return juce::Font (juce::FontOptions (14.0f)); }
juce::Font ToqueLookAndFeel::getLabelFont (juce::Label& l)     { return l.getFont(); }


// ============================================================================
//  Editor
// ============================================================================
juce::Slider& ToqueEditor::knob (juce::Slider& s, const char* paramId, int colour, TextId label, TextId help)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 16);
    s.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    s.setMouseDragSensitivity (250);
    s.setColour (juce::Slider::rotarySliderFillColourId, moduleColour (colour));
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.setColour (juce::Slider::textBoxTextColourId, dimText.brighter (0.3f));
    addAndMakeVisible (s);
    sliderAtts.push_back (std::make_unique<SliderAtt> (proc.apvts, paramId, s));
    if (auto* prm = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (paramId)))
        s.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    if (label != T_NumTexts) knobLabels.push_back ({ &s, label });
    tips.push_back ({ &s, help });
    return s;
}

void ToqueEditor::combo (juce::ComboBox& b, const char* paramId, int numItems)
{
    for (int i = 0; i < numItems; ++i) b.addItem ("-", i + 1);
    addAndMakeVisible (b);
    comboAtts.push_back (std::make_unique<ComboAtt> (proc.apvts, paramId, b));
}

ToqueEditor::ToqueEditor (ToqueProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    // Fila 1
    cards.push_back ({ { 14, 72, 220, 206 },  M_Envelope, H_Envelope, 0 });
    cards.push_back ({ { 242, 72, 140, 206 }, M_Nail,     H_Nail,     1 });
    cards.push_back ({ { 390, 72, 180, 206 }, M_Comp,     H_Comp,     2 });
    cards.push_back ({ { 578, 72, 236, 206 }, M_Sat,      H_Sat,      3 });
    cards.push_back ({ { 822, 72, 134, 206 }, M_Exciter,  H_Exciter,  4 });
    // Fila 2
    cards.push_back ({ { 14, 286, 220, 226 },  M_Symp,   H_Symp,   5 });
    cards.push_back ({ { 242, 286, 476, 226 }, M_Space,  H_Space,  6 });
    cards.push_back ({ { 726, 286, 230, 226 }, M_Duende, H_Duende, 7 });

    knob (attackK,  "attack",  0, T_Attack,  H_Envelope);
    knob (sustainK, "sustain", 0, T_Sustain, H_Envelope);
    knob (nailK,    "nail",    1, T_Nail,    H_Nail);
    knob (squeezeK, "squeeze", 2, T_Squeeze, H_Comp);
    knob (heatK,    "heat",    3, T_Heat,    H_Sat);
    knob (shineK,   "shine",   4, T_Shine,   H_Exciter);
    knob (sympK,    "symp",    5, T_Amount,  H_Symp);
    knob (spaceK,   "space",   6, T_Space,   H_Space);
    knob (breathK,  "breath",  6, T_Breath,  H_Breath);
    knob (duendeK,  "duende",  7, T_NumTexts, H_Duende);
    knob (outK,     "out",     7, T_Output,  T_Output);
    duendeK.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 18);

    journeyS.setSliderStyle (juce::Slider::LinearHorizontal);
    journeyS.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    journeyS.setColour (juce::Slider::trackColourId, moduleColour (6));
    journeyS.setColour (juce::Slider::backgroundColourId, panelEdge.brighter (0.1f));
    journeyS.setColour (juce::Slider::thumbColourId, cream);
    addAndMakeVisible (journeyS);
    sliderAtts.push_back (std::make_unique<SliderAtt> (proc.apvts, "journey", journeyS));

    combo (eraBox, "era", NumEras);
    combo (toqueBox, "toque", NumToques);
    combo (roomABox, "roomA", NumSpaces);
    combo (roomBBox, "roomB", NumSpaces);

    langBox.addItem ("Castellano", 1);
    langBox.addItem (u8 ("Català"), 2);
    langBox.addItem ("English", 3);
    addChildComponent (langBox);
    {
        const char* names[] = { "CA", "ES", "EN" };
        const int ids[] = { 2, 1, 3 };
        for (int i = 0; i < 3; ++i)
        {
            langBtn[i].setButtonText (names[i]);
            langBtn[i].getProperties().set ("flat", true);
            const int id = ids[i];
            langBtn[i].onClick = [this, id] { langBox.setSelectedId (id, juce::sendNotificationSync); };
            addAndMakeVisible (langBtn[i]);
        }
    }
    comboAtts.push_back (std::make_unique<ComboAtt> (proc.apvts, "lang", langBox));

    const auto& presets = getPresets();
    for (int i = 0; i < (int) presets.size(); ++i) presetBox.addItem (u8 (presets[(size_t) i].name), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
        {
            proc.setCurrentProgram (idx);
            proc.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
        }
    };
    addAndMakeVisible (presetBox);

    setSize (W, H);
    applyLanguage();
    startTimerHz (30);
}

ToqueEditor::~ToqueEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ToqueEditor::applyLanguage()
{
    const int l = (int) proc.apvts.getRawParameterValue ("lang")->load();
    if (l == lang) return;
    lang = l;
    { const int btn[] = { 1, 0, 2 }; for (int i = 0; i < 3; ++i) langBtn[i].setToggleState (btn[juce::jlimit (0, 2, l)] == i, juce::dontSendNotification); }

    auto relabel = [this] (juce::ComboBox& b, const char* id, int n, std::function<juce::String (int)> name)
    {
        for (int i = 0; i < n; ++i) b.changeItemText (i + 1, name (i));
        const int idx = (int) proc.apvts.getRawParameterValue (id)->load();
        b.setText (b.getItemText (idx), juce::dontSendNotification);
    };
    relabel (eraBox,   "era",   NumEras,   [l] (int i) { return eraName (i, l); });
    relabel (toqueBox, "toque", NumToques, [l] (int i) { return toqueName (i, l); });
    relabel (roomABox, "roomA", NumSpaces, [l] (int i) { return "A  " + spaceName (i, l); });
    relabel (roomBBox, "roomB", NumSpaces, [l] (int i) { return "B  " + spaceName (i, l); });

    for (auto& t : tips) t.first->setTooltip (tr (t.second, l));
    journeyS.setTooltip (tr (H_Space, l));
    repaint();
}

void ToqueEditor::timerCallback()
{
    applyLanguage();
    gr = juce::jmax (proc.grMeter.load(), gr * 0.85f);
    duck = juce::jmax (proc.breathMeter.load(), duck * 0.85f);
    sympGlow = juce::jmax (juce::jlimit (0.0f, 1.0f, proc.sympMeter.load() * 4.0f), sympGlow * 0.9f);

    const int pi = proc.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != pi) presetBox.setSelectedId (pi, juce::dontSendNotification);

    repaint (cards[2].r);
    repaint (cards[5].r);
    repaint (cards[6].r);
}

void ToqueEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);

    // Cabecera
    {
        const auto tf = champin::serif (40.0f);
        const float tw = juce::GlyphArrangement::getStringWidth (tf, "toque");
        g.setColour (cream); g.setFont (tf);
        g.drawText ("toque", 22, 6, (int) tw + 6, 46, juce::Justification::centredLeft);
        g.setColour (gold); g.fillEllipse (22.0f + tw + 2.0f, 36.0f, 8.0f, 8.0f);
        g.setColour (cream.withAlpha (0.8f)); g.setFont (champin::ui (14.0f));
        g.drawText (tr (T_Tagline, lang), (int) (22 + tw + 30), 22, 330, 18, juce::Justification::centredLeft);
    }
    g.setColour (dimText);
    g.setFont (juce::Font (juce::FontOptions (10.5f)));
    g.drawText (tr (T_Preset, lang).toUpperCase(), W - 410, 8, 100, 12, juce::Justification::centredLeft);
    { juce::Button* lb[] = { &langBtn[0], &langBtn[1], &langBtn[2] }; g.setColour (cream.withAlpha (0.7f)); g.setFont (champin::ui (15.0f, true));
      for (int i = 0; i < 2; ++i) g.drawText (juce::String::fromUTF8 ("\xc2\xb7"), (lb[i]->getRight() + lb[i + 1]->getX()) / 2 - 5, lb[i]->getY(), 10, lb[i]->getHeight(), juce::Justification::centred); }

    // Tarjetas de módulo
    for (auto& c : cards)
    {
        const auto r = c.r.toFloat();
        const auto col = moduleColour (c.colour);
        g.setColour (panel);
        g.fillRoundedRectangle (r, 10.0f);
        g.setColour (panelEdge);
        g.drawRoundedRectangle (r, 10.0f, 1.0f);
        g.setColour (col);
        g.fillRoundedRectangle (r.getX() + 14.0f, r.getY() + 14.0f, 18.0f, 3.0f, 1.5f);

        g.setColour (cream);
        g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
        g.drawText (tr (c.title, lang), c.r.getX() + 38, c.r.getY() + 7, c.r.getWidth() - 44, 18,
                    juce::Justification::centredLeft);
        g.setColour (dimText);
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.drawFittedText (tr (c.help, lang), c.r.getX() + 14, c.r.getY() + 26, c.r.getWidth() - 28, 28,
                          juce::Justification::topLeft, 2, 1.0f);
    }

    // Etiquetas bajo los mandos
    g.setColour (cream.withAlpha (0.85f));
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    for (auto& k : knobLabels)
    {
        const auto b = k.s->getBounds();
        g.drawText (tr (k.label, lang), b.getX() - 10, b.getBottom(), b.getWidth() + 20, 14, juce::Justification::centred);
    }

    // Medidor de compresión
    {
        const auto& c = cards[2].r;
        const juce::Rectangle<float> m ((float) c.getRight() - 40.0f, (float) c.getY() + 66.0f, 10.0f, 112.0f);
        g.setColour (juce::Colour (0xff0c0a09));
        g.fillRoundedRectangle (m, 3.0f);
        const float frac = juce::jlimit (0.0f, 1.0f, gr / 15.0f);
        g.setColour (moduleColour (2));
        g.fillRoundedRectangle (m.withHeight (m.getHeight() * frac), 3.0f);
        g.setColour (dimText);
        g.setFont (juce::Font (juce::FontOptions (10.0f)));
        g.drawText (juce::String (-gr, 1), (int) m.getX() - 16, (int) m.getBottom() + 2, 42, 12, juce::Justification::centred);
    }

    // Brillo de las simpáticas
    {
        const auto b = sympK.getBounds().toFloat().withSizeKeepingCentre (110, 110).translated (0, -8);
        g.setColour (moduleColour (5).withAlpha (0.22f * sympGlow));
        g.fillEllipse (b);
    }

    // Viaje A ⟷ B y medidor de Respiro
    {
        const auto jb = journeyS.getBounds();
        g.setColour (cream);
        g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        g.drawText ("A", jb.getX() - 16, jb.getY(), 14, jb.getHeight(), juce::Justification::centred);
        g.drawText ("B", jb.getRight() + 2, jb.getY(), 14, jb.getHeight(), juce::Justification::centred);
        g.setColour (cream.withAlpha (0.85f));
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawText (tr (T_Journey, lang), jb.getX(), jb.getBottom() - 2, jb.getWidth(), 14, juce::Justification::centred);

        const auto bb = breathK.getBounds();
        const juce::Rectangle<float> m ((float) bb.getRight() + 14.0f, (float) bb.getY() + 4.0f, 8.0f, 64.0f);
        g.setColour (juce::Colour (0xff0c0a09));
        g.fillRoundedRectangle (m, 3.0f);
        g.setColour (moduleColour (6).withAlpha (0.9f));
        g.fillRoundedRectangle (m.withHeight (m.getHeight() * juce::jlimit (0.0f, 1.0f, duck / 14.0f)), 3.0f);
    }

    g.setColour (dimText.withAlpha (0.5f));
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText (u8 ("ChampinAudio Devices  ·  v2.0"), W - 220, H - 18, 200, 12, juce::Justification::centredRight);
}

void ToqueEditor::resized()
{
    presetBox.setBounds (W - 410, 22, 260, 26);
    langBox.setBounds (W - 142, 22, 128, 26);
    for (int i = 0; i < 3; ++i) langBtn[i].setBounds (W - 150 + i * 46, 20, 40, 30);

    auto at = [this] (int card, int dx, int dy, int w, int h)
    { return juce::Rectangle<int> (cards[(size_t) card].r.getX() + dx, cards[(size_t) card].r.getY() + dy, w, h); };

    attackK.setBounds  (at (0, 12, 62, 96, 112));
    sustainK.setBounds (at (0, 112, 62, 96, 112));
    nailK.setBounds    (at (1, 22, 62, 96, 112));
    squeezeK.setBounds (at (2, 16, 62, 106, 112));
    eraBox.setBounds   (at (3, 14, 62, 208, 26));
    heatK.setBounds    (at (3, 70, 96, 96, 92));
    shineK.setBounds   (at (4, 19, 62, 96, 112));

    toqueBox.setBounds (at (5, 14, 62, 192, 26));
    sympK.setBounds    (at (5, 62, 100, 96, 100));

    roomABox.setBounds (at (6, 14, 62, 214, 26));
    roomBBox.setBounds (at (6, 248, 62, 214, 26));
    journeyS.setBounds (at (6, 34, 96, 408, 24));
    spaceK.setBounds   (at (6, 110, 128, 86, 78));
    breathK.setBounds  (at (6, 270, 128, 86, 78));

    duendeK.setBounds  (at (7, 10, 60, 136, 148));
    outK.setBounds     (at (7, 150, 96, 70, 80));
}
