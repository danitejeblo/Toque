#include "PluginEditor.h"
#include "TracaCard.h"
#include "BinaryData.h"
using namespace traca;
using champin::tr;

namespace txt
{
    const champin::Tr subtitle { "Sinte de frases · tu poses l'acord, Traca la frase", "Sinte de frases · tú pones el acorde, Traca la frase", "Phrase synth · you play the chord, Traca plays the phrase" };
    const champin::Tr hint { "Mà esquerra: acords (C2-B3)\nC1-B1 o pads del Launchkey: frases\nDe C4 amunt: toques directe", "Mano izquierda: acordes (C2-B3)\nC1-B1 o pads del Launchkey: frases\nDe C4 arriba: tocas directo", "Left hand: chords (C2-B3)\nC1-B1 or Launchkey pads: phrases\nC4 and up: play directly" };
    const champin::Tr play { "Toca un acord…", "Toca un acorde…", "Play a chord…" };
    const champin::Tr energy[3] = { { "Suau", "Suave", "Soft" }, { "Base", "Base", "Base" }, { "Plena", "Plena", "Full" } };
    const champin::Tr macro[4] = { { "Cos", "Cuerpo", "Body" }, { "Brillo", "Brillo", "Bright" }, { "Moviment", "Movimiento", "Motion" }, { "Espai", "Espacio", "Space" } };
    const champin::Tr swing { "Swing", "Swing", "Swing" };
    const champin::Tr drag { "Arrossega la frase a Logic", "Arrastra la frase a Logic", "Drag the phrase into Logic" };
    const champin::Tr dragTip { "Arrossega aquest botó a una pista MIDI: hi deixa dos compassos de la frase amb l'acord que toques", "Arrastra este botón a una pista MIDI: deja dos compases de la frase con el acorde que tocas", "Drag this onto a MIDI track: it drops two bars of the phrase with your current chord" };
    const champin::Tr more { "Més", "Más", "More" }, less { "Menys", "Menos", "Less" };
    const champin::Tr phrases { "FRASES", "FRASES", "PHRASES" };
}

// ------------------------------------------------------------------ passos
void StepView::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (pal.stage); g.fillRoundedRectangle (b, 14);
    auto& e = proc.engine; const auto& st = styles()[(size_t) e.style];
    const auto& ph = st.phrases[(size_t) std::min (e.phrase, (int) st.phrases.size() - 1)];
    const int n = (int) std::strlen (ph.rhythm);
    g.setFont (champin::serif (26.0f)); g.setColour (pal.ink);
    g.drawText (juce::String::fromUTF8 (ph.name), 18, 10, 400, 30, juce::Justification::centredLeft);
    g.setFont (champin::ui (12.0f, true)); g.setColour (pal.ink.withAlpha (0.6f));
    g.drawText (juce::String::fromUTF8 (champin::tr ({ st.ca, st.es, st.en }, proc.lang).toRawUTF8()).toUpperCase(), (int) b.getRight() - 240, 16, 222, 20, juce::Justification::centredRight);
    auto row = b.reduced (18, 0).withTrimmedTop (52).withTrimmedBottom (18);
    const float cw = row.getWidth() / (float) n;
    for (int i = 0; i < n; ++i)
    {
        auto c = juce::Rectangle<float> (row.getX() + i * cw, row.getY(), cw, row.getHeight()).reduced (3, 0);
        const char ch = ph.rhythm[i]; const bool now = i == e.currentStep && e.chord.root >= 0;
        g.setColour (pal.ink.withAlpha (i % 4 == 0 ? 0.10f : 0.05f)); g.fillRoundedRectangle (c, 6);
        float h = ch == 'X' ? 1.0f : ch == 'x' ? 0.7f : ch == 'o' ? 0.35f : ch == '-' ? 0.12f : 0.0f;
        if (h > 0)
        {
            auto bar = c.withTrimmedTop (c.getHeight() * (1 - h));
            g.setColour (ch == '-' ? pal.ink.withAlpha (0.35f) : (now ? pal.accent2 : pal.ink)); g.fillRoundedRectangle (bar, 6);
        }
        if (now) { g.setColour (pal.accent2); g.drawRoundedRectangle (c, 6, 2.5f); }
    }
}

void DragMidi::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (1);
    g.setColour (hover ? pal.ink : pal.ink.withAlpha (0.9f)); g.fillRoundedRectangle (b, b.getHeight() * 0.5f);
    // icona: tres notes que surten
    auto ic = b.removeFromLeft (b.getHeight()).reduced (12);
    g.setColour (pal.bg);
    for (int i = 0; i < 3; ++i) g.fillRoundedRectangle (ic.getX() + i * ic.getWidth() / 3.0f, ic.getY() + (2 - i) * ic.getHeight() / 4.0f, ic.getWidth() / 3.6f, ic.getHeight() / 4.0f, 2);
    g.setFont (champin::ui (13.5f, true)); g.drawText (label, b.reduced (4, 0), juce::Justification::centredLeft);
}
void DragMidi::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6 || proc.engine.chord.root < 0) return;
    dragging = true;
    auto f = proc.writePhraseMidi();
    if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this))
        c->performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; });
    else dragging = false;
}

// ------------------------------------------------------------------ editor
TracaEditor::TracaEditor (TracaProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    champin::Fonts::get().load (BinaryData::DMSerifDisplayRegular_ttf, BinaryData::DMSerifDisplayRegular_ttfSize, BinaryData::FiraSansRegular_ttf, BinaryData::FiraSansRegular_ttfSize,
                                BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
    setLookAndFeel (&look);
    addAndMakeVisible (header); addAndMakeVisible (steps); addAndMakeVisible (drag); addAndMakeVisible (latchBtn); addAndMakeVisible (moreBtn);
    header.ab.setVisible (false);   // en un sinte no hi ha original per comparar
    header.onLanguage = [this] (champin::Lang l) { proc.lang = l; refreshTexts(); if (showMore) buildDetail(); resized(); repaint(); };
    header.presets.onChange = [this] { int i = header.presets.getSelectedId() - 1; if (i >= 0 && i != proc.getCurrentProgram()) proc.setCurrentProgram (i); };
    for (int i = 0; i < (int) styles().size(); ++i)
    { auto* b = styleBtn.add (new juce::TextButton()); b->setRadioGroupId (501); b->setClickingTogglesState (true);
      b->onClick = [this, i] { proc.setParam ("style", (float) i); }; addAndMakeVisible (b); }
    for (int i = 0; i < 12; ++i)
    { auto* b = phraseBtn.add (new juce::TextButton()); b->setRadioGroupId (502); b->setClickingTogglesState (true);
      b->onClick = [this, i] { proc.lastPhraseParam = -1; proc.setParam ("phrase", (float) i); }; addAndMakeVisible (b); }
    for (int i = 0; i < 3; ++i)
    { auto* b = energyBtn.add (new juce::TextButton()); b->setRadioGroupId (503); b->setClickingTogglesState (true);
      b->onClick = [this, i] { proc.setParam ("energy", (float) i); }; addAndMakeVisible (b); }
    latchBtn.setButtonText ("Latch"); latchBtn.setClickingTogglesState (true);
    latchAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "latch", latchBtn);
    moreBtn.onClick = [this] { showMore = ! showMore; if (showMore) buildDetail(); else { sAtt.clear(); cAtt.clear(); detail.clear(); groupBtn.clear(); } refreshTexts(); resized(); repaint(); };
    static const char* mid[4] = { "cos", "brillo", "moviment", "espai" };
    for (int i = 0; i < 4; ++i)
    { macro[i].setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); macro[i].setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
      addAndMakeVisible (macro[i]); macroAtt[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, mid[i], macro[i]); }
    swing.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); swing.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (swing); swingAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "swing", swing);
    header.setLanguage (proc.lang); refreshTexts();
    setSize (980, 640); startTimerHz (30);
}
TracaEditor::~TracaEditor() { setLookAndFeel (nullptr); }

void TracaEditor::refreshTexts()
{
    auto L = proc.lang;
    header.setSubtitle (tr (txt::subtitle, L));
    for (int i = 0; i < styleBtn.size(); ++i) { auto& s = styles()[(size_t) i]; styleBtn[i]->setButtonText (tr ({ s.ca, s.es, s.en }, L)); }
    for (int i = 0; i < 3; ++i) energyBtn[i]->setButtonText (tr (txt::energy[i], L));
    moreBtn.setButtonText (tr (showMore ? txt::less : txt::more, L));
    drag.label = tr (txt::drag, L); drag.setTooltip (tr (txt::dragTip, L)); drag.repaint();
    header.presets.clear (juce::dontSendNotification);
    for (int i = 0; i < proc.getNumPrograms(); ++i) header.presets.addItem (proc.getProgramName (i), i + 1);
    header.presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    shownStyle = -1;
}

void TracaEditor::buildDetail()
{
    sAtt.clear(); cAtt.clear(); detail.clear(); detailLabels.clear(); groupBtn.clear();
    for (int i = 0; i < kNumGroups; ++i)
    { auto* b = groupBtn.add (new juce::TextButton (tr (groupNames[i], proc.lang))); b->setRadioGroupId (504); b->setClickingTogglesState (true);
      b->setToggleState (i == group, juce::dontSendNotification); b->onClick = [this, i] { group = i; buildDetail(); resized(); repaint(); }; addAndMakeVisible (b); }
    for (auto& d : paramDefs())
    {
        if (d.grp != group) continue;
        detailLabels.push_back (tr (d.name, proc.lang));
        if (d.kind == Kind::choice)
        { auto* c = new juce::ComboBox(); int k = 1; for (auto& t : d.choices) c->addItem (tr (t, proc.lang), k++);
          detail.add (c); addAndMakeVisible (c); cAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, d.id, *c)); }
        else
        { auto* s = new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow); s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 86, 16);
          look.styleSlider (*s); s->setDoubleClickReturnValue (true, d.def);
          detail.add (s); addAndMakeVisible (s); sAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, d.id, *s)); }
    }
}

void TracaEditor::paint (juce::Graphics& g)
{
    g.fillAll (pal.bg);
    auto L = proc.lang; auto& e = proc.engine;
    // acord
    auto card = juce::Rectangle<float> (24, 146, 300, 300);
    g.setColour (pal.ink); g.fillRoundedRectangle (card, 18);
    g.setColour (pal.bg);
    if (e.chord.root >= 0) { g.setFont (champin::serif (84.0f)); g.drawText (juce::String (e.chordText), card.withTrimmedBottom (110).toNearestInt(), juce::Justification::centred); }
    else { g.setFont (champin::serif (30.0f)); g.drawText (tr (txt::play, L), card.withTrimmedBottom (110).toNearestInt(), juce::Justification::centred); }
    g.setFont (champin::ui (12.5f)); g.setColour (pal.bg.withAlpha (0.75f));
    g.drawFittedText (tr (txt::hint, L), card.reduced (22).removeFromBottom (64).toNearestInt(), juce::Justification::centredLeft, 3);
    if (! showMore)
    {
        g.setFont (champin::ui (11.0f, true)); g.setColour (pal.ink.withAlpha (0.6f));
        g.drawText (tr (txt::phrases, L), 344, 306, 200, 14, juce::Justification::centredLeft);
        for (int i = 0; i < 4; ++i)
        { auto r = macro[i].getBounds(); g.setFont (champin::ui (14.5f, true)); g.setColour (pal.ink);
          g.drawText (tr (txt::macro[i], L), r.getX() - 20, r.getBottom() + 2, r.getWidth() + 40, 18, juce::Justification::centred); }
        auto r = swing.getBounds(); g.setFont (champin::ui (12.0f)); g.setColour (pal.ink.withAlpha (0.65f));
        g.drawText (tr (txt::swing, L), r.getX() - 20, r.getBottom() + 2, r.getWidth() + 40, 16, juce::Justification::centred);
    }
    else
    {
        g.setFont (champin::ui (12.0f)); g.setColour (pal.ink.withAlpha (0.65f));
        for (int i = 0; i < detail.size(); ++i) { auto r = detail[i]->getBounds(); g.drawText (detailLabels[(size_t) i], r.getX() - 10, r.getY() - 18, r.getWidth() + 20, 16, juce::Justification::centred); }
    }
}

void TracaEditor::resized()
{
    header.setBounds (0, 0, getWidth(), 84);
    int x = 24; for (auto* b : styleBtn) { int w = 118; b->setBounds (x, 100, w, 30); x += w + 6; }
    moreBtn.setBounds (getWidth() - 24 - 76, 100, 76, 30);
    steps.setBounds (344, 146, getWidth() - 368, 150);
    drag.setBounds (24, 470, 300, 46);
    latchBtn.setBounds (24, 530, 92, 30);
    for (int i = 0; i < 3; ++i) energyBtn[i]->setBounds (126 + i * 66, 530, 62, 30);
    for (auto* b : phraseBtn) b->setVisible (! showMore);
    for (auto& m : macro) m.setVisible (! showMore); swing.setVisible (! showMore);
    if (! showMore)
    {
        const int pw = (getWidth() - 368 - 5 * 8) / 6;
        for (int i = 0; i < 12; ++i) phraseBtn[i]->setBounds (344 + (i % 6) * (pw + 8), 326 + (i / 6) * 40, pw, 34);
        const int kw = 96, y0 = 430; int area = getWidth() - 368 - 80;
        for (int i = 0; i < 4; ++i) macro[i].setBounds (344 + i * (area / 4) + (area / 4 - kw) / 2, y0, kw, kw);
        swing.setBounds (getWidth() - 24 - 64, y0 + 20, 60, 60);
    }
    else
    {
        int gx = 344; for (auto* b : groupBtn) { b->setBounds (gx, 314, 112, 28); gx += 118; }
        int cx = 344, cy = 372; const int cw = 87, ch = 112;
        for (auto* c : detail)
        {
            if (cx + cw > getWidth() - 24) { cx = 344; cy += ch; }
            if (dynamic_cast<juce::Slider*> (c)) c->setBounds (cx + 4, cy, cw - 8, 86); else c->setBounds (cx + 1, cy + 28, cw - 2, 28);
            cx += cw;
        }
    }
}

void TracaEditor::timerCallback()
{
    auto& e = proc.engine;
    // la frase triada per tecla o pad es reflecteix al paràmetre
    const int pv = (int) proc.apvts.getRawParameterValue ("phrase")->load();
    if (e.phrase != pv) { proc.lastPhraseParam = e.phrase; proc.setParam ("phrase", (float) e.phrase); }
    if (e.style != shownStyle || e.phrase != shownPhrase)
    {
        shownStyle = e.style; shownPhrase = e.phrase;
        const auto& st = styles()[(size_t) e.style];
        for (int i = 0; i < 12; ++i) { bool has = i < (int) st.phrases.size(); phraseBtn[i]->setButtonText (has ? juce::String::fromUTF8 (st.phrases[(size_t) i].name) : ""); phraseBtn[i]->setEnabled (has);
                                        phraseBtn[i]->setToggleState (i == e.phrase, juce::dontSendNotification); }
        for (int i = 0; i < styleBtn.size(); ++i) styleBtn[i]->setToggleState (i == e.style, juce::dontSendNotification);
    }
    const int en = (int) proc.apvts.getRawParameterValue ("energy")->load();
    for (int i = 0; i < 3; ++i) energyBtn[i]->setToggleState (i == en, juce::dontSendNotification);
    if (header.presets.getSelectedId() != proc.getCurrentProgram() + 1) header.presets.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    steps.repaint(); repaint (24, 146, 300, 300);
}

juce::AudioProcessorEditor* TracaProcessor::createEditor() { return new TracaCardEditor (*this); }
