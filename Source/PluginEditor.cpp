#include "PluginEditor.h"

using namespace veu;

namespace
{
const juce::Colour bg        (0xff0f0f11);
const juce::Colour panel     (0xff18181c);
const juce::Colour panelEdge (0xff2a2a30);
const juce::Colour cream     (0xffeee6d6);
const juce::Colour dimText   (0xff8d8a84);
const juce::Colour gold      (0xffd4a84b);

constexpr int W = 1160, H = 664;

juce::Font font (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}

// orden de la cadena según el orden de los compresores
std::vector<int> chainOrder (int compOrder)
{
    if (compOrder == 0) return { M_CLEAN, M_DEESS, M_SUAU, M_FET, M_OPTO, M_SAT, M_EQ, M_DBL, M_ECO, M_SPACE, M_OUT };
    return { M_CLEAN, M_DEESS, M_SUAU, M_OPTO, M_FET, M_SAT, M_EQ, M_DBL, M_ECO, M_SPACE, M_OUT };
}
} // namespace

juce::Colour veu::moduleColour (int m)
{
    static const juce::uint32 c[M_NUM] = { 0xffa0a0a0, 0xff6fb7a8, 0xff8fd0e8, 0xffb39ddb, 0xffe8875a, 0xffe8b45a,
                                           0xffd9604f, 0xfff2d16b, 0xff7fc97f, 0xff5da9e8, 0xff9b8cf2, 0xffeee6d6 };
    return juce::Colour (c[juce::jlimit (0, M_NUM - 1, m)]);
}

// ============================================================================
//  LookAndFeel
// ============================================================================
VeuLookAndFeel::VeuLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, cream.withAlpha (0.8f));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, gold.withAlpha (0.3f));
    setColour (juce::ComboBox::backgroundColourId, panel.brighter (0.05f));
    setColour (juce::ComboBox::textColourId, cream);
    setColour (juce::ComboBox::outlineColourId, panelEdge);
    setColour (juce::ComboBox::arrowColourId, gold);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1c1c21));
    setColour (juce::PopupMenu::textColourId, cream);
    setColour (juce::PopupMenu::headerTextColourId, gold);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, gold.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, cream);
    setColour (juce::Label::textColourId, cream);
    setColour (juce::TextButton::buttonColourId, panel.brighter (0.06f));
    setColour (juce::TextButton::buttonOnColourId, gold.withAlpha (0.35f));
    setColour (juce::TextButton::textColourOffId, cream);
    setColour (juce::TextButton::textColourOnId, cream);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff222228));
    setColour (juce::TextEditor::textColourId, cream);
    setColour (juce::TextEditor::outlineColourId, panelEdge);
    setColour (juce::TextEditor::focusedOutlineColourId, gold.withAlpha (0.6f));
    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff1c1c21));
    setColour (juce::AlertWindow::textColourId, cream);
    setColour (juce::AlertWindow::outlineColourId, gold.withAlpha (0.5f));
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff222228));
    setColour (juce::TooltipWindow::textColourId, cream);
    setColour (juce::TooltipWindow::outlineColourId, gold.withAlpha (0.4f));
}

void VeuLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                       float start, float end, juce::Slider& s)
{
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float size = (float) juce::jmin (w, h) - 6.0f;
    const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = size * 0.5f;
    const float ang = start + pos * (end - start);

    juce::Path track;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, start, end, true);
    g.setColour (panelEdge.brighter (0.2f));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float zeroPos = bipolar ? (float) s.valueToProportionOfLength (0.0) : 0.0f;
    const float a0 = start + zeroPos * (end - start);
    juce::Path val;
    val.addCentredArc (c.x, c.y, r, r, 0.0f, juce::jmin (a0, ang), juce::jmax (a0, ang), true);
    g.setColour (s.isEnabled() ? accent : accent.withAlpha (0.3f));
    g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float kr = r - 6.0f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff38383f), c.x, c.y - kr,
                                             juce::Colour (0xff141417), c.x, c.y + kr, false));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);

    juce::Path tick;
    tick.addRoundedRectangle (-1.2f, -kr + 2.0f, 2.4f, kr * 0.5f, 1.0f);
    g.setColour (cream);
    g.fillPath (tick, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
}

void VeuLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    juce::Path arrow;
    const float ax = (float) w - 12.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.fillPath (arrow);
}

void VeuLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hi, bool)
{
    const auto accent = b.findColour (juce::ToggleButton::tickColourId);
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? accent.withAlpha (0.22f) : panel.brighter (hi ? 0.1f : 0.04f));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (on ? accent : panelEdge.brighter (0.3f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
    const float d = r.getHeight() * 0.42f;
    auto led = juce::Rectangle<float> (r.getX() + r.getHeight() * 0.3f, r.getCentreY() - d * 0.5f, d, d);
    g.setColour (on ? accent : dimText.withAlpha (0.5f));
    g.fillEllipse (led);
    g.setColour (on ? cream : dimText);
    g.setFont (font (13.0f, on));
    g.drawFittedText (b.getButtonText(), r.withTrimmedLeft (r.getHeight() * 0.3f + d + 4).toNearestInt(),
                      juce::Justification::centredLeft, 1);
}

void VeuLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& c, bool hi, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    auto col = b.getToggleState() ? b.findColour (juce::TextButton::buttonOnColourId) : c;
    if (hi) col = col.brighter (0.1f);
    if (down) col = col.brighter (0.2f);
    g.setColour (col);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (panelEdge.brighter (0.25f));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
}

juce::Font VeuLookAndFeel::getComboBoxFont (juce::ComboBox&) { return font (13.5f); }
juce::Font VeuLookAndFeel::getTextButtonFont (juce::TextButton&, int h) { return font (juce::jmin (14.0f, h * 0.55f)); }
juce::Font VeuLookAndFeel::getLabelFont (juce::Label& l) { return l.getFont(); }

// ============================================================================
//  Baldosas
// ============================================================================
void VeuTile::paint (juce::Graphics& g)
{
    const auto col = moduleColour (module);
    const char* onId = moduleOnParam (module);
    const bool on = onId == nullptr || ed.param (onId) > 0.5f;
    auto r = getLocalBounds().toFloat().reduced (2.0f);

    g.setColour (selected ? col.withAlpha (0.16f) : panel);
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (selected ? col : panelEdge);
    g.drawRoundedRectangle (r, 7.0f, selected ? 1.8f : 1.0f);

    // LED
    auto led = juce::Rectangle<float> (r.getX() + 8, r.getY() + 9, 10, 10);
    if (on)
    {
        g.setColour (col.withAlpha (0.35f));
        g.fillEllipse (led.expanded (3));
    }
    g.setColour (on ? col : dimText.withAlpha (0.4f));
    g.fillEllipse (led);

    g.setColour (on ? cream : dimText);
    g.setFont (font (12.5f, true));
    g.drawFittedText (moduleName (module, ed.lang()), r.withTrimmedTop (26).withHeight (18).toNearestInt(),
                      juce::Justification::centred, 1);

    // mini medidor
    auto m = r.reduced (10, 0).withTop (r.getBottom() - 16).withHeight (5);
    g.setColour (panelEdge);
    g.fillRoundedRectangle (m, 2.5f);
    if (on && meter > 0.001f)
    {
        g.setColour (col.withAlpha (0.9f));
        g.fillRoundedRectangle (m.withWidth (m.getWidth() * juce::jlimit (0.0f, 1.0f, meter)), 2.5f);
    }
}

void VeuTile::mouseDown (const juce::MouseEvent& e)
{
    if (e.x < 30 && e.y < 30) ed.toggleModule (module);
    else ed.selectModule (module);
}

// ============================================================================
//  Editor
// ============================================================================
VeuEditor::VeuEditor (VeuProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    for (auto& s : paramSpecs())
    {
        auto c = std::make_unique<Ctl>();
        c->id = s.id; c->module = s.module; c->kind = s.kind;
        const auto col = moduleColour (s.module);
        if (s.kind == K_FLOAT)
        {
            c->slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
            c->slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 16);
            c->slider->setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
            c->slider->setMouseDragSensitivity (260);
            c->slider->setColour (juce::Slider::rotarySliderFillColourId, col);
            c->slider->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            c->sa = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, s.id, *c->slider);
            c->slider->setDoubleClickReturnValue (true, s.def);
        }
        else if (s.kind == K_BOOL)
        {
            c->toggle = std::make_unique<juce::ToggleButton>();
            c->toggle->setColour (juce::ToggleButton::tickColourId, col);
            c->ba = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, s.id, *c->toggle);
        }
        else
        {
            c->combo = std::make_unique<juce::ComboBox>();
            for (int i = 0; i < s.numChoices; ++i) c->combo->addItem ("-", i + 1);
            c->ca = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, s.id, *c->combo);
        }
        c->label = std::make_unique<juce::Label>();
        c->label->setJustificationType (juce::Justification::centred);
        c->label->setFont (font (12.5f));
        c->label->setColour (juce::Label::textColourId, dimText.brighter (0.4f));
        c->label->setInterceptsMouseClicks (false, false);
        addChildComponent (*c->comp());
        addChildComponent (*c->label);
        ctls.push_back (std::move (c));
    }

    for (int m = 1; m < M_NUM; ++m)
    {
        auto t = std::make_unique<VeuTile> (*this, m);
        addAndMakeVisible (*t);
        tiles.push_back (std::move (t));
    }
    addAndMakeVisible (visual);

    // siempre visibles: entrada y salida
    for (auto id : { "in_gain", "in_phase", "out_gain", "out_mix" })
        if (auto* c = ctl (id)) { c->comp()->setVisible (true); c->label->setVisible (true); }

    addAndMakeVisible (powerBtn);

    for (auto* b : { &prevBtn, &nextBtn, &presetBtn, &saveBtn, &abBtn, &learnBtn })
        addAndMakeVisible (*b);
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (+1); };
    presetBtn.onClick = [this] { showPresetMenu(); };
    saveBtn.onClick = [this] { savePreset(); };
    abBtn.setClickingTogglesState (false);
    abBtn.onClick = [this] { proc.toggleAB(); };
    learnBtn.onClick = [this]
    {
        proc.startLearn();
        learnMsg = {};
    };

    langBox.addItem ("Castellano", 1);
    langBox.addItem (u8 ("Català"), 2);
    langBox.addItem ("English", 3);
    langBox.onChange = [this] { proc.setLanguage (langBox.getSelectedId() - 1); };
    addAndMakeVisible (langBox);

    setSize (W, H);
    selectModule (M_CLEAN);
    applyLanguage();
    startTimerHz (30);
}

VeuEditor::~VeuEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

VeuEditor::Ctl* VeuEditor::ctl (const juce::String& id)
{
    for (auto& c : ctls)
        if (c->id == id) return c.get();
    return nullptr;
}

void VeuEditor::selectModule (int m)
{
    selected = m;
    for (auto& t : tiles) t->selected = t->module == m;
    visual.module = m;

    powerAtt.reset();
    if (auto* onId = moduleOnParam (m))
    {
        powerBtn.setVisible (true);
        powerBtn.setColour (juce::ToggleButton::tickColourId, moduleColour (m));
        powerAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, onId, powerBtn);
    }
    else powerBtn.setVisible (false);

    layoutModule();
    repaint();
}

void VeuEditor::toggleModule (int m)
{
    if (auto* onId = moduleOnParam (m))
        if (auto* prm = proc.apvts.getParameter (onId))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.0f : 1.0f);
            prm->endChangeGesture();
        }
    repaint();
}

void VeuEditor::applyLanguage()
{
    langIdx = proc.getLanguage();
    langBox.setSelectedId (langIdx + 1, juce::dontSendNotification);

    for (auto& c : ctls)
    {
        c->label->setText (paramLabel (c->id, langIdx), juce::dontSendNotification);
        const auto tip = paramTip (c->id, langIdx);
        if (c->slider) c->slider->setTooltip (tip);
        if (c->toggle) { c->toggle->setTooltip (tip); c->toggle->setButtonText (paramLabel (c->id, langIdx)); }
        if (c->combo)
        {
            c->combo->setTooltip (tip);
            const int sel = c->combo->getSelectedItemIndex() + 1;
            const auto names = choiceNames (c->id, langIdx);
            for (int i = 0; i < names.size(); ++i) c->combo->changeItemText (i + 1, names[i]);
            c->combo->setSelectedId (0, juce::dontSendNotification);
            c->combo->setSelectedId (sel, juce::dontSendNotification);
        }
    }
    for (auto& t : tiles) t->setTooltip (moduleHelp (t->module, langIdx) + "\n(" + ui (UI_ClickToToggle, langIdx) + ": LED)");
    powerBtn.setButtonText ("On");

    saveBtn.setButtonText (ui (UI_Save, langIdx));
    saveBtn.setTooltip (ui (UI_SaveTip, langIdx));
    abBtn.setTooltip (ui (UI_ABTip, langIdx));
    learnBtn.setButtonText (ui (UI_Learn, langIdx));
    learnBtn.setTooltip (ui (UI_LearnTip, langIdx));
    prevBtn.setTooltip (ui (UI_Prev, langIdx));
    nextBtn.setTooltip (ui (UI_Next, langIdx));
    langBox.setTooltip (ui (UI_Lang, langIdx));
    repaint();
}

void VeuEditor::layoutModule()
{
    for (auto& c : ctls)
    {
        if (c->module == M_IN || c->id == "out_gain" || c->id == "out_mix") continue;
        const bool show = c->module == selected && c->id != juce::String (moduleOnParam (c->module) ? moduleOnParam (c->module) : "");
        c->comp()->setVisible (show);
        c->label->setVisible (show && c->kind != K_BOOL);
    }

    std::vector<Ctl*> items;
    for (auto& c : ctls)
        if (c->module == selected && c->comp()->isVisible() && c->module != M_IN
            && c->id != "out_gain" && c->id != "out_mix")
            items.push_back (c.get());

    const int cellW = 90, cellH = 118;
    const int cols = juce::jmax (1, knobsR.getWidth() / cellW);
    const int rows = ((int) items.size() + cols - 1) / cols;
    const int y0 = knobsR.getY() + juce::jmax (0, (knobsR.getHeight() - rows * cellH) / 2);
    for (size_t k = 0; k < items.size(); ++k)
    {
        const int row = (int) k / cols, col = (int) k % cols;
        const int inRow = juce::jmin (cols, (int) items.size() - row * cols);
        const int x0 = knobsR.getX() + (knobsR.getWidth() - inRow * cellW) / 2;
        auto cell = juce::Rectangle<int> (x0 + col * cellW, y0 + row * cellH, cellW, cellH).reduced (4, 4);
        auto* c = items[k];
        c->label->setBounds (cell.removeFromTop (18));
        if (c->kind == K_FLOAT)       c->slider->setBounds (cell.withSizeKeepingCentre (84, 92));
        else if (c->kind == K_CHOICE) c->combo->setBounds (cell.withSizeKeepingCentre (84, 26).translated (0, -10));
        else                          c->toggle->setBounds (cell.withSizeKeepingCentre (84, 28).translated (0, -18));
    }
}

void VeuEditor::resized()
{
    headerR = { 0, 0, W, 62 };
    leftR = { 12, 74, 104, H - 86 };
    rightR = { W - 116, 74, 104, H - 86 };
    tilesR = { 126, 74, W - 252, 82 };
    panelR = { 126, 166, W - 252, H - 178 };
    auto inner = panelR.reduced (14);
    inner.removeFromTop (40);
    visualR = inner.removeFromRight (360);
    inner.removeFromRight (12);
    knobsR = inner;
    visual.setBounds (visualR);
    powerBtn.setBounds (panelR.getRight() - 90, panelR.getY() + 12, 70, 24);

    // cabecera
    const int cy = 15;
    prevBtn.setBounds (330, cy, 30, 32);
    presetBtn.setBounds (364, cy, 300, 32);
    nextBtn.setBounds (668, cy, 30, 32);
    saveBtn.setBounds (708, cy, 78, 32);
    abBtn.setBounds (792, cy, 46, 32);
    learnBtn.setBounds (W - 290, cy, 140, 32);
    langBox.setBounds (W - 140, cy + 3, 124, 26);

    // baldosas
    const auto order = chainOrder ((int) param ("comp_order"));
    const float tw = (float) tilesR.getWidth() / (float) order.size();
    for (size_t k = 0; k < order.size(); ++k)
        for (auto& t : tiles)
            if (t->module == order[k])
                t->setBounds (juce::Rectangle<float> (tilesR.getX() + tw * (float) k, (float) tilesR.getY(), tw, (float) tilesR.getHeight())
                                  .toNearestInt());

    // columnas laterales
    inMeterR = { leftR.getX() + 30, leftR.getY() + 50, 32, 276 };
    outMeterR = { rightR.getX() + 30, rightR.getY() + 50, 32, 276 };
    auto place = [this] (const char* id, juce::Rectangle<int> r)
    {
        if (auto* c = ctl (id))
        {
            c->label->setBounds (r.removeFromTop (18));
            if (c->kind == K_FLOAT) c->slider->setBounds (r.withSizeKeepingCentre (84, 86));
            else { c->toggle->setBounds (r.withSizeKeepingCentre (88, 26)); c->label->setVisible (false); }
        }
    };
    place ("in_gain", { leftR.getX(), inMeterR.getBottom() + 14, leftR.getWidth(), 106 });
    place ("in_phase", { leftR.getX(), inMeterR.getBottom() + 126, leftR.getWidth(), 44 });
    place ("out_gain", { rightR.getX(), outMeterR.getBottom() + 14, rightR.getWidth(), 106 });
    place ("out_mix", { rightR.getX(), outMeterR.getBottom() + 124, rightR.getWidth(), 106 });

    layoutModule();
}

void VeuEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);

    // ---- cabecera
    g.setColour (juce::Colour (0xff131316));
    g.fillRect (headerR);
    g.setColour (panelEdge);
    g.drawHorizontalLine (headerR.getBottom(), 0.0f, (float) W);

    // marca
    g.setColour (gold);
    g.setFont (font (11.5f, true));
    g.drawText ("CHAMPINAUDIO", 22, 10, 200, 14, juce::Justification::left);
    g.setColour (cream);
    g.setFont (font (30.0f, true));
    g.drawText ("Veu", 20, 22, 80, 34, juce::Justification::left);
    g.setColour (dimText);
    g.setFont (font (13.0f));
    g.drawText (ui (UI_Tagline, langIdx), 86, 34, 220, 18, juce::Justification::left);

    if (learnMsg.isNotEmpty())
    {
        g.setColour (gold);
        g.setFont (font (12.0f));
        g.drawText (learnMsg, learnBtn.getX() - 170, learnBtn.getY(), 164, learnBtn.getHeight(), juce::Justification::centredRight);
    }

    // ---- columnas laterales
    for (int side = 0; side < 2; ++side)
    {
        auto col = side == 0 ? leftR : rightR;
        g.setColour (panel);
        g.fillRoundedRectangle (col.toFloat(), 8.0f);
        g.setColour (panelEdge);
        g.drawRoundedRectangle (col.toFloat(), 8.0f, 1.0f);
        g.setColour (dimText.brighter (0.3f));
        g.setFont (font (12.0f, true));
        g.drawText (ui (side == 0 ? UI_Input : UI_Output, langIdx), col.getX(), col.getY() + 8, col.getWidth(), 18,
                    juce::Justification::centred);

        auto m = (side == 0 ? inMeterR : outMeterR).toFloat();
        g.setColour (juce::Colour (0xff0b0b0d));
        g.fillRoundedRectangle (m, 4.0f);
        const float lvl = side == 0 ? inLevel : outLevel, hold = side == 0 ? inPeakHold : outPeakHold;
        auto toY = [m] (float db) { return m.getBottom() - m.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 63.0f); };
        const float db = gainToDb (lvl);
        auto bar = m.reduced (5.0f, 3.0f).withTop (toY (db));
        juce::ColourGradient grad (juce::Colour (0xff6fb7a8), m.getCentreX(), m.getBottom(),
                                   juce::Colour (0xffd9604f), m.getCentreX(), m.getY(), false);
        grad.addColour (0.75, juce::Colour (0xfff2d16b));
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bar, 2.0f);
        g.setColour (cream);
        g.fillRect (m.getX() + 4, toY (gainToDb (hold)) - 1.0f, m.getWidth() - 8, 2.0f);

        // escala y marca de −18 dBFS (nivel de referencia de los presets)
        g.setFont (font (9.5f));
        for (float d : { 0.0f, -6.0f, -12.0f, -18.0f, -24.0f, -36.0f, -48.0f })
        {
            const float y = toY (d);
            g.setColour (d == -18.0f ? gold : dimText.withAlpha (0.7f));
            g.drawText (juce::String ((int) d), (int) m.getRight() + 2, (int) y - 6, 28, 12, juce::Justification::left);
            g.drawHorizontalLine ((int) y, m.getRight() - 4, m.getRight());
        }
        g.setColour (dimText.brighter (0.3f));
        g.setFont (font (11.0f));
        g.drawText (hold > 1.0e-5f ? juce::String (gainToDb (hold), 1) : "-inf", col.getX(), (int) m.getY() - 18, col.getWidth(), 14,
                    juce::Justification::centred);
    }

    // ---- panel del módulo
    const auto mc = moduleColour (selected);
    g.setColour (panel);
    g.fillRoundedRectangle (panelR.toFloat(), 10.0f);
    g.setColour (mc.withAlpha (0.55f));
    g.drawRoundedRectangle (panelR.toFloat(), 10.0f, 1.2f);
    g.setColour (mc);
    g.fillRoundedRectangle ((float) panelR.getX() + 14, (float) panelR.getY() + 16, 4.0f, 18.0f, 2.0f);
    g.setColour (cream);
    g.setFont (font (19.0f, true));
    g.drawText (moduleName (selected, langIdx), panelR.getX() + 26, panelR.getY() + 10, 220, 30, juce::Justification::left);
    g.setColour (dimText.brighter (0.2f));
    g.setFont (font (13.0f));
    g.drawFittedText (moduleHelp (selected, langIdx), panelR.getX() + 26 + 190, panelR.getY() + 12, panelR.getWidth() - 340, 28,
                      juce::Justification::centredLeft, 2);

    g.setColour (panel.brighter (0.035f));
    g.fillRoundedRectangle (visualR.toFloat().expanded (2), 8.0f);
}

// ============================================================================
void VeuEditor::timerCallback()
{
    if (proc.getLanguage() != langIdx) applyLanguage();

    // medidores de entrada / salida
    auto upd = [] (float& lvl, float& hold, float v)
    {
        lvl = std::max (v, lvl * 0.85f);
        hold = v > hold ? v : hold * 0.985f;
    };
    upd (inLevel, inPeakHold, proc.inMeter.getAndReset());
    upd (outLevel, outPeakHold, proc.outMeter.getAndReset());

    auto gr = [] (float& v, float n) { v = std::max (n, v * 0.88f); };
    gr (grClean, proc.clean.grMeter.getAndReset());
    gr (grDeess, proc.deess.grMeter.getAndReset());
    gr (grFet, proc.fet.grMeter.getAndReset());
    gr (grOpto, proc.opto.grMeter.getAndReset());
    gr (grLim, proc.limiter.grMeter.getAndReset());
    float suMax = 0.0f;
    for (int b = 0; b < Suau::kBands; ++b)
    {
        suauBands[b] = proc.suau.bandRed[(size_t) b].load();
        suMax = std::max (suMax, suauBands[b]);
    }

    visual.fetHist[(size_t) visual.histPos] = grFet;
    visual.optoHist[(size_t) visual.histPos] = grOpto;
    visual.histPos = (visual.histPos + 1) % (int) visual.fetHist.size();

    for (auto& t : tiles)
    {
        float m = 0.0f;
        switch (t->module)
        {
            case M_CLEAN: m = grClean / 20.0f; break;
            case M_DEESS: m = grDeess / 12.0f; break;
            case M_SUAU:  m = suMax / 10.0f; break;
            case M_FET:   m = grFet / 15.0f; break;
            case M_OPTO:  m = grOpto / 15.0f; break;
            case M_OUT:   m = grLim / 6.0f; break;
            case M_SAT:   m = param ("sat_drive") / 30.0f; break;
            case M_EQ:    m = (std::abs (param ("eq_lg")) + std::abs (param ("eq_bg")) + std::abs (param ("eq_pg")) + std::abs (param ("eq_ag"))) / 24.0f; break;
            case M_DBL:   m = param ("dbl_amt") / 100.0f; break;
            case M_ECO:   m = (param ("dly_level") + 48.0f) / 54.0f; break;
            case M_SPACE: m = (param ("rv_level") + 48.0f) / 54.0f; break;
            default: break;
        }
        t->meter = m;
        t->repaint();
    }

    // mandos que no actúan en el estado actual, atenuados
    if (auto* c = ctl ("dly_time")) c->slider->setEnabled ((int) param ("dly_sync") == 0);
    const bool gateOn = param ("cl_gthr") > -89.5f;
    if (auto* c = ctl ("cl_grange")) c->slider->setEnabled (gateOn);
    if (auto* c = ctl ("cl_grel")) c->slider->setEnabled (gateOn);
    if (auto* c = ctl ("fet_makeup")) c->slider->setAlpha (param ("fet_auto") > 0.5f ? 0.75f : 1.0f);

    // orden de compresores cambiado -> recolocar baldosas
    const int order = (int) param ("comp_order");
    if (order != lastOrder) { lastOrder = order; resized(); }

    // aprender
    const int ls = proc.learnState();
    if (ls == 1)
    {
        learnBtn.setButtonText (ui (UI_Learning, langIdx));
        learnBtn.setToggleState ((++learnFlash / 8) % 2 == 0, juce::dontSendNotification);
    }
    else
    {
        if (ls == 2)
        {
            const float v = proc.takeLearnResult();
            if (auto* prm = proc.apvts.getParameter ("in_gain"))
            {
                auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (prm);
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (ranged->convertTo0to1 (v));
                prm->endChangeGesture();
            }
            learnMsg = ui (UI_LearnDone, langIdx) + ": " + (v > 0 ? "+" : "") + juce::String (v, 1) + " dB";
        }
        else if (ls == 3)
        {
            proc.takeLearnResult();
            learnMsg = ui (UI_NoSignal, langIdx);
        }
        if (learnBtn.getToggleState() || ls >= 2)
        {
            learnBtn.setToggleState (false, juce::dontSendNotification);
            learnBtn.setButtonText (ui (UI_Learn, langIdx));
            repaint (headerR);
        }
    }

    // nombre del preset y A/B
    const auto name = proc.currentPresetName();
    if (presetBtn.getButtonText() != name) presetBtn.setButtonText (name);
    const auto ab = proc.currentAB() == 0 ? juce::String ("A") : juce::String ("B");
    if (abBtn.getButtonText() != ab) abBtn.setButtonText (ab);

    visual.repaint();
    repaint (leftR);
    repaint (rightR);
}

// ============================================================================
//  Presets
// ============================================================================
void VeuEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    const auto& fp = factoryPresets();
    const auto current = proc.currentPresetName();
    for (int c = 0; c < C_NUM; ++c)
    {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) fp.size(); ++i)
            if (fp[(size_t) i].cat == c)
            {
                const auto nm = u8 (fp[(size_t) i].name[langIdx]);
                sub.addItem (i + 1, nm, true, nm == current);
            }
        menu.addSubMenu (categoryName (c, langIdx), sub);
    }
    const auto users = proc.userPresets();
    juce::PopupMenu us;
    for (int i = 0; i < users.size(); ++i)
    {
        const auto nm = users[i].getFileNameWithoutExtension();
        us.addItem (1000 + i, nm, true, nm == current);
    }
    menu.addSeparator();
    menu.addSubMenu (ui (UI_UserCat, langIdx), us, users.size() > 0);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBtn).withMinimumWidth (presetBtn.getWidth()),
                        [this, users] (int r)
                        {
                            if (r <= 0) return;
                            if (r >= 1000) proc.loadUserPreset (users[r - 1000]);
                            else proc.applyFactoryPreset (r - 1);
                            repaint();
                        });
}

void VeuEditor::stepPreset (int delta)
{
    const int n = (int) factoryPresets().size();
    const int next = ((proc.getCurrentProgram() + delta) % n + n) % n;
    proc.applyFactoryPreset (next);
    repaint();
}

void VeuEditor::savePreset()
{
    auto* w = new juce::AlertWindow (ui (UI_Save, langIdx), ui (UI_PresetName, langIdx), juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.currentPresetName());
    w->addButton (ui (UI_Ok, langIdx), 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton (ui (UI_Cancel, langIdx), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->setLookAndFeel (&lnf);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r)
    {
        if (r == 1) proc.saveUserPreset (w->getTextEditorContents ("name"));
        repaint();
    }), true);
}

// ============================================================================
//  Visualizaciones
// ============================================================================
void VeuVisual::drawGrBar (juce::Graphics& g, juce::Rectangle<float> r, float grDb, float maxDb, juce::Colour c, const juce::String& label)
{
    g.setColour (juce::Colour (0xff0b0b0d));
    g.fillRoundedRectangle (r, 4.0f);
    const float f = juce::jlimit (0.0f, 1.0f, grDb / maxDb);
    g.setColour (c);
    g.fillRoundedRectangle (r.withWidth (r.getWidth() * f), 4.0f);
    g.setColour (cream);
    g.setFont (font (12.0f));
    g.drawText (label + "  -" + juce::String (grDb, 1) + " dB", r.reduced (8, 0), juce::Justification::centredLeft);
}

void VeuVisual::drawResponse (juce::Graphics& g, juce::Rectangle<float> r, bool includeEq)
{
    const double fs = 48000.0;
    Clean::Settings cs;
    cs.hpf = ed.param ("cl_hpf"); cs.slope = (int) ed.param ("cl_slope");
    cs.c1f = ed.param ("cl_c1f"); cs.c1g = ed.param ("cl_c1g"); cs.c1q = ed.param ("cl_c1q");
    cs.c2f = ed.param ("cl_c2f"); cs.c2g = ed.param ("cl_c2g"); cs.c2q = ed.param ("cl_c2q");
    Biquad cf[4];
    Clean::design (fs, cs, cf);
    ToneEq::Settings es;
    es.lf = ed.param ("eq_lf"); es.lg = ed.param ("eq_lg"); es.bf = ed.param ("eq_bf"); es.bg = ed.param ("eq_bg");
    es.bq = ed.param ("eq_bq"); es.pf = ed.param ("eq_pf"); es.pg = ed.param ("eq_pg"); es.pq = ed.param ("eq_pq");
    es.af = ed.param ("eq_af"); es.ag = ed.param ("eq_ag"); es.lpf = ed.param ("eq_lpf");
    Biquad ef[5];
    ToneEq::design (fs, es, ef);
    const bool cleanOn = ed.param ("cl_on") > 0.5f, eqOn = ed.param ("eq_on") > 0.5f;

    auto xOf = [r] (double f) { return r.getX() + r.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); };
    auto yOf = [r] (double db) { return r.getCentreY() - (float) (db / 18.0) * r.getHeight() * 0.5f; };

    g.setFont (font (10.0f));
    for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
    {
        g.setColour (panelEdge);
        g.drawVerticalLine ((int) xOf (f), r.getY(), r.getBottom());
        g.setColour (dimText.withAlpha (0.7f));
        g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), (int) xOf (f) + 2,
                    (int) r.getBottom() - 13, 30, 12, juce::Justification::left);
    }
    for (double d : { -12.0, -6.0, 6.0, 12.0 })
    {
        g.setColour (panelEdge.withAlpha (0.6f));
        g.drawHorizontalLine ((int) yOf (d), r.getX(), r.getRight());
    }
    g.setColour (dimText);
    g.drawHorizontalLine ((int) yOf (0), r.getX(), r.getRight());

    juce::Path path;
    for (int i = 0; i <= 240; ++i)
    {
        const double f = 20.0 * std::pow (1000.0, i / 240.0);
        double db = 0.0;
        if (cleanOn) for (auto& b : cf) db += b.magnitudeDb (f, fs);
        if (includeEq && eqOn) for (auto& b : ef) db += b.magnitudeDb (f, fs);
        const float x = xOf (f), y = juce::jlimit (r.getY(), r.getBottom(), yOf (db));
        if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
    }
    juce::Path fill (path);
    fill.lineTo (r.getRight(), yOf (0)); fill.lineTo (r.getX(), yOf (0)); fill.closeSubPath();
    const auto c = moduleColour (module);
    g.setColour (c.withAlpha (0.12f));
    g.fillPath (fill);
    g.setColour (c);
    g.strokePath (path, juce::PathStrokeType (2.0f));
}

void VeuVisual::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (10.0f);
    const auto c = moduleColour (module);
    const int lang = ed.lang();
    g.setFont (font (12.0f, true));
    g.setColour (dimText.brighter (0.2f));
    auto title = r.removeFromTop (18);

    switch (module)
    {
        case M_CLEAN:
        case M_EQ:
        {
            g.drawText (ui (UI_Response, lang), title, juce::Justification::left);
            auto bar = r.removeFromBottom (24);
            drawResponse (g, r.withTrimmedBottom (8), true);
            if (module == M_CLEAN) drawGrBar (g, bar, ed.grClean, 30.0f, c.withAlpha (0.7f), moduleName (M_CLEAN, lang) + " / gate");
            break;
        }
        case M_DEESS:
        {
            g.drawText (moduleName (M_DEESS, lang), title, juce::Justification::left);
            auto bar = r.removeFromBottom (30);
            auto area = r.withTrimmedBottom (10);
            // espectro esquemático con la zona tratada
            auto xOf = [area] (double f) { return area.getX() + area.getWidth() * (float) (std::log (f / 1000.0) / std::log (20.0)); };
            const float fx = xOf (ed.param ("ds_freq"));
            g.setColour (c.withAlpha (0.15f + 0.5f * juce::jlimit (0.0f, 1.0f, ed.grDeess / 10.0f)));
            g.fillRect (juce::Rectangle<float> (fx, area.getY(), area.getRight() - fx, area.getHeight()));
            g.setColour (c);
            g.drawVerticalLine ((int) fx, area.getY(), area.getBottom());
            g.setFont (font (11.0f));
            g.drawText (formatValue (*findSpec ("ds_freq"), ed.param ("ds_freq")), (int) fx + 4, (int) area.getY() + 4, 80, 14,
                        juce::Justification::left);
            g.setColour (dimText);
            for (double f : { 2000.0, 5000.0, 10000.0 })
                g.drawText (juce::String ((int) (f / 1000)) + "k", (int) xOf (f) - 10, (int) area.getBottom() - 14, 30, 12,
                            juce::Justification::centred);
            drawGrBar (g, bar, ed.grDeess, 15.0f, c, ui (UI_GR, lang));
            break;
        }
        case M_SUAU:
        {
            g.drawText (ui (UI_Activity, lang), title, juce::Justification::left);
            auto area = r.withTrimmedBottom (16);
            const float bw = area.getWidth() / Suau::kBands;
            for (int b = 0; b < Suau::kBands; ++b)
            {
                const float v = juce::jlimit (0.0f, 1.0f, ed.suauBands[b] / 12.0f);
                auto bar = juce::Rectangle<float> (area.getX() + b * bw + 1, area.getY(), bw - 2, area.getHeight() * v);
                g.setColour (c.withAlpha (0.35f + 0.65f * v));
                g.fillRoundedRectangle (bar, 1.5f);
            }
            auto xOf = [area] (double f) { return area.getX() + area.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); };
            g.setColour (gold.withAlpha (0.6f));
            g.drawVerticalLine ((int) xOf (ed.param ("su_low")), area.getY(), area.getBottom());
            g.drawVerticalLine ((int) xOf (ed.param ("su_high")), area.getY(), area.getBottom());
            g.setFont (font (10.0f));
            g.setColour (dimText);
            for (double f : { 100.0, 1000.0, 10000.0 })
                g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), (int) xOf (f) - 10,
                            (int) r.getBottom() - 12, 30, 12, juce::Justification::centred);
            g.drawText ("0 dB", (int) area.getX(), (int) area.getY(), 40, 12, juce::Justification::left);
            g.drawText ("-12 dB", (int) area.getX(), (int) area.getBottom() - 12, 50, 12, juce::Justification::left);
            break;
        }
        case M_FET:
        case M_OPTO:
        {
            g.drawText (ui (UI_GR, lang), title, juce::Justification::left);
            auto bars = r.removeFromBottom (64);
            auto area = r.withTrimmedBottom (10);
            g.setColour (juce::Colour (0xff0b0b0d));
            g.fillRoundedRectangle (area, 4.0f);
            for (int d : { 3, 6, 10, 15 })
            {
                const float y = area.getY() + area.getHeight() * d / 20.0f;
                g.setColour (panelEdge);
                g.drawHorizontalLine ((int) y, area.getX(), area.getRight());
                g.setColour (dimText);
                g.setFont (font (10.0f));
                g.drawText ("-" + juce::String (d), (int) area.getRight() - 24, (int) y - 12, 22, 12, juce::Justification::right);
            }
            const int nH = (int) fetHist.size();
            for (int k = 0; k < 2; ++k)
            {
                auto& h = k == 0 ? fetHist : optoHist;
                juce::Path pth;
                for (int i = 0; i < nH; ++i)
                {
                    const float v = h[(size_t) ((histPos + i) % nH)];
                    const float x = area.getX() + area.getWidth() * i / (float) (nH - 1);
                    const float y = area.getY() + area.getHeight() * juce::jlimit (0.0f, 1.0f, v / 20.0f);
                    if (i == 0) pth.startNewSubPath (x, y); else pth.lineTo (x, y);
                }
                g.setColour (moduleColour (k == 0 ? M_FET : M_OPTO).withAlpha (module == (k == 0 ? M_FET : M_OPTO) ? 1.0f : 0.45f));
                g.strokePath (pth, juce::PathStrokeType (module == (k == 0 ? M_FET : M_OPTO) ? 2.0f : 1.2f));
            }
            drawGrBar (g, bars.removeFromTop (28), ed.grFet, 20.0f, moduleColour (M_FET), "FET");
            bars.removeFromTop (6);
            drawGrBar (g, bars.removeFromTop (28), ed.grOpto, 20.0f, moduleColour (M_OPTO), moduleName (M_OPTO, lang));
            break;
        }
        case M_SAT:
        {
            g.drawText (ui (UI_Transfer, lang), title, juce::Justification::left);
            auto area = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight()), juce::jmin (r.getWidth(), r.getHeight()));
            g.setColour (panelEdge);
            g.drawHorizontalLine ((int) area.getCentreY(), area.getX(), area.getRight());
            g.drawVerticalLine ((int) area.getCentreX(), area.getY(), area.getBottom());
            g.drawLine (area.getX(), area.getBottom(), area.getRight(), area.getY(), 1.0f);
            const int mode = (int) ed.param ("sat_mode");
            const float d = dbToGain (ed.param ("sat_drive")) * 1.2f;
            float norm = 0.0f;
            for (int i = 0; i <= 200; ++i) norm = std::max (norm, std::abs (Saturator::shape (mode, (-1.0f + i / 100.0f) * d)));
            norm = std::max (norm, 1.0e-3f);
            juce::Path pth;
            for (int i = 0; i <= 200; ++i)
            {
                const float x = -1.0f + i / 100.0f;
                const float y = Saturator::shape (mode, x * d) / norm;
                const float px = area.getCentreX() + x * area.getWidth() * 0.48f;
                const float py = area.getCentreY() - y * area.getHeight() * 0.48f;
                if (i == 0) pth.startNewSubPath (px, py); else pth.lineTo (px, py);
            }
            g.setColour (c);
            g.strokePath (pth, juce::PathStrokeType (2.2f));
            break;
        }
        case M_DBL:
        {
            g.drawText (ui (UI_Stereo, lang), title, juce::Justification::left);
            auto area = r.reduced (10);
            const float wdt = ed.param ("dbl_width") / 100.0f, amt = ed.param ("dbl_amt") / 100.0f;
            const bool on = ed.param ("dbl_on") > 0.5f;
            const float cy = area.getCentreY();
            g.setColour (panelEdge);
            g.drawHorizontalLine ((int) cy, area.getX(), area.getRight());
            g.setColour (dimText);
            g.setFont (font (11.0f));
            g.drawText ("L", area.withWidth (20), juce::Justification::centredLeft);
            g.drawText ("R", area.withTrimmedLeft (area.getWidth() - 20), juce::Justification::centredRight);
            g.setColour (cream);
            g.fillEllipse (area.getCentreX() - 9, cy - 9, 18, 18);
            const float rad = 6.0f + 14.0f * amt;
            for (int k = -1; k <= 1; k += 2)
            {
                const float x = area.getCentreX() + k * wdt * area.getWidth() * 0.4f;
                g.setColour (c.withAlpha (on ? 0.8f : 0.25f));
                g.fillEllipse (x - rad, cy - rad + k * 14.0f, rad * 2, rad * 2);
            }
            break;
        }
        case M_ECO:
        {
            const double bpm = ed.proc.getBpm();
            Echo::Settings es;
            es.sync = (int) ed.param ("dly_sync"); es.time = ed.param ("dly_time");
            const float ms = Echo::delayMs (es, bpm);
            g.drawText (ui (UI_Taps, lang) + "  ·  " + juce::String (juce::roundToInt (ms)) + " ms  ·  " + juce::String (bpm, 1) + " bpm",
                        title, juce::Justification::left);
            auto area = r.reduced (4).withTrimmedBottom (10);
            const int mode = (int) ed.param ("dly_mode");
            const float fb = ed.param ("dly_fb") / 100.0f;
            const float span = std::max (1500.0f, ms * 6.0f);
            g.setColour (cream);
            g.fillRect (area.getX(), area.getY() + area.getHeight() * 0.25f, 4.0f, area.getHeight() * 0.5f);
            float amp = 0.8f;
            for (int k = 1; k < 16 && amp > 0.02f; ++k)
            {
                const float x = area.getX() + area.getWidth() * (k * ms) / span;
                if (x > area.getRight()) break;
                const float hgt = area.getHeight() * 0.5f * amp;
                float y = area.getCentreY() - hgt * 0.5f;
                if (mode == 2) y += (k % 2 == 1 ? -1.0f : 1.0f) * area.getHeight() * 0.2f;
                g.setColour (c.withAlpha (0.3f + 0.7f * amp));
                g.fillRoundedRectangle (x - 2.5f, y, 5.0f, hgt, 2.0f);
                amp *= mode == 0 ? std::min (fb, 0.35f) : fb;
            }
            break;
        }
        case M_SPACE:
        {
            g.drawText (ui (UI_Decay, lang), title, juce::Justification::left);
            auto area = r.reduced (4).withTrimmedBottom (14);
            const float decay = ed.param ("rv_decay"), pre = ed.param ("rv_pre") / 1000.0f;
            const float span = std::max (1.0f, (decay + pre) * 1.15f);
            juce::Path pth;
            pth.startNewSubPath (area.getX(), area.getBottom());
            const float x0 = area.getX() + area.getWidth() * pre / span;
            pth.lineTo (x0, area.getBottom());
            pth.lineTo (x0 + 3, area.getY() + 4);
            for (int i = 1; i <= 120; ++i)
            {
                const float t = decay * i / 120.0f;
                const float db = -60.0f * t / decay;
                const float x = x0 + area.getWidth() * t / span;
                const float y = area.getY() + 4 + (area.getHeight() - 4) * (1.0f - dbToGain (db * 0.5f));
                pth.lineTo (x, y);
            }
            pth.lineTo (x0 + area.getWidth() * decay / span, area.getBottom());
            pth.closeSubPath();
            g.setColour (c.withAlpha (0.25f));
            g.fillPath (pth);
            g.setColour (c);
            g.strokePath (pth, juce::PathStrokeType (1.6f));
            g.setColour (dimText);
            g.setFont (font (10.0f));
            for (float s = 0.0f; s <= span; s += span > 5 ? 2.0f : 0.5f)
                g.drawText (juce::String (s, 1) + " s", (int) (area.getX() + area.getWidth() * s / span) - 14,
                            (int) area.getBottom() + 2, 40, 12, juce::Justification::left);
            break;
        }
        case M_OUT:
        {
            g.drawText (moduleName (M_OUT, lang), title, juce::Justification::left);
            auto bar = r.removeFromTop (34).translated (0, 10);
            drawGrBar (g, bar, ed.grLim, 12.0f, c.withAlpha (0.8f), ui (UI_GR, lang));
            g.setColour (dimText.brighter (0.2f));
            g.setFont (font (13.0f));
            const double sr = ed.proc.getSampleRate() > 0 ? ed.proc.getSampleRate() : 48000.0;
            const int lat = ed.proc.getTotalLatency();
            g.drawFittedText (ui (UI_Latency, lang) + ": " + juce::String (lat) + " samples (" + juce::String (1000.0 * lat / sr, 1) + " ms)",
                              r.withTrimmedTop (30).toNearestInt(), juce::Justification::topLeft, 2);
            break;
        }
        default: break;
    }
}
