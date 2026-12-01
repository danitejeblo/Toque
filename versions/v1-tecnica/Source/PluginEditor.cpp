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

constexpr int W = 980, H = 650;
constexpr int rowTop = 206, rowH = 56, knobX0 = 236, colW = 118;
} // namespace

juce::Colour toque::techColour (int t)
{
    static const juce::uint32 c[NumTechniques] = { 0xffc0392b, 0xffe67e22, 0xfff1c40f, 0xff9b59b6, 0xff1abc9c, 0xff5dade2 };
    return juce::Colour (c[juce::jlimit (0, NumTechniques - 1, t)]);
}

// ============================================================================
//  LookAndFeel
// ============================================================================
ToqueLookAndFeel::ToqueLookAndFeel()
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
//  Timeline
// ============================================================================
void Timeline::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0c0a09));
    g.fillRoundedRectangle (b, 8.0f);

    const int N = ToqueProcessor::historySize;
    const int wIdx = proc.historyWrite.load (std::memory_order_acquire);
    const float colWf = b.getWidth() / (float) N;
    const float midY = b.getCentreY();
    const float halfH = b.getHeight() * 0.5f - 6.0f;

    g.setColour (panelEdge);
    g.drawHorizontalLine ((int) midY, b.getX() + 6, b.getRight() - 6);

    for (int i = 0; i < N; ++i)
    {
        const uint32_t v = proc.history[(size_t) ((wIdx + i) % N)].load (std::memory_order_relaxed);
        if ((v >> 24) == 0) continue;
        const int tech   = (int) (v & 7u);
        const bool onset = (v & 8u) != 0;
        const float lvl  = (float) ((v >> 8) & 255u) / 255.0f;
        const float wv   = (float) ((v >> 16) & 255u) / 255.0f;
        const float x    = b.getX() + i * colWf;
        const float hh   = juce::jmax (1.0f, lvl * lvl * halfH);
        g.setColour (techColour (tech).withAlpha (0.25f + 0.75f * wv));
        g.fillRect (x, midY - hh, colWf + 0.6f, hh * 2.0f);
        if (onset)
        {
            g.setColour (cream.withAlpha (0.55f));
            g.fillRect (x, b.getY() + 4.0f, 1.0f, 5.0f);
        }
    }

    float lx = b.getX() + 10.0f;
    g.setFont (juce::Font (juce::FontOptions (11.5f)));
    for (int t = 0; t < NumTechniques; ++t)
    {
        g.setColour (techColour (t));
        g.fillEllipse (lx, b.getBottom() - 15.0f, 7.0f, 7.0f);
        g.setColour (dimText);
        const auto name = techName (t, lang);
        g.drawText (name, (int) lx + 10, (int) b.getBottom() - 19, 80, 14, juce::Justification::centredLeft);
        lx += 22.0f + (float) juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), name);
    }
}

// ============================================================================
//  Editor v1.0 (todos los controles por técnica)
// ============================================================================
ToqueEditor::ToqueEditor (ToqueProcessor& p)
    : AudioProcessorEditor (&p), proc (p), timeline (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (timeline);

    for (int t = 0; t < NumTechniques; ++t)
    {
        auto& lab = techLabels[(size_t) t];
        lab.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)));
        lab.setColour (juce::Label::textColourId, cream);
        lab.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (lab);
        for (int k = 0; k < NumLaneParams; ++k)
        {
            auto& s = laneKnobs[(size_t) t][(size_t) k];
            setupKnob (s);
            s.setColour (juce::Slider::rotarySliderFillColourId, techColour (t));
            addAndMakeVisible (s);
            sliderAtts.push_back (std::make_unique<SliderAtt> (proc.apvts, laneParamId (t, k), s));
        }
    }

    juce::Slider* globals[] = { &sensKnob, &roomKnob, &mixKnob, &outKnob };
    const char* gids[] = { "sens", "room", "mix", "out" };
    for (int i = 0; i < 4; ++i)
    {
        setupKnob (*globals[i]);
        globals[i]->setColour (juce::Slider::rotarySliderFillColourId, gold);
        globals[i]->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 16);
        addAndMakeVisible (*globals[i]);
        sliderAtts.push_back (std::make_unique<SliderAtt> (proc.apvts, gids[i], *globals[i]));
    }

    for (int i = 0; i <= NumTechniques; ++i) listenBox.addItem ("-", i + 1);
    addAndMakeVisible (listenBox);
    listenAtt = std::make_unique<ComboAtt> (proc.apvts, "listen", listenBox);

    langBox.addItem ("Castellano", 1);
    langBox.addItem (u8 ("Català"), 2);
    langBox.addItem ("English", 3);
    addAndMakeVisible (langBox);
    langAtt = std::make_unique<ComboAtt> (proc.apvts, "lang", langBox);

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

void ToqueEditor::setupKnob (juce::Slider& s)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 14);
    s.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    s.setDoubleClickReturnValue (true, 0.0);
    s.setMouseDragSensitivity (220);
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.setColour (juce::Slider::textBoxTextColourId, dimText.brighter (0.3f));
}

void ToqueEditor::applyLanguage()
{
    const int l = (int) proc.apvts.getRawParameterValue ("lang")->load();
    if (l == lang) return;
    lang = l;
    timeline.lang = l;
    for (int t = 0; t < NumTechniques; ++t)
    {
        techLabels[(size_t) t].setText (techName (t, l), juce::dontSendNotification);
        techLabels[(size_t) t].setTooltip (techHint (t, l));
    }
    listenBox.changeItemText (1, tr (T_All, l));
    for (int t = 0; t < NumTechniques; ++t) listenBox.changeItemText (t + 2, techName (t, l));
    const int idx = juce::jlimit (0, (int) NumTechniques, (int) proc.apvts.getRawParameterValue ("listen")->load());
    listenBox.setText (listenBox.getItemText (idx), juce::dontSendNotification);
    repaint();
}

void ToqueEditor::timerCallback()
{
    applyLanguage();
    for (int t = 0; t < NumTechniques; ++t)
        ledLevel[(size_t) t] = juce::jmax (proc.liveWeights[(size_t) t].load(), ledLevel[(size_t) t] * 0.85f);

    const int dc = proc.decisionCounter.load();
    if (dc != lastDecisionCount) { lastDecisionCount = dc; flashTech = proc.lastDecision.load(); flash = 1.0f; }
    else flash *= 0.9f;

    const int pi = proc.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != pi) presetBox.setSelectedId (pi, juce::dontSendNotification);

    timeline.repaint();
    repaint (0, rowTop - 30, knobX0, NumTechniques * rowH + 30);
    repaint (W - 300, 64, 280, 30);
}

void ToqueEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (gold);
    g.setFont (juce::Font (juce::FontOptions (34.0f, juce::Font::bold)));
    g.drawText ("TOQUE", 22, 10, 160, 40, juce::Justification::centredLeft);
    g.setColour (dimText);
    g.setFont (juce::Font (juce::FontOptions (12.5f)));
    g.drawText (u8 ("ChampinAudio  ·  v1.0 Técnica"), 160, 14, 260, 16, juce::Justification::centredLeft);
    g.setColour (cream.withAlpha (0.8f));
    g.drawText (tr (T_Tagline, lang), 160, 30, 360, 16, juce::Justification::centredLeft);

    g.setColour (dimText);
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText (tr (T_Preset, lang).toUpperCase(), W - 470, 6, 100, 12, juce::Justification::centredLeft);
    g.drawText (tr (T_Language, lang).toUpperCase(), W - 150, 6, 100, 12, juce::Justification::centredLeft);

    if (flashTech >= 0)
    {
        g.setColour (dimText);
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.drawText (tr (T_Detected, lang), W - 300, 64, 150, 14, juce::Justification::centredRight);
        g.setColour (techColour (flashTech).withAlpha (0.35f + 0.65f * flash));
        g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
        g.drawText (techName (flashTech, lang), W - 140, 60, 120, 24, juce::Justification::centredLeft);
    }

    auto grid = juce::Rectangle<float> (14.0f, (float) rowTop - 32.0f, (float) W - 28.0f, (float) (NumTechniques * rowH) + 40.0f);
    g.setColour (panel);
    g.fillRoundedRectangle (grid, 10.0f);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (grid, 10.0f, 1.0f);

    g.setColour (dimText);
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    const TextId heads[NumLaneParams] = { T_Level, T_Attack, T_Body, T_Bright, T_Warm, T_Space };
    for (int k = 0; k < NumLaneParams; ++k)
        g.drawText (tr (heads[k], lang), knobX0 + k * colW, rowTop - 26, colW, 16, juce::Justification::centred);

    for (int t = 0; t < NumTechniques; ++t)
    {
        const int y = rowTop + t * rowH;
        if (t > 0)
        {
            g.setColour (panelEdge.withAlpha (0.6f));
            g.drawHorizontalLine (y, 28.0f, (float) W - 28.0f);
        }
        const float lv = ledLevel[(size_t) t];
        const auto col = techColour (t);
        const float cx = 40.0f, cy = (float) y + rowH * 0.5f;
        g.setColour (col.withAlpha (0.25f * lv));
        g.fillEllipse (cx - 13, cy - 13, 26, 26);
        g.setColour (col.withMultipliedBrightness (0.35f + 0.65f * lv));
        g.fillEllipse (cx - 7, cy - 7, 14, 14);
        g.setColour (panelEdge);
        g.fillRoundedRectangle (64.0f, cy + 12.0f, 150.0f, 3.0f, 1.5f);
        g.setColour (col.withAlpha (0.9f));
        g.fillRoundedRectangle (64.0f, cy + 12.0f, 150.0f * juce::jlimit (0.0f, 1.0f, lv), 3.0f, 1.5f);
    }

    const TextId gl[4] = { T_Sens, T_Room, T_Mix, T_Output };
    g.setColour (dimText);
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    for (int i = 0; i < 4; ++i)
        g.drawText (tr (gl[i], lang), 30 + i * 130, rowTop + NumTechniques * rowH + 20, 120, 14, juce::Justification::centred);
    g.drawText (tr (T_Listen, lang), 600, rowTop + NumTechniques * rowH + 20, 200, 14, juce::Justification::centredLeft);
}

void ToqueEditor::resized()
{
    presetBox.setBounds (W - 470, 20, 300, 26);
    langBox.setBounds (W - 150, 20, 128, 26);
    timeline.setBounds (14, 90, W - 28, 76);
    for (int t = 0; t < NumTechniques; ++t)
    {
        const int y = rowTop + t * rowH;
        techLabels[(size_t) t].setBounds (60, y + 8, 160, 22);
        for (int k = 0; k < NumLaneParams; ++k)
            laneKnobs[(size_t) t][(size_t) k].setBounds (knobX0 + k * colW + 14, y + 2, colW - 28, rowH - 4);
    }
    const int fy = rowTop + NumTechniques * rowH + 36;
    juce::Slider* globals[] = { &sensKnob, &roomKnob, &mixKnob, &outKnob };
    for (int i = 0; i < 4; ++i) globals[i]->setBounds (30 + i * 130 + 25, fy, 70, 66);
    listenBox.setBounds (600, fy + 10, 200, 28);
}
