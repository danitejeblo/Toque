#include "PluginEditor.h"
#include "BlauCard.h"
#include "BinaryData.h"
using namespace blau;
using champin::tr;

namespace txt
{
    const champin::Tr subtitle { "Guitarra jazz · tretze guitarristes, cinquanta sons", "Guitarra jazz · trece guitarristas, cincuenta sonidos", "Jazz guitar · thirteen guitarists, fifty tones" };
    const champin::Tr more { "Més", "Más", "More" }, less { "Menys", "Menos", "Less" };
    const champin::Tr modified { "modificat", "modificado", "modified" };
    const champin::Tr chainTip { "La cadena d'aquest so (fosc = encès). Clic en un pedal per obrir-lo", "La cadena de este sonido (oscuro = encendido). Clic en un pedal para abrirlo", "This tone's chain (dark = on). Click a pedal to open it" };
    const champin::Tr volume { "Volum", "Volumen", "Volume" };
    const champin::Tr in { "ENTRADA", "ENTRADA", "IN" }, out { "SORTIDA", "SALIDA", "OUT" };
    const champin::Tr power { "Encès", "Encendido", "On" };
    const champin::Tr prev { "Guitarrista anterior", "Guitarrista anterior", "Previous guitarist" }, next { "Guitarrista següent", "Guitarrista siguiente", "Next guitarist" };
    const champin::Tr homage { "Homenatge: sons inspirats en els seus discos, sense relació amb els artistes",
                               "Homenaje: sonidos inspirados en sus discos, sin relación con los artistas",
                               "Homage: tones inspired by their records, not affiliated with the artists" };
}

// ------------------------------------------------------------------ la cadena en petit
juce::Rectangle<float> ChainStrip::cell (int i) const
{
    const float gap = 6, w = ((float) getWidth() - gap * (kNumModules - 1)) / kNumModules;
    return { i * (w + gap), 0, w, (float) getHeight() };
}
void ChainStrip::paint (juce::Graphics& g)
{
    for (int m = 0; m < kNumModules; ++m)
    {
        auto c = cell (m);
        const juce::String sw = moduleSwitch (m);
        const bool on = sw.isEmpty() || proc.apvts.getRawParameterValue (sw)->load() > 0.5f;
        const bool sel = m == selected;
        g.setColour (sel ? pal.accent : on ? pal.ink : pal.ink.withAlpha (0.07f)); g.fillRoundedRectangle (c, c.getHeight() * 0.5f);
        if (sel && ! on) { g.setColour (pal.accent.withAlpha (0.25f)); g.fillRoundedRectangle (c, c.getHeight() * 0.5f); }
        g.setColour (sel ? (on ? pal.onAccent : pal.accent) : on ? pal.bg : pal.ink.withAlpha (0.4f)); g.setFont (champin::ui (11.5f, true));
        g.drawFittedText (tr (moduleNames[m], proc.lang), c.reduced (6, 0).toNearestInt(), juce::Justification::centred, 1, 0.7f);
    }
}
void ChainStrip::mouseUp (const juce::MouseEvent& e)
{
    if (! e.mouseWasClicked()) return;
    for (int m = 0; m < kNumModules; ++m) if (cell (m).contains (e.position)) { if (onOpen) onOpen (m); return; }
}

// ------------------------------------------------------------------ editor
BlauEditor::BlauEditor (BlauProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    champin::Fonts::get().load (BinaryData::DMSerifDisplayRegular_ttf, BinaryData::DMSerifDisplayRegular_ttfSize, BinaryData::FiraSansRegular_ttf, BinaryData::FiraSansRegular_ttfSize,
                                BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
    setLookAndFeel (&look);
    addAndMakeVisible (header);
    header.ab.setVisible (false);   // en un ampli no hi ha original per comparar
    header.onLanguage = [this] (champin::Lang l) { proc.lang = l; refreshTexts(); buildDetail(); resized(); repaint(); };
    header.presets.onChange = [this] { const int i = header.presets.getSelectedId() - 1; if (i >= 0 && i != proc.getCurrentProgram()) proc.setCurrentProgram (i); };

    for (auto* b : { &prevBtn, &nextBtn, &moreBtn }) addAndMakeVisible (b);
    prevBtn.onClick = [this] { stepGuitarist (-1); };
    nextBtn.onClick = [this] { stepGuitarist (1); };
    moreBtn.onClick = [this] { showMore = ! showMore; buildDetail(); refreshTexts(); resized(); repaint(); };
    addAndMakeVisible (whoBox);
    for (int i = 0; i < (int) guitarists().size(); ++i) whoBox.addItem (guitarists()[(size_t) i].name, i + 1);
    whoBox.onChange = [this] { const int w = whoBox.getSelectedId() - 1; if (w >= 0 && w != who()) proc.setCurrentProgram (presetsOf (w).front()); };

    addAndMakeVisible (chain);
    chain.onOpen = [this] (int m) { openModule (m); };

    for (int i = 0; i < 3; ++i)
    {
        macroK[i].setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); macroK[i].setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        macroK[i].setDoubleClickReturnValue (true, macros()[(size_t) i].def);
        addAndMakeVisible (macroK[i]);
        macroAtt[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, macros()[(size_t) i].id, macroK[i]);
    }
    volume.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); volume.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (volume);
    volumeAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "outGain", volume);

    powerBtn.setClickingTogglesState (true); addChildComponent (powerBtn);

    header.setLanguage (proc.lang);
    refreshTexts(); buildDetail();
    setSize (980, 640);
    startTimerHz (30);
}
BlauEditor::~BlauEditor() { setLookAndFeel (nullptr); }

void BlauEditor::stepGuitarist (int d)
{
    const int n = (int) guitarists().size(), w = (who() + d + n) % n;
    proc.setCurrentProgram (presetsOf (w).front());
}

void BlauEditor::refreshTexts()
{
    auto L = proc.lang;
    header.setSubtitle (tr (txt::subtitle, L));
    header.presets.clear (juce::dontSendNotification);
    int lastWho = -1;
    for (int i = 0; i < proc.getNumPrograms(); ++i)
    {
        const int w = presets()[(size_t) i].who;
        if (w != lastWho) { header.presets.addSectionHeading (guitarists()[(size_t) w].name); lastWho = w; }
        header.presets.addItem (proc.getProgramName (i), i + 1);
    }
    moreBtn.setButtonText (tr (showMore ? txt::less : txt::more, L));
    prevBtn.setTooltip (tr (txt::prev, L)); nextBtn.setTooltip (tr (txt::next, L));
    chain.setTooltip (tr (txt::chainTip, L));
    for (int i = 0; i < 3; ++i) macroK[i].setTooltip (tr (macros()[(size_t) i].tip, L));
    powerBtn.setButtonText (tr (txt::power, L));
    shownPreset = -1; syncPreset();
}

void BlauEditor::syncPreset()
{
    const int cur = proc.getCurrentProgram();
    if (cur == shownPreset) return;
    shownPreset = cur;
    header.presets.setSelectedId (cur + 1, juce::dontSendNotification);
    whoBox.setSelectedId (who() + 1, juce::dontSendNotification);
    variantBtn.clear();
    for (int idx : presetsOf (who()))
    {
        auto* b = variantBtn.add (new juce::TextButton (proc.variantName (idx)));
        b->setToggleState (idx == cur, juce::dontSendNotification);
        b->setTooltip (tr (presets()[(size_t) idx].desc, proc.lang));
        b->onClick = [this, idx] { proc.setCurrentProgram (idx); };
        addAndMakeVisible (b);
    }
    resized(); repaint();
}

void BlauEditor::buildDetail()
{
    powerAtt.reset(); sAtt.clear(); cAtt.clear(); detail.clear(); detailLabels.clear();
    chain.selected = showMore ? selModule : -1; chain.repaint();
    const juce::String sw = moduleSwitch (selModule);
    powerBtn.setVisible (showMore && sw.isNotEmpty());
    if (showMore && sw.isNotEmpty()) powerAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, sw, powerBtn);
    for (auto& k : macroK) k.setVisible (! showMore);
    volume.setVisible (! showMore);
    if (! showMore) return;
    for (auto& d : paramDefs())
    {
        if (d.mod != selModule || d.kind == Kind::toggle) continue;
        detailLabels.push_back (tr (d.name, proc.lang));
        if (d.kind == Kind::choice)
        {
            auto* c = new juce::ComboBox(); int k = 1;
            for (auto& t : d.choices) c->addItem (tr (t, proc.lang), k++);
            detail.add (c); addAndMakeVisible (c);
            cAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, d.id, *c));
        }
        else
        {
            auto* s = new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
            s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 86, 16);
            look.styleSlider (*s); s->setDoubleClickReturnValue (true, d.def);
            detail.add (s); addAndMakeVisible (s);
            sAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, d.id, *s));
        }
    }
}

void BlauEditor::paint (juce::Graphics& g)
{
    g.fillAll (pal.bg);
    auto L = proc.lang;
    // escenari: el guitarrista
    auto st = juce::Rectangle<float> (24, 144, (float) getWidth() - 48, 186);
    g.setColour (pal.stage); g.fillRoundedRectangle (st, 14);
    const auto& gu = guitarists()[(size_t) who()];
    g.setColour (pal.ink); g.setFont (champin::serif (34.0f));
    g.drawText (gu.name, 44, 154, 600, 42, juce::Justification::centredLeft);
    g.setColour (pal.accent2); g.setFont (champin::ui (13.0f, true));
    g.drawText (gu.years, getWidth() - 44 - 200, 160, 200, 30, juce::Justification::centredRight);
    g.setColour (pal.dim()); g.setFont (champin::ui (13.5f));
    g.drawText (tr (gu.gear, L), 44, 194, getWidth() - 88, 18, juce::Justification::centredLeft);
    juce::String d = tr (presets()[(size_t) proc.getCurrentProgram()].desc, L);
    if (modified) d << "  " << juce::String::fromUTF8 ("·") << "  " << tr (txt::modified, L);
    g.setColour (pal.ink.withAlpha (0.85f)); g.setFont (champin::ui (13.0f));
    g.drawText (d, 44, 258, getWidth() - 88, 18, juce::Justification::centredLeft);

    if (! showMore)
    {
        for (int i = 0; i < 3; ++i)
        {
            auto r = macroK[i].getBounds();
            g.setFont (champin::ui (15.0f, true)); g.setColour (pal.ink);
            g.drawText (tr (macros()[(size_t) i].name, L), r.getX() - 20, r.getBottom() + 4, r.getWidth() + 40, 20, juce::Justification::centred);
        }
        auto r = volume.getBounds(); g.setFont (champin::ui (12.5f)); g.setColour (pal.dim());
        g.drawText (tr (txt::volume, L), r.getX() - 20, r.getBottom() + 2, r.getWidth() + 40, 16, juce::Justification::centred);
    }
    else
    {
        g.setColour (pal.ink); g.setFont (champin::serif (22.0f));
        g.drawText (tr (moduleNames[selModule], L), 24, 350, 300, 30, juce::Justification::centredLeft);
        g.setFont (champin::ui (12.0f)); g.setColour (pal.dim());
        for (int i = 0; i < detail.size(); ++i)
        { auto r = detail[i]->getBounds(); const bool combo = dynamic_cast<juce::ComboBox*> (detail[i]) != nullptr;
          g.drawText (detailLabels[(size_t) i], r.getX() - 10, r.getY() - (combo ? 22 : 18), r.getWidth() + 20, 16, juce::Justification::centred); }
    }
    // peu
    auto f = getLocalBounds().removeFromBottom (54).reduced (24, 0);
    g.setColour (pal.line); g.fillRect (0, getHeight() - 54, getWidth(), 1);
    champin::drawMeter (g, juce::Rectangle<float> ((float) f.getX(), f.getY() + 30.0f, 260, 6), inDb, pal, tr (txt::in, L));
    champin::drawMeter (g, juce::Rectangle<float> ((float) f.getX() + 300, f.getY() + 30.0f, 260, 6), outDb, pal, tr (txt::out, L));
    g.setColour (pal.ink.withAlpha (0.45f)); g.setFont (champin::ui (10.5f));
    g.drawFittedText (tr (txt::homage, L), f.getX() + 590, f.getY() + 14, f.getWidth() - 590, 32, juce::Justification::centredRight, 2);
}

void BlauEditor::resized()
{
    const int W = getWidth();
    header.setBounds (0, 0, W, 84);
    prevBtn.setBounds (24, 100, 34, 30);
    whoBox.setBounds (64, 100, 260, 30);
    nextBtn.setBounds (330, 100, 34, 30);
    moreBtn.setBounds (W - 24 - 90, 100, 90, 30);
    int x = 44;
    for (auto* b : variantBtn)
    {
        const int bw = juce::jlimit (90, 200, (int) juce::GlyphArrangement::getStringWidth (champin::ui (13.0f, true), b->getButtonText()) + 32);
        b->setBounds (x, 220, bw, 30); x += bw + 8;
    }
    chain.setBounds (44, 288, W - 88, 26);
    if (! showMore)
    {
        auto area = juce::Rectangle<int> (24, 350, W - 48, getHeight() - 350 - 62);
        const int kw = 128, gap = (area.getWidth() - 3 * kw - 90) / 4;
        for (int i = 0; i < 3; ++i) macroK[i].setBounds (area.getX() + gap + i * (kw + gap), area.getY() + 24, kw, kw);
        volume.setBounds (area.getRight() - 90, area.getY() + 54, 70, 70);
    }
    else
    {
        powerBtn.setBounds (W - 24 - 96, 352, 96, 28);
        int cx = 24; const int cy = 420;
        for (auto* c : detail)
        {
            if (dynamic_cast<juce::ComboBox*> (c)) { c->setBounds (cx, cy + 24, 160, 28); cx += 176; }
            else { c->setBounds (cx + 8, cy, 88, 88); cx += 104; }
        }
    }
}

void BlauEditor::timerCallback()
{
    syncPreset();
    if (++tick % 6 == 0)
    {
        const bool mod = proc.isModified();
        if (mod != modified) { modified = mod; repaint (24, 250, getWidth() - 48, 30); }
        chain.repaint();
    }
    inDb = std::max (proc.inDb.load(), inDb - 1.5f); outDb = std::max (proc.outDb.load(), outDb - 1.5f);
    repaint (0, getHeight() - 54, getWidth(), 54);
}

juce::AudioProcessorEditor* BlauProcessor::createEditor() { return new BlauCardEditor (*this); }
