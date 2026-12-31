#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
const char* ids[18] = { "machine", "drive", "age", "copies", "speed", "bias", "noise", "echo", "output", "mix", "stop",
                        "input", "lowlat", "depth", "bars", "group", "brush", "soft" };
const int shared[11] = { 0, 1, 2, 3, 4, 5, 6, 7, 13, 14, 17 };                 // el que comparteix un grup
juce::Array<RovellProcessor*>& instances() { static juce::Array<RovellProcessor*> a; return a; }
struct Preset { const char* ca; const char* es; const char* en; float machine, drive, age; int copies, speed; float bias, noise, echo; };
const Preset presets[] = {
    { "Cinta neta", "Cinta limpia", "Clean tape",                 0.05f, 0.20f, 0.00f, 1, 2,  0.2f, 0.0f, 0.0f },
    { "Bateria grossa", "Bater\xc3\xad" "a gorda", "Fat drums",   0.00f, 0.60f, 0.05f, 1, 1,  0.0f, 0.0f, 0.0f },
    { "Baix rod\xc3\xb3", "Bajo redondo", "Round bass",           0.10f, 0.50f, 0.00f, 1, 1,  0.3f, 0.0f, 0.0f },
    { "Veu calenta", "Voz c\xc3\xa1lida", "Warm vocal",           0.33f, 0.40f, 0.05f, 1, 1,  0.1f, 0.0f, 0.0f },
    { "Bus de mescla", "Bus de mezcla", "Mix bus",                0.33f, 0.25f, 0.00f, 1, 2,  0.2f, 0.0f, 0.0f },
    { "Magnet\xc3\xb2" "fon del iaio", "Magnet\xc3\xb3" "fono del abuelo", "Grandpa's reel", 0.66f, 0.45f, 0.35f, 1, 0, 0.0f, 0.35f, 0.15f },
    { "Casset del cotxe", "Casete del coche", "Car cassette",     1.00f, 0.50f, 0.30f, 2, 1, -0.2f, 0.3f, 0.0f },
    { "Cinta al sol", "Cinta al sol", "Left in the sun",          0.85f, 0.55f, 0.80f, 2, 0, -0.3f, 0.3f, 0.1f },
    { "C\xc3\xb2pia de c\xc3\xb2pia", "Copia de copia", "Copy of a copy", 0.75f, 0.50f, 0.20f, 6, 1, 0.0f, 0.4f, 0.0f },
    { "Fantasma", "Fantasma", "Ghost",                            0.40f, 0.35f, 0.25f, 2, 0,  0.0f, 0.2f, 0.9f },
};
constexpr int numPresets = (int) (sizeof (presets) / sizeof (presets[0]));
}

juce::AudioProcessorValueTreeState::ParameterLayout RovellProcessor::layout()
{
    using F = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = [&l] (const char* id, const char* name, float def)
    { l.add (std::make_unique<F> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0, 1), def)); };
    pct ("machine", "Maquina", 0.12f); pct ("drive", "Empenta", 0.4f); pct ("age", "Edat", 0.1f);
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "copies", 1 }, "Copia de copia", 1, 6, 1));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "speed", 1 }, "Velocitat", juce::StringArray { "7.5 ips", "15 ips", "30 ips" }, 1));
    l.add (std::make_unique<F> (juce::ParameterID { "bias", 1 }, "Biaix", juce::NormalisableRange<float> (-1, 1), 0.0f));
    pct ("noise", "Soroll", 0.0f); pct ("echo", "Eco fantasma", 0.0f);
    l.add (std::make_unique<F> (juce::ParameterID { "output", 1 }, "Sortida", juce::NormalisableRange<float> (-12, 12), 0.0f));
    pct ("mix", "Mescla", 1.0f);
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "stop", 1 }, "Parada", false));
    l.add (std::make_unique<F> (juce::ParameterID { "input", 2 }, "Entrada", juce::NormalisableRange<float> (-18, 18), 0.0f));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "lowlat", 2 }, "Baixa latencia", false));
    l.add (std::make_unique<F> (juce::ParameterID { "depth", 2 }, "Intensitat taques", juce::NormalisableRange<float> (0, 1), 0.8f));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "bars", 2 }, "Volta de l'anell", juce::StringArray { "1", "2", "4" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "group", 2 }, "Grup", juce::StringArray { "-", "A", "B", "C", "D" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "brush", 2 }, "Pinzell", juce::StringArray { "Mou", "Brut", "Sorda", "Tremolor", "Caiguda", "Parada" }, 0));
    l.add (std::make_unique<F> (juce::ParameterID { "soft", 3 }, "Vellut", juce::NormalisableRange<float> (0, 1), 0.0f));
    return l;
}

RovellProcessor::RovellProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ROVELL", layout())
{
    for (int i = 0; i < 18; ++i) raw[i] = apvts.getRawParameterValue (ids[i]);
    instances().add (this);
    startTimerHz (15);
}

RovellProcessor::~RovellProcessor() { stopTimer(); instances().removeFirstMatchingValue (this); }

void RovellProcessor::paintStain (int slot, int kind)
{
    if (stains[(size_t) slot].exchange ((uint8_t) kind) != (uint8_t) kind) ++stainVersion;
}
void RovellProcessor::clearStains() { for (int i = 0; i < rovell::kSlots; ++i) paintStain (i, 0); }

void RovellProcessor::timerCallback()
{
    const int lat = raw[12]->load() > 0.5f ? latencyLow : latencyFull;
    if (latencyFull > 0 && lat != getLatencySamples()) setLatencySamples (lat);

    const int group = juce::roundToInt (raw[15]->load());
    auto snapshot = [] (RovellProcessor& p) { for (int k = 0; k < 11; ++k) p.lastShared[(size_t) k] = p.raw[shared[k]]->load(); p.lastStainVersion = p.stainVersion; };
    auto copy = [&snapshot] (RovellProcessor& from, RovellProcessor& to)
    {
        for (int k = 0; k < 11; ++k)
            if (auto* q = to.apvts.getParameter (ids[shared[k]]))
                if (to.raw[shared[k]]->load() != from.raw[shared[k]]->load()) q->setValueNotifyingHost (q->convertTo0to1 (from.raw[shared[k]]->load()));
        for (int i = 0; i < rovell::kSlots; ++i) to.paintStain (i, from.stain (i));
        snapshot (to);
    };
    if (group != lastGroup)
    {
        lastGroup = group;
        if (group > 0)
            for (auto* other : instances())
                if (other != this && other->lastGroup == group) { copy (*other, *this); return; }
        snapshot (*this); return;
    }
    if (group == 0) return;
    bool changed = stainVersion != lastStainVersion;
    for (int k = 0; k < 11; ++k) changed = changed || raw[shared[k]]->load() != lastShared[(size_t) k];
    if (! changed) return;
    for (auto* other : instances())
        if (other != this && other->lastGroup == group) copy (*this, *other);
    snapshot (*this);
}

bool RovellProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto out = b.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) && out == b.getMainInputChannelSet();
}

void RovellProcessor::prepareToPlay (double sr, int block)
{
    sampleRate = sr;
    maxBlock = juce::jmax (16, block);
    os.initProcessing ((size_t) maxBlock); os.reset();
    tape.prepare (sr);
    drive.prepare ((float) sr * 4.0f);
    latencyLow = juce::roundToInt (os.getLatencyInSamples()) + 1;
    latencyFull = latencyLow - 1 + tape.latency();
    const int lat = raw[12]->load() > 0.5f ? latencyLow : latencyFull;
    setLatencySamples (lat);
    dryDelay.setMaximumDelayInSamples (latencyFull + 4);
    dryDelay.prepare ({ sr, (juce::uint32) maxBlock, 2 });
    dryDelay.setDelay ((float) lat);
    dry.setSize (2, maxBlock);
    for (auto* s : { &gainSm, &asymSm, &compSm }) s->reset (sr * 4.0, 0.03);
    mixSm.reset (sr, 0.03); outSm.reset (sr, 0.03); inSm.reset (sr, 0.03);
    rovell::Params p; p.machine = raw[0]->load(); p.drive = raw[1]->load(); p.bias = raw[5]->load(); drive.set (p);
    gainSm.setCurrentAndTargetValue (drive.gain); asymSm.setCurrentAndTargetValue (drive.asym); compSm.setCurrentAndTargetValue (drive.comp);
    mixSm.setCurrentAndTargetValue (raw[9]->load());
    outSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (raw[8]->load()));
    inSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (raw[11]->load()));
    vuSq = 0; freePhase = 0;
}

void RovellProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int chans = juce::jmin (2, buffer.getNumChannels()), total = buffer.getNumSamples();
    rovell::Params p;
    p.machine = raw[0]->load(); p.drive = raw[1]->load(); p.age = raw[2]->load();
    p.copies = juce::roundToInt (raw[3]->load()); p.speed = juce::roundToInt (raw[4]->load());
    p.bias = raw[5]->load(); p.noise = raw[6]->load(); p.echo = raw[7]->load(); p.stop = raw[10]->load() > 0.5f;
    p.lowLatency = raw[12]->load() > 0.5f; p.depth = raw[13]->load(); p.soft = raw[17]->load(); p.bars = juce::roundToInt (raw[14]->load());
    tape.setParams (p);
    drive.set (p);
    gainSm.setTargetValue (drive.gain); asymSm.setTargetValue (drive.asym); compSm.setTargetValue (drive.comp);
    mixSm.setTargetValue (raw[9]->load());
    outSm.setTargetValue (juce::Decibels::decibelsToGain (raw[8]->load()));
    inSm.setTargetValue (juce::Decibels::decibelsToGain (raw[11]->load()));
    const int lat = p.lowLatency ? latencyLow : latencyFull;
    dryDelay.setDelay ((float) lat);

    // posició a l'anell: lligada al compàs de Logic; amb el transport aturat corre sola
    double bpm = 120, ppq = 0, beatsPerBar = 4; bool playing = false;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (auto v = pos->getBpm()) bpm = *v;
            if (auto v = pos->getTimeSignature()) beatsPerBar = v->numerator * 4.0 / v->denominator;
            if (auto v = pos->getPpqPosition()) { ppq = *v; playing = pos->getIsPlaying(); }
        }
    const double beats = beatsPerBar * (1 << p.bars), inc = bpm / 60.0 / sampleRate / beats;
    double phase = playing ? ppq / beats - lat * inc : freePhase;
    phase -= std::floor (phase);
    freePhase = phase + total * inc; freePhase -= std::floor (freePhase);
    ringPhase.store ((float) phase);
    uint8_t map[rovell::kSlots];
    for (int i = 0; i < rovell::kSlots; ++i) map[i] = stains[(size_t) i].load (std::memory_order_relaxed);

    float peak = 0;
    for (int start = 0; start < total; start += maxBlock)
    {
        const int n = juce::jmin (maxBlock, total - start);
        for (int c = 0; c < chans; ++c) dry.copyFrom (c, 0, buffer, c, start, n);
        for (int i = 0; i < n; ++i)
        {
            const float g = inSm.getNextValue();
            float sq = 0;
            for (int c = 0; c < chans; ++c)
            {
                const float x = buffer.getSample (c, start + i) * g;
                buffer.setSample (c, start + i, x);
                peak = juce::jmax (peak, std::abs (x)); sq += x * x;
            }
            vuSq += (sq / (float) chans - vuSq) * (float) (1.0 / (0.13 * sampleRate));
        }
        juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) chans, (size_t) start, (size_t) n);
        auto up = os.processSamplesUp (block);
        for (size_t i = 0; i < up.getNumSamples(); ++i)
        {
            drive.gain = gainSm.getNextValue(); drive.asym = asymSm.getNextValue(); drive.comp = compSm.getNextValue();
            for (int c = 0; c < chans; ++c) up.setSample (c, (int) i, drive.tick (up.getSample (c, (int) i), c));
        }
        os.processSamplesDown (block);
        tape.process (buffer.getWritePointer (0, start), chans > 1 ? buffer.getWritePointer (1, start) : nullptr, n,
                      map, phase + start * inc, inc);
        for (int i = 0; i < n; ++i)
        {
            const float mix = mixSm.getNextValue(), out = outSm.getNextValue();
            for (int c = 0; c < chans; ++c)
            {
                dryDelay.pushSample (c, dry.getSample (c, i));
                const float d = dryDelay.popSample (c);
                buffer.setSample (c, start + i, (d + mix * (buffer.getSample (c, start + i) - d)) * out);
            }
        }
    }
    level.store (peak);
    vuDb.store (juce::Decibels::gainToDecibels (std::sqrt (vuSq), -60.0f));
}

int RovellProcessor::getNumPrograms() { return numPresets; }
juce::String RovellProcessor::presetName (int i, int lang)
{
    const auto& p = presets[juce::jlimit (0, numPresets - 1, i)];
    return juce::String::fromUTF8 (lang == 0 ? p.ca : lang == 1 ? p.es : p.en);
}
const juce::String RovellProcessor::getProgramName (int i) { return presetName (i, 0); }
void RovellProcessor::setCurrentProgram (int i)
{
    program = juce::jlimit (0, numPresets - 1, i);
    const auto& p = presets[program];
    const float v[11] = { p.machine, p.drive, p.age, (float) p.copies, (float) p.speed, p.bias, p.noise, p.echo, 0.0f, 1.0f, 0.0f };
    for (int k = 0; k < 11; ++k)
        if (auto* q = apvts.getParameter (ids[k])) q->setValueNotifyingHost (q->convertTo0to1 (v[k]));
    if (auto* q = apvts.getParameter ("soft")) q->setValueNotifyingHost (0.0f);
}

void RovellProcessor::getStateInformation (juce::MemoryBlock& d)
{
    auto s = apvts.copyState();
    s.setProperty ("program", program, nullptr); s.setProperty ("lang", language, nullptr);
    juce::String map; for (int i = 0; i < rovell::kSlots; ++i) map << stain (i);
    s.setProperty ("stains", map, nullptr);
    if (auto xml = s.createXml()) copyXmlToBinary (*xml, d);
}
void RovellProcessor::setStateInformation (const void* d, int size)
{
    if (auto xml = getXmlFromBinary (d, size))
        if (xml->hasTagName ("ROVELL"))
        {
            auto s = juce::ValueTree::fromXml (*xml);
            program = s.getProperty ("program", 0); language = s.getProperty ("lang", 0);
            apvts.replaceState (s);
            const juce::String map = s.getProperty ("stains", "").toString();
            for (int i = 0; i < rovell::kSlots; ++i) paintStain (i, i < map.length() ? juce::jlimit (0, 5, (int) (map[i] - '0')) : 0);
        }
}

juce::AudioProcessorEditor* RovellProcessor::createEditor() { return new RovellEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RovellProcessor(); }
