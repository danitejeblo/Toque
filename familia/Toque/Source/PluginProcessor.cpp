#include "PluginProcessor.h"
#include "ToqueCard.h"
#include "PluginEditor.h"

using namespace toque;

// ============================================================================
//  Presets
// ============================================================================
const std::vector<Preset>& toque::getPresets()
{
    //  nombre                 duende atq  sos  uña  apr  época    calor brillo toque      simp  salaA     salaB     viaje esp  resp
    static const std::vector<Preset> presets = {
        { "Neutro",               0,   0,   0,   0,   0,  Cinta,    0,    0,  PorArriba,  0,  Tablao,   Teatro,     0,   0,   0 },
        { "Natural",              0,   0,  10,  10,  25,  Cinta,   15,   10,  PorArriba,  0,  Tablao,   Teatro,    35,  22,  30 },
        { "Bulerías al frente",   0,  30,   0,  40,  50,  Valvula, 25,   25,  PorArriba,  0,  Tablao,   Patio,     10,  14,  60 },
        { "Picado cristalino",    0,  10,   0,  50,  20,  Cinta,   10,   35,  PorArriba,  0,  Placa,    Teatro,    20,  20,  70 },
        { "Concierto",            0,   0,  15,  10,  30,  Valvula, 15,   20,  PorArriba, 15,  Teatro,   Mezquita,  25,  32,  40 },
        { "Sacromonte",           0,  10,  10,  15,  30,  Cinta,   30,   10,  PorMedio,  25,  Cueva,    Tablao,    15,  35,  25 },
        { "Disco antiguo",        0,   0,   0,   0,  40,  Pizarra, 70,    0,  PorArriba,  0,  Patio,    Tablao,    20,  25,  10 },
        { "Granaína nocturna",   20,   0,  25,   0,  25,  Valvula, 15,   15,  Granaina,  40,  Mezquita, Cueva,     40,  40,  50 },
        { "Mucho duende",        70,  10,  10,  20,  25,  Cinta,   20,   15,  PorArriba, 15,  Tablao,   Teatro,    40,  22,  40 },
        // palos (afegits: els primers nou conserven la posició per als projectes antics)
        { "Bulerías de Jerez",   25,  35,   0,  35,  45,  Valvula, 25,   25,  PorArriba, 10,  Tablao,   Patio,     15,  16,  55 },
        { "Soleá por medio",     30,   5,  20,  10,  25,  Cinta,   25,   10,  PorMedio,  30,  Cueva,    Teatro,    30,  30,  45 },
        { "Alegrías de Cádiz",   15,  25,   5,  30,  35,  Cinta,   15,   30,  PorArriba, 10,  Patio,    Tablao,    20,  20,  55 },
        { "Seguiriya",           45,  10,  25,   5,  30,  Valvula, 30,    5,  PorMedio,  35,  Cueva,    Mezquita,  35,  38,  35 },
        { "Tangos de Triana",    10,  30,   0,  25,  45,  Cinta,   20,   20,  PorArriba,  5,  Tablao,   Patio,     10,  15,  60 },
        { "Rumba",                5,  35, -10,  20,  55,  Cinta,   20,   25,  PorArriba,  0,  Placa,    Tablao,     5,  12,  50 },
        { "Taranta minera",      35,   0,  30,   5,  20,  Valvula, 15,   10,  Minera,    45,  Mezquita, Cueva,     45,  42,  40 },
        { "Rondeña",             30,   0,  30,   5,  20,  Cinta,   15,   15,  Rondena,   50,  Teatro,   Mezquita,  40,  40,  40 },
        { "Fandangos de Huelva", 15,  25,   5,  30,  35,  Cinta,   15,   25,  PorArriba, 10,  Patio,    Tablao,    15,  20,  55 },
        { "Farruca",             25,  20,  10,  25,  35,  Valvula, 25,   15,  PorMedio,  15,  Tablao,   Teatro,    20,  22,  50 },
    };
    return presets;
}

// ============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout ToqueProcessor::createLayout()
{
    using F = juce::AudioParameterFloat;
    using C = juce::AudioParameterChoice;
    using R = juce::NormalisableRange<float>;
    const auto pct  = juce::AudioParameterFloatAttributes().withLabel ("%");
    const auto& d = getPresets()[1];

    juce::StringArray eras, rooms, toques;
    for (int i = 0; i < NumEras; ++i)    eras.add (eraName (i, ES));
    for (int i = 0; i < NumSpaces; ++i)  rooms.add (spaceName (i, ES));
    for (int i = 0; i < NumToques; ++i)  toques.add (toqueName (i, ES));

    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<F> (juce::ParameterID { "duende", 1 },  "Duende",     R (0, 100, 1), d.duende, pct));
    l.add (std::make_unique<F> (juce::ParameterID { "attack", 1 },  "Ataque",     R (-100, 100, 1), d.attack, pct));
    l.add (std::make_unique<F> (juce::ParameterID { "sustain", 1 }, u8 ("Sostén"), R (-100, 100, 1), d.sustain, pct));
    l.add (std::make_unique<F> (juce::ParameterID { "nail", 1 },    u8 ("Uña"),    R (-100, 100, 1), d.nail, pct));
    l.add (std::make_unique<F> (juce::ParameterID { "squeeze", 1 }, "Apretar",    R (0, 100, 1), d.squeeze, pct));
    l.add (std::make_unique<C> (juce::ParameterID { "era", 1 },     u8 ("Época"),  eras, d.era));
    l.add (std::make_unique<F> (juce::ParameterID { "heat", 1 },    "Calor",      R (0, 100, 1), d.heat, pct));
    l.add (std::make_unique<F> (juce::ParameterID { "shine", 1 },   "Brillo",     R (0, 100, 1), d.shine, pct));
    l.add (std::make_unique<C> (juce::ParameterID { "toque", 1 },   "Toque",      toques, d.toque));
    l.add (std::make_unique<F> (juce::ParameterID { "symp", 1 },    u8 ("Simpáticas"), R (0, 100, 1), d.symp, pct));
    l.add (std::make_unique<C> (juce::ParameterID { "roomA", 1 },   "Sala A",     rooms, d.roomA));
    l.add (std::make_unique<C> (juce::ParameterID { "roomB", 1 },   "Sala B",     rooms, d.roomB));
    l.add (std::make_unique<F> (juce::ParameterID { "journey", 1 }, "Viaje",      R (0, 100, 1), d.journey, pct));
    l.add (std::make_unique<F> (juce::ParameterID { "space", 1 },   "Espacio",    R (0, 100, 1), d.space, pct));
    l.add (std::make_unique<F> (juce::ParameterID { "breath", 1 },  "Respiro",    R (0, 100, 1), d.breath, pct));
    l.add (std::make_unique<F> (juce::ParameterID { "out", 1 },     "Salida",     R (-18, 12, 0.1f), 0.0f,
                                juce::AudioParameterFloatAttributes().withLabel ("dB")));
    l.add (std::make_unique<C> (juce::ParameterID { "lang", 1 },    "Idioma",
                                juce::StringArray { "Castellano", u8 ("Català"), "English" }, 0,
                                juce::AudioParameterChoiceAttributes().withAutomatable (false)));
    return l;
}

ToqueProcessor::ToqueProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TOQUE", createLayout())
{
}

bool ToqueProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    if (in  != juce::AudioChannelSet::stereo() && in  != juce::AudioChannelSet::mono()) return false;
    return ! (in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::mono());
}

void ToqueProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    const float fs = (float) sampleRate;
    enveloper.prepare (sampleRate);
    nail.prepare (sampleRate);
    comp.prepare (sampleRate);
    sat.prepare (sampleRate * 4);          // trabajan a 4x
    exciter.prepare (sampleRate * 4);
    for (auto& o : over) o.reset();
    symp.prepare (sampleRate);
    for (int i = 0; i < NumSpaces; ++i) spaces[i].prepare (sampleRate, i);
    sendHP.setCutoff (220.0f, fs); sendHP.reset();
    sendLP.setCutoff (9000.0f, fs); sendLP.reset();
    breathEnv.set (5.0f, 220.0f, fs); breathEnv.reset();
    for (auto& g : spaceGain) g = 0.0f;
    smCoef = std::exp (-1.0f / (0.02f * fs));   // 20 ms de suavizado de mandos
    setLatencySamples (Over4::kDelay);
    for (auto& d : bypD) d.assign ((size_t) Over4::kDelay, 0.0f);
    bypP = 0;
}

void ToqueProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    for (int c = numIn; c < numOut; ++c) buffer.copyFrom (c, 0, buffer, 0, 0, n);
    const bool stereo = numOut > 1;

    // ---- Mandos (Duende empuja varios a la vez) ----
    const float du = p ("duende") * 0.01f;
    auto cl = [] (float v, float lo, float hi) { return juce::jlimit (lo, hi, v); };
    const float tAttack  = cl (p ("attack")  * 0.01f, -1, 1);
    const float tSustain = cl (p ("sustain") * 0.01f + 0.25f * du, -1, 1);
    const float tNail    = cl (p ("nail")    * 0.01f + 0.20f * du, -1, 1);
    const float tSqueeze = cl (p ("squeeze") * 0.01f + 0.30f * du, 0, 1);
    const float tHeat    = cl (p ("heat")    * 0.01f + 0.30f * du, 0, 1);
    const float tShine   = cl (p ("shine")   * 0.01f + 0.25f * du, 0, 1);
    const float tSymp    = cl (p ("symp")    * 0.01f + 0.25f * du, 0, 1);
    const float tSpace   = cl (p ("space")   * 0.01f + 0.20f * du, 0, 1);
    const float tBreath  = cl (p ("breath")  * 0.01f + 0.20f * du, 0, 1);
    const float tOut     = dbToGain (p ("out"));
    const int era   = (int) p ("era");
    const int toqueK = (int) p ("toque");
    const int roomA = (int) p ("roomA"), roomB = (int) p ("roomB");
    const float journey = p ("journey") * 0.01f;

    float spaceTarget[NumSpaces] {};
    spaceTarget[roomA] += 1.0f - journey;
    spaceTarget[roomB] += journey;

    float* L = buffer.getWritePointer (0);
    float* R = stereo ? buffer.getWritePointer (1) : nullptr;
    float grPeak = 0.0f, breathDuck = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        auto sm = [this] (float& v, float t) { v = t + smCoef * (v - t); };
        sm (sAttack, tAttack); sm (sSustain, tSustain); sm (sNail, tNail); sm (sSqueeze, tSqueeze);
        sm (sHeat, tHeat); sm (sShine, tShine); sm (sSymp, tSymp); sm (sSpace, tSpace); sm (sBreath, tBreath); sm (sOut, tOut);

        float x[2] = { L[i], stereo ? R[i] : L[i] };
        const float dryMono = 0.5f * (x[0] + x[1]);
        meterIn = std::max (meterIn, std::abs (dryMono));

        // 1 · Envolvente
        const float ge = enveloper.process (dryMono, sAttack, sSustain);
        // 2 · Uña (sólo la banda aguda del ataque)
        float hi[2];
        for (int c = 0; c < 2; ++c) hi[c] = nail.splitHigh (c, x[c]);
        const float gn = dbToGain (nail.computeDb (0.5f * (hi[0] + hi[1]), sNail));
        for (int c = 0; c < 2; ++c) x[c] = (x[c] - hi[c] + hi[c] * gn) * ge;

        // 3 · Compresión flamenca
        const float gc = comp.process (0.5f * (x[0] + x[1]), sSqueeze);
        grPeak = std::max (grPeak, comp.getGrDb());

        for (int c = 0; c < 2; ++c)
        {
            // 4 · Saturación por épocas y 5 · Excitador, los dos a 4x
            x[c] = over[c].process (x[c] * gc, [&] (float v) { return exciter.process (c, sat.process (c, v, era, sHeat), sShine); });
        }

        // 6 · Cuerdas simpáticas
        const float mono = 0.5f * (x[0] + x[1]);
        float sL, sR;
        symp.process (mono, toqueK, sSymp, sL, sR);
        meterSymp = std::max (meterSymp, std::abs (sL) + std::abs (sR));
        x[0] += sL; x[1] += sR;

        // 7 · Espacios (con Respiro: la sala se aparta mientras suenas)
        const float send = sendLP.lp (sendHP.hp (0.5f * (x[0] + x[1])));
        const float env = breathEnv.process (dryMono * dryMono);
        const float duckDb = -14.0f * sBreath * smoothstep (powToDb (env), -50.0f, -18.0f);
        breathDuck = std::min (breathDuck, duckDb);
        const float wetG = sSpace * 0.9f * dbToGain (duckDb);

        float wL = 0.0f, wR = 0.0f;
        for (int k = 0; k < NumSpaces; ++k)
        {
            spaceGain[k] = spaceTarget[k] + smCoef * (spaceGain[k] - spaceTarget[k]);
            if (spaceGain[k] > 1.0e-4f || spaceTarget[k] > 0.0f)
            {
                spaces[k].active = true;
                float oL, oR;
                spaces[k].process (send, oL, oR);
                wL += oL * spaceGain[k]; wR += oR * spaceGain[k];
            }
            else if (spaces[k].active)
                spaces[k].reset();
        }

        const float outL = (x[0] + wL * wetG) * sOut;
        const float outR = (x[1] + wR * wetG) * sOut;
        L[i] = outL;
        if (stereo) R[i] = outR;
        meterOut = std::max (meterOut, std::max (std::abs (outL), std::abs (outR)));
    }

    // medidores
    grMeter.store (grPeak);
    breathMeter.store (-breathDuck);
    inMeter.store (gainToDb (meterIn));
    outMeter.store (gainToDb (meterOut));
    sympMeter.store (meterSymp);
    meterIn *= 0.7f; meterOut *= 0.7f; meterSymp *= 0.7f;
}

// ============================================================================
// amb el bypass del DAW també cal el mateix retard
void ToqueProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const int n = buffer.getNumSamples(), nch = juce::jmin (2, buffer.getNumChannels()), len = (int) bypD[0].size();
    if (getTotalNumInputChannels() == 1 && nch > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    if (len == 0) return;
    for (int i = 0; i < n; ++i)
    {
        for (int c = 0; c < nch; ++c) std::swap (buffer.getWritePointer (c)[i], bypD[c][(size_t) bypP]);
        bypP = (bypP + 1) % len;
    }
}

int ToqueProcessor::getNumPrograms() { return (int) getPresets().size(); }

const juce::String ToqueProcessor::getProgramName (int index)
{
    const auto& ps = getPresets();
    return juce::isPositiveAndBelow (index, (int) ps.size()) ? u8 (ps[(size_t) index].name) : juce::String();
}

void ToqueProcessor::setCurrentProgram (int index)
{
    const auto& ps = getPresets();
    if (! juce::isPositiveAndBelow (index, (int) ps.size())) return;
    currentProgram = index;
    const auto& pr = ps[(size_t) index];
    auto set = [this] (const char* id, float v)
    {
        if (auto* prm = apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set ("duende", pr.duende);   set ("attack", pr.attack);  set ("sustain", pr.sustain);
    set ("nail", pr.nail);       set ("squeeze", pr.squeeze); set ("era", (float) pr.era);
    set ("heat", pr.heat);       set ("shine", pr.shine);    set ("toque", (float) pr.toque);
    set ("symp", pr.symp);       set ("roomA", (float) pr.roomA); set ("roomB", (float) pr.roomB);
    set ("journey", pr.journey); set ("space", pr.space);    set ("breath", pr.breath);
}

void ToqueProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ToqueProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        currentProgram = tree.getProperty ("program", 1);
        apvts.replaceState (tree);
    }
}

juce::AudioProcessorEditor* ToqueProcessor::createEditor() { return new ToqueCardEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ToqueProcessor(); }
