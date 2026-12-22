#include "PluginProcessor.h"
#include "VoltaCard.h"
#include "PluginEditor.h"

using namespace volta;

namespace
{
    // ordre dels punters crus
    enum { P_sala, P_predelay, P_durada, P_mida, P_porta, P_spkX, P_spkY, P_micX, P_micY, P_altaveu, P_micro,
           P_cinta, P_wow, P_valvula, P_greus, P_aguts, P_edat, P_ambient, P_ress, P_nota, P_mix, P_sortida, P_Count };

    const char* rawIds[P_Count] = { ids::sala, ids::predelay, ids::durada, ids::mida, ids::porta, ids::spkX, ids::spkY,
                                    ids::micX, ids::micY, ids::altaveu, ids::micro, ids::cinta, ids::wow, ids::valvula,
                                    ids::greus, ids::aguts, ids::edat, ids::ambient, ids::ress, ids::nota, ids::mix, ids::sortida };

    juce::ApplicationProperties& appProps()
    {
        static juce::ApplicationProperties props;
        static bool init = false;
        if (! init)
        {
            juce::PropertiesFile::Options o;
            o.applicationName     = "Volta";
            o.filenameSuffix      = ".settings";
            o.folderName          = "Dani Tejedor/Volta";
            o.osxLibrarySubFolder = "Application Support";
            props.setStorageParameters (o);
            init = true;
        }
        return props;
    }
}

int VoltaProcessor::getLanguage()
{
    auto* f = appProps().getUserSettings();
    if (f != nullptr && f->containsKey ("idioma"))
        return juce::jlimit (0, 2, f->getIntValue ("idioma"));

    // Idioma de la interfície del sistema (no el format regional): "ca", "ca-ES", "ca-ES-valencia"…
    auto sys = juce::SystemStats::getDisplayLanguage().toLowerCase();
    if (sys.isEmpty()) sys = juce::SystemStats::getUserLanguage().toLowerCase();
    if (sys.startsWith ("ca")) return CA;
    if (sys.startsWith ("es")) return ES;
    if (sys.startsWith ("en")) return EN;
    return CA;
}

void VoltaProcessor::setLanguage (int lang)
{
    if (auto* f = appProps().getUserSettings())
    {
        f->setValue ("idioma", juce::jlimit (0, 2, lang));
        f->saveIfNeeded();
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout VoltaProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    StringArray salaNames;
    for (int i = 0; i < kNumSpaces; ++i) salaNames.add (U (getSpaces()[i].name));

    StringArray notes;
    for (int i = 0; i < 12; ++i) notes.add (noteName (i, CA));

    auto pct = [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; };
    auto ms  = [] (float v, int) { return String (roundToInt (v)) + " ms"; };
    auto db  = [] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; };
    auto mult= [] (float v, int) { return String (v, 2) + "x"; };
    auto pos = [] (float v, int) { return String (roundToInt (v * 100.0f)); };

    auto fp = [&] (const char* id, const char* name, NormalisableRange<float> r, float def,
                   std::function<String (float, int)> fn)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, U (name), r, def,
                        AudioParameterFloatAttributes().withStringFromValueFunction (fn)));
    };

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::sala, 1 }, "Cambra", salaNames, 9));

    NormalisableRange<float> pdR (0.0f, 300.0f, 0.1f); pdR.setSkewForCentre (50.0f);
    fp (ids::predelay, "Predelay", pdR, 20.0f, ms);
    NormalisableRange<float> durR (0.2f, 3.0f, 0.001f); durR.setSkewForCentre (1.0f);
    fp (ids::durada, "Durada", durR, 1.0f, mult);
    fp (ids::mida,   "Mida", { 0.6f, 1.6f, 0.001f }, 1.0f, mult);
    fp (ids::porta,  "Porta", { 0.0f, 1.0f, 0.001f }, 0.0f, pct);

    fp (ids::spkX, "Altaveu X", { 0.0f, 1.0f, 0.001f }, 0.25f, pos);
    fp (ids::spkY, "Altaveu Y", { 0.0f, 1.0f, 0.001f }, 0.5f,  pos);
    fp (ids::micX, "Micro X",   { 0.0f, 1.0f, 0.001f }, 0.72f, pos);
    fp (ids::micY, "Micro Y",   { 0.0f, 1.0f, 0.001f }, 0.5f,  pos);

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::altaveu, 1 }, "Altaveu",
                    StringArray { U ("Ràdio"), "Botzina", "Cinema" }, 2));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::micro, 1 }, "Micro",
                    StringArray { "Cinta", U ("Vàlvules"), U ("Dinàmic") }, 1));

    fp (ids::cinta,   "Cinta",   { 0.0f, 1.0f, 0.001f }, 0.3f, pct);
    fp (ids::wow,     "Wow",     { 0.0f, 1.0f, 0.001f }, 0.2f, pct);
    fp (ids::valvula, U ("Vàlvula").toRawUTF8(), { 0.0f, 1.0f, 0.001f }, 0.3f, pct);
    fp (ids::greus,   "Greus",   { -12.0f, 12.0f, 0.01f }, 0.0f, db);
    fp (ids::aguts,   "Aguts",   { -12.0f, 12.0f, 0.01f }, 0.0f, db);
    fp (ids::edat,    "Edat",    { 0.0f, 1.0f, 0.001f }, 0.25f, pct);
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::ambient, 1 }, "Ambient", false));
    fp (ids::ress,    U ("Ressonància").toRawUTF8(), { 0.0f, 1.0f, 0.001f }, 0.5f, pct);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::nota, 1 }, "Nota", notes, 7));
    fp (ids::mix,     "Mescla",  { 0.0f, 100.0f, 0.1f }, 30.0f, [] (float v, int) { return String (roundToInt (v)) + " %"; });
    fp (ids::sortida, "Sortida", { -24.0f, 12.0f, 0.01f }, 0.0f, db);

    return layout;
}

VoltaProcessor::VoltaProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VOLTA", createLayout())
{
    for (int i = 0; i < P_Count; ++i)
    {
        raw.p[i] = apvts.getRawParameterValue (rawIds[i]);
        jassert (raw.p[i] != nullptr);
    }
}

bool VoltaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo()) return false;
    return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

void VoltaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    wet.setSize (2, std::max (1, samplesPerBlock), false, false, true);
    mixSm.reset (sampleRate, 0.05);
    outSm.reset (sampleRate, 0.05);
    mixSm.setCurrentAndTargetValue (raw.p[P_mix]->load() * 0.01f);
    outSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (raw.p[P_sortida]->load()));
    vuState = 0.0f;
}

void VoltaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0) return;
    if (wet.getNumSamples() < n) wet.setSize (2, n, false, false, true);

    const int numIn = getTotalNumInputChannels();
    if (numIn == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    for (int c = std::max (2, numIn); c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);

    EngineParams p;
    p.sala       = (int) raw.p[P_sala]->load();
    p.predelayMs = raw.p[P_predelay]->load();
    p.durada     = raw.p[P_durada]->load();
    p.mida       = raw.p[P_mida]->load();
    p.porta      = raw.p[P_porta]->load();
    p.spkX       = raw.p[P_spkX]->load();
    p.spkY       = raw.p[P_spkY]->load();
    p.micX       = raw.p[P_micX]->load();
    p.micY       = raw.p[P_micY]->load();
    p.altaveu    = (int) raw.p[P_altaveu]->load();
    p.micro      = (int) raw.p[P_micro]->load();
    p.cinta      = raw.p[P_cinta]->load();
    p.wow        = raw.p[P_wow]->load();
    p.valvula    = raw.p[P_valvula]->load();
    p.greusDb    = raw.p[P_greus]->load();
    p.agutsDb    = raw.p[P_aguts]->load();
    p.edat       = raw.p[P_edat]->load();
    p.ambient    = raw.p[P_ambient]->load() > 0.5f;
    p.ress       = raw.p[P_ress]->load();
    p.nota       = (int) raw.p[P_nota]->load();

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (buffer.getNumChannels() > 1 ? 1 : 0);
    float* wL = wet.getWritePointer (0);
    float* wR = wet.getWritePointer (1);

    engine.process (L, R, wL, wR, n, p);

    mixSm.setTargetValue (raw.p[P_mix]->load() * 0.01f);
    outSm.setTargetValue (juce::Decibels::decibelsToGain (raw.p[P_sortida]->load()));

    float peakSq = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float m = mixSm.getNextValue();
        const float dryG = std::cos (m * juce::MathConstants<float>::halfPi);
        const float wetG = std::sin (m * juce::MathConstants<float>::halfPi);
        const float g = outSm.getNextValue();
        const float oL = (L[i] * dryG + wL[i] * wetG) * g;
        const float oR = (R[i] * dryG + wR[i] * wetG) * g;
        L[i] = oL;
        if (R != L) R[i] = oR;
        peakSq += 0.5f * (oL * oL + oR * oR);
    }

    // VU: mitjana quadràtica amb balística d'uns 300 ms
    const float blockMs = 1000.0f * (float) n / (float) getSampleRate();
    const float coeff = std::exp (-blockMs / 300.0f);
    vuState = coeff * vuState + (1.0f - coeff) * (peakSq / (float) n);
    vuDb.store (juce::Decibels::gainToDecibels (std::sqrt (vuState), -60.0f));
}

void VoltaProcessor::setParam (const char* id, float plainValue)
{
    if (auto* prm = apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (plainValue));
        prm->endChangeGesture();
    }
}

float VoltaProcessor::getParam (const char* id) const
{
    if (auto* v = apvts.getRawParameterValue (id)) return v->load();
    return 0.0f;
}

void VoltaProcessor::selectSala (int index)
{
    index = juce::jlimit (0, kNumSpaces - 1, index);
    const SpaceDef& sp = getSpaces()[index];
    setParam (ids::sala, (float) index);
    setParam (ids::spkX, sp.spkX);
    setParam (ids::spkY, sp.spkY);
    setParam (ids::micX, sp.micX);
    setParam (ids::micY, sp.micY);
    setParam (ids::nota, (float) sp.bellNote);
}

void VoltaProcessor::applyPreset (int index)
{
    const auto& list = getPresets();
    if (index < 0 || index >= (int) list.size()) return;
    const Preset& pr = list[(size_t) index];
    const SpaceDef& sp = getSpaces()[pr.sala];
    const PresetVals& v = pr.v;

    setParam (ids::sala,     (float) pr.sala);
    setParam (ids::predelay, v.predelay);
    setParam (ids::durada,   v.durada);
    setParam (ids::mida,     v.mida);
    setParam (ids::porta,    v.porta);
    setParam (ids::spkX,     v.spkX < 0 ? sp.spkX : v.spkX);
    setParam (ids::spkY,     v.spkY < 0 ? sp.spkY : v.spkY);
    setParam (ids::micX,     v.micX < 0 ? sp.micX : v.micX);
    setParam (ids::micY,     v.micY < 0 ? sp.micY : v.micY);
    setParam (ids::altaveu,  (float) v.altaveu);
    setParam (ids::micro,    (float) v.micro);
    setParam (ids::cinta,    v.cinta);
    setParam (ids::wow,      v.wow);
    setParam (ids::valvula,  v.valvula);
    setParam (ids::greus,    v.greus);
    setParam (ids::aguts,    v.aguts);
    setParam (ids::edat,     v.edat);
    setParam (ids::ambient,  v.ambient ? 1.0f : 0.0f);
    setParam (ids::ress,     v.ress);
    setParam (ids::nota,     (float) (v.nota < 0 ? sp.bellNote : v.nota));
    setParam (ids::mix,      v.mix);
    setParam (ids::sortida,  v.sortida);
}

void VoltaProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    currentProgram = index;
    applyPreset (index);
}

const juce::String VoltaProcessor::getProgramName (int index)
{
    const auto& list = getPresets();
    if (index < 0 || index >= (int) list.size()) return {};
    return U (list[(size_t) index].name[getLanguage()].c_str());
}

void VoltaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentProgram, nullptr);
    state.setProperty ("version", "1.1.0", nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void VoltaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) tree.getProperty ("preset", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* VoltaProcessor::createEditor() { return new VoltaCardEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VoltaProcessor(); }
