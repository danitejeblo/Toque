// ChampinAudio Masclet — interfície. A dalt, el kit; al mig, un instrument i la seva forma; a sota, el que es toca.
// Regla: a la vista només hi ha el que fa falta ara; la resta és a un clic.
#include "PluginEditor.h"
using namespace champin;

static Palette pal()    // pólvora i flama
{
    Palette p; p.bg = juce::Colour (0xff2a2c30); p.ink = juce::Colour (0xfff2f2f2); p.accent = juce::Colour (0xffffb020); p.accent2 = juce::Colour (0xffff6a1a);
    p.line = juce::Colour (0xff484b52); p.chip = juce::Colour (0xff43464e); p.stage = juce::Colour (0xff34363b); p.knob = juce::Colour (0xff43464e); p.onAccent = juce::Colour (0xff2a1c05); p.dark = true; return p;
}
static juce::String u8s (const char* s) { return juce::String::fromUTF8 (s); }
struct Ctl { const char* id; Tr name, what, help; };
static const Ctl kMain[] {
    { "foc", { "Foc", "Fuego", "Fire" }, { "to", "tono", "pitch" }, { "Foc: puja o baixa el to de tot el so", "Fuego: sube o baja el tono de todo el sonido", "Fire: raises or lowers the whole sound" } },
    { "metxa", { "Metxa", "Mecha", "Fuse" }, { "llargada", "duraci\xc3\xb3n", "length" }, { "Metxa: quant dura el so", "Mecha: cu\xc3\xa1nto dura el sonido", "Fuse: how long the sound lasts" } },
    { "bombeta", { "Bombeta", "Bombeta", "Bang" }, { "cop", "golpe", "click" }, { "Bombeta: la for\xc3\xa7" "a del cop inicial (a la caixa, els bordons)", "Bombeta: la fuerza del golpe inicial (en la caja, los bordones)", "Bang: strength of the initial hit (snare wires on the snare)" } },
    { "fum", { "Fum", "Humo", "Smoke" }, { "brut\xc3\xad" "cia", "suciedad", "dirt" }, { "Fum: embruta i engreixa el so (saturaci\xc3\xb3)", "Humo: ensucia y engorda el sonido (saturaci\xc3\xb3n)", "Smoke: dirties and thickens the sound (saturation)" } } };
static const Ctl kPol[] {
    { "cos", { "Cos", "Cuerpo", "Body" }, {}, { "Cos: m\xc3\xa9s harm\xc3\xb2nics, m\xc3\xa9s to o m\xc3\xa9s soroll, segons l'instrument", "Cuerpo: m\xc3\xa1s arm\xc3\xb3nicos, m\xc3\xa1s tono o m\xc3\xa1s ruido, seg\xc3\xban el instrumento", "Body: more harmonics, tone or noise, depending on the instrument" } },
    { "brill", { "Brillantor", "Brillo", "Tone" }, {}, { "Brillantor: cap a l'esquerra, el so s'apaga", "Brillo: hacia la izquierda, el sonido se apaga", "Tone: turn left for a darker sound" } },
    { "vel", { "Din\xc3\xa0mica", "Din\xc3\xa1mica", "Velocity" }, {}, { "Din\xc3\xa0mica: quant canvia el volum segons la for\xc3\xa7" "a amb qu\xc3\xa8 toques", "Din\xc3\xa1mica: cu\xc3\xa1nto cambia el volumen seg\xc3\xban la fuerza con que tocas", "Velocity: how much playing harder changes the level" } },
    { "ample", { "Amplada", "Anchura", "Width" }, {}, { "Amplada: del centre a tot l'est\xc3\xa8reo", "Anchura: del centro a todo el est\xc3\xa9reo", "Width: from centre to full stereo" } },
    { "sala", { "Sala", "Sala", "Room" }, {}, { "Sala: quanta reverberaci\xc3\xb3 t\xc3\xa9 aquest instrument", "Sala: cu\xc3\xa1nta reverberaci\xc3\xb3n tiene este instrumento", "Room: how much reverb this instrument gets" } },
    { "pan", { "Panorama", "Panorama", "Pan" }, {}, { "Panorama: esquerra o dreta", "Panorama: izquierda o derecha", "Pan: left or right" } } };
static const Ctl kBus[] {
    { "cola", { "Cola", "Cola", "Glue" }, {}, { "Cola: compressor que ho enganxa tot", "Cola: compresor que lo pega todo", "Glue: a compressor that holds the kit together" } },
    { "flama", { "Flama", "Llama", "Flame" }, {}, { "Flama: saturaci\xc3\xb3 de tot el kit", "Llama: saturaci\xc3\xb3n de todo el kit", "Flame: saturation for the whole kit" } },
    { "bombeig", { "Bombeig", "Bombeo", "Pump" }, {}, { "Bombeig: la resta s'ajup quan pica el bombo", "Bombeo: el resto se agacha cuando pega el bombo", "Pump: everything ducks under the kick" } },
    { "huma", { "Hum\xc3\xa0", "Humano", "Human" }, {}, { "Hum\xc3\xa0: petites difer\xc3\xa8ncies de for\xc3\xa7" "a i de to a cada cop", "Humano: peque\xc3\xb1" "as diferencias de fuerza y tono en cada golpe", "Human: small level and pitch changes on each hit" } },
    { "mida", { "Mida de sala", "Tama\xc3\xb1o sala", "Room size" }, {}, { "Mida de la sala: de la cambra a la catedral", "Tama\xc3\xb1o de la sala: de la habitaci\xc3\xb3n a la catedral", "Room size: from closet to cathedral" } },
    { "sortida", { "Sortida", "Salida", "Output" }, {}, { "Volum general", "Volumen general", "Master level" } } };

MascletBody::MascletBody (MascletProcessor& p) : proc (p), look (pal()), pads (p, look.pal), curves (p, look.pal), groove (p, look.pal),
    main { { look.pal, true }, { look.pal, true }, { look.pal, true }, { look.pal, true } }, inv { { look.pal, true }, { look.pal, true }, { look.pal, true }, { look.pal, true } },
    pol { { look.pal, false }, { look.pal, false }, { look.pal, false }, { look.pal, false }, { look.pal, false }, { look.pal, false } },
    bus { { look.pal, false }, { look.pal, false }, { look.pal, false }, { look.pal, false }, { look.pal, false }, { look.pal, false } }, swing (look.pal, false),
    dragVoice (look.pal), dragLoop (look.pal), dragMidi (look.pal), play (look.pal), big (serif (32.0f)), small (ui (15.0f)), foots (ui (13.5f, true).withExtraKerningFactor (0.2f))
{
    setLookAndFeel (&look);
    for (auto* c : std::initializer_list<juce::Component*> { &pads, &curves, &groove, &kitBox, &styleBox, &modelBox, &clickBox, &prev, &next, &undo, &redo, &diceKit, &optBtn, &luck, &play, &grooveBtn, &follow, &newGroove, &swing, &dragVoice, &dragLoop, &dragMidi }) addAndMakeVisible (c);
    addChildComponent (addBtn);
    for (auto& b : langBtn) addAndMakeVisible (b);
    for (auto& b : pageBtn) addAndMakeVisible (b);
    for (auto& b : chip) addChildComponent (b);
    for (int i = 0; i < 4; ++i) { addAndMakeVisible (main[i]); main[i].setColour (kMascletCol[i]); addChildComponent (inv[i]); addChildComponent (invBox[i]); }
    for (auto& k : pol) addAndMakeVisible (k);
    for (auto& k : bus) addAndMakeVisible (k);

    // el kit
    kitBox.onChange = [this] { const int i = kitBox.getSelectedId() - 1; if (i >= 0) { proc.setCurrentProgram (i); proc.updateHostDisplay(); } };
    auto go = [this] (int d) { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + d + n) % n); proc.updateHostDisplay(); if (! proc.freeRun) proc.audition (voice); };
    prev.setButtonText (u8s ("\xe2\x80\xb9")); prev.onClick = [go] { go (-1); }; next.setButtonText (u8s ("\xe2\x80\xba")); next.onClick = [go] { go (1); };
    undo.setButtonText (u8s ("\xe2\x86\xb6")); undo.onClick = [this] { proc.snapshot(); proc.travel (-1); bind(); }; redo.setButtonText (u8s ("\xe2\x86\xb7")); redo.onClick = [this] { proc.travel (1); bind(); };
    diceKit.onClick = [this] { proc.surpriseKit(); if (! proc.freeRun) proc.audition (voice); };
    optBtn.setButtonText (u8s ("\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2")); optBtn.onClick = [this] { options(); };
    for (int i = 0; i < 3; ++i) { langBtn[i].setButtonText (i == 0 ? "CA" : i == 1 ? "ES" : "EN"); langBtn[i].getProperties().set ("flat", true); langBtn[i].onClick = [this, i] { proc.setLanguage (i); refreshTexts(); }; pageBtn[i].onClick = [this, i] { setPage (i); }; }
    grooveBtn.onClick = [this] { setView (view == 0 ? 1 : 0); };

    // l'instrument
    styleBox.onChange = [this] { const int i = styleBox.getSelectedId() - 1; if (i >= 0) { proc.applyStyle (voice, i); proc.audition (voice); } };
    luck.onClick = [this] { proc.surprise (voice); proc.audition (voice); };
    for (int i = 0; i < 4; ++i) chip[i].onClick = [this, i] { addInvent (masclet::kHomeInvents[voice][i]); };
    addBtn.onClick = [this] { inventMenu(); };
    auto hear = [this] { if (! proc.freeRun) proc.audition (voice); };
    for (int i = 0; i < 4; ++i) { main[i].s.onDragEnd = hear; inv[i].s.onDragEnd = hear; if (i < 3) main[i].s.onDragStart = [this, i] { curves.setCurve (i); }; }
    for (auto& k : pol) k.s.onDragEnd = hear;
    for (int i = 0; i < 6; ++i) bus[i].bind (proc.apvts, kBus[i].id);

    // el ritme
    play.onClick = [this] { proc.freeRun = ! proc.freeRun; refreshTexts(); };
    follow.setClickingTogglesState (true); follow.getProperties().set ("led", true); followAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "ritme", follow);
    newGroove.onClick = [this] { proc.newGroove(); }; swing.bind (proc.apvts, "swing");
    dragVoice.make = [this] { return proc.renderVoiceWav (voice); }; dragLoop.make = [this] { return proc.renderGrooveWav(); }; dragMidi.make = [this] { return proc.writeGrooveMidi(); };
    pads.onPick = [this] (int v) { pickVoice (v, true); }; groove.onPick = [this] (int v) { pickVoice (v, false); };
    setSize (kW, kH); pickVoice (0, false); setView (0); setPage (0); refreshTexts(); proc.snapshot(); startTimerHz (30);
}
MascletBody::~MascletBody()
{
    stopTimer(); proc.freeRun = false; for (auto& a : invAtt) a.reset(); modelAtt.reset(); clickAtt.reset(); followAtt.reset();
    for (auto& k : main) k.release();
    for (auto& k : inv) k.release();
    for (auto& k : pol) k.release();
    for (auto& k : bus) k.release();
    swing.release(); setLookAndFeel (nullptr);
}

void MascletBody::pickVoice (int v, bool play_) { const bool same = v == voice; voice = v; pads.current = groove.current = v; if (! same || shownStyle == -3) { curves.setVoice (v); bind(); refreshTexts(); } if (play_) proc.audition (v); }
void MascletBody::bind()
{
    for (int i = 0; i < 4; ++i)
    {
        main[i].bind (proc.apvts, MascletProcessor::pid (voice, kMain[i].id)); inv[i].bind (proc.apvts, invId (i));
        invAtt[i].reset(); invBox[i].clear (juce::dontSendNotification); for (int k = 0; k < masclet::numInvents; ++k) { const auto& x = masclet::kInventNames[(size_t) k]; invBox[i].addItem (k == 0 ? t ({ "Treu-lo", "Quitar", "Remove" }) : t ({ x.ca, x.es, x.en }), k + 1); }
        invAtt[i] = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, invId (i) + "t", invBox[i]);
    }
    for (int i = 0; i < 6; ++i) pol[i].bind (proc.apvts, MascletProcessor::pid (voice, kPol[i].id));
    modelAtt.reset(); modelBox.clear (juce::dontSendNotification); modelBox.addItemList (MascletProcessor::modelNames()[(size_t) voice], 1); modelAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, MascletProcessor::pid (voice, "model"), modelBox);
    clickAtt.reset(); if (clickBox.getNumItems() == 0) clickBox.addItemList ({ "Impuls", "Soroll", "Fusta", "Metall", "Petard" }, 1); clickAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, MascletProcessor::pid (voice, "cop"), clickBox);
    shownStyle = -2; layoutInvents (true); repaint();
}
void MascletBody::setView (int i)
{
    // la graella s'obre damunt de les corbes; el play i les etiquetes hi són sempre
    view = i; curves.setVisible (i == 0); grooveBtn.setToggleState (i == 1, juce::dontSendNotification);
    for (auto* c : std::initializer_list<juce::Component*> { &groove, &follow, &newGroove, &swing }) c->setVisible (i == 1);
    refreshTexts();
}
void MascletBody::setPage (int i)
{
    page = i; for (int k = 0; k < 3; ++k) pageBtn[k].setToggleState (k == i, juce::dontSendNotification);
    for (auto& k : pol) k.setVisible (i == 1);
    modelBox.setVisible (i == 1); clickBox.setVisible (i == 1);
    for (auto& k : bus) k.setVisible (i == 2);
    layoutInvents (true); repaint();
}

// ------------------------------------------------------------------ invents: només ocupen lloc els que fas servir
void MascletBody::layoutInvents (bool force)
{
    int mask = 0; for (int i = 0; i < 4; ++i) if (value (invId (i)) > 0.005f && value (invId (i) + "t") > 0.5f) mask |= 1 << i;
    if (! force && mask == used) return;
    used = mask; const bool on = page == 0; int n = 0; const int x0 = right.getX() + 14, y = right.getY() + 54;
    for (int i = 0; i < 4; ++i)
    {
        const bool u = on && (mask & (1 << i)) != 0; inv[i].setVisible (u); invBox[i].setVisible (u);
        if (u) { invBox[i].setBounds (x0 + n * 126, y, 120, 30); inv[i].setBounds (x0 + n * 126, y + 34, 120, 104); ++n; }
        chip[i].setVisible (on && mask == 0); chip[i].setBounds (right.getX() + 20 + i * 123, y + 44, 117, 38);
    }
    addBtn.setVisible (on && n < 4); if (mask == 0) addBtn.setBounds (right.getX() + 20, y + 94, 117, 32); else addBtn.setBounds (x0 + n * 126 + 6, y, 108, 30);
    addBtn.setButtonText (mask == 0 ? t ({ "Tots\xe2\x80\xa6", "Todos\xe2\x80\xa6", "All\xe2\x80\xa6" }) : t ({ "+ Invent", "+ Invento", "+ Invention" })); repaint();
}
void MascletBody::addInvent (int type)
{
    // si ja hi és, no el repeteix; si no, el posa al primer lloc lliure
    int slotFree = -1; for (int i = 3; i >= 0; --i) { const bool u = (used & (1 << i)) != 0; if (u && (int) value (invId (i) + "t") == type) return; if (! u) slotFree = i; }
    if (slotFree < 0) return;
    proc.put (invId (slotFree) + "t", (float) type); proc.put (invId (slotFree), 0.5f); layoutInvents (true); if (! proc.freeRun) proc.audition (voice);
}
void MascletBody::inventMenu()
{
    juce::PopupMenu m; m.setLookAndFeel (&look); for (int k = 1; k < masclet::numInvents; ++k) { const auto &a = masclet::kInventNames[(size_t) k], &b = masclet::kInventWhat[(size_t) k]; m.addItem (k, t ({ a.ca, a.es, a.en }) + ":  " + t ({ b.ca, b.es, b.en })); }
    juce::Component::SafePointer<MascletBody> me (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (addBtn), [me] (int r) { if (me != nullptr && r > 0) me->addInvent (r); });
}

// ------------------------------------------------------------------ menú d'opcions: el que es toca un cop i prou
void MascletBody::options()
{
    juce::PopupMenu m, sizes, keys; m.setLookAndFeel (&look);
    for (int z : { 80, 100, 115, 130, 150, 175 }) sizes.addItem (1000 + z, juce::String (z) + " %", true, z == sizePct);
    for (int v = 0; v < masclet::numVoices; ++v) { const auto& n = masclet::kVoiceNames[(size_t) v]; keys.addItem (2000 + v, t ({ n.ca, n.es, n.en }), true, (int) value ("teclat") == v); }
    m.addSubMenu (t ({ "Mida de la finestra", "Tama\xc3\xb1o de la ventana", "Window size" }), sizes);
    m.addSubMenu (t ({ "Teclat afinat, de Do3 amunt", "Teclado afinado, de Do3 arriba", "Tuned keys, from C3 up" }), keys);
    m.addItem (1, t ({ "Sortides separades (Multi-Output)", "Salidas separadas (Multi-Output)", "Separate outputs (Multi-Output)" }), true, value ("separades") > 0.5f);
    m.addSeparator(); m.addItem (2, sideB ? t ({ "Compara: torna a la versi\xc3\xb3 A", "Compara: vuelve a la versi\xc3\xb3n A", "Compare: back to version A" }) : t ({ "Compara: passa a la versi\xc3\xb3 B", "Compara: pasa a la versi\xc3\xb3n B", "Compare: go to version B" }));
    juce::Component::SafePointer<MascletBody> me (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (optBtn), [me] (int r)
    {
        if (me == nullptr || r == 0) return; auto& b = *me;
        if (r == 1) b.proc.put ("separades", b.value ("separades") > 0.5f ? 0.0f : 1.0f);
        else if (r == 2) { b.proc.getStateInformation (b.slot[b.sideB ? 1 : 0]); b.sideB = ! b.sideB; auto& s = b.slot[b.sideB ? 1 : 0]; if (s.isEmpty()) s = b.slot[b.sideB ? 0 : 1]; else { const int l = b.proc.getLanguage(); b.proc.setStateInformation (s.getData(), (int) s.getSize()); b.proc.setLanguage (l); b.bind(); } }
        else if (r >= 2000) b.proc.put ("teclat", (float) (r - 2000));
        else if (r >= 1000 && b.onSize) b.onSize (r - 1000);
    });
}

void MascletBody::refreshTexts()
{
    const auto L = lang(); pads.lang = groove.lang = L; curves.setLang (L); for (int i = 0; i < 3; ++i) langBtn[i].setToggleState (i == (int) L, juce::dontSendNotification);
    for (auto* b : { &kitBox, &styleBox }) { b->clear (juce::dontSendNotification); for (int i = 0; i < proc.getNumPrograms(); ++i) { if (i == 0) b->addSectionHeading (t ({ "Cl\xc3\xa0ssics", "Cl\xc3\xa1sicos", "Classics" })); if (i == 16) b->addSectionHeading (t ({ "Creatius", "Creativos", "Creative" })); b->addItem (proc.getProgramName (i), i + 1); } }
    shownKit = -2; if (shownStyle > -3) shownStyle = -2;
    for (int i = 0; i < 4; ++i) { main[i].setText (t (kMain[i].name), t (kMain[i].what)); main[i].setHelp (t (kMain[i].help)); const auto& n = masclet::kInventNames[(size_t) masclet::kHomeInvents[voice][i]]; const auto& w = masclet::kInventWhat[(size_t) masclet::kHomeInvents[voice][i]]; chip[i].setButtonText (t ({ n.ca, n.es, n.en })); chip[i].setTooltip (t ({ w.ca, w.es, w.en })); }
    for (int i = 0; i < 6; ++i) { pol[i].setText (t (kPol[i].name)); pol[i].setHelp (t (kPol[i].help)); bus[i].setText (t (kBus[i].name)); bus[i].setHelp (t (kBus[i].help)); }
    grooveBtn.setButtonText (view == 1 ? t ({ "Tanca el ritme", "Cerrar el ritmo", "Close groove" }) : t ({ "Obre el ritme", "Abrir el ritmo", "Open groove" })); grooveBtn.setTooltip (view == 1 ? t ({ "Torna a les corbes del so", "Vuelve a las curvas del sonido", "Back to the sound curves" }) : t ({ "Obre la graella per canviar el ritme", "Abre la rejilla para cambiar el ritmo", "Open the grid to change the groove" }));
    pageBtn[0].setButtonText (t ({ "Invents", "Inventos", "Inventions" })); pageBtn[0].setTooltip (t ({ "Transformacions creatives d'aquest instrument", "Transformaciones creativas de este instrumento", "Creative twists for this instrument" }));
    pageBtn[1].setButtonText (t ({ "Ajustos fins", "Ajustes finos", "Fine tuning" })); pageBtn[1].setTooltip (t ({ "Detalls d'aquest instrument: model, brillantor, espai", "Detalles de este instrumento: modelo, brillo, espacio", "Details of this instrument: model, tone, space" }));
    pageBtn[2].setButtonText (t ({ "Tot el kit", "Todo el kit", "Whole kit" })); pageBtn[2].setTooltip (t ({ "El que afecta tots els instruments alhora", "Lo que afecta a todos los instrumentos a la vez", "What affects every instrument at once" }));
    luck.setButtonText (t ({ "Sorpresa", "Sorpresa", "Surprise" })); luck.setTooltip (t ({ "Un so nou per a aquest instrument. Si no t'agrada, desf\xc3\xa9s", "Un sonido nuevo para este instrumento. Si no te gusta, deshaz", "A new sound for this instrument. Don't like it? Undo" }));
    diceKit.setButtonText (t ({ "Kit sorpresa", "Kit sorpresa", "Surprise kit" })); diceKit.setTooltip (t ({ "Un kit nou de cap a peus. Si no t'agrada, desf\xc3\xa9s", "Un kit nuevo de pies a cabeza. Si no te gusta, deshaz", "A whole new kit. Don't like it? Undo" }));
    kitBox.setTooltip (t ({ "Tria un kit sencer", "Elige un kit entero", "Choose a whole kit" })); styleBox.setTooltip (t ({ "Agafa nom\xc3\xa9s aquest instrument d'un altre kit", "Coge solo este instrumento de otro kit", "Take just this instrument from another kit" }));
    undo.setTooltip (t ({ "Desf\xc3\xa9s", "Deshacer", "Undo" })); redo.setTooltip (t ({ "Ref\xc3\xa9s", "Rehacer", "Redo" })); prev.setTooltip (t ({ "Kit anterior", "Kit anterior", "Previous kit" })); next.setTooltip (t ({ "Kit seg\xc3\xbc" "ent", "Kit siguiente", "Next kit" }));
    optBtn.setTooltip (t ({ "Opcions: mida de la finestra, teclat, sortides, comparar", "Opciones: tama\xc3\xb1o de la ventana, teclado, salidas, comparar", "Options: window size, keys, outputs, compare" })); addBtn.setTooltip (t ({ "Afegeix una transformaci\xc3\xb3 creativa", "A\xc3\xb1" "ade una transformaci\xc3\xb3n creativa", "Add a creative twist" }));
    modelBox.setTooltip (t ({ "Model: d'on surt el so", "Modelo: de d\xc3\xb3nde sale el sonido", "Model: where the sound comes from" })); clickBox.setTooltip (t ({ "De qu\xc3\xa8 est\xc3\xa0 fet el cop inicial", "De qu\xc3\xa9 est\xc3\xa1 hecho el golpe inicial", "What the initial hit is made of" }));
    play.setButtonText (proc.freeRun ? t ({ "Atura", "Para", "Stop" }) : t ({ "Fes-lo petar", "Hazlo petar", "Light it up" })); play.setToggleState (proc.freeRun, juce::dontSendNotification); play.setTooltip (t ({ "Fa sonar el kit en un ritme mentre el retoques", "Hace sonar el kit en un ritmo mientras lo retocas", "Plays the kit in a groove while you tweak it" }));
    follow.setButtonText (t ({ "Segueix el DAW", "Sigue al DAW", "Follow the DAW" })); follow.setTooltip (t ({ "El ritme sona quan el projecte est\xc3\xa0 en marxa", "El ritmo suena cuando el proyecto est\xc3\xa1 en marcha", "The groove plays while the project runs" })); newGroove.setButtonText (t ({ "Ritme nou", "Ritmo nuevo", "New groove" })); newGroove.setTooltip (t ({ "Tira els daus i surt un altre ritme", "Tira los dados y sale otro ritmo", "Roll the dice for another groove" })); swing.setText ("Swing"); swing.setHelp (t ({ "Swing: fa coixejar el ritme", "Swing: hace cojear el ritmo", "Swing: gives the groove a limp" }));
    dragVoice.text = t ({ "So WAV", "Sonido WAV", "Sound WAV" }); dragLoop.text = t ({ "Ritme WAV", "Ritmo WAV", "Groove WAV" }); dragMidi.text = t ({ "Ritme MIDI", "Ritmo MIDI", "Groove MIDI" });
    dragVoice.setTooltip (t ({ "Arrossega aquest instrument en \xc3\xa0udio a una pista o a una carpeta", "Arrastra este instrumento en audio a una pista o a una carpeta", "Drag this instrument as audio to a track or a folder" }));
    dragLoop.setTooltip (t ({ "Arrossega el ritme sencer en \xc3\xa0udio, al tempo del projecte", "Arrastra el ritmo entero en audio, al tempo del proyecto", "Drag the whole groove as audio, at the project tempo" }));
    dragMidi.setTooltip (t ({ "Arrossega el ritme en MIDI a la pista del Masclet", "Arrastra el ritmo en MIDI a la pista del Masclet", "Drag the groove as MIDI onto Masclet's track" }));
    for (auto* d : { &dragVoice, &dragLoop, &dragMidi }) d->repaint();
    for (int i = 0; i < 4; ++i) { const int id = invBox[i].getSelectedId(); for (int k = 0; k < invBox[i].getNumItems(); ++k) { const auto& x = masclet::kInventNames[(size_t) k]; invBox[i].changeItemText (k + 1, k == 0 ? t ({ "Treu-lo", "Quitar", "Remove" }) : t ({ x.ca, x.es, x.en })); } invBox[i].setSelectedId (id, juce::dontSendNotification); }
    layoutInvents (true); repaint();
}

void MascletBody::timerCallback()
{
    const float h = proc.engine.uiHit[(size_t) voice].load(); if (h > 0) pads.hitCurrent (h);
    if (view == 0) curves.tick(); else { proc.engine.uiHit[(size_t) voice].exchange (0.0f); groove.tick(); }
    pads.tick (voice);
    if (const int k = proc.getCurrentProgram(); k != shownKit) { shownKit = k; kitBox.setSelectedId (k + 1, juce::dontSendNotification); }
    if (const int s = proc.voiceStyle (voice); s != shownStyle) { shownStyle = s; if (s >= 0) styleBox.setSelectedId (s + 1, juce::dontSendNotification); else styleBox.setText (t ({ "Sorpresa", "Sorpresa", "Surprise" }), juce::dontSendNotification); }
    const bool pressed = juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown();
    for (int i = 0; i < 4; ++i)
    {
        if (value (invId (i) + "t") < 0.5f && value (invId (i)) > 0) proc.put (invId (i), 0);      // «Treu-lo»
        const auto& w = masclet::kInventWhat[(size_t) juce::jlimit (0, masclet::numInvents - 1, invBox[i].getSelectedId() - 1)]; const auto tip = t ({ w.ca, w.es, w.en }); if (inv[i].s.getTooltip() != tip) { inv[i].setHelp (tip); invBox[i].setTooltip (tip); }
    }
    if (! pressed) layoutInvents (false);
    if (++quiet >= 15) { quiet = 0; if (! pressed) proc.snapshot(); undo.setEnabled (proc.canUndo()); redo.setEnabled (proc.canRedo()); }
    // la línia d'ajuda explica el que hi ha sota el ratolí
    juce::String now; for (auto* c = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse(); c != nullptr && c != this; c = c->getParentComponent()) if (auto* tc = dynamic_cast<juce::TooltipClient*> (c)) if (isParentOf (c)) { now = tc->getTooltip(); if (now.isNotEmpty()) break; }
    help = now;
    mL = juce::jmax (proc.engine.uiOutL.exchange (0), mL * 0.86f); mR = juce::jmax (proc.engine.uiOutR.exchange (0), mR * 0.86f); repaint (foot); repaint (live.withHeight (0).getUnion (juce::Rectangle<int> (0, 716, kW, 44)));
}

void MascletBody::paint (juce::Graphics& g)
{
    const auto& p = look.pal; g.fillAll (p.bg);
    const auto nf = serif (46.0f); g.setFont (nf); g.setColour (p.ink); const float nw = juce::GlyphArrangement::getStringWidth (nf, "masclet"); g.drawText ("masclet", juce::Rectangle<float> (28, 14, nw + 6, 52), juce::Justification::centredLeft, false);
    g.setColour (p.accent); g.fillEllipse (28 + nw + 2, 48, 9, 9);
    juce::Button* lb[] = { &langBtn[0], &langBtn[1], &langBtn[2] }; card::paintLangDots (g, lb, 3, p);
    g.setColour (card::liveColour (p)); g.fillRect (live);
    for (auto& r : { left, right }) { g.setColour (p.bg.brighter (0.06f)); g.fillRoundedRectangle (r.toFloat(), 14); g.setColour (p.line); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 14, 1); }
    const auto& n = masclet::kVoiceNames[(size_t) voice]; g.setColour (p.ink); g.setFont (big); g.drawText (t ({ n.ca, n.es, n.en }), 28, 216, 160, 40, juce::Justification::centredLeft, false);
    g.setFont (small); g.setColour (p.ink.withAlpha (0.75f));
    if (page == 0 && used == 0) g.drawText (t ({ "Aquest instrument encara no en t\xc3\xa9 cap. Prova'n un:", "Este instrumento a\xc3\xban no tiene ninguno. Prueba uno:", "This instrument has none yet. Try one:" }), right.getX() + 22, right.getY() + 60, 480, 26, juce::Justification::centredLeft, false);
    if (page == 1) { g.drawText (t ({ "Model", "Modelo", "Model" }), right.getX() + 10, right.getY() + 56, 62, 30, juce::Justification::centredRight, false); g.drawText (t ({ "Cop", "Golpe", "Click" }), right.getX() + 264, right.getY() + 56, 56, 30, juce::Justification::centredRight, false); }
    if (view == 1) { g.setColour (p.ink.withAlpha (0.7f)); g.drawText (juce::String (juce::roundToInt (proc.uiBpm.load())) + " bpm", newGroove.getX(), swing.getBottom(), newGroove.getWidth(), 18, juce::Justification::centred, false); }
    g.setColour (p.line); g.fillRect (0, foot.getY(), kW, 1);
    if (help.isEmpty()) { g.setColour (p.ink.withAlpha (0.8f)); g.setFont (foots); g.drawText ("CHAMPINAUDIO", 28, foot.getY(), 300, foot.getHeight(), juce::Justification::centredLeft, false); }
    else { g.setColour (p.ink); g.setFont (small); g.drawFittedText (help, 28, foot.getY() + 1, dragVoice.getX() - 44, foot.getHeight() - 1, juce::Justification::centredLeft, 2, 0.9f); }
    for (int c = 0; c < 2; ++c)
    {
        const float db = 20 * std::log10 ((c == 0 ? mL : mR) + 1.0e-5f), x = juce::jlimit (0.0f, 1.0f, (db + 48) / 48); auto r = juce::Rectangle<float> ((float) kW - 128, (float) foot.getY() + 14 + c * 8, 100, 5);
        g.setColour (p.chip); g.fillRoundedRectangle (r, 2.5f); g.setColour (db > -2 ? p.accent2 : p.accent); g.fillRoundedRectangle (r.withWidth (r.getWidth() * x), 2.5f);
    }
}

void MascletBody::resized()
{
    int x = kW - 28; optBtn.setBounds (x -= 44, 24, 44, 34); x -= 12; for (int i = 2; i >= 0; --i) { x -= 38; langBtn[i].setBounds (x, 26, 38, 30); x -= 8; }
    diceKit.setBounds (x -= 132, 24, 122, 34); next.setBounds (x -= 40, 24, 34, 34); kitBox.setBounds (x -= 226, 24, 220, 34); prev.setBounds (x -= 40, 24, 34, 34); redo.setBounds (x -= 56, 24, 34, 34); undo.setBounds (x -= 38, 24, 34, 34);
    pads.setBounds (20, 70, kW - 40, 132);
    live = { 0, 210, kW, 292 }; styleBox.setBounds (190, 220, 200, 34); luck.setBounds (398, 220, 110, 34); grooveBtn.setBounds (kW - 28 - 134, 220, 134, 34); play.setBounds (kW - 28 - 134 - 8 - 146, 220, 146, 34);
    curves.setBounds (18, 258, kW - 36, 242);
    auto gz = juce::Rectangle<int> (28, 264, kW - 56, 230); auto side = gz.removeFromRight (150); gz.removeFromRight (20); groove.setBounds (gz);
    follow.setBounds (side.removeFromTop (34)); side.removeFromTop (8); newGroove.setBounds (side.removeFromTop (34)); side.removeFromTop (14); swing.setBounds (side.removeFromTop (110).withSizeKeepingCentre (110, 110));
    left = { 20, 514, 500, 196 }; right = { 532, 514, 528, 196 }; foot = { 0, 720, kW, 40 };
    for (int i = 0; i < 4; ++i) main[i].setBounds (left.getX() + 8 + i * 121, left.getY() + 18, 121, 164);
    for (int i = 0; i < 3; ++i) pageBtn[i].setBounds (right.getX() + 14 + i * 118, right.getY() + 12, 112, 32);
    modelBox.setBounds (right.getX() + 80, right.getY() + 56, 172, 30); clickBox.setBounds (right.getX() + 328, right.getY() + 56, 182, 30);
    for (int i = 0; i < 6; ++i) { pol[i].setBounds (right.getX() + 8 + i * 86, right.getY() + 94, 84, 98); bus[i].setBounds (right.getX() + 8 + i * 86, right.getY() + 66, 84, 116); }
    dragVoice.setBounds (524, 726, 130, 28); dragLoop.setBounds (662, 726, 134, 28); dragMidi.setBounds (804, 726, 134, 28); layoutInvents (true);
}
