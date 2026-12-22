#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace traca;
static const char* kMacro[4] = { "cos", "brillo", "moviment", "espai" };

juce::AudioProcessorValueTreeState::ParameterLayout TracaProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& d : paramDefs())
    {
        auto name = juce::String::fromUTF8 (d.name.ca);
        if (d.kind == Kind::choice) { juce::StringArray c; for (auto& t : d.choices) c.add (juce::String::fromUTF8 (t.ca)); l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { d.id, 2 }, name, c, (int) d.def)); }
        else if (std::string (d.id) == "octave") l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { d.id, 2 }, name, -2, 2, 0));
        else { juce::NormalisableRange<float> r (d.lo, d.hi); if (d.skew > d.lo && d.skew < d.hi) r.setSkewForCentre (d.skew);
               const float span = d.hi - d.lo; const int dec = span >= 50 ? 0 : span > 5 ? 1 : 2; juce::String unit = d.unit;
               l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { d.id, 2 }, name, r, d.def,
                   juce::AudioParameterFloatAttributes().withStringFromValueFunction ([dec, unit] (float v, int) { if (std::abs (v) < 0.005f) v = 0; return juce::String (v, dec) + (unit.isEmpty() ? "" : " " + unit); }))); }
    }
    juce::StringArray st; for (auto& s : styles()) st.add (juce::String::fromUTF8 (s.ca));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "style", 2 }, "Estil", st, 0));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "phrase", 2 }, "Frase", 0, 11, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "energy", 2 }, "Energia", juce::StringArray { "Suau", "Base", "Plena" }, 1));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "latch", 2 }, "Latch", false));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "swing", 2 }, "Swing", juce::NormalisableRange<float> (0, 0.4f), 0));
    const char* mn[4] = { "Cos", "Brillo", "Moviment", "Espai" }; const float md[4] = { 0.5f, 0.5f, 0.3f, 0.3f };
    for (int i = 0; i < 4; ++i) l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { kMacro[i], 2 }, mn[i], juce::NormalisableRange<float> (0, 1), md[i]));
    return l;
}

TracaProcessor::TracaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "TRACA", layout())
{
    for (auto& d : paramDefs()) raw.push_back (apvts.getRawParameterValue (d.id));
    pStyle = apvts.getRawParameterValue ("style"); pPhrase = apvts.getRawParameterValue ("phrase"); pEnergy = apvts.getRawParameterValue ("energy");
    pLatch = apvts.getRawParameterValue ("latch"); pSwing = apvts.getRawParameterValue ("swing");
    for (int i = 0; i < 4; ++i) pMacro[i] = apvts.getRawParameterValue (kMacro[i]);
    setCurrentProgram (0);
}

void TracaProcessor::prepareToPlay (double sr, int) { engine.prepare (sr); }

void TracaProcessor::setParam (const juce::String& id, float v)
{ if (auto* p = apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }

void TracaProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buf.clear();
    const auto& defs = paramDefs();
    for (size_t i = 0; i < defs.size(); ++i) defs[i].apply (engine.p, raw[i]->load());
    engine.p.cos = pMacro[0]->load(); engine.p.brillo = pMacro[1]->load(); engine.p.moviment = pMacro[2]->load(); engine.p.espai = pMacro[3]->load();
    engine.style = (int) pStyle->load(); engine.latch = pLatch->load() > 0.5f; engine.swingAmt = pSwing->load();
    engine.energy = (float) pEnergy->load() * 0.5f;
    // la frase pot venir del paràmetre o de les tecles / pads; el paràmetre mana si l'usuari el toca
    const int ph = (int) pPhrase->load();
    // canviar frase, estil o latch mentre sona: apaga les veus perquè cap nota es quedi penjada
    const int sty = (int) pStyle->load(); const bool lat = pLatch->load() > 0.5f;
    if (ph != lastPhraseParam || sty != lastStyleParam || lat != lastLatchParam) engine.releaseAll();
    if (ph != lastPhraseParam) { engine.phrase = ph; lastPhraseParam = ph; }
    lastStyleParam = sty; lastLatchParam = lat;

    double ppq = 0, bpm = 120; bool playing = false;
    if (auto* h = getPlayHead()) if (auto pos = h->getPosition())
    { if (auto b = pos->getBpm()) bpm = *b; if (auto q = pos->getPpqPosition()) ppq = *q; playing = pos->getIsPlaying(); }
    lastBpm = bpm;
    float* L = buf.getWritePointer (0); float* R = buf.getWritePointer (buf.getNumChannels() > 1 ? 1 : 0);
    int pos = 0; const int n = buf.getNumSamples(); const double spb = 60.0 / bpm * getSampleRate();
    for (const auto m : midi)
    {
        const auto msg = m.getMessage(); const int at = juce::jlimit (0, n, m.samplePosition);
        if (at > pos) { engine.process (L + pos, R + pos, at - pos, ppq + pos / spb, bpm, playing); pos = at; }
        if (msg.isNoteOn())
        {
            if (msg.getChannel() == 10 && msg.getNoteNumber() >= 36 && msg.getNoteNumber() <= 51) engine.padHit (msg.getNoteNumber() - 36);   // pads del Launchkey (Drum)
            else engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        }
        else if (msg.isNoteOff()) { if (msg.getChannel() != 10) engine.noteOff (msg.getNoteNumber()); }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine.allNotesOff();
    }
    if (pos < n) engine.process (L + pos, R + pos, n - pos, ppq + pos / spb, bpm, playing);
    if (buf.getNumChannels() > 1 && L == R) buf.copyFrom (1, 0, buf, 0, 0, n);
    midi.clear();
}

void TracaProcessor::setCurrentProgram (int i)
{
    const auto& ps = presets(); if (i < 0 || i >= (int) ps.size()) return;
    currentPreset = i;
    Params p; ps[(size_t) i].make (p);
    for (auto& d : paramDefs()) setParam (d.id, d.get (p));
    setParam ("style", (float) ps[(size_t) i].style); setParam ("phrase", (float) ps[(size_t) i].phrase);
    setParam ("swing", styles()[(size_t) ps[(size_t) i].style].swing);
    const float md[4] = { 0.5f, 0.5f, 0.3f, 0.3f }; for (int k = 0; k < 4; ++k) setParam (kMacro[k], md[k]);
    engine.phrase = ps[(size_t) i].phrase;
}

juce::File TracaProcessor::writePhraseMidi()
{
    auto notes = engine.renderPhrase (2);
    juce::MidiMessageSequence seq; const int tpq = 960, step = tpq / 4;
    seq.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / lastBpm)), 0);
    for (auto& n : notes)
    { seq.addEvent (juce::MidiMessage::noteOn (1, juce::jlimit (0, 127, n.note), (juce::uint8) n.vel), n.step * step);
      seq.addEvent (juce::MidiMessage::noteOff (1, juce::jlimit (0, 127, n.note)), (n.step + n.len) * step - 10); }
    seq.updateMatchedPairs();
    juce::MidiFile mf; mf.setTicksPerQuarterNote (tpq); mf.addTrack (seq);
    const auto& st = styles()[(size_t) engine.style];
    auto name = juce::String ("Traca ") + juce::String::fromUTF8 (st.phrases[(size_t) engine.phrase].name) + " " + juce::String (engine.chordText) + ".mid";
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (juce::File::createLegalFileName (name));
    f.deleteFile(); juce::FileOutputStream os (f); if (os.openedOk()) mf.writeTo (os);
    return f;
}

void TracaProcessor::getStateInformation (juce::MemoryBlock& mb)
{
    auto st = apvts.copyState(); st.setProperty ("traca2", 1, nullptr); st.setProperty ("lang", (int) lang, nullptr); st.setProperty ("preset", currentPreset, nullptr);
    std::unique_ptr<juce::XmlElement> x (st.createXml()); copyXmlToBinary (*x, mb);
}
void TracaProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> x (getXmlFromBinary (data, size)); if (x == nullptr) return;
    auto st = juce::ValueTree::fromXml (*x); if (! st.isValid()) return;
    lang = (champin::Lang) (int) st.getProperty ("lang", 0);
    if (! (bool) st.getProperty ("traca2", false)) { setCurrentProgram ((int) st.getProperty ("program", 0)); return; }   // sessió de la 0.1
    if (st.hasType (apvts.state.getType())) apvts.replaceState (st);
    currentPreset = (int) st.getProperty ("preset", 0);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TracaProcessor(); }
