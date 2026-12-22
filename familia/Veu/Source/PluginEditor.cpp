#include "PluginEditor.h"
#include "VeuCard.h"
#include "BinaryData.h"
using namespace veu;
using champin::tr;

namespace txt
{
    const champin::Tr subtitle { "Cadena de veu · escolta i proposa", "Cadena de voz · escucha y propone", "Vocal chain · listens and suggests" };
    const champin::Tr listen { "ESCOLTA", "ESCUCHA", "LISTEN" };
    const champin::Tr listening { "Escoltant… prem per acabar", "Escuchando… pulsa para terminar", "Listening… press to finish" };
    const champin::Tr listenTip { "Prem, fes sonar 20-30 segons de la veu i torna a prémer: Veu proposa el nivell, la neteja, el de-esser i la compressió.",
                                  "Pulsa, haz sonar 20-30 segundos de la voz y vuelve a pulsar: Veu propone el nivel, la limpieza, el de-esser y la compresión.",
                                  "Press, play 20-30 seconds of the vocal and press again: Veu suggests level, cleanup, de-esser and compression." };
    const champin::Tr idle { "Prem ESCOLTA i fes sonar la veu", "Pulsa ESCUCHA y haz sonar la voz", "Press LISTEN and play the vocal" };
    const champin::Tr done { "Fet: ajustat a la teva presa", "Hecho: ajustado a tu toma", "Done: tuned to your take" };
    const champin::Tr fail { "Massa poca veu: torna-ho a provar amb més estona", "Demasiada poca voz: vuelve a probar con más rato", "Not enough voice: try again for longer" };
    const champin::Tr more { "Més", "Más", "More" };
    const champin::Tr found { "L'ESCOLTA ha trobat", "La ESCUCHA ha encontrado", "LISTEN found" };
    const champin::Tr level { "nivell", "nivel", "level" };
    const champin::Tr box { "caixa", "caja", "boxiness" };
    const champin::Tr harsh { "duresa", "dureza", "harshness" };
    const champin::Tr none { "cap ressonància marcada", "ninguna resonancia marcada", "no strong resonance" };
    const champin::Tr ride { "rider engegat (frases irregulars)", "rider activado (frases irregulares)", "rider on (uneven phrases)" };
    const champin::Tr steady { "frases regulars", "frases regulares", "steady phrases" };
    const champin::Tr less { "Menys", "Menos", "Less" };
    const champin::Tr out { "Sortida", "Salida", "Output" };
    const champin::Tr in { "ENTRADA", "ENTRADA", "INPUT" };
    const champin::Tr outU { "SORTIDA", "SALIDA", "OUTPUT" };
    const champin::Tr abTip { "Escolta l'original al mateix volum, per comparar de manera honesta", "Escucha el original al mismo volumen, para comparar de forma honesta", "Hear the original at the same loudness, for an honest comparison" };
    const champin::Tr macroName[4] = { { "Neteja", "Limpieza", "Cleanup" }, { "Compressió", "Compresión", "Compression" }, { "Color", "Color", "Colour" }, { "Espai", "Espacio", "Space" } };
    const champin::Tr macroTip[4] = {
        { "Més o menys tractament de ressonàncies, talls i esses", "Más o menos tratamiento de resonancias, cortes y eses", "More or less treatment of resonances, cuts and esses" },
        { "Més o menys compressió (FET i opto alhora)", "Más o menos compresión (FET y opto a la vez)", "More or less compression (FET and opto together)" },
        { "Cap a l'esquerra, més càlida; cap a la dreta, més presència, aire i saturació", "Hacia la izquierda, más cálida; hacia la derecha, más presencia, aire y saturación", "Left: warmer; right: more presence, air and saturation" },
        { "Quant d'eco, espai i doblador", "Cuánto eco, espacio y doblador", "How much echo, space and doubler" } };
}

// ------------------------------------------------------------------ cadena
static const int kChainMods[] = { mNeteja, mRider, mSuau, mComp, mDeEsser, mSaturacio, mColor, mDoblador, mEco, mEspai, mSortida };
static constexpr int kChainN = 11;

juce::Point<float> ChainView::nodePos (int i) const
{
    auto b = getLocalBounds().toFloat().reduced (40, 0);
    return { b.getX() + b.getWidth() * (float) i / (kChainN - 1), getHeight() * 0.5f };
}
int ChainView::hit (juce::Point<float> p) const
{ for (int i = 0; i < kChainN; ++i) if (p.getDistanceFrom (nodePos (i)) < 22) return i; return -1; }
void ChainView::mouseUp (const juce::MouseEvent& e) { int h = hit (e.position); if (h >= 0 && onPick) onPick (kChainMods[h]); }

void ChainView::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (pal.stage); g.fillRoundedRectangle (b, 14);
    const auto& e = proc.engine; const auto p = e.p;
    const bool on[kChainN] = { p.clOn, p.rideOn, p.suOn, p.fetOn || p.optoOn, p.dsOn, p.satOn, p.eqOn, p.dblOn, p.dlyOn, p.rvOn, true };
    const float work[kChainN] = { 1.0f - e.gateGain, 0, e.grSu / 6.0f, (e.grFet + e.grOpto) / 10.0f, e.grDs / 8.0f, p.satOn ? p.satDrive / 24.0f : 0, 0, 0, 0, 0, e.grLim / 4.0f };
    // ona de la veu que travessa el collaret
    juce::Path w; const float cy = b.getCentreY();
    for (int i = 0; i < 96; ++i)
    { float x = b.getX() + 20 + (b.getWidth() - 40) * i / 95.0f, a = wave[(wpos + i) % 96] * 26.0f * std::sin (i * 0.9f);
      if (i == 0) w.startNewSubPath (x, cy + a); else w.lineTo (x, cy + a); }
    g.setColour (pal.accent2.withAlpha (0.55f)); g.strokePath (w, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved));
    g.setColour (pal.accent.withAlpha (0.5f)); g.drawLine (b.getX() + 40, cy, b.getRight() - 40, cy, 2.0f);
    for (int i = 0; i < kChainN; ++i)
    {
        auto c = nodePos (i); const float r = 11 + 6 * juce::jlimit (0.0f, 1.0f, work[i]);
        const bool sel = selected == kChainMods[i], hov = hover == i;
        g.setColour (on[i] ? pal.accent : pal.chip); g.fillEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (c));
        g.setColour (sel || hov ? pal.ink : pal.accent.withAlpha (on[i] ? 1.0f : 0.5f)); g.drawEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (c), sel ? 2.5f : 1.5f);
        g.setColour (on[i] ? pal.ink : pal.dim()); g.setFont (champin::ui (11.5f, sel));
        g.drawText (tr (moduleNames[kChainMods[i]], proc.lang), juce::Rectangle<float> (90, 16).withCentre ({ c.x, c.y + 32 }), juce::Justification::centred);
    }
}

// ------------------------------------------------------------------ editor
VeuEditor::VeuEditor (VeuProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    champin::Fonts::get().load (BinaryData::DMSerifDisplayRegular_ttf, BinaryData::DMSerifDisplayRegular_ttfSize,
                                BinaryData::FiraSansRegular_ttf, BinaryData::FiraSansRegular_ttfSize,
                                BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
    setLookAndFeel (&look);
    addAndMakeVisible (header); addAndMakeVisible (chain); addAndMakeVisible (listenBtn); addAndMakeVisible (moreBtn);
    header.onLanguage = [this] (champin::Lang l) { setLanguage (l); };
    header.ab.onClick = [this] { proc.abOriginal = header.ab.getToggleState(); };
    header.presets.onChange = [this] { int i = header.presets.getSelectedId() - 1; if (i >= 0 && i != proc.getCurrentProgram()) { proc.setCurrentProgram (i); listenStatus = {}; repaint(); } };
    chain.onPick = [this] (int m) { module = m; showMore = true; buildDetail (m); resized(); repaint(); };
    listenBtn.setClickingTogglesState (false);
    listenBtn.onClick = [this]
    {
        if (! proc.isListening()) { proc.startListening(); listenStatus = tr (txt::listening, proc.lang); }
        else listenStatus = tr (proc.finishListening() ? txt::done : txt::fail, proc.lang);
        listenBtn.setToggleState (proc.isListening(), juce::dontSendNotification); repaint();
    };
    moreBtn.onClick = [this] { showMore = ! showMore; if (showMore) buildDetail (module); else { sAtt.clear(); bAtt.clear(); cAtt.clear(); detail.clear(); moduleChips.clear(); } refreshTexts(); resized(); repaint(); };
    static const char* mids[4] = { "m_clean", "m_comp", "m_color", "m_space" };
    for (int i = 0; i < 4; ++i)
    {
        macro[i].setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); macro[i].setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        macro[i].setDoubleClickReturnValue (true, 0.5);
        addAndMakeVisible (macro[i]); macroAtt[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, mids[i], macro[i]);
    }
    outGain.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); outGain.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0); outGain.setDoubleClickReturnValue (true, 0);
    addAndMakeVisible (outGain); outAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "out_gain", outGain);
    header.setLanguage (proc.lang);
    refreshTexts();
    setSize (980, 640);
    startTimerHz (30);
}
VeuEditor::~VeuEditor() { setLookAndFeel (nullptr); }

void VeuEditor::fillPresetMenu()
{
    header.presets.clear (juce::dontSendNotification);
    juce::String lastGroup; auto* menu = header.presets.getRootMenu();
    const auto& ps = presets();
    for (int i = 0; i < (int) ps.size(); ++i)
    {
        auto g = tr (ps[(size_t) i].group, proc.lang);
        if (g != lastGroup) { menu->addSectionHeader (g); lastGroup = g; }
        menu->addItem (i + 1, tr (ps[(size_t) i].name, proc.lang));
    }
    header.presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
}

void VeuEditor::setLanguage (champin::Lang l) { proc.lang = l; refreshTexts(); if (showMore) buildDetail (module); resized(); repaint(); }

void VeuEditor::refreshTexts()
{
    header.setSubtitle (tr (txt::subtitle, proc.lang));
    header.ab.setTooltip (tr (txt::abTip, proc.lang));
    listenBtn.setButtonText (tr (txt::listen, proc.lang)); listenBtn.setTooltip (tr (txt::listenTip, proc.lang));
    moreBtn.setButtonText (tr (showMore ? txt::less : txt::more, proc.lang));
    for (int i = 0; i < 4; ++i) macro[i].setTooltip (tr (txt::macroTip[i], proc.lang));
    fillPresetMenu();
}

void VeuEditor::buildDetail (int m)
{
    module = m; chain.selected = m;
    sAtt.clear(); bAtt.clear(); cAtt.clear(); detail.clear(); detailLabels.clear(); moduleChips.clear();
    for (int i = 0; i < kNumModules; ++i)
    {
        auto* b = moduleChips.add (new juce::TextButton (tr (moduleNames[i], proc.lang)));
        b->setRadioGroupId (4410); b->setClickingTogglesState (true); b->setToggleState (i == m, juce::dontSendNotification);
        // el botó no es pot esborrar dins del seu propi clic: es refà el panell just després
        b->onClick = [this, i]
        {
            juce::Component::SafePointer<VeuEditor> safe (this);
            juce::MessageManager::callAsync ([safe, i] { if (safe != nullptr) { safe->buildDetail (i); safe->resized(); safe->repaint(); } });
        };
        addAndMakeVisible (b);
    }
    for (const auto& d : paramDefs())
    {
        if (d.mod != m) continue;
        detailLabels.push_back (tr (d.name, proc.lang));
        if (d.kind == Kind::toggle)
        {
            auto* b = new juce::TextButton (tr (d.name, proc.lang)); b->setClickingTogglesState (true); b->setTooltip (tr (d.tip, proc.lang));
            detail.add (b); addAndMakeVisible (b); bAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, d.id, *b));
        }
        else if (d.kind == Kind::choice)
        {
            auto* c = new juce::ComboBox(); int k = 1; for (auto& t : d.choices) c->addItem (tr (t, proc.lang), k++); c->setTooltip (tr (d.tip, proc.lang));
            detail.add (c); addAndMakeVisible (c); cAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, d.id, *c));
        }
        else
        {
            auto* s = new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
            s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 86, 16); look.styleSlider (*s); s->setTooltip (tr (d.tip, proc.lang));
            s->setDoubleClickReturnValue (true, d.def);
            detail.add (s); addAndMakeVisible (s); sAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, d.id, *s));
        }
    }
}

void VeuEditor::paint (juce::Graphics& g)
{
    g.fillAll (pal.bg);
    auto L = proc.lang;
    // estat de l'ESCOLTA
    g.setFont (champin::ui (13.5f)); g.setColour (pal.ink.withAlpha (0.8f));
    juce::String st = listenStatus.isEmpty() ? tr (txt::idle, L) : listenStatus;
    if (proc.isListening()) st << "  ·  " << juce::String (proc.listenedSeconds(), 0) << " s";
    g.drawText (st, 190, 104, 520, 20, juce::Justification::centredLeft);
    if (! showMore && proc.lastResult.valid)
    {
        const auto& r = proc.lastResult; const auto& q = r.suggested;
        juce::String s = tr (txt::found, L) + ":   " + tr (txt::level, L) + " " + juce::String (juce::roundToInt (r.level)) + " dB → " + (q.inGain >= 0 ? "+" : "") + juce::String (q.inGain, 1) + " dB";
        juce::StringArray parts;
        if (q.cut1G < -0.4f) parts.add (tr (txt::box, L) + " " + juce::String (q.cut1F, 0) + " Hz (" + juce::String (q.cut1G, 1) + " dB)");
        if (q.cut2G < -0.4f) parts.add (tr (txt::harsh, L) + " " + juce::String (q.cut2F, 0) + " Hz (" + juce::String (q.cut2G, 1) + " dB)");
        if (parts.isEmpty()) parts.add (tr (txt::none, L));
        parts.add (tr (q.rideOn ? txt::ride : txt::steady, L));
        s << "   ·   " << parts.joinIntoString ("   ·   ");
        auto rr = juce::Rectangle<int> (24, getHeight() - 54 - 44, getWidth() - 48, 30);
        g.setColour (pal.chip.withAlpha (0.6f)); g.fillRoundedRectangle (rr.toFloat(), 15);
        g.setFont (champin::ui (13.0f)); g.setColour (pal.ink); g.drawText (s, rr.reduced (16, 0), juce::Justification::centredLeft);
    }
    if (! showMore)
    {
        for (int i = 0; i < 4; ++i)
        {
            auto r = macro[i].getBounds();
            g.setFont (champin::ui (15.0f, true)); g.setColour (pal.ink);
            g.drawText (tr (txt::macroName[i], L), r.getX() - 20, r.getBottom() + 4, r.getWidth() + 40, 20, juce::Justification::centred);
        }
        auto r = outGain.getBounds(); g.setFont (champin::ui (12.5f)); g.setColour (pal.dim());
        g.drawText (tr (txt::out, L), r.getX() - 20, r.getBottom() + 2, r.getWidth() + 40, 16, juce::Justification::centred);
    }
    else
    {
        g.setFont (champin::ui (12.0f)); g.setColour (pal.dim());
        for (int i = 0; i < detail.size(); ++i)
            if (dynamic_cast<juce::Slider*> (detail[i]) != nullptr || dynamic_cast<juce::ComboBox*> (detail[i]) != nullptr)
            { auto r = detail[i]->getBounds(); g.drawText (detailLabels[(size_t) i], r.getX() - 10, r.getY() - 18, r.getWidth() + 20, 16, juce::Justification::centred); }
    }
    // peu
    auto f = getLocalBounds().removeFromBottom (54).reduced (24, 0);
    g.setColour (pal.line); g.fillRect (0, getHeight() - 54, getWidth(), 1);
    champin::drawMeter (g, juce::Rectangle<float> ((float) f.getX(), f.getY() + 30.0f, 260, 6), inDb, pal, tr (txt::in, L));
    champin::drawMeter (g, juce::Rectangle<float> ((float) f.getX() + 300, f.getY() + 30.0f, 260, 6), outDb, pal, tr (txt::outU, L));
}

void VeuEditor::resized()
{
    auto b = getLocalBounds();
    header.setBounds (b.removeFromTop (84));
    listenBtn.setBounds (24, 98, 150, 34);
    moreBtn.setBounds (getWidth() - 24 - 90, 100, 90, 30);
    chain.setBounds (24, 146, getWidth() - 48, 150);
    auto area = juce::Rectangle<int> (24, 312, getWidth() - 48, getHeight() - 312 - 62);
    for (auto& m : macro) m.setVisible (! showMore);
    outGain.setVisible (! showMore);
    if (! showMore)
    {
        const int kw = 128, gap = (area.getWidth() - 4 * kw - 90) / 5;
        for (int i = 0; i < 4; ++i) macro[i].setBounds (area.getX() + gap + i * (kw + gap), area.getY() + 20, kw, kw);
        outGain.setBounds (area.getRight() - 90, area.getY() + 50, 70, 70);
    }
    else
    {
        auto chips = area.removeFromTop (30);
        const int cw = (chips.getWidth() - (kNumModules - 1) * 6) / kNumModules;
        for (int i = 0; i < moduleChips.size(); ++i) moduleChips[i]->setBounds (chips.getX() + i * (cw + 6), chips.getY(), cw, 28);
        area.removeFromTop (34);
        int x = area.getX(), y = area.getY(); const int cellW = 104, cellH = 110;
        for (auto* c : detail)
        {
            if (x + cellW > area.getRight()) { x = area.getX(); y += cellH; }
            if (dynamic_cast<juce::Slider*> (c)) c->setBounds (x + 12, y, cellW - 24, 92);
            else if (dynamic_cast<juce::ComboBox*> (c)) c->setBounds (x + 2, y + 30, cellW - 4, 28);
            else c->setBounds (x + 6, y + 30, cellW - 12, 30);
            x += cellW;
        }
    }
}

void VeuEditor::timerCallback()
{
    auto& e = proc.engine;
    inDb = std::max (e.meterIn, inDb - 1.5f); outDb = std::max (e.meterOut, outDb - 1.5f);
    float lvl = juce::jlimit (0.0f, 1.0f, (e.meterOut + 50) / 50);
    chain.wave[chain.wpos] = lvl; chain.wpos = (chain.wpos + 1) % 96;
    chain.repaint(); repaint (0, getHeight() - 54, getWidth(), 54); repaint (180, 100, 540, 28);
    if (proc.isListening() && proc.listenedSeconds() > 40) { listenStatus = tr (proc.finishListening() ? txt::done : txt::fail, proc.lang); listenBtn.setToggleState (false, juce::dontSendNotification); }
    if (header.presets.getSelectedId() != proc.getCurrentProgram() + 1) header.presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
}

juce::AudioProcessorEditor* VeuProcessor::createEditor() { return new VeuCardEditor (*this); }
