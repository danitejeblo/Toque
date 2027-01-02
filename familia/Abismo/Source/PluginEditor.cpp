#include "PluginEditor.h"

namespace colours
{
    const juce::Colour bg       { 0xff0f0d16 };
    const juce::Colour panel    { 0xff1a1724 };
    const juce::Colour track    { 0xff2c2838 };
    const juce::Colour text     { 0xffede7da };
    const juce::Colour dim      { 0xff7d7794 };
    const juce::Colour warm     { 0xffe8b04a };   // acreción
    const juce::Colour violet   { 0xff8c7bd9 };
    const juce::Colour cold     { 0xff4fb3ff };   // gravedad negativa
    const juce::Colour ice      { 0xffcfeeff };   // infinito
}

// =============================================================================
AbismoLookAndFeel::AbismoLookAndFeel() : champin::Look (champin::palettes::abismo())
{
    setColour (juce::Slider::textBoxTextColourId, colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, colours::text);
}

juce::Label* AbismoLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (juce::FontOptions (12.0f));
    l->setColour (juce::Label::textColourId, colours::dim);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::outlineWhenEditingColourId, colours::violet);
    return l;
}

void AbismoLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float startAngle, float endAngle, juce::Slider& s)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r  = std::min (b.getWidth(), b.getHeight()) * 0.5f;
    const float cx = b.getCentreX(), cy = b.getCentreY();
    const float thick = std::max (3.0f, r * 0.11f);
    const float arcR  = r - thick;

    const bool bipolar = (bool) s.getProperties()["bipolar"];
    const float angle  = startAngle + pos * (endAngle - startAngle);
    const float a0     = bipolar ? 0.5f * (startAngle + endAngle) : startAngle;

    // pista
    juce::Path trackPath;
    trackPath.addCentredArc (cx, cy, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (colours::track);
    g.strokePath (trackPath, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // valor
    juce::Colour accent = colours::warm;
    if (bipolar && angle < a0) accent = colours::cold;

    juce::Path valuePath;
    valuePath.addCentredArc (cx, cy, arcR, arcR, 0.0f, std::min (a0, angle), std::max (a0, angle), true);
    g.setGradientFill (juce::ColourGradient (accent, cx - r, cy + r, colours::violet, cx + r, cy - r, false));
    g.strokePath (valuePath, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // cuerpo
    const float bodyR = arcR - thick * 1.3f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1828), cx, cy - bodyR,
                                             juce::Colour (0xff07070c), cx, cy + bodyR, false));
    g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (juce::Colour (0x22ffffff));
    g.drawEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    // indicador
    juce::Path ptr;
    const float pl = bodyR * 0.75f;
    ptr.addRoundedRectangle (-1.5f, -pl, 3.0f, pl * 0.55f, 1.5f);
    g.setColour (colours::text);
    g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

void AbismoLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();

    g.setColour (on ? colours::ice.withAlpha (0.18f) : colours::panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (on ? colours::ice : (highlighted ? colours::violet : colours::track));
    g.drawRoundedRectangle (r, 8.0f, 1.5f);

    g.setColour (on ? colours::ice : colours::dim);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText (juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x9e  ")) + b.getButtonText(), r, juce::Justification::centred);
}

// =============================================================================
HorizonView::HorizonView (AbismoProcessor& p) : proc (p)
{
    setInterceptsMouseClicks (false, false);
    startTimerHz (40);
}

void HorizonView::timerCallback()
{
    const float target = juce::jlimit (0.0f, 1.0f, proc.getWetLevel() * 4.0f);
    level += 0.25f * (target - level);
    const bool frozen = proc.apvts.getRawParameterValue ("freeze")->load() > 0.5f;
    rot += frozen ? 0.002f : 0.006f + 0.03f * level;
    repaint();
}

void HorizonView::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const float cx = b.getCentreX(), cy = b.getCentreY();
    const float maxR = std::min (b.getWidth(), b.getHeight()) * 0.5f;

    const float size    = proc.apvts.getRawParameterValue ("size")->load() * 0.01f;
    const float gravity = proc.apvts.getRawParameterValue ("gravity")->load() * 0.01f;
    const bool  frozen  = proc.apvts.getRawParameterValue ("freeze")->load() > 0.5f;

    const float holeR = maxR * (0.22f + 0.22f * size);

    juce::Colour inner = gravity < 0.0f ? colours::cold.interpolatedWith (colours::warm, 1.0f + gravity)
                                        : colours::warm;
    if (frozen) inner = colours::ice;

    // halo
    const float glow = 0.15f + 0.65f * level;
    juce::ColourGradient halo (inner.withAlpha (glow), cx, cy, colours::violet.withAlpha (0.0f), cx + maxR, cy, true);
    halo.addColour (holeR / maxR, inner.withAlpha (glow));
    halo.addColour (std::min (0.99f, holeR / maxR + 0.25f), colours::violet.withAlpha (glow * 0.35f));
    g.setGradientFill (halo);
    g.fillEllipse (cx - maxR, cy - maxR, maxR * 2.0f, maxR * 2.0f);

    // disco de acreción: arcos girando (inclinados en elipse)
    for (int k = 0; k < 7; ++k)
    {
        const float rr  = holeR * (1.12f + 0.11f * (float) k);
        const float ry  = rr * 0.34f;
        const float off = rot * (1.0f + 0.25f * (float) k) * (gravity < 0.0f ? -1.0f : 1.0f) + (float) k * 0.9f;

        juce::Path arc;
        arc.addCentredArc (cx, cy, rr, ry, -0.18f, off, off + 2.3f, true);
        g.setColour (inner.interpolatedWith (colours::violet, (float) k / 7.0f).withAlpha (0.25f + 0.6f * level));
        g.strokePath (arc, juce::PathStrokeType (1.6f + 1.5f * level, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // horizonte de sucesos
    g.setColour (juce::Colours::black);
    g.fillEllipse (cx - holeR, cy - holeR, holeR * 2.0f, holeR * 2.0f);
    g.setColour (inner.withAlpha (0.55f + 0.4f * level));
    g.drawEllipse (cx - holeR, cy - holeR, holeR * 2.0f, holeR * 2.0f, 1.5f);
}

// =============================================================================
AbismoEditor::AbismoEditor (AbismoProcessor& p)
    : AudioProcessorEditor (&p), proc (p), horizon (p)
{
    setLookAndFeel (&lnf);

    addAndMakeVisible (horizon);

    setupKnob (gravity,  "gravity",  {}, true, true);
    setupKnob (size,     "size",     {}, true);
    setupKnob (feedback, "feedback", {}, true);
    setupKnob (mix,      "mix",      {}, true);

    setupKnob (predelay, "predelay", {}, false);
    setupKnob (modDepth, "moddepth", {}, false);
    setupKnob (modRate,  "modrate",  {}, false);
    setupKnob (lowCut,   "lowcut",   {}, false);
    setupKnob (highCut,  "highcut",  {}, false);
    setupKnob (width,    "width",    {}, false);
    setupKnob (marea,    "marea",    {}, false);
    setupKnob (output,   "output",   {}, false);

    addAndMakeVisible (period);

    addAndMakeVisible (freeze);
    freezeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "freeze", freeze);

    refreshTexts();
    startTimerHz (4);          // l'idioma es pot canviar des de la portada

    setResizable (true, true);
    setResizeLimits (760, 460, 1520, 920);
    getConstrainer()->setFixedAspectRatio (900.0 / 540.0);
    setSize (900, 540);
}

AbismoEditor::~AbismoEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

int AbismoEditor::language() const { return juce::jlimit (0, 2, (int) proc.apvts.state.getProperty ("lang", 0)); }

void AbismoEditor::timerCallback() { if (language() != shownLang) refreshTexts(); }

void AbismoEditor::refreshTexts()
{
    shownLang = language();
    const auto L = (champin::Lang) shownLang;
    auto put = [L] (Knob& k, champin::Tr t) { k.label.setText (champin::upperAll (champin::tr (t, L)), juce::dontSendNotification); };
    put (gravity,  { "Gravetat", "Gravedad", "Gravity" });
    put (size,     { "Mida", "Tama\xc3\xb1o", "Size" });
    put (feedback, { "Cua", "Cola", "Tail" });
    put (mix,      { "Mescla", "Mezcla", "Mix" });
    put (predelay, { "Pre-delay", "Pre-delay", "Pre-delay" });
    put (modDepth, { "Mod. prof.", "Mod. prof.", "Mod depth" });
    put (modRate,  { "Mod. vel.", "Mod. vel.", "Mod rate" });
    put (lowCut,   { "Greus", "Graves", "Low cut" });
    put (highCut,  { "Aguts", "Agudos", "High cut" });
    put (width,    { "Amplada", "Anchura", "Width" });
    put (marea,    { "Marea", "Marea", "Tide" });
    put (output,   { "Sortida", "Salida", "Output" });
    freeze.setButtonText (champin::upperAll (champin::tr ({ "Infinit", "Infinito", "Infinite" }, L)));

    const champin::Tr waves[5] = { { "Onada: 1/4", "Ola: 1/4", "Wave: 1/4" }, { "Onada: 1/2", "Ola: 1/2", "Wave: 1/2" },
                                   { "Onada: 1 comp\xc3\xa0s", "Ola: 1 comp\xc3\xa1s", "Wave: 1 bar" },
                                   { "Onada: 2 compassos", "Ola: 2 compases", "Wave: 2 bars" }, { "Onada: 4 compassos", "Ola: 4 compases", "Wave: 4 bars" } };
    periodAtt.reset();
    period.clear (juce::dontSendNotification);
    for (int i = 0; i < 5; ++i) period.addItem (champin::tr (waves[i], L), i + 1);
    periodAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "mareaper", period);
    const auto tip = champin::tr ({ "Marea: la cua puja i baixa amb el comp\xc3\xa0s, com una onada. A 0, Abisme de sempre",
                                    "Marea: la cola sube y baja con el comp\xc3\xa1s, como una ola. A 0, el Abisme de siempre",
                                    "Tide: the tail rises and falls with the bar, like a wave. At 0, the usual Abisme" }, L);
    marea.slider.setTooltip (tip); period.setTooltip (tip);
    repaint();
}

void AbismoEditor::setupKnob (Knob& k, const juce::String& id, const juce::String& title, bool big, bool bipolar)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    k.slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    k.slider.getProperties().set ("bipolar", bipolar);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.slider.setColour (juce::Slider::textBoxTextColourId, colours::dim);
    k.slider.setDoubleClickReturnValue (true, proc.apvts.getParameterRange (id).convertFrom0to1 (
                                                  proc.apvts.getParameter (id)->getDefaultValue()));
    addAndMakeVisible (k.slider);

    k.label.setText (title, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::FontOptions (big ? 14.0f : 11.5f, juce::Font::bold));
    k.label.setColour (juce::Label::textColourId, big ? colours::text : colours::dim);
    addAndMakeVisible (k.label);

    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
}

void AbismoEditor::paint (juce::Graphics& g)
{
    g.fillAll (colours::bg);

    // estrellas fijas
    juce::Random rnd (1979);
    for (int i = 0; i < 140; ++i)
    {
        const float x = rnd.nextFloat() * (float) getWidth();
        const float y = rnd.nextFloat() * (float) getHeight() * 0.78f;
        g.setColour (juce::Colours::white.withAlpha (0.08f + 0.35f * rnd.nextFloat()));
        const float s = rnd.nextFloat() < 0.9f ? 1.0f : 2.0f;
        g.fillEllipse (x, y, s, s);
    }

    const float sc = (float) getWidth() / 900.0f;

    // panel inferior
    auto bottom = getLocalBounds().toFloat().removeFromBottom (150.0f * sc).reduced (14.0f * sc, 10.0f * sc);
    g.setColour (colours::panel.withAlpha (0.9f));
    g.fillRoundedRectangle (bottom, 12.0f * sc);
    g.setColour (colours::track);
    g.drawRoundedRectangle (bottom, 12.0f * sc, 1.0f);

    // título
    g.setColour (colours::text);
    g.setFont (juce::FontOptions (26.0f * sc, juce::Font::bold));
    g.drawText ("ABISME", juce::Rectangle<float> (24.0f * sc, 14.0f * sc, 300.0f * sc, 32.0f * sc), juce::Justification::left);
    g.setColour (colours::dim);
    g.setFont (juce::FontOptions (12.0f * sc));
    g.drawText (champin::tr ({ "reverb d'espais impossibles  \xc2\xb7  ChampinAudio", "reverb de espacios imposibles  \xc2\xb7  ChampinAudio", "impossible-space reverb  \xc2\xb7  ChampinAudio" }, (champin::Lang) language()),
                juce::Rectangle<float> (24.0f * sc, 44.0f * sc, 400.0f * sc, 18.0f * sc), juce::Justification::left);
}

void AbismoEditor::resized()
{
    const float sc = (float) getWidth() / 900.0f;
    auto area = getLocalBounds();

    auto bottom = area.removeFromBottom (juce::roundToInt (150.0f * sc)).reduced (juce::roundToInt (24.0f * sc), juce::roundToInt (18.0f * sc));
    area.removeFromTop (juce::roundToInt (60.0f * sc));

    // fila inferior: 8 knobs + botón Infinito + onada de la Marea
    Knob* smalls[] = { &predelay, &modDepth, &modRate, &lowCut, &highCut, &width, &marea, &output };
    const int freezeW = juce::roundToInt (130.0f * sc);
    auto freezeArea = bottom.removeFromRight (freezeW);
    freeze.setBounds (freezeArea.removeFromTop (juce::roundToInt (44.0f * sc)));
    freezeArea.removeFromTop (juce::roundToInt (14.0f * sc));
    period.setBounds (freezeArea.removeFromTop (juce::roundToInt (30.0f * sc)).reduced (2, 0));

    const int cellW = bottom.getWidth() / 8;
    for (auto* k : smalls)
    {
        auto cell = bottom.removeFromLeft (cellW);
        k->label.setBounds (cell.removeFromTop (juce::roundToInt (16.0f * sc)));
        k->slider.setBounds (cell);
    }

    // zona superior: horizonte en el centro, 2 knobs grandes a cada lado
    auto top = area.reduced (juce::roundToInt (20.0f * sc), 0);
    const int sideW = juce::roundToInt (220.0f * sc);
    auto left  = top.removeFromLeft (sideW);
    auto right = top.removeFromRight (sideW);
    horizon.setBounds (top);

    auto place = [sc] (Knob& k, juce::Rectangle<int> r)
    {
        r = r.reduced (juce::roundToInt (6.0f * sc));
        k.label.setBounds (r.removeFromTop (juce::roundToInt (20.0f * sc)));
        k.slider.setBounds (r);
    };

    const int half = left.getHeight() / 2;
    place (gravity,  left.removeFromTop (half));
    place (size,     left);
    place (feedback, right.removeFromTop (half));
    place (mix,      right);
}
