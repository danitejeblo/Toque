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

constexpr int W = 820, H = 500;
constexpr int stripTop = 150, stripH = 236, stripX0 = 14;
constexpr int colW = (W - 28) / 6;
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
//  Editor v1.1 (una rueda por técnica)
// ============================================================================
ToqueEditor::ToqueEditor (ToqueProcessor& p)
    : AudioProcessorEditor (&p), proc (p), timeline (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (timeline);

    for (int t = 0; t < NumTechniques; ++t)
    {
        auto& s = presKnobs[(size_t) t];
        setupKnob (s);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 16);
        s.setColour (juce::Slider::rotarySliderFillColourId, techColour (t));
        addAndMakeVisible (s);
        sliderAtts.push_back (std::make_unique<SliderAtt> (proc.apvts, presParamId (t), s));
    }

    juce::Slider* globals[] = { &spaceKnob, &sensKnob, &outKnob };
    const char* gids[] = { "space", "sens", "out" };
    for (int i = 0; i < 3; ++i)
    {
        setupKnob (*globals[i]);
        globals[i]->setColour (juce::Slider::rotarySliderFillColourId, gold);
        globals[i]->setTextBoxStyle (juce::Slider::TextBoxRight, false, 50, 16);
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
    s.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    s.setDoubleClickReturnValue (true, 0.0);
    s.setMouseDragSensitivity (250);
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.setColour (juce::Slider::textBoxTextColourId, dimText.brighter (0.3f));
}

void ToqueEditor::applyLanguage()
{
    const int l = (int) proc.apvts.getRawParameterValue ("lang")->load();
    if (l == lang) return;
    lang = l;
    timeline.lang = l;
    for (int t = 0; t < NumTechniques; ++t) presKnobs[(size_t) t].setTooltip (techHint (t, l));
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
    repaint (stripX0, stripTop, W - 28, 56);
    repaint (stripX0, stripTop + stripH - 22, W - 28, 22);
}

void ToqueEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (gold);
    g.setFont (juce::Font (juce::FontOptions (32.0f, juce::Font::bold)));
    g.drawText ("TOQUE", 22, 12, 150, 38, juce::Justification::centredLeft);
    g.setColour (dimText);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawText (u8 ("ChampinAudio  ·  v1.1 Rueda"), 150, 16, 220, 14, juce::Justification::centredLeft);
    g.setColour (cream.withAlpha (0.8f));
    g.drawText (tr (T_Tagline, lang), 150, 31, 300, 14, juce::Justification::centredLeft);

    g.setColour (dimText);
    g.setFont (juce::Font (juce::FontOptions (10.5f)));
    g.drawText (tr (T_Preset, lang).toUpperCase(), W - 360, 8, 100, 12, juce::Justification::centredLeft);
    g.drawText (tr (T_Language, lang).toUpperCase(), W - 140, 8, 100, 12, juce::Justification::centredLeft);

    auto panelR = juce::Rectangle<float> ((float) stripX0, (float) stripTop, (float) W - 28.0f, (float) stripH);
    g.setColour (panel);
    g.fillRoundedRectangle (panelR, 10.0f);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (panelR, 10.0f, 1.0f);

    for (int t = 0; t < NumTechniques; ++t)
    {
        const int x = stripX0 + t * colW;
        const auto col = techColour (t);
        const float lv = ledLevel[(size_t) t];
        const bool hot = (t == flashTech) && flash > 0.05f;
        if (t > 0)
        {
            g.setColour (panelEdge.withAlpha (0.7f));
            g.drawVerticalLine (x, (float) stripTop + 12.0f, (float) (stripTop + stripH) - 12.0f);
        }
        const float cx = (float) x + colW * 0.5f, cy = (float) stripTop + 20.0f;
        g.setColour (col.withAlpha (0.25f * lv));
        g.fillEllipse (cx - 12, cy - 12, 24, 24);
        g.setColour (col.withMultipliedBrightness (0.3f + 0.7f * lv));
        g.fillEllipse (cx - 6, cy - 6, 12, 12);

        g.setColour (hot ? col.interpolatedWith (cream, 1.0f - flash) : cream);
        g.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)));
        g.drawText (techName (t, lang), x, stripTop + 32, colW, 20, juce::Justification::centred);

        const float bw = (float) colW - 36.0f;
        const float by = (float) (stripTop + stripH) - 16.0f;
        g.setColour (panelEdge);
        g.fillRoundedRectangle ((float) x + 18.0f, by, bw, 3.0f, 1.5f);
        g.setColour (col);
        g.fillRoundedRectangle ((float) x + 18.0f, by, bw * juce::jlimit (0.0f, 1.0f, lv), 3.0f, 1.5f);
    }

    g.setColour (dimText.withAlpha (0.85f));
    g.setFont (juce::Font (juce::FontOptions (11.5f)));
    g.drawText (tr (T_Hint, lang), 14, stripTop + stripH + 6, W - 28, 16, juce::Justification::centred);

    const TextId gl[3] = { T_Space, T_Sens, T_Output };
    g.setColour (dimText);
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    for (int i = 0; i < 3; ++i)
        g.drawText (tr (gl[i], lang), 24 + i * 165, H - 82, 140, 12, juce::Justification::centredLeft);
    g.drawText (tr (T_Listen, lang), W - 230, H - 82, 200, 12, juce::Justification::centredLeft);
}

void ToqueEditor::resized()
{
    presetBox.setBounds (W - 360, 22, 210, 26);
    langBox.setBounds (W - 140, 22, 118, 26);
    timeline.setBounds (14, 64, W - 28, 74);
    for (int t = 0; t < NumTechniques; ++t)
        presKnobs[(size_t) t].setBounds (stripX0 + t * colW + 16, stripTop + 60, colW - 32, 140);
    juce::Slider* globals[] = { &spaceKnob, &sensKnob, &outKnob };
    for (int i = 0; i < 3; ++i) globals[i]->setBounds (20 + i * 165, H - 68, 120, 50);
    listenBox.setBounds (W - 230, H - 62, 200, 28);
}
