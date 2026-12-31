// ChampinAudio Masclet — processador
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <numeric>

using namespace masclet;
static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }

const std::vector<juce::StringArray>& MascletProcessor::modelNames()
{
    static const std::vector<juce::StringArray> m {
        { "Sinus", "Triangle", "Dur", "FM" },
        { U ("Analògica"), U ("Acústica"), U ("Metàl·lica"), "Vora" },
        { "Sinus", "Fusta", U ("Elèctric"), "Conga FM" },
        { "Mans", "Sec", "Multitud", "Espetec" },
        { "Metall", "Soroll", "Metall fosc", "Digital" },
        { "Crash", "Ride", "Gong", U ("Xinès") },
        { "Sweep", "Maraques", "Pandereta", "Espurnes", "Coet", "Caixeta" } };
    return m;
}

juce::AudioProcessorValueTreeState::ParameterLayout MascletProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    using F = juce::AudioParameterFloat; using R = juce::NormalisableRange<float>; using A = juce::AudioParameterFloatAttributes;
    auto pct = A().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100)) + " %"; })
                  .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100.0f; });
    auto db = A().withStringFromValueFunction ([] (float v, int) { return v < -59.5f ? juce::String ("-inf") : juce::String (v, 1) + " dB"; });
    auto st = A().withStringFromValueFunction ([] (float v, int) { return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " st"; });
    auto ms = A().withStringFromValueFunction ([] (float v, int) { return v < 1000 ? juce::String (juce::roundToInt (v)) + " ms" : juce::String (v / 1000, 2) + " s"; })
                 .withValueFromStringFunction ([] (const juce::String& s) { const float v = s.getFloatValue(); return s.containsIgnoreCase ("m") || v > 10 ? v : v * 1000; });
    auto pn = A().withStringFromValueFunction ([] (float v, int) { const int p = juce::roundToInt (v * 100); return p == 0 ? juce::String ("C") : (p < 0 ? "E " : "D ") + juce::String (std::abs (p)); });

    for (int v = 0; v < numVoices; ++v)
    {
        const auto& s = styles()[0].v[v]; const auto vn = U (kVoiceNames[(size_t) v].ca) + " ";
        auto g = std::make_unique<juce::AudioProcessorParameterGroup> (kVoiceIds[(size_t) v], U (kVoiceNames[(size_t) v].ca), "|");
        auto id = [v] (const char* w) { return juce::ParameterID { pid (v, w), 1 }; };
        R len (20, 4000); len.setSkewForCentre (400);
        g->addChild (std::make_unique<F> (id ("foc"), vn + "Foc", R (-24, 24, 0.1f), 0.0f, st));
        g->addChild (std::make_unique<F> (id ("metxa"), vn + "Metxa", len, s.len, ms));
        g->addChild (std::make_unique<F> (id ("bombeta"), vn + "Bombeta", R (0, 1), s.bomb, pct));
        g->addChild (std::make_unique<F> (id ("fum"), vn + "Fum", R (0, 1), s.fum, pct));
        g->addChild (std::make_unique<juce::AudioParameterChoice> (id ("model"), vn + "Model", modelNames()[(size_t) v], s.model));
        g->addChild (std::make_unique<juce::AudioParameterChoice> (id ("cop"), vn + "Tipus de cop", juce::StringArray { "Impuls", "Soroll", "Fusta", "Metall", "Petard" }, s.click));
        g->addChild (std::make_unique<F> (id ("cos"), vn + "Cos", R (0, 1), s.cos, pct));
        g->addChild (std::make_unique<F> (id ("brill"), vn + "Brillantor", R (0, 1), s.brill, pct));
        g->addChild (std::make_unique<F> (id ("vel"), vn + U ("Dinàmica"), R (0, 1), 0.7f, pct));
        g->addChild (std::make_unique<F> (id ("ample"), vn + "Amplada", R (0, 1), v >= clap ? 0.5f : 0.15f, pct));
        g->addChild (std::make_unique<F> (id ("sala"), vn + "Sala", R (0, 1), s.sala, pct));
        g->addChild (std::make_unique<F> (id ("volum"), vn + "Volum", R (-60, 12, 0.1f, 2.5f), 0.0f, db));
        g->addChild (std::make_unique<F> (id ("pan"), vn + "Panorama", R (-1, 1), 0.0f, pn));
        juce::StringArray inv; for (auto& n : kInventNames) inv.add (U (n.ca));
        for (int i = 0; i < kSlots; ++i)
        {
            const auto n = juce::String (i + 1);
            g->addChild (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { pid (v, "inv") + n + "t", 1 }, vn + "Invent " + n, inv, kHomeInvents[v][i]));
            g->addChild (std::make_unique<F> (juce::ParameterID { pid (v, "inv") + n, 1 }, vn + "Invent " + n + " quantitat", R (0, 1), 0.0f, pct));
        }
        l.add (std::move (g));
    }
    juce::StringArray vs; for (auto& n : kVoiceNames) vs.add (U (n.ca));
    l.add (std::make_unique<F> (juce::ParameterID { "sortida", 1 }, "Sortida", R (-24, 12, 0.1f), 0.0f, db));
    l.add (std::make_unique<F> (juce::ParameterID { "mida", 1 }, "Mida de la sala", R (0, 1), 0.4f, pct));
    const auto x = kitExtra (0);
    l.add (std::make_unique<F> (juce::ParameterID { "cola", 1 }, "Cola", R (0, 1), x.cola, pct));
    l.add (std::make_unique<F> (juce::ParameterID { "flama", 1 }, "Flama", R (0, 1), x.flama, pct));
    l.add (std::make_unique<F> (juce::ParameterID { "bombeig", 1 }, "Bombeig", R (0, 1), x.bombeig, pct));
    l.add (std::make_unique<F> (juce::ParameterID { "huma", 1 }, U ("Humà"), R (0, 1), 0.1f, pct));
    l.add (std::make_unique<F> (juce::ParameterID { "swing", 1 }, "Swing", R (0, 1), x.swing, pct));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "ritme", 1 }, "Ritme amb el DAW", false));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "separades", 1 }, "Sortides separades", false));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "teclat", 1 }, "Teclat afinat", vs, 0));
    return l;
}

MascletProcessor::MascletProcessor()
    : AudioProcessor ([] { auto b = BusesProperties().withOutput ("Mescla", juce::AudioChannelSet::stereo(), true);
                           for (auto& n : kVoiceNames) b = b.withOutput (U (n.ca), juce::AudioChannelSet::stereo(), false); return b; }()),
      apvts (*this, nullptr, "MASCLET", layout())
{
    static const char* ids[] = { "model", "cop", "foc", "metxa", "bombeta", "fum", "cos", "brill", "vel", "ample", "sala", "volum", "pan", "inv1t", "inv2t", "inv3t", "inv4t", "inv1", "inv2", "inv3", "inv4" };
    for (int v = 0; v < numVoices; ++v)
    {
        for (int r = 0; r < numRaw; ++r) { raw[(size_t) v][(size_t) r] = apvts.getRawParameterValue (pid (v, ids[r])); jassert (raw[(size_t) v][(size_t) r] != nullptr); }
        trim[(size_t) v] = styleGainDb (0, v); auto c = makeCurves (styles()[0].v[v]);
        for (int k = 0; k < numCurves; ++k) setCurve (v, k, c[(size_t) k]);
    }
    rawOut = apvts.getRawParameterValue ("sortida"); rawRoom = apvts.getRawParameterValue ("mida"); rawKeys = apvts.getRawParameterValue ("teclat");
    rawGlue = apvts.getRawParameterValue ("cola"); rawFlame = apvts.getRawParameterValue ("flama"); rawDuck = apvts.getRawParameterValue ("bombeig"); rawHuman = apvts.getRawParameterValue ("huma");
    rawSwing = apvts.getRawParameterValue ("swing"); rawFollow = apvts.getRawParameterValue ("ritme"); rawSplit = apvts.getRawParameterValue ("separades");
    loadGroove (0);
}

bool MascletProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto o = b.getMainOutputChannelSet();
    if (o != juce::AudioChannelSet::stereo() && o != juce::AudioChannelSet::mono()) return false;
    for (int i = 1; i < b.outputBuses.size(); ++i) if (! b.outputBuses[i].isDisabled() && b.outputBuses[i] != juce::AudioChannelSet::stereo() && b.outputBuses[i] != juce::AudioChannelSet::mono()) return false;
    return true;
}

void MascletProcessor::note (const juce::String& what)
{
    auto dir = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("JUCE/Masclet/Diagnostic"); if (! dir.isDirectory()) return;
    juce::String s; s << juce::Time::getCurrentTime().toString (false, true, true, true) << "  " << juce::String::toHexString ((juce::pointer_sized_int) this).getLastCharacters (6) << "  " << juce::PluginHostType().getHostDescription() << "  " << what << ":";
    for (int i = 0; i < getBusCount (false); ++i) s << " " << getChannelCountOfBus (false, i);
    dir.getChildFile ("logic.txt").appendText (s + "\n");
}

void MascletProcessor::prepareToPlay (double s, int)
{
    note ("prepara " + juce::String (s));
    sr = s; engine.prepare (s); roomTail = 0; freePpq = 0; uiStep = -1;
}

VoiceParams MascletProcessor::readVoice (int v) const
{
    const auto& r = raw[(size_t) v]; auto g = [&r] (int i) { return r[(size_t) i]->load (std::memory_order_relaxed); };
    VoiceParams p;
    p.model = (int) g (rModel); p.clickType = (int) g (rClick); p.foc = g (rFoc); p.metxa = g (rMetxa); p.bombeta = g (rBombeta); p.fum = g (rFum);
    p.cos = g (rCos); p.brill = g (rBrill); p.vel = g (rVel); p.ample = g (rAmple); p.sala = g (rSala); p.pan = g (rPan);
    const float db = g (rVolum); p.gain = db < -59.5f ? 0.0f : std::pow (10.0f, (db + trim[(size_t) v].load (std::memory_order_relaxed)) * 0.05f);
    for (int i = 0; i < kSlots; ++i) { auto& x = p.inv[juce::jlimit (0, numInvents - 1, (int) g (rInvT + i))]; x = juce::jmax (x, g (rInvA + i)); }
    p.inv[iRes] = 0;
    return p;
}

void MascletProcessor::addEvent (Ev e)
{
    if (numEvents >= (int) events.size()) return;
    int i = numEvents++; for (; i > 0 && events[(size_t) i - 1].pos > e.pos; --i) events[(size_t) i] = events[(size_t) i - 1];
    events[(size_t) i] = e;
}
// els passos que cauen dins d'aquest bloc, amb swing i cada fila amb la seva llargada
void MascletProcessor::collectGroove (double ppq, double bps, int n)
{
    const double end = ppq + bps * n, sw = rawSwing->load() * 0.5;
    for (auto k = (juce::int64) std::floor (ppq * 4) - 1; k <= (juce::int64) std::ceil (end * 4); ++k)
    {
        if (k < 0) continue;
        const double t = ((double) k + ((k & 1) != 0 ? sw : 0.0)) * 0.25;
        if (t < ppq - 1.0e-9 || t >= end - 1.0e-9) continue;
        const int pos = juce::jlimit (0, n - 1, (int) std::round ((t - ppq) / bps)); uiStep = (int) (k % 5040);
        for (int l = 0; l < numLanes; ++l) if (const int v = steps[(size_t) l][(size_t) (k % laneLen[(size_t) l].load())].load(); v > 0) addEvent ({ pos, 0, l, (float) v / 127.0f });
    }
}

void MascletProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    buffer.clear();
    if (buffer.getNumChannels() == 0 || total == 0) return;

    for (int v = 0; v < numVoices; ++v)
        engine.params[(size_t) v] = readVoice (v);
    engine.master = 1.41f * std::pow (10.0f, rawOut->load() * 0.05f); engine.chromatic = (int) rawKeys->load();
    engine.glue = rawGlue->load(); engine.flame = rawFlame->load(); engine.duck = rawDuck->load(); engine.human = rawHuman->load();
    if (const int r = request.exchange (0); r > 0) engine.trigger (r - 1, 0.95f);

    // notes i ritme, ordenats
    numEvents = 0;
    for (const auto m : midi) if (m.numBytes >= 3 && (m.data[0] & 0xf0) == 0x90 && m.data[2] > 0) addEvent ({ m.samplePosition, m.data[1], -1, (float) m.data[2] / 127.0f });
    double ppq = 0; bool playing = false;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto x = pos->getBpm()) bpmNow = juce::jlimit (20.0, 400.0, *x); if (auto q = pos->getPpqPosition()) { ppq = *q; playing = pos->getIsPlaying(); } }
    uiBpm = (float) bpmNow; const double bps = bpmNow / 60.0 / sr;
    if (playing && (rawFollow->load() > 0.5f || freeRun.load())) collectGroove (ppq, bps, total);
    else if (! playing && freeRun.load()) { collectGroove (freePpq, bps, total); freePpq += bps * total; }
    else { freePpq = 0; uiStep = -1; }

    auto main = getBusBuffer (buffer, false, 0);
    const bool split = rawSplit->load() > 0.5f;           // en AU totes les sortides consten sempre com a obertes: mana l'interruptor, no el bus
    for (int pos = 0, ev = 0; pos < total;)
    {
        for (; ev < numEvents && events[(size_t) ev].pos <= pos; ++ev)
        {
            const auto& e = events[(size_t) ev];
            if (e.lane < 0) engine.noteOn (e.note, e.vel); else engine.noteOn (kLaneNote[e.lane], e.vel);
        }
        int stop = juce::jmin (total, pos + kChunk); if (ev < numEvents) stop = juce::jmin (stop, events[(size_t) ev].pos);
        const int n = stop - pos; for (int i = 0; i < 4; ++i) std::fill_n (tmp[(size_t) i].data(), n, 0.0f);
        auto *L = tmp[0].data(), *R = tmp[1].data(), *sL = tmp[2].data(), *sR = tmp[3].data(), *a = tmp[4].data(), *b = tmp[5].data(), *g = tmp[6].data();
        engine.duckCurve (g, n);
        for (int v = 0; v < numVoices; ++v)
        {
            std::fill_n (a, n, 0.0f); std::fill_n (b, n, 0.0f);
            if (! engine.renderVoice (v, a, b, n)) continue;
            roomTail = (int) (sr * 7.0);
            if (v != bombo) for (int i = 0; i < n; ++i) { a[i] *= g[i]; b[i] *= g[i]; }
            const float sala = engine.params[(size_t) v].sala; for (int i = 0; i < n; ++i) { sL[i] += a[i] * sala; sR[i] += b[i] * sala; }
            // amb «Sortides separades», cada veu surt per la seva; si no, tot a la mescla
            auto* bus = split ? getBus (false, v + 1) : nullptr;
            if (bus != nullptr && bus->isEnabled()) { auto out = getBusBuffer (buffer, false, v + 1); if (out.getNumChannels() >= 2) { out.copyFrom (0, pos, a, n); out.copyFrom (1, pos, b, n); } else if (out.getNumChannels() == 1) for (int i = 0; i < n; ++i) out.setSample (0, pos + i, 0.5f * (a[i] + b[i])); }
            else for (int i = 0; i < n; ++i) { L[i] += a[i]; R[i] += b[i]; }
        }
        if (roomTail > 0) { roomTail -= n; engine.room.process (sL, sR, n, rawRoom->load()); for (int i = 0; i < n; ++i) { L[i] += sL[i]; R[i] += sR[i]; } }
        engine.output (L, R, n);
        if (main.getNumChannels() >= 2) { main.copyFrom (0, pos, L, n); main.copyFrom (1, pos, R, n); }
        else for (int i = 0; i < n; ++i) main.setSample (0, pos + i, 0.5f * (L[i] + R[i]));
        pos = stop;
    }
}

// ------------------------------------------------------------------ corbes i estils
Nodes MascletProcessor::getCurve (int v, int c) const { const juce::ScopedLock l (curveLock); return nodes[(size_t) v][(size_t) c]; }
void MascletProcessor::setCurve (int v, int c, Nodes n)
{
    const juce::ScopedLock l (curveLock);
    engine.curves[(size_t) v][(size_t) c].set (n); nodes[(size_t) v][(size_t) c] = std::move (n); ++curveVersion;
}
void MascletProcessor::setParam (const juce::String& id, float plain)
{
    if (auto* q = apvts.getParameter (id)) { const float n = q->convertTo0to1 (plain); if (std::abs (n - q->getValue()) > 1.0e-6f) { q->beginChangeGesture(); q->setValueNotifyingHost (n); q->endChangeGesture(); } }
}
void MascletProcessor::applyStyle (int v, int st)
{
    if (st < 0 || st >= getNumPrograms()) return;
    const auto& s = styles()[(size_t) st].v[v]; auto c = makeCurves (s);
    for (int k = 0; k < numCurves; ++k) setCurve (v, k, c[(size_t) k]);
    for (auto& [w, x] : std::initializer_list<std::pair<const char*, float>> { { "model", (float) s.model }, { "cop", (float) s.click }, { "foc", 0.0f }, { "metxa", s.len }, { "bombeta", s.bomb },
             { "fum", s.fum }, { "cos", s.cos }, { "brill", s.brill }, { "sala", s.sala }, { "volum", 0.0f } })
        setParam (pid (v, w), x);
    trim[(size_t) v] = styleGainDb (st, v);
    std::vector<Inv> inv; for (auto& i : { s.i0, s.i1, s.i2 }) if (i.t != iRes) inv.push_back (i);
    for (int h : kHomeInvents[v]) if (inv.size() < kSlots && std::none_of (inv.begin(), inv.end(), [h] (auto& i) { return i.t == h; })) inv.push_back ({ h, 0.0f });
    for (int i = 0; i < kSlots; ++i) { const auto n = juce::String (i + 1); setParam (pid (v, "inv") + n + "t", (float) inv[(size_t) i].t); setParam (pid (v, "inv") + n, inv[(size_t) i].a); }
    vStyle[(size_t) v] = st;
}
void MascletProcessor::surprise (int v)
{
    auto rnd = [this] (float lo, float hi) { return lo + (hi - lo) * dice.nextFloat(); };
    // la forma ve d'un estil a l'atzar; la resta, dels daus
    const auto& s = styles()[(size_t) dice.nextInt (getNumPrograms())].v[v]; auto c = makeCurves (s);
    const float up = rnd (-0.045f, 0.045f); for (auto& n : c[cFoc]) { n.y = juce::jlimit (0.0f, 1.0f, n.y + up); n.bend = juce::jlimit (-1.0f, 1.0f, n.bend + rnd (-0.5f, 0.5f)); }
    if (dice.nextFloat() < 0.35f && c[cMetxa].size() > 3) c[cMetxa][2].y = juce::jlimit (0.0f, 1.0f, c[cMetxa][2].y + rnd (-0.25f, 0.4f));
    for (int k = 0; k < numCurves; ++k) setCurve (v, k, c[(size_t) k]);
    setParam (pid (v, "model"), v == barregeta ? (float) s.model : (float) dice.nextInt (modelNames()[(size_t) v].size())); setParam (pid (v, "cop"), (float) dice.nextInt (5));
    setParam (pid (v, "foc"), 0); setParam (pid (v, "metxa"), s.len * rnd (0.7f, 1.4f)); setParam (pid (v, "bombeta"), juce::jlimit (0.0f, 1.0f, s.bomb + rnd (-0.3f, 0.3f)));
    setParam (pid (v, "fum"), s.fum * rnd (0.4f, 1.4f)); setParam (pid (v, "cos"), juce::jlimit (0.0f, 1.0f, s.cos + rnd (-0.3f, 0.3f))); setParam (pid (v, "brill"), s.brill); setParam (pid (v, "sala"), s.sala);
    std::array<int, numInvents - 1> bag; std::iota (bag.begin(), bag.end(), 1); for (size_t i = bag.size() - 1; i > 0; --i) std::swap (bag[i], bag[(size_t) dice.nextInt ((int) i + 1)]);
    const int on = 1 + dice.nextInt (3);
    for (int i = 0; i < kSlots; ++i) { const auto n = juce::String (i + 1); setParam (pid (v, "inv") + n + "t", (float) bag[(size_t) i]); setParam (pid (v, "inv") + n, i < on ? rnd (0.2f, 0.85f) : 0.0f); }
    // volum: es mesura el so nou i es deixa al nivell que toca a l'instrument
    auto e = std::make_unique<Engine>(); e->prepare (48000); for (int k = 0; k < numCurves; ++k) e->curves[(size_t) v][(size_t) k].set (c[(size_t) k]);
    auto p = readVoice (v); p.gain = 1; p.pan = 0; e->params[(size_t) v] = p;
    trim[(size_t) v] = juce::jlimit (-40.0f, 6.0f, kMixDb[(size_t) v] - 10.0f - loudnessOf (*e, v, 48000)); setParam (pid (v, "volum"), 0);
    vStyle[(size_t) v] = -1;
}
void MascletProcessor::surpriseKit()
{
    const int pool[3] { dice.nextInt (getNumPrograms()), dice.nextInt (getNumPrograms()), dice.nextInt (getNumPrograms()) };
    for (int v = 0; v < numVoices; ++v) { if (dice.nextFloat() < 0.35f) surprise (v); else applyStyle (v, pool[dice.nextInt (3)]); }
}

// ------------------------------------------------------------------ ritme
void MascletProcessor::loadGroove (int k)
{
    const auto x = kitExtra (k); const auto& g = grooves()[(size_t) x.groove];
    for (int l = 0; l < numLanes; ++l) { laneLen[(size_t) l] = 16; for (int s = 0; s < 16; ++s) steps[(size_t) l][(size_t) s] = stepVel (g[(size_t) l][s]); }
    ++grooveVersion;
}
bool MascletProcessor::grooveIsKit() const
{
    const auto& g = grooves()[(size_t) kitExtra (kit).groove];
    for (int l = 0; l < numLanes; ++l) { if (laneLen[(size_t) l] != 16) return false; for (int s = 0; s < 16; ++s) if (steps[(size_t) l][(size_t) s] != stepVel (g[(size_t) l][s])) return false; }
    return true;
}
void MascletProcessor::newGroove()
{
    // columna vertebral d'un ritme, files d'altres, i quatre pessics: així surt nou però es balla
    const auto& base = grooves()[(size_t) dice.nextInt ((int) grooves().size())];
    for (int l = 0; l < numLanes; ++l)
    {
        const auto& g = l <= lClap || dice.nextFloat() < 0.4f ? base : grooves()[(size_t) dice.nextInt ((int) grooves().size())];
        static constexpr int odd[] { 12, 14, 6, 7, 10 }; laneLen[(size_t) l] = l >= lToms && dice.nextFloat() < 0.35f ? odd[dice.nextInt (5)] : 16;
        for (int s = 0; s < 16; ++s) { int v = stepVel (g[(size_t) l][s]); if (l > lBombo && dice.nextFloat() < 0.07f) v = v > 0 ? 0 : 50 + dice.nextInt (40); steps[(size_t) l][(size_t) s] = v; }
    }
    ++grooveVersion;
}

// ------------------------------------------------------------------ desfer
void MascletProcessor::snapshot()
{
    juce::MemoryBlock b; getStateInformation (b);
    if (histPos >= 0 && history[(size_t) histPos] == b) return;
    history.resize ((size_t) (histPos + 1)); history.push_back (std::move (b)); if (history.size() > 60) history.erase (history.begin());
    histPos = (int) history.size() - 1;
}
void MascletProcessor::travel (int dir)
{
    const int to = histPos + dir; if (to < 0 || to >= (int) history.size()) return;
    histPos = to; const int l = getLanguage(); const auto b = history[(size_t) to]; setStateInformation (b.getData(), (int) b.getSize()); setLanguage (l);
    getStateInformation (history[(size_t) to]);
}

// ------------------------------------------------------------------ exportar
juce::File MascletProcessor::writeWav (const juce::AudioBuffer<float>& b, const juce::String& name, double rate)
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ChampinAudio Masclet"); dir.createDirectory();
    auto f = dir.getChildFile (juce::File::createLegalFileName (name) + ".wav"); f.deleteFile();
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream()); if (os == nullptr) return {};
    juce::WavAudioFormat w; if (auto wr = w.createWriterFor (os, juce::AudioFormatWriterOptions().withSampleRate (rate).withNumChannels (2).withBitsPerSample (24))) { wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); return f; }
    return {};
}
juce::File MascletProcessor::renderVoiceWav (int v)
{
    // un altre Masclet igual que aquest, fora del fil d'àudio
    MascletProcessor q; juce::MemoryBlock st; getStateInformation (st); q.setStateInformation (st.getData(), (int) st.getSize()); q.setPlayConfigDetails (0, 2, sr, 512); q.prepareToPlay (sr, 512);
    q.setParam ("huma", 0);
    juce::AudioBuffer<float> out (2, (int) (sr * 10)); juce::MidiBuffer m; q.audition (v); int last = 0;
    for (int p = 0; p + 512 <= out.getNumSamples(); p += 512) { juce::AudioBuffer<float> x (out.getArrayOfWritePointers(), 2, p, 512); q.processBlock (x, m); if (x.getMagnitude (0, 512) > 1.0e-4f) last = p + 512; else if (p - last > sr) break; }
    out.setSize (2, juce::jmax (512, last), true);
    return writeWav (out, "Masclet " + U (kVoiceNames[(size_t) v].ca) + " " + juce::String (juce::Time::getCurrentTime().formatted ("%H%M%S")), sr);
}
juce::File MascletProcessor::renderGrooveWav()
{
    MascletProcessor q; juce::MemoryBlock st; getStateInformation (st); q.setStateInformation (st.getData(), (int) st.getSize()); q.setPlayConfigDetails (0, 2, sr, 512); q.prepareToPlay (sr, 512);
    q.bpmNow = bpmNow; q.freeRun = true; const int bar = (int) std::round (sr * 240.0 / bpmNow);
    // dues voltes de dos compassos: es queda la segona, que ja porta les cues, i el bucle no es nota
    juce::AudioBuffer<float> out (2, bar * 4); juce::MidiBuffer m;
    for (int p = 0; p < out.getNumSamples(); p += 512) { juce::AudioBuffer<float> x (out.getArrayOfWritePointers(), 2, p, juce::jmin (512, out.getNumSamples() - p)); q.processBlock (x, m); }
    juce::AudioBuffer<float> loop (2, bar * 2); for (int c = 0; c < 2; ++c) loop.copyFrom (c, 0, out, c, bar * 2, bar * 2);
    return writeWav (loop, "Masclet ritme " + juce::String (juce::roundToInt (bpmNow)) + " bpm " + juce::Time::getCurrentTime().formatted ("%H%M%S"), sr);
}
juce::File MascletProcessor::writeGrooveMidi()
{
    juce::MidiMessageSequence t; const double sw = rawSwing->load() * 0.5; bool all16 = true; for (auto& l : laneLen) all16 &= l == 16; const int n = all16 ? 16 : 64;
    for (int k = 0; k < n; ++k) for (int l = 0; l < numLanes; ++l) if (const int v = steps[(size_t) l][(size_t) (k % laneLen[(size_t) l].load())]; v > 0)
    { const double at = (k + ((k & 1) ? sw : 0.0)) * 240.0; t.addEvent (juce::MidiMessage::noteOn (1, kLaneNote[l], (juce::uint8) v), at); t.addEvent (juce::MidiMessage::noteOff (1, kLaneNote[l]), at + 110); }
    t.updateMatchedPairs(); t.addEvent (juce::MidiMessage::endOfTrack(), n * 240.0); juce::MidiFile mf; mf.setTicksPerQuarterNote (960); mf.addTrack (t);
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ChampinAudio Masclet"); dir.createDirectory(); auto f = dir.getChildFile ("Masclet ritme.mid"); f.deleteFile();
    if (auto os = f.createOutputStream()) { mf.writeTo (*os); return f; }
    return {};
}
void MascletProcessor::setCurrentProgram (int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    const bool follow = grooveIsKit();                    // un ritme retocat a mà no es perd en canviar de kit
    for (int v = 0; v < numVoices; ++v) applyStyle (v, i);
    const auto x = kitExtra (i); setParam ("cola", x.cola); setParam ("flama", x.flama); setParam ("bombeig", x.bombeig);
    if (follow) { loadGroove (i); setParam ("swing", x.swing); }
    kit = i;
}
const juce::String MascletProcessor::getProgramName (int i)
{
    if (i < 0 || i >= getNumPrograms()) return {};
    const auto& n = styles()[(size_t) i].name; const int l = getLanguage();
    return U (l == 0 ? n.ca : l == 1 ? n.es : n.en);
}

// ------------------------------------------------------------------ estat
void MascletProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("kit", kit, nullptr);
    st.removeChild (st.getChildWithName ("CORBES"), nullptr);
    juce::ValueTree cs ("CORBES");
    for (int v = 0; v < numVoices; ++v)
    {
        juce::ValueTree t ("VEU"); t.setProperty ("id", kVoiceIds[(size_t) v], nullptr); t.setProperty ("estil", vStyle[(size_t) v], nullptr); t.setProperty ("trim", juce::String (trim[(size_t) v].load(), 2), nullptr);
        static const char* cn[] = { "foc", "metxa", "bombeta" };
        for (int c = 0; c < numCurves; ++c)
        {
            juce::StringArray a; for (auto& n : getCurve (v, c)) { a.add (juce::String (n.x, 5)); a.add (juce::String (n.y, 5)); a.add (juce::String (n.bend, 4)); }
            t.setProperty (cn[c], a.joinIntoString (" "), nullptr);
        }
        cs.appendChild (t, nullptr);
    }
    st.appendChild (cs, nullptr);
    st.removeChild (st.getChildWithName ("RITME"), nullptr); juce::ValueTree gr ("RITME");
    for (int l = 0; l < numLanes; ++l) { juce::StringArray a; a.add (juce::String (laneLen[(size_t) l].load())); for (auto& x : steps[(size_t) l]) a.add (juce::String (x.load())); gr.setProperty ("f" + juce::String (l), a.joinIntoString (" "), nullptr); }
    st.appendChild (gr, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void MascletProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto st = juce::ValueTree::fromXml (*xml);
    auto cs = st.getChildWithName ("CORBES");
    for (auto t : cs)
        for (int v = 0; v < numVoices; ++v)
            if (t["id"].toString() == kVoiceIds[(size_t) v])
            {
                vStyle[(size_t) v] = juce::jlimit (-1, getNumPrograms() - 1, (int) t.getProperty ("estil", 0));
                trim[(size_t) v] = juce::jlimit (-60.0f, 24.0f, t["trim"].toString().getFloatValue());
                static const char* cn[] = { "foc", "metxa", "bombeta" };
                for (int c = 0; c < numCurves; ++c)
                {
                    juce::StringArray a; a.addTokens (t[cn[c]].toString(), " ", ""); Nodes n; float px = 0;
                    for (int i = 0; i + 2 < a.size() && n.size() < 32; i += 3)
                    { px = juce::jlimit (px, 1.0f, a[i].getFloatValue()); n.push_back ({ px, juce::jlimit (0.0f, 1.0f, a[i + 1].getFloatValue()), juce::jlimit (-1.0f, 1.0f, a[i + 2].getFloatValue()) }); }
                    if (! n.empty()) setCurve (v, c, std::move (n));
                }
            }
    st.removeChild (cs, nullptr);
    if (auto gr = st.getChildWithName ("RITME"); gr.isValid())
    {
        for (int l = 0; l < numLanes; ++l) { juce::StringArray a; a.addTokens (gr["f" + juce::String (l)].toString(), " ", ""); if (a.size() < 17) continue; laneLen[(size_t) l] = juce::jlimit (1, 16, a[0].getIntValue()); for (int i = 0; i < 16; ++i) steps[(size_t) l][(size_t) i] = juce::jlimit (0, 127, a[i + 1].getIntValue()); }
        st.removeChild (gr, nullptr); ++grooveVersion;
    }
    kit = juce::jlimit (0, getNumPrograms() - 1, (int) st.getProperty ("kit", 0));
    apvts.replaceState (st);
}

juce::AudioProcessorEditor* MascletProcessor::createEditor() { return new MascletEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MascletProcessor(); }
