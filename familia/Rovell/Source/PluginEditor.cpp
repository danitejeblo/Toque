#include "PluginEditor.h"

using champin::Lang; using champin::Tr; using champin::tr;

namespace
{
champin::Palette rovellPalette()
{
    champin::Palette p;
    p.bg = juce::Colour (0xff14474c); p.ink = juce::Colour (0xfff2ead9); p.accent = juce::Colour (0xffe09560); p.accent2 = juce::Colour (0xfff2c66d);
    p.line = juce::Colour (0x33f2ead9); p.chip = juce::Colour (0xff1c575c); p.stage = juce::Colour (0xff103c41);
    p.knob = juce::Colour (0xff1c575c); p.onAccent = juce::Colour (0xff2a1408); p.dark = true;
    return p;
}
const char* sliderIds[12] = { "machine", "drive", "age", "copies", "bias", "noise", "echo", "mix", "input", "output", "depth", "soft" };
const Tr sliderNames[12] = {
    { "M\xc3\xa0quina", "M\xc3\xa1quina", "Machine" }, { "Empenta", "Empuje", "Drive" }, { "Edat", "Edad", "Age" },
    { "C\xc3\xb2pia de c\xc3\xb2pia", "Copia de copia", "Generations" }, { "Biaix", "Bias", "Bias" },
    { "Soroll", "Ruido", "Hiss" }, { "Eco fantasma", "Eco fantasma", "Ghost echo" }, { "Mescla", "Mezcla", "Mix" },
    { "Entrada", "Entrada", "Input" }, { "Sortida", "Salida", "Output" }, { "Intensitat", "Intensidad", "Depth" }, { "Vellut", "Terciopelo", "Velvet" } };
const juce::Colour stainColours[6] = { juce::Colour (0x00000000), juce::Colour (0xff4a2410), juce::Colour (0xff5b6f72),
                                       juce::Colour (0xfff2c66d), juce::Colour (0xff0b2a2d), juce::Colour (0xffd9432b) };
const Tr brushNames[6] = { { "Mou la cinta", "Mueve la cinta", "Move tape" }, { "Brut", "Sucio", "Dirt" }, { "Sorda", "Sorda", "Dull" },
                           { "Tremolor", "Temblor", "Wobble" }, { "Caiguda", "Ca\xc3\xad" "da", "Dropout" }, { "Parada", "Parada", "Stop" } };
const Tr machineNames[4] = { { "Estudi 2\"", "Estudio 2\"", "Studio 2\"" }, { "Mescla \xc2\xbd\"", "Mezcla \xc2\xbd\"", "Mixdown \xc2\xbd\"" },
                             { "Magnet\xc3\xb2" "fon de casa", "Magnet\xc3\xb3" "fono de casa", "Home reel" }, { "Casset de cotxe", "Casete de coche", "Car cassette" } };
}

TapeView::TapeView (RovellProcessor& p) : proc (p)
{
    machine = p.apvts.getParameter ("machine"); drive = p.apvts.getParameter ("drive");
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
}

void TapeView::tick (bool animate)
{
    level += (juce::jlimit (0.0f, 1.0f, proc.level.load()) - level) * 0.2f;
    if (animate)
    {
        phase += 0.02f + 0.05f * level;
        auto wrap = [] (float x) { return x - std::floor (x + 0.5f); };
        const bool stopped = proc.apvts.getRawParameterValue ("stop")->load() > 0.5f;
        const int spd = juce::jlimit (0, 2, juce::roundToInt (proc.apvts.getRawParameterValue ("speed")->load()));
        const float ring = proc.ringPhase.load(), d = wrap (ring - lastRing);
        lastRing = ring;
        run += ((stopped ? 0.0f : 1.0f) - run) * 0.12f;
        if (! painting)     // mentre es pinten taques la cinta s'atura
        {
            off += d * run;
            if (! stopped) off += wrap (ring - off) * 0.08f * run * run * run * run;   // torna a lligar amb l'audio
            off -= std::floor (off);
            const float rate[3] = { 0.025f, 0.045f, 0.075f };
            light = std::fmod (light + rate[spd] * run, juce::MathConstants<float>::twoPi);
        }
    }
    rebuild(); repaint();
}

void TapeView::rebuild()
{
    if (getWidth() < 40) return;
    auto val = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    const float m = val ("machine"), e = val ("drive"), a = val ("age"), pi2 = juce::MathConstants<float>::twoPi;
    copies = juce::roundToInt (val ("copies"));
    static const juce::Colour cols[4] = { juce::Colour (0xffa9754f), juce::Colour (0xffc07a48), juce::Colour (0xff9a6a5c), juce::Colour (0xff8b7670) };
    const float pos = m * 3; const int i = juce::jmin (2, (int) pos);
    const auto col = cols[i].interpolatedWith (cols[i + 1], pos - (float) i);
    const float scale = juce::jmin ((float) getWidth() / 900.0f, (float) getHeight() / 440.0f);
    const float cx = (float) getWidth() * 0.5f, cy = (float) getHeight() * 0.5f + 16.0f * scale;
    const float sway = juce::MathConstants<float>::halfPi, tilt = 1.08f;   // el pas 0 queda al davant

    auto project = [&] (float u, float side, float& depth)
    {
        const float s = u + off * pi2;   // coordenada sobre la cinta
        const float w = (30 + e * 55 + level * 3) * side, tw = u * 0.5f + 0.9f + 0.3f * std::sin (s * 2);
        const float R = 310 + a * 15 * std::sin (s * 7 + phase * 2) + a * 6 * std::sin (s * 17 - phase * 3);
        const float r = R + w * std::cos (tw), y = w * std::sin (tw);
        const float X = r * std::cos (u + sway), Z = r * std::sin (u + sway);
        const float Y = y * std::cos (tilt) + Z * std::sin (tilt) * 0.55f;
        depth = Z * std::cos (tilt) - y * std::sin (tilt);
        const float k = 1500.0f / (1500.0f + depth);
        return juce::Point<float> (cx + X * k * 1.25f * scale, cy + Y * k * scale);
    };

    {
        float d;
        headA = project (0.0f, 1.5f, d); headB = project (0.0f, -1.5f, d);   // capcal fix
        shift = juce::roundToInt (off * segs) % segs;
    }
    for (auto& g : ghosts) g.clear();
    for (int n = 0; n < segs; ++n)
    {
        const float u = pi2 * (float) n / segs, v = pi2 * (float) (n + 1) / segs;
        float d0, d1, d2, d3;
        const auto p0 = project (u, 1, d0), p1 = project (v, 1, d1), p2 = project (v, -1, d2), p3 = project (u, -1, d3);
        auto& q = quads[(size_t) n];
        q.face.clear(); q.edge.clear();
        const int k = (n + shift) % segs;   // tros de cinta que passa per aquí
        const bool hole = a > 0.6f && (float) (k * 37 % 101) < (a - 0.6f) * 30.0f;
        if (! hole)
        {
            q.face.startNewSubPath (p0); q.face.lineTo (p1); q.face.lineTo (p2); q.face.lineTo (p3); q.face.closeSubPath();
            q.edge.startNewSubPath (p0); q.edge.lineTo (p1); q.edge.startNewSubPath (p3); q.edge.lineTo (p2);
        }
        q.depth = (d0 + d2) * 0.5f;
        centres[(size_t) n] = (p0 + p1 + p2 + p3) * 0.25f;
        const float shine = std::pow (juce::jmax (0.0f, std::cos (u - 1.9f)), 12.0f) * (e * 0.3f + level * 0.2f);
        const float sh = 0.82f + 0.22f * std::abs (std::cos (u * 0.5f + 0.9f)) - q.depth / 1800.0f + shine
                       + 0.07f * std::sin ((u + off * pi2) * 9) + 0.05f * std::sin ((u + off * pi2) * 31)    // gra
                       + 0.18f * std::pow (juce::jmax (0.0f, std::cos ((u + light) * 3)), 16.0f);              // reflexos
        q.colour = col.withMultipliedBrightness (sh).withMultipliedSaturation (1.0f - a * 0.4f);
        const int kind = proc.stain (k * rovell::kSlots / segs);
        if (kind > 0) q.colour = q.colour.interpolatedWith (stainColours[kind], 0.85f);
        for (int j = 0; j < copies - 1; ++j)
        {
            const float dy = (float) (j + 1) * 13.0f * scale;
            ghosts[(size_t) j].startNewSubPath (p3.translated (0, dy));
            ghosts[(size_t) j].lineTo (p2.translated (0, dy));
        }
        order[(size_t) n] = n;
    }
    std::sort (order.begin(), order.end(), [this] (int x, int y) { return quads[(size_t) x].depth > quads[(size_t) y].depth; });
}

void TapeView::paint (juce::Graphics& g)
{
    for (int j = copies - 2; j >= 0; --j)
    {
        g.setColour (juce::Colour (0xffe09560).withAlpha (0.5f / (float) (j + 1) + 0.08f));
        g.strokePath (ghosts[(size_t) j], juce::PathStrokeType (1.6f));
    }
    for (int n : order)
    {
        const auto& q = quads[(size_t) n];
        g.setColour (q.colour); g.fillPath (q.face); g.strokePath (q.face, juce::PathStrokeType (0.8f));
        g.setColour (juce::Colour (0x66f2ead9)); g.strokePath (q.edge, juce::PathStrokeType (1.0f));
    }
    g.setColour (juce::Colour (0xfff2ead9));
    g.drawLine ({ headA, headB }, 3.0f);
    g.fillEllipse (juce::Rectangle<float> (9, 9).withCentre (headB));
}

bool TapeView::paintAt (juce::Point<float> pt, bool erase)
{
    const int kind = juce::roundToInt (proc.apvts.getRawParameterValue ("brush")->load());
    if (kind == 0) return false;
    int best = -1; float dist = 45.0f;
    for (int n = 0; n < segs; ++n)
        if (const float d = centres[(size_t) n].getDistanceFrom (pt); d < dist) { dist = d; best = n; }
    if (best >= 0) proc.paintStain (((best + shift) % segs) * rovell::kSlots / segs, erase ? 0 : kind);
    return true;
}

void TapeView::mouseDown (const juce::MouseEvent& e)
{
    painting = paintAt (e.position, e.mods.isAltDown() || e.mods.isRightButtonDown());
    if (painting) return;
    startM = machine->getValue(); startD = drive->getValue();
    machine->beginChangeGesture(); drive->beginChangeGesture();
}
void TapeView::mouseDrag (const juce::MouseEvent& e)
{
    if (painting) { paintAt (e.position, e.mods.isAltDown() || e.mods.isRightButtonDown()); return; }
    machine->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, startM + (float) e.getDistanceFromDragStartX() / 450.0f));
    drive->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, startD - (float) e.getDistanceFromDragStartY() / 250.0f));
}
void TapeView::mouseUp (const juce::MouseEvent&)
{
    if (! painting) { machine->endChangeGesture(); drive->endChangeGesture(); }
    painting = false;
}

RovellEditor::RovellEditor (RovellProcessor& p)
    : AudioProcessorEditor (p), proc (p), pal (rovellPalette()), look (pal), header ("Rovell", pal), tapeView (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (header); addAndMakeVisible (tapeView);
    for (int i = 0; i < 12; ++i)
    {
        auto& s = sliders[i];
        s.setSliderStyle (juce::Slider::LinearHorizontal);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setPopupDisplayEnabled (true, false, this);
        s.setColour (juce::Slider::trackColourId, pal.accent);
        s.setColour (juce::Slider::backgroundColourId, pal.stage);
        s.setColour (juce::Slider::thumbColourId, pal.ink);
        addAndMakeVisible (s); addAndMakeVisible (labels[i]);
        labels[i].setFont (champin::ui (14.0f, true));
        sa.add (new juce::AudioProcessorValueTreeState::SliderAttachment (p.apvts, sliderIds[i], s));
        if (i != 3) s.textFromValueFunction = [i] (double v)
        {
            return i == 8 || i == 9 ? juce::String (v, 1) + " dB" : juce::String (juce::roundToInt (v * 100.0)) + (i == 4 ? "" : " %");
        };
    }
    speed.addItemList ({ "7,5 ips", "15 ips", "30 ips" }, 1);
    addAndMakeVisible (speed); addAndMakeVisible (speedLabel); speedLabel.setFont (champin::ui (14.0f, true));
    speedA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "speed", speed);
    stop.setClickingTogglesState (true); addAndMakeVisible (stop);
    stopA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "stop", stop);
    auto combo = [this, &p] (juce::ComboBox& box, juce::Label& label, const char* id, juce::StringArray items,
                             std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att)
    {
        box.addItemList (items, 1); addAndMakeVisible (box); addAndMakeVisible (label); label.setFont (champin::ui (14.0f, true));
        att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, id, box);
    };
    combo (brush, brushLabel, "brush", { "1", "2", "3", "4", "5", "6" }, brushA);
    combo (bars, barsLabel, "bars", { "1", "2", "4" }, barsA);
    combo (group, groupLabel, "group", { "-", "A", "B", "C", "D" }, groupA);
    clean.onClick = [this] { proc.clearStains(); };
    addAndMakeVisible (clean);
    lowLat.setClickingTogglesState (true); addAndMakeVisible (lowLat);
    lowA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "lowlat", lowLat);
    more.onClick = [this] { showMore (! moreShown); };
    addAndMakeVisible (more);

    header.onLanguage = [this] (Lang l) { proc.language = (int) l; applyLanguage(); };
    header.presets.onChange = [this] { const int i = header.presets.getSelectedItemIndex(); if (i >= 0 && i != proc.getCurrentProgram()) proc.setCurrentProgram (i); };
    proc.getStateInformation (slotA); slotB = slotA;
    header.ab.onClick = [this]
    {
        const bool toB = header.ab.getToggleState();
        auto& save = toB ? slotA : slotB; auto& load = toB ? slotB : slotA;
        const int lang = proc.language;
        proc.getStateInformation (save);
        proc.setStateInformation (load.getData(), (int) load.getSize());
        proc.language = lang;
        header.presets.setSelectedItemIndex (proc.getCurrentProgram(), juce::dontSendNotification);
    };
    setSize (920, 760);
    applyLanguage(); showMore (false);
    tapeView.tick (false);
    startTimerHz (30);
}

RovellEditor::~RovellEditor() { setLookAndFeel (nullptr); }

void RovellEditor::applyLanguage()
{
    const auto l = (Lang) proc.language;
    header.setLanguage (l);
    header.setSubtitle (tr ({ "Cinta amb car\xc3\xa0" "cter. Arrossega-la.", "Cinta con car\xc3\xa1" "cter. Arr\xc3\xa1strala.", "Tape with character. Drag it." }, l));
    header.presets.clear (juce::dontSendNotification);
    for (int i = 0; i < proc.getNumPrograms(); ++i) header.presets.addItem (RovellProcessor::presetName (i, proc.language), i + 1);
    header.presets.setSelectedItemIndex (proc.getCurrentProgram(), juce::dontSendNotification);
    for (int i = 0; i < 12; ++i) labels[i].setText (tr (sliderNames[i], l), juce::dontSendNotification);
    for (int i = 0; i < 6; ++i) brush.changeItemText (i + 1, tr (brushNames[i], l));
    brush.setSelectedItemIndex (juce::roundToInt (proc.apvts.getRawParameterValue ("brush")->load()), juce::dontSendNotification);
    brushLabel.setText (tr ({ "Pinzell", "Pincel", "Brush" }, l), juce::dontSendNotification);
    barsLabel.setText (tr ({ "Compassos", "Compases", "Bars" }, l), juce::dontSendNotification);
    groupLabel.setText (tr ({ "Grup", "Grupo", "Group" }, l), juce::dontSendNotification);
    clean.setButtonText (tr ({ "Neteja taques", "Limpiar manchas", "Clear stains" }, l));
    lowLat.setButtonText (tr ({ "Baixa lat\xc3\xa8ncia", "Baja latencia", "Low latency" }, l));
    speedLabel.setText (tr ({ "Velocitat", "Velocidad", "Speed" }, l), juce::dontSendNotification);
    stop.setButtonText (tr ({ "Parada de cinta", "Parada de cinta", "Tape stop" }, l));
    showMore (moreShown);
    repaint();
}

void RovellEditor::showMore (bool m)
{
    moreShown = m;
    const auto l = (Lang) proc.language;
    more.setButtonText (m ? tr ({ "Enrere", "Volver", "Back" }, l) : tr ({ "M\xc3\xa9s", "M\xc3\xa1s", "More" }, l));
    for (int i = 0; i < 12; ++i)
    {
        const bool v = i == 10 || ((i >= 4 && i <= 7) == m);     // intensitat sempre; entrada i sortida a la portada
        sliders[i].setVisible (v); labels[i].setVisible (v);
    }
    for (juce::Component* c : std::initializer_list<juce::Component*> { &speed, &speedLabel, &stop, &lowLat, &group, &groupLabel }) c->setVisible (m);
}

void RovellEditor::timerCallback()
{
    tapeView.tick (true);
    needle += (proc.vuDb.load() - needle) * 0.35f;
    repaint (getWidth() / 2 - 110, getHeight() - 74, 220, 74);
    if (header.presets.getSelectedItemIndex() != proc.getCurrentProgram())
        header.presets.setSelectedItemIndex (proc.getCurrentProgram(), juce::dontSendNotification);
    repaint (0, 426, getWidth(), 30);
}

void RovellEditor::paint (juce::Graphics& g)
{
    g.fillAll (pal.bg);
    const auto l = (Lang) proc.language;
    const float m = proc.apvts.getRawParameterValue ("machine")->load();
    g.setFont (champin::serif (22.0f)); g.setColour (pal.ink);
    g.drawText (tr (machineNames[juce::roundToInt (m * 3)], l), 24, 426, getWidth() - 48, 26, juce::Justification::centred);
    g.setFont (champin::ui (11.0f, true).withExtraKerningFactor (0.16f)); g.setColour (pal.ink.withAlpha (0.55f));
    g.drawText ("CHAMPINAUDIO", 24, getHeight() - 30, 200, 18, juce::Justification::centredLeft);
    drawVu (g, { (float) getWidth() * 0.5f - 100.0f, (float) getHeight() - 70.0f, 200.0f, 62.0f });
}

// vúmetre d'entrada: 0 VU = -18 dBFS
void RovellEditor::drawVu (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (pal.stage); g.fillRoundedRectangle (r, 8.0f);
    const float vu = juce::jlimit (-20.0f, 3.0f, needle + 18.0f);
    const float ang = juce::jmap (vu, -20.0f, 3.0f, -0.85f, 0.85f);
    const juce::Point<float> c (r.getCentreX(), r.getBottom() - 6.0f);
    auto at = [&c] (float a, float rad) { return juce::Point<float> (c.x + std::sin (a) * rad * 1.6f, c.y - std::cos (a) * rad); };
    for (int v : { -20, -10, -5, 0, 3 })
    {
        const float a = juce::jmap ((float) v, -20.0f, 3.0f, -0.85f, 0.85f);
        g.setColour (v > 0 ? pal.accent : pal.ink.withAlpha (0.5f));
        g.drawLine ({ at (a, 38.0f), at (a, 45.0f) }, 1.5f);
    }
    g.setColour (vu > 0 ? pal.accent : pal.ink); g.drawLine ({ c, at (ang, 43.0f) }, 2.0f);
    g.setColour (pal.ink.withAlpha (0.55f)); g.setFont (champin::ui (11.0f, true));
    g.drawText ("VU", r.withTrimmedTop (32.0f).withWidth (34.0f), juce::Justification::centred);
}

void RovellEditor::resized()
{
    header.setBounds (0, 0, getWidth(), 84);
    tapeView.setBounds (10, 88, getWidth() - 20, 338);
    brushLabel.setBounds (24, 462, 66, 30); brush.setBounds (90, 462, 160, 30);
    barsLabel.setBounds (264, 462, 86, 30); bars.setBounds (350, 462, 70, 30);
    labels[10].setBounds (436, 462, 80, 30); sliders[10].setBounds (516, 462, 220, 30);
    clean.setBounds (756, 462, 140, 30);
    auto place = [this] (juce::Component& label, juce::Component& control, int col, int row)
    {
        const int x = 44 + col * 430, y = 512 + row * 40;
        label.setBounds (x, y, 130, 28); control.setBounds (x + 134, y, 268, 28);
    };
    for (int i = 0; i < 4; ++i) place (labels[i], sliders[i], i % 2, i / 2);
    place (labels[8], sliders[8], 0, 2); place (labels[9], sliders[9], 1, 2);
    place (labels[11], sliders[11], 0, 3);
    for (int i = 4; i < 8; ++i) place (labels[i], sliders[i], i % 2, (i - 4) / 2);
    place (speedLabel, speed, 0, 2); place (groupLabel, group, 1, 2);
    stop.setBounds (24, getHeight() - 80, 180, 30);
    lowLat.setBounds (getWidth() - 204, getHeight() - 80, 180, 30);
    more.setBounds (getWidth() - 124, getHeight() - 42, 100, 30);
}
