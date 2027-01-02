#include "PluginEditor.h"
using mc::T;

namespace col
{
const juce::Colour bg      { 0xffffe14d };
const juce::Colour panel   { 0xfffff4b8 };
const juce::Colour border  { 0x2e000000 };
const juce::Colour grid    { 0x2e000000 };
const juce::Colour text    { 0xff151515 };
const juce::Colour dim     { 0xff625d45 };
const juce::Colour faint   { 0xff4c4836 };
const juce::Colour accent  { 0xff151515 };
const juce::Colour ref     { 0xffd9261c };
const juce::Colour good    { 0xff14854a };
const juce::Colour warn    { 0xffa85f00 };
const juce::Colour bad     { 0xffcf2a22 };
const juce::Colour pending { 0xff8a8468 };
const juce::Colour graph   { 0xfffffdf0 };      // fons de gràfiques i fitxes: clar, perquè les línies i el text negres es llegeixin
const juce::Colour track   { 0xffe9dfa6 };      // fons de les barres
}

static juce::Colour statusColour (mc::Status s)
{
    switch (s) { case mc::Good: return col::good; case mc::Warn: return col::warn; case mc::Bad: return col::bad; default: return col::pending; }
}
static juce::String U (const std::string& s) { return juce::String::fromUTF8 (s.c_str()); }
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
static juce::Font F (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}
static juce::String dbStr (float v, int dec = 1, const char* unit = "")
{
    if (v <= mc::kSilence + 1) return "--";
    return (dec == 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, dec)) + U (unit);
}

struct Preset { const char* name; float lufs, ceiling; };
static const Preset kPresets[] = {
    { "Personalizado", 0, 0 },
    { "Pop / electrónica  (-9)", -9.0f, -1.0f },
    { "Club / EDM  (-7)", -7.0f, -1.0f },
    { "Pop-rock  (-10)", -10.0f, -1.0f },
    { "Balada / acústico  (-12)", -12.0f, -1.0f },
    { "Streaming  (-14)", -14.0f, -1.0f },
    { "Apple Music  (-16)", -16.0f, -1.0f },
};
static constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));

//==============================================================================
MasterCheckLookAndFeel::MasterCheckLookAndFeel() : champin::Look (champin::palettes::master())
{
    setColour (juce::ResizableWindow::backgroundColourId, col::bg);
    setColour (juce::TextButton::buttonColourId, col::graph);
    setColour (juce::TextButton::buttonOnColourId, col::accent.darker (0.4f));
    setColour (juce::TextButton::textColourOffId, col::text);
    setColour (juce::TextButton::textColourOnId, col::text);
    setColour (juce::ComboBox::backgroundColourId, col::graph);
    setColour (juce::ComboBox::outlineColourId, col::border);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::arrowColourId, col::dim);
    setColour (juce::PopupMenu::backgroundColourId, col::graph);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::accent.darker (0.5f));
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::Slider::backgroundColourId, col::graph);
    setColour (juce::Slider::trackColourId, col::accent.withAlpha (0.35f));
    setColour (juce::Slider::textBoxTextColourId, col::text);
    setColour (juce::Slider::textBoxOutlineColourId, col::border);
    setColour (juce::ToggleButton::textColourId, col::dim);
    setColour (juce::ToggleButton::tickColourId, col::accent);
    setColour (juce::ToggleButton::tickDisabledColourId, col::faint);
}
juce::Font MasterCheckLookAndFeel::getTextButtonFont (juce::TextButton&, int) { return F (12.5f); }
juce::Font MasterCheckLookAndFeel::getComboBoxFont (juce::ComboBox&) { return F (13.0f); }
juce::Font MasterCheckLookAndFeel::getPopupMenuFont() { return F (13.5f); }

//==============================================================================
MasterCheckEditor::MasterCheckEditor (MasterCheckProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    presetBox.onChange = [this] { applyPreset (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    auto setupSlider = [this] (juce::Slider& s, double lo, double hi, double step, const char* suffix, std::atomic<float>& target)
    {
        s.setSliderStyle (juce::Slider::LinearBar);
        s.setRange (lo, hi, step);
        s.setTextValueSuffix (U (suffix));
        s.setColour (juce::Slider::textBoxTextColourId, col::text);
        s.setColour (juce::Slider::trackColourId, col::track);
        s.setColour (juce::Slider::backgroundColourId, col::graph);
        s.setValue (target.load(), juce::dontSendNotification);
        s.onValueChange = [this, &s, &target]
        {
            target = (float) s.getValue();
            proc.presetIndex = 0;
            presetBox.setSelectedId (1, juce::dontSendNotification);
        };
        addAndMakeVisible (s);
    };
    setupSlider (lufsSlider, -20.0, -5.0, 0.5, " LUFS obj.", proc.targetLufs);
    setupSlider (ceilSlider, -3.0, 0.0, 0.1, " dBTP techo", proc.targetCeiling);

    resetBtn.setButtonText ("Reset");
    resetBtn.onClick = [this] { proc.requestReset(); };
    addAndMakeVisible (resetBtn);

    autoResetBtn.setToggleState (proc.autoReset.load(), juce::dontSendNotification);
    autoResetBtn.onClick = [this] { proc.autoReset = autoResetBtn.getToggleState(); };
    addAndMakeVisible (autoResetBtn);

    refBox.onChange = [this]
    {
        const int id = refBox.getSelectedId();
        if (id >= 1) proc.selectReference (id - 2);
    };
    addAndMakeVisible (refBox);

    loadRefBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> (U (T ("Elige uno o varios temas de referencia")), juce::File(),
                                                       "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.m4a;*.caf;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::canSelectMultipleItems,
                              [this] (const juce::FileChooser& fc)
                              {
                                  juce::Array<juce::File> files;
                                  for (auto& f : fc.getResults()) if (f.existsAsFile()) files.add (f);
                                  if (files.size() == 1) proc.loadReferenceFiles (files, {});
                                  else if (files.size() > 1) askProfileName (files);
                              });
    };
    addAndMakeVisible (loadRefBtn);

    captureRefBtn.onClick = [this] { proc.captureReferenceFromLive(); };
    addAndMakeVisible (captureRefBtn);

    clearRefBtn.setButtonText (U ("✕"));
    clearRefBtn.onClick = [this]
    {
        const auto r = proc.getReference();
        if (! r.valid) return;
        juce::Component::SafePointer<MasterCheckEditor> safe (this);
        juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                          .withIconType (juce::MessageBoxIconType::QuestionIcon)
                                          .withTitle (U (T ("Borrar referencia")))
                                          .withMessage (U (T ("¿Borrar «")) + U (r.name) + U (T ("» de tu biblioteca?")))
                                          .withButton (U (T ("Borrar")))
                                          .withButton (U (T ("Cancelar")))
                                          .withAssociatedComponent (this),
                                      [safe] (int result) { if (safe != nullptr && result == 1) safe->proc.removeSelectedReference(); });
    };
    addAndMakeVisible (clearRefBtn);

    auto setupMon = [this] (juce::TextButton& b, const char* text, const char* tip, int mode)
    {
        b.setButtonText (U (text));
        b.setTooltip (U (tip));
        b.setColour (juce::TextButton::buttonOnColourId, col::bad.darker (0.3f));
        b.onClick = [this, mode] { setMonitor (proc.monitorMode.load() == mode ? 0 : mode); };
        addAndMakeVisible (b);
    };
    setupMon (monoBtn, "Mono", "Escuchar en mono (L+R)", 1);
    setupMon (sideBtn, "Side", "Escuchar solo la diferencia L-R: lo que desaparece en mono", 2);
    setupMon (lowBtn, "Graves", "Escuchar solo por debajo de 150 Hz", 3);
    setMonitor (proc.monitorMode.load());

    overlay.onClose = [this] { overlay.setVisible (false); };
    addChildComponent (overlay);

    setSize (1240, 780);
    refreshTexts();
    timerCallback();
    startTimerHz (30);
}

MasterCheckEditor::~MasterCheckEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

// posa tots els textos dels controls en l'idioma triat a la portada
void MasterCheckEditor::refreshTexts()
{
    shownLang = mc::uiLanguage = juce::jlimit (0, 2, proc.uiLang.load());
    const int id = presetBox.getSelectedId() > 0 ? presetBox.getSelectedId() : proc.presetIndex.load() + 1;
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < kNumPresets; ++i) presetBox.addItem (U (T (kPresets[i].name)), i + 1);
    presetBox.setSelectedId (id, juce::dontSendNotification);
    lufsSlider.setTextValueSuffix (U (T (" LUFS obj.")));
    ceilSlider.setTextValueSuffix (U (T (" dBTP techo")));
    autoResetBtn.setButtonText (U (T ("Reset al dar Play")));
    refBox.setTooltip (U (T ("Referencias guardadas (comunes a todos tus proyectos)")));
    loadRefBtn.setButtonText (U (T ("Cargar…")));
    loadRefBtn.setTooltip (U (T ("Analiza uno o varios temas. Varios = perfil de estilo promediado")));
    captureRefBtn.setButtonText (U (T ("Capturar")));
    captureRefBtn.setTooltip (U (T ("Guarda lo medido ahora como referencia (p. ej. para comparar dos versiones)")));
    clearRefBtn.setTooltip (U (T ("Borrar esta referencia de la biblioteca")));
    monoBtn.setTooltip (U (T ("Escuchar en mono (L+R)")));
    sideBtn.setTooltip (U (T ("Escuchar solo la diferencia L-R: lo que desaparece en mono")));
    lowBtn.setButtonText (U (T ("Graves")));
    lowBtn.setTooltip (U (T ("Escuchar solo por debajo de 150 Hz")));
    overlay.refreshTexts();
    rebuildRefBox();
}

void AdviceOverlay::refreshTexts() { closeBtn.setButtonText (U (T ("Cerrar"))); }

void MasterCheckEditor::setMonitor (int mode)
{
    proc.monitorMode = mode;
    monoBtn.setToggleState (mode == 1, juce::dontSendNotification);
    sideBtn.setToggleState (mode == 2, juce::dontSendNotification);
    lowBtn.setToggleState (mode == 3, juce::dontSendNotification);
}

void MasterCheckEditor::rebuildRefBox()
{
    refBox.clear (juce::dontSendNotification);
    refBox.addItem (U (T ("Sin referencia (guía genérica)")), 1);
    const auto names = proc.getLibraryNames();
    if (! names.isEmpty()) refBox.addSeparator();
    for (int i = 0; i < names.size(); ++i) refBox.addItem (names[i], i + 2);
    refBox.setSelectedId (proc.getSelectedReference() + 2, juce::dontSendNotification);
}

void MasterCheckEditor::askProfileName (juce::Array<juce::File> files)
{
    nameDialog = std::make_unique<juce::AlertWindow> (U (T ("Perfil de estilo")),
                                                      U (T ("Vas a crear una referencia promediando ")) + juce::String (files.size())
                                                          + U (T (" temas. ¿Cómo la llamamos?")),
                                                      juce::MessageBoxIconType::NoIcon, this);
    nameDialog->addTextEditor ("name", U (T ("Mi perfil")), U (T ("Nombre")));
    nameDialog->addButton (U (T ("Crear")), 1, juce::KeyPress (juce::KeyPress::returnKey));
    nameDialog->addButton (U (T ("Cancelar")), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<MasterCheckEditor> safe (this);
    nameDialog->enterModalState (true, juce::ModalCallbackFunction::create ([safe, files] (int result)
    {
        if (safe == nullptr || safe->nameDialog == nullptr) return;
        auto name = safe->nameDialog->getTextEditorContents ("name").trim();
        if (name.isEmpty()) name = U (T ("Perfil"));
        if (result == 1) safe->proc.loadReferenceFiles (files, name);
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->nameDialog.reset(); });
    }), false);
}

void MasterCheckEditor::applyPreset (int idx)
{
    proc.presetIndex = idx;
    if (idx <= 0 || idx >= kNumPresets) return;
    proc.targetLufs = kPresets[idx].lufs;
    proc.targetCeiling = kPresets[idx].ceiling;
    lufsSlider.setValue (kPresets[idx].lufs, juce::dontSendNotification);
    ceilSlider.setValue (kPresets[idx].ceiling, juce::dontSendNotification);
}

void MasterCheckEditor::timerCallback()
{
    if (proc.uiLang.load() != shownLang) refreshTexts();
    mc::uiLanguage = shownLang;          // hi pot haver més d'un Master Check obert
    proc.getSnapshot (res);
    ref = proc.getReference();
    ev = mc::evaluate (res, ref, proc.getTargets());

    for (int c = 0; c < 2; ++c)
    {
        const float v = res.truePeakLive[c];
        tpDisp[c] = v > tpDisp[c] ? v : juce::jmax (v, tpDisp[c] - 1.2f);
        if (v >= tpHold[c] || tpHoldAge[c] > 60) { tpHold[c] = v; tpHoldAge[c] = 0; }
        else ++tpHoldAge[c];
    }
    clearRefBtn.setEnabled (ref.valid);
    if (proc.libraryVersion.load() != lastLibVersion) { lastLibVersion = proc.libraryVersion.load(); rebuildRefBox(); }
    if (monoBtn.getToggleState() != (proc.monitorMode.load() == 1) || sideBtn.getToggleState() != (proc.monitorMode.load() == 2)
        || lowBtn.getToggleState() != (proc.monitorMode.load() == 3))
        setMonitor (proc.monitorMode.load());
    if (overlay.isVisible()) overlay.setEvaluation (ev);
    repaint();
}

void MasterCheckEditor::resized()
{
    rHeader  = { 0, 0, 1240, 56 };
    rLoud    = { 12, 64, 300, 340 };
    rTonal   = { 322, 64, 600, 340 };
    rStereo  = { 932, 64, 296, 340 };
    rHist    = { 12, 414, 420, 354 };
    rChecks  = { 442, 414, 530, 354 };
    rVerdict = { 982, 414, 246, 354 };

    presetBox.setBounds (300, 15, 210, 26);
    lufsSlider.setBounds (520, 15, 160, 26);
    ceilSlider.setBounds (690, 15, 160, 26);
    resetBtn.setBounds (960, 15, 70, 26);
    autoResetBtn.setBounds (1040, 15, 188, 26);

    const int ty = rTonal.getY() + 6;
    clearRefBtn.setBounds (rTonal.getRight() - 36, ty, 28, 22);
    captureRefBtn.setBounds (rTonal.getRight() - 108, ty, 68, 22);
    loadRefBtn.setBounds (rTonal.getRight() - 178, ty, 66, 22);
    refBox.setBounds (rTonal.getX() + 116, ty, rTonal.getWidth() - 116 - 184, 22);

    const int sy = rStereo.getY() + 6;
    lowBtn.setBounds (rStereo.getRight() - 62, sy, 54, 22);
    sideBtn.setBounds (rStereo.getRight() - 108, sy, 44, 22);
    monoBtn.setBounds (rStereo.getRight() - 156, sy, 46, 22);

    overlay.setBounds (getLocalBounds());
}

int MasterCheckEditor::checkIndexAt (juce::Point<int> p) const
{
    auto in = rChecks.reduced (12).withTrimmedTop (24);
    if (! in.contains (p) || ev.checks.empty()) return -1;
    const int rowH = (int) (in.getHeight() / (float) ev.checks.size());
    const int i = (p.y - in.getY()) / juce::jmax (1, rowH);
    return i < (int) ev.checks.size() ? i : -1;
}

void MasterCheckEditor::openAdvice (int checkIndex)
{
    overlay.setEvaluation (ev);
    overlay.setVisible (true);
    overlay.toFront (false);
    if (checkIndex >= 0) overlay.scrollToCheck (checkIndex);
}

void MasterCheckEditor::mouseUp (const juce::MouseEvent& e)
{
    if (verdictBox.contains (e.getPosition())) { openAdvice(); return; }
    const int i = checkIndexAt (e.getPosition());
    if (i >= 0) openAdvice (i);
}

void MasterCheckEditor::mouseExit (const juce::MouseEvent&) { hoverPos = { -1, -1 }; }

void MasterCheckEditor::mouseMove (const juce::MouseEvent& e)
{
    hoverPos = histGraph.contains (e.getPosition()) ? e.getPosition() : juce::Point<int> { -1, -1 };
    const bool hot = verdictBox.contains (e.getPosition()) || checkIndexAt (e.getPosition()) >= 0;
    setMouseCursor (hot ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

//==============================================================================
juce::Rectangle<int> MasterCheckEditor::drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
{
    g.setColour (col::panel);
    g.fillRoundedRectangle (r.toFloat(), 8.0f);
    g.setColour (col::border);
    g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 8.0f, 1.0f);
    g.setColour (col::dim);
    g.setFont (F (11.5f, true));
    g.drawText (title, r.getX() + 12, r.getY() + 8, r.getWidth() - 24, 18, juce::Justification::centredLeft);
    return r.reduced (12).withTrimmedTop (24);
}

void MasterCheckEditor::paint (juce::Graphics& g)
{
    mc::uiLanguage = shownLang;
    g.fillAll (col::bg);
    paintHeader (g);
    paintLoudness (g, rLoud);
    paintTonal (g, rTonal);
    paintStereo (g, rStereo);
    paintHistory (g, rHist);
    paintChecks (g, rChecks);
    paintVerdict (g, rVerdict);
}

void MasterCheckEditor::paintHeader (juce::Graphics& g)
{
    g.setColour (col::text);
    g.setFont (F (22.0f, true));
    g.drawText ("MASTER CHECK", 16, 8, 220, 26, juce::Justification::centredLeft);
    g.setColour (col::dim);
    g.setFont (F (11.5f));
    juce::String status;
    if (! proc.hostHasTransport.load()) status = U (T ("Midiendo en continuo"));
    else status = proc.transportPlaying.load() ? U (T ("● Midiendo")) : U (T ("■ En pausa (dale al Play)"));
    g.setColour (proc.transportPlaying.load() ? col::accent : col::dim);
    g.drawText (status, 16, 33, 260, 16, juce::Justification::centredLeft);

    const int mon = proc.monitorMode.load();
    if (mon != 0)
    {
        static const char* names[] = { "", "MONO", "SIDE", "GRAVES" };
        const bool blink = (juce::Time::getMillisecondCounter() / 500) % 2 == 0;
        auto r = juce::Rectangle<float> (860.0f, 44.0f, 0, 0);
        juce::ignoreUnused (r);
        g.setColour (col::bad.withAlpha (blink ? 0.95f : 0.6f));
        g.setFont (F (11.5f, true));
        g.drawText (U (T ("● ESCUCHANDO ")) + U (T (names[mon])) + U (T (" — no es el sonido real")), 300, 42, 560, 14, juce::Justification::centredLeft);
    }
}

void MasterCheckEditor::paintLoudness (juce::Graphics& g, juce::Rectangle<int> r)
{
    auto in = drawPanel (g, r, "LOUDNESS");
    auto meters = in.removeFromRight (46);
    in.removeFromRight (8);

    // Integrada grande
    const auto& ci = ev.checks[0];
    g.setColour (res.integratedValid ? statusColour (ci.status == mc::Pending ? mc::Pending : ci.status) : col::pending);
    if (res.integratedValid && ci.status == mc::Pending) g.setColour (col::text);
    g.setFont (F (46.0f, true));
    g.drawText (dbStr (res.integrated), in.getX(), in.getY() + 2, in.getWidth(), 52, juce::Justification::centredLeft);
    g.setColour (col::dim);
    g.setFont (F (12.0f));
    g.drawText (U (T ("LUFS integrada  ·  objetivo ")) + juce::String (proc.targetLufs.load(), 1),
                in.getX(), in.getY() + 54, in.getWidth(), 16, juce::Justification::centredLeft);

    struct Row { const char* name; juce::String value; juce::Colour c; };
    const float ceil = proc.targetCeiling.load();
    const int mins = (int) (res.measuredSeconds / 60), secs = (int) res.measuredSeconds % 60;
    Row rows[] = {
        { "Short-term", dbStr (res.shortTerm, 1, " LUFS"), col::text },
        { "Momentánea", dbStr (res.momentary, 1, " LUFS"), col::text },
        { "Máx. short-term", dbStr (res.maxShortTerm, 1, " LUFS"), col::text },
        { "True peak máx.", dbStr (res.truePeakMax, 2, " dBTP"), res.truePeakMax > ceil + 0.05f ? col::bad : col::text },
        { "Sample peak máx.", dbStr (res.samplePeakMax, 2, " dBFS"), col::text },
        { "PLR (pico / loudness)", res.integratedValid ? juce::String (res.plr, 1) + " dB" : juce::String ("--"), col::text },
        { "LRA", res.integratedValid ? juce::String (res.lra, 1) + " LU" : juce::String ("--"), col::text },
        { "Tiempo medido", juce::String (mins) + ":" + juce::String (secs).paddedLeft ('0', 2), col::text },
    };
    int y = in.getY() + 82;
    for (auto& row : rows)
    {
        g.setColour (col::dim);
        g.setFont (F (12.5f));
        g.drawText (U (T (row.name)), in.getX(), y, in.getWidth() - 90, 24, juce::Justification::centredLeft);
        g.setColour (row.c);
        g.setFont (F (14.0f, true));
        g.drawText (row.value, in.getX(), y, in.getWidth(), 24, juce::Justification::centredRight);
        g.setColour (col::grid);
        g.drawHorizontalLine (y + 24, (float) in.getX(), (float) in.getRight());
        y += 27;
    }

    // Medidores de true peak L/R
    auto mArea = meters.withTrimmedBottom (14);
    const float lo = -24.0f, hi = 0.0f;
    auto yOf = [&] (float db) { return (float) mArea.getBottom() - (juce::jlimit (lo, hi, db) - lo) / (hi - lo) * (float) mArea.getHeight(); };
    for (int c = 0; c < 2; ++c)
    {
        juce::Rectangle<float> bar ((float) mArea.getX() + 4 + c * 16, (float) mArea.getY(), 12, (float) mArea.getHeight());
        g.setColour (col::track);
        g.fillRoundedRectangle (bar, 2.0f);
        if (tpDisp[c] > lo)
        {
            auto fill = bar.withTop (yOf (tpDisp[c]));
            g.setGradientFill (juce::ColourGradient (col::bad, 0, yOf (0), col::accent, 0, yOf (-12), false));
            g.fillRoundedRectangle (fill, 2.0f);
        }
        if (tpHold[c] > lo)
        {
            g.setColour (tpHold[c] > ceil ? col::bad : col::text);
            g.fillRect (bar.getX(), yOf (tpHold[c]) - 1, bar.getWidth(), 2.0f);
        }
        g.setColour (col::dim);
        g.setFont (F (10.0f));
        g.drawText (c == 0 ? "L" : "R", (int) bar.getX(), mArea.getBottom() + 1, 12, 12, juce::Justification::centred);
    }
    g.setColour (col::ref);
    g.drawHorizontalLine ((int) yOf (ceil), (float) mArea.getX(), (float) mArea.getX() + 36);
    g.setColour (col::faint);
    g.setFont (F (9.0f));
    for (float d : { 0.0f, -6.0f, -12.0f, -18.0f })
        g.drawText (juce::String ((int) d), mArea.getX() + 34, (int) yOf (d) - 6, 14, 12, juce::Justification::centredLeft);
}

void MasterCheckEditor::paintTonal (juce::Graphics& g, juce::Rectangle<int> r)
{
    auto in = drawPanel (g, r, U (T ("BALANCE TONAL")));

    auto macroArea = in.removeFromBottom (56);
    in.removeFromBottom (6);
    auto graph = in.withTrimmedLeft (26).withTrimmedBottom (14);

    const float range = 18.0f;
    auto xOf = [&] (int b) { return (float) graph.getX() + (b + 0.5f) / mc::kNumBands * (float) graph.getWidth(); };
    auto yOf = [&] (float db) { return (float) graph.getCentreY() - juce::jlimit (-range, range, db) / range * (float) graph.getHeight() * 0.5f; };

    g.setColour (col::graph);
    g.fillRect (graph);
    g.setFont (F (9.5f));
    for (float d : { -12.0f, -6.0f, 0.0f, 6.0f, 12.0f })
    {
        g.setColour (d == 0 ? col::border.brighter (0.2f) : col::grid);
        g.drawHorizontalLine ((int) yOf (d), (float) graph.getX(), (float) graph.getRight());
        g.setColour (col::faint);
        g.drawText ((d > 0 ? "+" : "") + juce::String ((int) d), graph.getX() - 26, (int) yOf (d) - 6, 22, 12, juce::Justification::centredRight);
    }
    for (int b = 0; b < mc::kNumBands; b += 3)
    {
        g.setColour (col::grid);
        g.drawVerticalLine ((int) xOf (b), (float) graph.getY(), (float) graph.getBottom());
        g.setColour (col::faint);
        g.drawText (mc::bandLabel (b), (int) xOf (b) - 15, graph.getBottom() + 1, 30, 12, juce::Justification::centred);
    }

    auto makePath = [&] (const float* v)
    {
        juce::Path p;
        for (int b = 0; b < mc::kNumBands; ++b)
        {
            const float x = xOf (b), y = yOf (v[b]);
            if (b == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        return p;
    };

    // guia o referencia
    if (ref.valid)
    {
        g.setColour (col::ref);
        g.strokePath (makePath (ref.bandsDb), juce::PathStrokeType (2.0f));
    }
    else
    {
        float guide[mc::kNumBands];
        mc::guideCurve (guide);
        juce::Path corridor;
        for (int b = 0; b < mc::kNumBands; ++b)
        {
            if (b == 0) corridor.startNewSubPath (xOf (b), yOf (guide[b] + 4)); else corridor.lineTo (xOf (b), yOf (guide[b] + 4));
        }
        for (int b = mc::kNumBands - 1; b >= 0; --b) corridor.lineTo (xOf (b), yOf (guide[b] - 4));
        corridor.closeSubPath();
        g.setColour (col::dim.withAlpha (0.10f));
        g.fillPath (corridor);
        g.setColour (col::dim.withAlpha (0.5f));
        juce::Path gp = makePath (guide), dashed;
        const float dashes[] = { 4.0f, 4.0f };
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, gp, dashes, 2);
        g.fillPath (dashed);
    }

    // en vivo
    if (res.measuredSeconds > 0.5)
    {
        g.setColour (col::text.withAlpha (0.35f));
        g.strokePath (makePath (res.liveBandsDb), juce::PathStrokeType (1.0f));
    }
    // largo plazo
    if (res.spectrumValid)
    {
        auto p = makePath (res.bandsDb);
        juce::Path fill (p);
        fill.lineTo (xOf (mc::kNumBands - 1), (float) graph.getBottom());
        fill.lineTo (xOf (0), (float) graph.getBottom());
        fill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (col::accent.withAlpha (0.28f), 0, (float) graph.getY(), col::accent.withAlpha (0.02f), 0, (float) graph.getBottom(), false));
        g.fillPath (fill);
        g.setColour (col::accent);
        g.strokePath (p, juce::PathStrokeType (2.2f));
    }

    // estado de la carga de referencia
    {
        const int st = proc.refStatus.load();
        juce::String msg;
        juce::Colour c = col::ref;
        if (st == 1) msg = U (T ("Analizando referencia… ")) + juce::String ((int) (proc.refProgress.load() * 100)) + "%";
        else if (st == 2) { msg = U ("Error: ") + proc.refError; c = col::bad; }
        else if (ref.valid) msg = U (ref.name) + U ("  ·  ") + dbStr (ref.integrated, 1, " LUFS") + U ("  ·  PLR ") + juce::String (ref.plr, 1);
        g.setColour (c);
        g.setFont (F (10.5f));
        g.drawText (msg, graph.getX() + 8, graph.getY() + 18, graph.getWidth() - 16, 14, juce::Justification::centredLeft, true);
    }

    // leyenda
    g.setFont (F (10.5f));
    int lx = graph.getX() + 8;
    auto legend = [&] (juce::Colour c, const juce::String& s)
    {
        g.setColour (c); g.fillRect (lx, graph.getY() + 9, 12, 3);
        g.setColour (col::dim); g.drawText (s, lx + 16, graph.getY() + 3, 110, 14, juce::Justification::centredLeft);
        lx += 22 + g.getCurrentFont().getStringWidth (s);
    };
    legend (col::accent, U (T ("Tu máster (promedio)")));
    legend (col::text.withAlpha (0.5f), U (T ("En vivo")));
    legend (ref.valid ? col::ref : col::dim, ref.valid ? U (T ("Referencia")) : U (T ("Guía genérica ±4 dB")));

    // macro bandas
    const int w = macroArea.getWidth() / mc::kNumMacro;
    for (int m = 0; m < mc::kNumMacro; ++m)
    {
        auto cell = juce::Rectangle<int> (macroArea.getX() + m * w, macroArea.getY(), w - 4, macroArea.getHeight());
        g.setColour (col::graph);
        g.fillRoundedRectangle (cell.toFloat(), 5.0f);
        g.setColour (col::dim);
        g.setFont (F (10.5f, true));
        g.drawText (U (T (mc::macroName (m))), cell.getX(), cell.getY() + 4, cell.getWidth(), 14, juce::Justification::centred);
        g.setColour (col::faint);
        g.setFont (F (9.0f));
        g.drawText (mc::macroRange (m), cell.getX(), cell.getY() + 17, cell.getWidth(), 12, juce::Justification::centred);
        if (res.spectrumValid)
        {
            const float d = ev.macroDev[m];
            const float a = std::abs (d);
            juce::Colour c = a <= 2 ? col::good : (a <= 4 ? col::warn : col::bad);
            if (! ev.vsReference) c = a <= 4 ? col::text : col::warn;
            g.setColour (c);
            g.setFont (F (15.0f, true));
            g.drawText ((d >= 0 ? "+" : "") + juce::String (d, 1), cell.getX(), cell.getY() + 30, cell.getWidth(), 20, juce::Justification::centred);
        }
    }
}

void MasterCheckEditor::paintStereo (juce::Graphics& g, juce::Rectangle<int> r)
{
    auto in = drawPanel (g, r, U (T ("ESTÉREO Y MONO")));

    // goniometro
    auto gon = in.removeFromTop (112).withSizeKeepingCentre (112, 112).toFloat();
    g.setColour (col::graph);
    g.fillEllipse (gon);
    g.setColour (col::grid);
    g.drawLine (gon.getCentreX(), gon.getY(), gon.getCentreX(), gon.getBottom());
    g.drawLine (gon.getX(), gon.getCentreY(), gon.getRight(), gon.getCentreY());
    g.drawLine (gon.getX() + gon.getWidth() * 0.146f, gon.getY() + gon.getHeight() * 0.146f, gon.getRight() - gon.getWidth() * 0.146f, gon.getBottom() - gon.getHeight() * 0.146f);
    g.drawLine (gon.getRight() - gon.getWidth() * 0.146f, gon.getY() + gon.getHeight() * 0.146f, gon.getX() + gon.getWidth() * 0.146f, gon.getBottom() - gon.getHeight() * 0.146f);
    g.setColour (col::faint);
    g.setFont (F (9.0f));
    g.drawText ("M", (int) gon.getCentreX() - 6, (int) gon.getY() + 2, 12, 10, juce::Justification::centred);
    g.drawText ("L", (int) gon.getX() + 14, (int) gon.getY() + 12, 12, 10, juce::Justification::centred);
    g.drawText ("R", (int) gon.getRight() - 26, (int) gon.getY() + 12, 12, 10, juce::Justification::centred);
    {
        float peak = 0.05f;
        for (int i = 0; i < mc::kGonioLen; ++i) peak = juce::jmax (peak, std::abs (res.gonioL[(size_t) i]), std::abs (res.gonioR[(size_t) i]));
        const float scale = gon.getWidth() * 0.5f * 0.85f / (peak * 1.4142f);
        g.setColour (col::accent.withAlpha (0.55f));
        for (int i = 0; i < mc::kGonioLen; ++i)
        {
            const float l = res.gonioL[(size_t) i], rr = res.gonioR[(size_t) i];
            const float x = gon.getCentreX() + (rr - l) * 0.7071f * scale;
            const float y = gon.getCentreY() - (l + rr) * 0.7071f * scale;
            g.fillRect (x, y, 1.3f, 1.3f);
        }
    }

    // correlacion
    in.removeFromTop (8);
    auto corrRow = in.removeFromTop (34);
    {
        g.setColour (col::dim);
        g.setFont (F (11.0f));
        g.drawText (U (T ("Correlación")), corrRow.getX(), corrRow.getY(), 100, 14, juce::Justification::centredLeft);
        g.setColour (col::text);
        g.setFont (F (11.0f, true));
        g.drawText (juce::String (res.corrLive, 2), corrRow.getRight() - 60, corrRow.getY(), 60, 14, juce::Justification::centredRight);
        auto bar = corrRow.withTrimmedTop (18).withHeight (10).toFloat();
        g.setGradientFill (juce::ColourGradient (col::bad.withAlpha (0.6f), bar.getX(), 0, col::good.withAlpha (0.6f), bar.getRight(), 0, false));
        g.fillRoundedRectangle (bar, 3.0f);
        g.setColour (col::bg.withAlpha (0.6f));
        g.drawVerticalLine ((int) bar.getCentreX(), bar.getY(), bar.getBottom());
        auto xOf = [&] (float c) { return bar.getX() + (juce::jlimit (-1.0f, 1.0f, c) + 1.0f) * 0.5f * bar.getWidth(); };
        if (res.measuredSeconds > 1)
        {
            g.setColour (col::text.withAlpha (0.6f));
            g.fillRect (xOf (res.corrLong) - 1, bar.getY() - 2, 2.0f, bar.getHeight() + 4);
        }
        g.setColour (col::text);
        g.fillEllipse (xOf (res.corrLive) - 5, bar.getCentreY() - 5, 10, 10);
    }

    // ancho por banda
    in.removeFromTop (6);
    g.setColour (col::dim);
    g.setFont (F (11.0f));
    g.drawText (U (T ("Anchura por banda (side)")), in.getX(), in.getY(), in.getWidth(), 14, juce::Justification::centredLeft);
    in.removeFromTop (17);
    const int rowH = 14;
    for (int m = 0; m < mc::kNumMacro; ++m)
    {
        auto row = in.removeFromTop (rowH);
        g.setColour (col::faint);
        g.setFont (F (10.0f));
        g.drawText (U (T (mc::macroName (m))), row.getX(), row.getY(), 70, rowH, juce::Justification::centredLeft);
        auto bar = row.withTrimmedLeft (72).withTrimmedRight (40).withSizeKeepingCentre (row.getWidth() - 112, 6).toFloat();
        g.setColour (col::track);
        g.fillRoundedRectangle (bar, 2.0f);
        const float w = res.spectrumValid ? res.widthMacro[m] : 0.0f;
        juce::Colour c = col::accent;
        if (m <= 1 && w > 0.15f) c = col::warn;
        if (m <= 1 && w > 0.30f) c = col::bad;
        if (res.spectrumValid && res.monoLossMacro[m] < -6.0f) c = col::bad;
        g.setColour (c);
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, w / 0.6f)), 2.0f);
        if (ref.valid)
        {
            g.setColour (col::ref);
            g.fillRect (bar.getX() + bar.getWidth() * juce::jlimit (0.0f, 1.0f, ref.widthMacro[m] / 0.6f) - 1, bar.getY() - 3, 2.0f, bar.getHeight() + 6);
        }
        g.setColour (col::dim);
        g.drawText (res.spectrumValid ? juce::String ((int) std::round (w * 100)) + "%" : juce::String ("--"),
                    row.getRight() - 38, row.getY(), 38, rowH, juce::Justification::centredRight);
    }
    in.removeFromTop (4);
    g.setColour (col::dim);
    g.setFont (F (10.5f));
    g.drawText (U (T ("Graves <150 Hz: corr ")) + juce::String (res.corrLowLong, 2) + U ("  ·  side ") + dbStr (res.sideLowDb, 0, " dB"),
                in.getX(), in.getY(), in.getWidth(), 14, juce::Justification::centredLeft);
}

void MasterCheckEditor::paintHistory (juce::Graphics& g, juce::Rectangle<int> r)
{
    auto in = drawPanel (g, r, U (T ("LÍNEA DE TIEMPO")));
    const int laneH = 11, nLanes = 5;
    auto lanes = in.removeFromBottom (nLanes * laneH + 2);
    in.removeFromBottom (4);
    auto graph = in.withTrimmedLeft (40).withTrimmedBottom (14);
    histGraph = graph.withBottom (lanes.getBottom());
    lanes = lanes.withTrimmedLeft (40);

    const float lo = -30.0f, hi = -3.0f;
    auto yOf = [&] (float v) { return (float) graph.getBottom() - (juce::jlimit (lo, hi, v) - lo) / (hi - lo) * (float) graph.getHeight(); };

    g.setColour (col::graph);
    g.fillRect (graph);
    g.setFont (F (9.5f));
    for (float d : { -27.0f, -21.0f, -15.0f, -9.0f, -3.0f })
    {
        g.setColour (col::grid);
        g.drawHorizontalLine ((int) yOf (d), (float) graph.getX(), (float) graph.getRight());
        g.setColour (col::faint);
        g.drawText (juce::String ((int) d), graph.getX() - 26, (int) yOf (d) - 6, 22, 12, juce::Justification::centredRight);
    }
    // objetivo
    {
        juce::Path t, dashed;
        t.startNewSubPath ((float) graph.getX(), yOf (proc.targetLufs.load()));
        t.lineTo ((float) graph.getRight(), yOf (proc.targetLufs.load()));
        const float dashes[] = { 5.0f, 4.0f };
        juce::PathStrokeType (1.2f).createDashedStroke (dashed, t, dashes, 2);
        g.setColour (col::ref.withAlpha (0.8f));
        g.fillPath (dashed);
    }

    // carriles de eventos
    static const char* laneNames[nLanes] = { "Clip", "Picos", "Fase", "Eses", "Cortes" };
    const juce::Colour laneCols[nLanes] = { col::bad, col::ref, juce::Colour (0xffb07cff), col::warn, col::bad };
    for (int k = 0; k < nLanes; ++k)
    {
        auto lane = juce::Rectangle<int> (lanes.getX(), lanes.getY() + k * laneH, lanes.getWidth(), laneH - 2);
        g.setColour (col::graph);
        g.fillRect (lane);
        g.setColour (col::faint);
        g.setFont (F (9.0f));
        g.drawText (U (T (laneNames[k])), lanes.getX() - 40, lane.getY() - 1, 36, laneH, juce::Justification::centredRight);
    }

    const int n = res.historyCount;
    const float ceil = proc.targetCeiling.load();
    auto at = [&] (int i) { return (size_t) ((res.historyStart + i) % mc::kHistoryLen); };
    if (n > 1)
    {
        juce::Path p;
        const int px = graph.getWidth();
        bool started = false;
        for (int x = 0; x < px; ++x)
        {
            const int a = (int) ((int64_t) x * n / px), b = juce::jmax (a + 1, (int) ((int64_t) (x + 1) * n / px));
            if (a >= n) break;
            float v = mc::kSilence;
            bool ev[nLanes] {};
            for (int i = a; i < b && i < n; ++i)
            {
                const auto k = at (i);
                v = juce::jmax (v, res.history[k]);
                const uint8_t f = res.histFlags[k];
                ev[0] |= (f & 3) != 0;
                ev[1] |= res.histTp[k] > ceil + 0.05f;
                ev[2] |= res.histCorr[k] < 0.0f;
                ev[3] |= res.sibValidBlocks >= 50 && res.histSib[k] > mc::kSilence + 1 && res.histSib[k] > res.sibMedian + 6.0f;
                ev[4] |= (f & 4) != 0;
            }
            const float y = yOf (v);
            if (! started) { p.startNewSubPath ((float) (graph.getX() + x), y); started = true; }
            else p.lineTo ((float) (graph.getX() + x), y);
            for (int k = 0; k < nLanes; ++k)
                if (ev[k])
                {
                    g.setColour (laneCols[k]);
                    g.fillRect (lanes.getX() + x, lanes.getY() + k * laneH, 2, laneH - 2);
                }
        }
        juce::Path fill (p);
        fill.lineTo (p.getCurrentPosition().x, (float) graph.getBottom());
        fill.lineTo ((float) graph.getX(), (float) graph.getBottom());
        fill.closeSubPath();
        g.setColour (col::accent.withAlpha (0.15f));
        g.fillPath (fill);
        g.setColour (col::accent);
        g.strokePath (p, juce::PathStrokeType (1.5f));
    }
    if (res.integratedValid)
    {
        g.setColour (col::text.withAlpha (0.7f));
        g.drawHorizontalLine ((int) yOf (res.integrated), (float) graph.getX(), (float) graph.getRight());
    }
    g.setColour (col::faint);
    g.setFont (F (9.5f));
    const double t0 = res.historyFirstTime, t1 = t0 + n / 10.0;
    g.drawText (U (mc::mmss (t0)), graph.getX(), graph.getBottom() + 1, 40, 12, juce::Justification::centredLeft);
    g.drawText (U (mc::mmss (t1)), graph.getRight() - 40, graph.getBottom() + 1, 40, 12, juce::Justification::centredRight);
    g.drawText (U (T ("short-term  ·  — integrada  ·  - - objetivo  ·  pasa el ratón para ver valores")), graph.getX() + 40, graph.getBottom() + 1, graph.getWidth() - 80, 12, juce::Justification::centred);

    // hover: valores en ese instante
    if (n > 1 && hoverPos.x >= graph.getX() && hoverPos.x < graph.getRight())
    {
        const int x = hoverPos.x - graph.getX();
        const int a = juce::jlimit (0, n - 1, (int) ((int64_t) x * n / graph.getWidth()));
        const int b = juce::jlimit (a + 1, n, (int) ((int64_t) (x + 1) * n / graph.getWidth()));
        float st = mc::kSilence, tp = mc::kSilence, corr = 2.0f, sib = mc::kSilence;
        uint8_t flags = 0;
        for (int i = a; i < b; ++i)
        {
            const auto k = at (i);
            st = juce::jmax (st, res.history[k]); tp = juce::jmax (tp, res.histTp[k]);
            if (res.histCorr[k] < 1.5f) corr = juce::jmin (corr, res.histCorr[k]);
            sib = juce::jmax (sib, res.histSib[k]); flags |= res.histFlags[k];
        }
        g.setColour (col::text.withAlpha (0.5f));
        g.drawVerticalLine (hoverPos.x, (float) graph.getY(), (float) lanes.getBottom());

        juce::StringArray lines;
        lines.add (U (mc::mmss (t0 + a * 0.1)));
        lines.add (U ("Short-term ") + dbStr (st, 1, " LUFS"));
        lines.add (U ("True peak ") + dbStr (tp, 1, " dBTP"));
        if (corr < 1.5f) lines.add (U (T ("Correlación ")) + juce::String (corr, 2));
        if (sib > mc::kSilence + 1 && res.sibValidBlocks >= 50) lines.add (U (T ("Agudos 5-9k ")) + juce::String (sib - res.sibMedian, 1) + U (T (" dB vs media")));
        if (flags & 1) lines.add (U (T ("⚠ Recorte")));
        if (flags & 2) lines.add (U ("⚠ Over > 0 dB"));
        if (flags & 4) lines.add (U (T ("⚠ Corte / clic")));
        const int bw = 150, bh = 6 + lines.size() * 14;
        int bx = hoverPos.x + 10;
        if (bx + bw > graph.getRight()) bx = hoverPos.x - 10 - bw;
        auto box = juce::Rectangle<int> (bx, graph.getY() + 4, bw, bh);
        g.setColour (col::graph);
        g.fillRoundedRectangle (box.toFloat(), 5.0f);
        g.setColour (col::border);
        g.drawRoundedRectangle (box.toFloat(), 5.0f, 1.0f);
        for (int i = 0; i < lines.size(); ++i)
        {
            g.setColour (i == 0 ? col::text : (lines[i].startsWith (U ("⚠")) ? col::bad : col::dim));
            g.setFont (F (i == 0 ? 11.5f : 10.5f, i == 0));
            g.drawText (lines[i], box.getX() + 8, box.getY() + 3 + i * 14, bw - 12, 14, juce::Justification::centredLeft);
        }
    }
}

void MasterCheckEditor::paintChecks (juce::Graphics& g, juce::Rectangle<int> r)
{
    auto in = drawPanel (g, r, U (T ("CHECKLIST DE TEMA ACABADO")));
    const int rowH = (int) (in.getHeight() / (float) ev.checks.size());
    for (auto& c : ev.checks)
    {
        auto row = in.removeFromTop (rowH);
        g.setColour (statusColour (c.status));
        g.fillEllipse ((float) row.getX() + 2, (float) row.getCentreY() - 5, 10, 10);
        g.setColour (col::text);
        g.setFont (F (12.5f, true));
        g.drawText (U (c.name), row.getX() + 20, row.getY(), 160, rowH, juce::Justification::centredLeft);
        g.setFont (F (12.5f));
        g.drawText (U (c.value), row.getX() + 180, row.getY(), 100, rowH, juce::Justification::centredLeft);
        g.setColour (col::dim);
        g.setFont (F (11.5f));
        g.drawText (U (c.note), row.getX() + 284, row.getY(), row.getWidth() - 284, rowH, juce::Justification::centredLeft, true);
        g.setColour (col::grid);
        g.drawHorizontalLine (row.getBottom() - 1, (float) row.getX(), (float) row.getRight());
    }
}

void MasterCheckEditor::paintVerdict (juce::Graphics& g, juce::Rectangle<int> r)
{
    auto in = drawPanel (g, r, U (T ("VEREDICTO")));
    auto box = in.removeFromTop (96).toFloat();
    verdictBox = box.toNearestInt();
    const auto c = statusColour (ev.overall);
    const bool hover = isMouseOver (true) && verdictBox.contains (getMouseXYRelative());
    g.setColour (c.withAlpha (hover ? 0.24f : 0.14f));
    g.fillRoundedRectangle (box, 6.0f);
    g.setColour (c.withAlpha (0.7f));
    g.drawRoundedRectangle (box.reduced (0.5f), 6.0f, 1.2f);
    g.setColour (ev.overall == mc::Pending ? col::text : c);
    g.setFont (F (ev.verdict.size() > 12 ? 19.0f : 24.0f, true));
    g.drawText (U (ev.verdict), verdictBox.withHeight (46), juce::Justification::centredBottom);
    g.setColour (col::dim);
    g.setFont (F (11.5f));
    g.drawText (U (ev.verdictNote), verdictBox.withTrimmedTop (48).withHeight (16), juce::Justification::centred);
    g.setColour (ev.overall == mc::Pending ? col::dim : col::accent);
    g.setFont (F (12.0f, true));
    g.drawText (U (T (ev.overall == mc::Bad || ev.overall == mc::Warn ? "Ver qué corregir  ›" : "Ver consejos  ›")),
                verdictBox.withTrimmedTop (68).withHeight (18), juce::Justification::centred);

    in.removeFromTop (10);
    g.setColour (col::dim);
    g.setFont (F (11.0f, true));
    g.drawText (U (T ("NORMALIZACIÓN EN PLATAFORMAS")), in.removeFromTop (16), juce::Justification::centredLeft);
    in.removeFromTop (4);
    int np = 0;
    const auto* pl = mc::platforms (np);
    for (int i = 0; i < np; ++i)
    {
        auto row = in.removeFromTop (20);
        g.setColour (col::text);
        g.setFont (F (12.0f));
        g.drawText (pl[i].name, row, juce::Justification::centredLeft);
        juce::String v = "--";
        juce::Colour vc = col::dim;
        if (res.integratedValid)
        {
            const float d = pl[i].level - res.integrated;
            v = (d > 0 ? "+" : "") + juce::String (d, 1) + " dB";
            vc = d < -0.05f ? col::dim : col::text;
        }
        g.setColour (vc);
        g.setFont (F (12.0f, true));
        g.drawText (v, row, juce::Justification::centredRight);
        g.setColour (col::grid);
        g.drawHorizontalLine (row.getBottom(), (float) row.getX(), (float) row.getRight());
    }
}

//==============================================================================
AdviceOverlay::AdviceOverlay()
{
    viewport.setViewedComponent (&content, false);
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollBarThickness (8);
    addAndMakeVisible (viewport);
    closeBtn.setButtonText ("Cerrar");
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (closeBtn);
}

void AdviceOverlay::resized()
{
    panel = getLocalBounds().withSizeKeepingCentre (820, 620);
    closeBtn.setBounds (panel.getRight() - 90, panel.getY() + 14, 74, 26);
    viewport.setBounds (panel.reduced (16).withTrimmedTop (44));
    setEvaluation (content.ev);
}

void AdviceOverlay::setEvaluation (const mc::Evaluation& e)
{
    content.ev = e;
    const int w = viewport.getMaximumVisibleWidth() > 50 ? viewport.getWidth() - 10 : 760;
    const int h = content.render (nullptr, w);
    content.setSize (w, h);
    content.repaint();
    repaint (panel.withHeight (50));
}

void AdviceOverlay::scrollToCheck (int index)
{
    if (index >= 0 && index < (int) content.itemY.size() && content.itemY[(size_t) index] >= 0)
        viewport.setViewPosition (0, juce::jmax (0, content.itemY[(size_t) index] - 4));
    else
        viewport.setViewPosition (0, 0);
}

void AdviceOverlay::mouseUp (const juce::MouseEvent& e)
{
    if (! panel.contains (e.getPosition()) && onClose) onClose();
}

void AdviceOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.65f));
    g.setColour (col::panel);
    g.fillRoundedRectangle (panel.toFloat(), 10.0f);
    g.setColour (col::border);
    g.drawRoundedRectangle (panel.toFloat().reduced (0.5f), 10.0f, 1.0f);
    g.setColour (col::text);
    g.setFont (F (18.0f, true));
    const auto& ev = content.ev;
    const bool problems = ev.overall == mc::Bad || ev.overall == mc::Warn;
    g.drawText (U (T (problems ? "Qué corregir" : "Consejos")), panel.getX() + 18, panel.getY() + 14, 200, 26, juce::Justification::centredLeft);
    g.setColour (statusColour (ev.overall) == col::pending ? col::dim : statusColour (ev.overall));
    g.setFont (F (13.0f, true));
    g.drawText (U (ev.verdict) + U ("  ·  ") + U (ev.verdictNote), panel.getX() + 170, panel.getY() + 14, 500, 26, juce::Justification::centredLeft);
}

static float para (juce::Graphics* g, const juce::String& text, const juce::Font& f, juce::Colour c, float x, float y, float w)
{
    juce::AttributedString as;
    as.setWordWrap (juce::AttributedString::byWord);
    as.append (text, f, c);
    juce::TextLayout tl;
    tl.createLayout (as, w);
    if (g != nullptr) tl.draw (*g, { x, y, w, tl.getHeight() });
    return tl.getHeight();
}

int AdviceOverlay::Content::render (juce::Graphics* g, int width)
{
    const float W = (float) width;
    float y = 0;
    itemY.assign (ev.checks.size(), -1);

    if (ev.overall == mc::Pending)
    {
        y += para (g, U (T ("Todavía estoy midiendo. Reproduce el tema entero desde el principio (o haz un bounce offline) y aquí aparecerá todo lo que haya que mirar.")),
                   F (14.0f), col::text, 0, y, W) + 18;
    }

    // problemas: primero rojos, luego ambar
    for (int pass = 0; pass < 2; ++pass)
    {
        const mc::Status want = pass == 0 ? mc::Bad : mc::Warn;
        for (size_t i = 0; i < ev.checks.size(); ++i)
        {
            const auto& c = ev.checks[i];
            if (c.status != want) continue;
            itemY[i] = (int) y;
            const float top = y, pad = 14, x = pad, w = W - 2 * pad;
            // medir primero la altura de la tarjeta
            float h = pad;
            h += 22;
            if (! c.why.empty()) h += para (nullptr, U (c.why), F (13.5f), col::text, x, 0, w) + 8;
            for (auto& t : c.tips) h += para (nullptr, U (t), F (13.0f), col::text, x + 16, 0, w - 16) + 6;
            h += pad - 6;

            if (g)
            {
                const auto sc = statusColour (c.status);
                g->setColour (col::graph);
                g->fillRoundedRectangle (0, top, W, h, 8.0f);
                g->setColour (sc.withAlpha (0.8f));
                g->fillRoundedRectangle (0, top, 4, h, 2.0f);
                g->fillEllipse (x, top + pad + 5, 10, 10);
                g->setColour (col::text);
                g->setFont (F (15.0f, true));
                g->drawText (U (c.name), (int) x + 18, (int) (top + pad), 260, 20, juce::Justification::centredLeft);
                g->setColour (sc);
                g->setFont (F (13.0f, true));
                g->drawText (U (c.value) + U ("  ·  ") + U (c.note), (int) x + 250, (int) (top + pad), (int) (w - 250), 20, juce::Justification::centredLeft, true);
            }
            float yy = top + pad + 22;
            if (! c.why.empty()) yy += para (g, U (c.why), F (13.5f), col::dim, x, yy, w) + 8;
            for (auto& t : c.tips)
            {
                if (g) { g->setColour (col::accent); g->fillEllipse (x + 3, yy + 6, 5, 5); }
                yy += para (g, U (t), F (13.0f), col::text, x + 16, yy, w - 16) + 6;
            }
            y = top + h + 10;
        }
    }

    // lo que esta bien
    juce::StringArray good;
    for (auto& c : ev.checks) if (c.status == mc::Good) good.add (U (c.name));
    if (! good.isEmpty())
    {
        if (g) { g->setColour (col::good); g->setFont (F (13.0f, true)); g->drawText (U (T ("En verde")), 0, (int) y, (int) W, 18, juce::Justification::centredLeft); }
        y += 20;
        y += para (g, good.joinIntoString (U ("  ·  ")), F (13.0f), col::dim, 0, y, W) + 16;
    }

    // consejos generales
    if (g) { g->setColour (col::accent); g->setFont (F (13.0f, true)); g->drawText (U (T ("Antes de entregar")), 0, (int) y, (int) W, 18, juce::Justification::centredLeft); }
    y += 22;
    static const char* general[] = {
        "Compara con la referencia a volumen igualado: si la ref suena 2 LU más fuerte, bájala 2 dB. Lo que suena más fuerte siempre parece mejor.",
        "Escucha el máster en mono, en auriculares, en el móvil y en el coche antes de darlo por cerrado.",
        "Exporta en WAV 24 bits (o 32 bits float) sin normalizar. Si haces una versión a 16 bits, el dither va solo al final.",
        "Revisa el inicio y el final: sin clics, fades limpios y sin silencios de más.",
        "Descansa los oídos y vuelve a escucharlo al día siguiente a volumen moderado." };
    for (auto* t : general)
    {
        if (g) { g->setColour (col::faint); g->fillEllipse (3, y + 6, 5, 5); }
        y += para (g, U (T (t)), F (13.0f), col::dim, 16, y, W - 16) + 6;
    }
    return (int) y + 10;
}
