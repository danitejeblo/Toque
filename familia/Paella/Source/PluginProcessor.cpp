// ChampinAudio Paella — processador
#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

namespace
{
    const char* const kIds[] = { "coccio", "hpf", "tilt", "brou", "ratio", "attack", "sc", "mix", "soc", "socHz", "socChar",
                                 "safra", "safraHz", "width", "mono", "empenta", "ceiling", "objectiu", "reposar", "reposarAuto",
                                 "out", "quality", "llimona", "diumenge", "foc", "llenya" };
    const double kRatios[] = { 1.5, 2.0, 3.0, 4.0 };
    const double kTargets[] = { -14.0, -16.0, -14.0, -10.0 };

    // Nombres amb coma decimal, com toca en català i castellà
    juce::String num (double v, int dec) { return juce::String (v, dec).replaceCharacter ('.', ','); }
    double parse (const juce::String& t) { return t.replaceCharacter (',', '.').retainCharacters ("0123456789.-+").getDoubleValue(); }
    juce::String signedNum (double v, int dec) { return (v > 0.0049 ? "+" : "") + num (v, dec); }

    juce::String hz (float v, int) { return v >= 1000.f ? num (v / 1000.0, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz"; }
    juce::String pct (float v, int) { return juce::String (juce::roundToInt (v)) + " %"; }
    juce::String db1 (float v, int) { return signedNum (v, 1) + " dB"; }

    struct Recipe
    {
        const char* name;
        std::vector<std::pair<const char*, float>> values;
        bool xorico = false;
    };

    // Els valors que no s'hi diuen tornen al de per defecte. Empenta, Sostre, Sortida,
    // Qualitat i els botons no es toquen: són decisions tècniques, no de recepta.
    const std::vector<Recipe>& recipes()
    {
        static const std::vector<Recipe> r =
        {
            { "Paella valenciana",    {} },
            { "Arros del senyoret",   { { "llenya", 20.f }, { "brou", 15.f }, { "soc", 0.f }, { "safra", 5.f }, { "coccio", 25.f } } },
            { "Arros negre",          { { "llenya", 35.f }, { "soc", 50.f }, { "socChar", 1.f }, { "tilt", -1.f }, { "mono", 150.f } } },
            { "Fideua",               { { "llenya", 50.f }, { "safra", 35.f }, { "tilt", 1.f }, { "width", 70.f } } },
            { "Arros caldos",         { { "llenya", 30.f }, { "ratio", 0.f }, { "mix", 60.f }, { "objectiu", 1.f } } },
            { "Arros a banda",        { { "llenya", 65.f }, { "ratio", 3.f }, { "attack", 30.f }, { "brou", 60.f } } },
            { "Arros al forn",        { { "llenya", 55.f }, { "coccio", 65.f }, { "objectiu", 3.f } } },
            { "Paella de diumenge",   { { "llenya", 60.f }, { "soc", 40.f }, { "socChar", 0.f }, { "coccio", 55.f } } },
            { "Amb xorico",           {}, true },
            { "Al punt",              { { "coccio", 50.f }, { "brou", 40.f }, { "soc", 25.f }, { "safra", 20.f } } },
        };
        return r;
    }
    // Noms bonics (amb accents) per a la interfície i el DAW
    const char* const kRecipeNames[] = { u8"Paella valenciana", u8"Arròs del senyoret", u8"Arròs negre", u8"Fideuà",
                                         u8"Arròs caldós", u8"Arròs a banda", u8"Arròs al forn", u8"Paella de diumenge", u8"Amb xoriço", u8"Al punt" };
    const char* const kRecipeParams[] = { "coccio", "hpf", "tilt", "brou", "ratio", "attack", "sc", "mix", "soc", "socHz",
                                          "socChar", "safra", "safraHz", "width", "mono", "reposar", "reposarAuto", "llenya" };
}

APVTS::ParameterLayout PaellaProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> v;
    auto F = [&v] (const char* id, const char* name, NormalisableRange<float> range, float def,
                   std::function<String (float, int)> toText)
    {
        v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
            AudioParameterFloatAttributes().withStringFromValueFunction (std::move (toText))
                                           .withValueFromStringFunction ([] (const String& t) { return (float) parse (t); })));
    };
    auto skewed = [] (float lo, float hi, float centre, float step = 0.f)
    {
        NormalisableRange<float> r (lo, hi, step); r.setSkewForCentre (centre); return r;
    };

    F ("coccio", "Coccio", { 0.f, 100.f, 0.1f }, 45.f, [] (float x, int)
    {
        const char* zone = x < 20 ? "Cru" : (x < 55 ? "Al punt" : (x < 80 ? "Socarrat" : "Cremat"));
        return String (roundToInt (x)) + " % (" + zone + ")";
    });
    F ("hpf", "Sofregit Low cut", { 10.f, 40.f, 0.5f }, 20.f, hz);
    F ("tilt", "Sofregit Tilt", { -3.f, 3.f, 0.1f }, 0.f, db1);
    F ("brou", "Brou Amount", { 0.f, 100.f, 0.1f }, 40.f, pct);
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "ratio", 1 }, "Brou Ratio",
                                                         StringArray { "1,5:1", "2:1", "3:1", "4:1" }, 1));
    F ("attack", "Brou Attack", skewed (0.1f, 30.f, 5.f, 0.01f), 10.f, [] (float x, int)
       { return (x < 1.f ? num (x, 2) : (x < 10.f ? num (x, 1) : String (roundToInt (x)))) + " ms"; });
    F ("sc", "Brou SC filter", skewed (20.f, 250.f, 90.f, 1.f), 90.f, hz);
    F ("mix", "Brou Mix", { 0.f, 100.f, 0.1f }, 100.f, pct);
    F ("soc", "Socarrat Amount", { 0.f, 100.f, 0.1f }, 25.f, pct);
    F ("socHz", "Socarrat Bottom", skewed (80.f, 300.f, 160.f, 1.f), 160.f, hz);
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "socChar", 1 }, "Socarrat Character",
                                                         StringArray { "Cinta", String::fromUTF8 (u8"Vàlvula") }, 0));
    F ("safra", "Safra Amount", { 0.f, 100.f, 0.1f }, 15.f, pct);
    F ("safraHz", "Safra Frequency", skewed (4000.f, 12000.f, 8000.f, 10.f), 8000.f, hz);
    F ("width", "Paella Mojo", { 0.f, 100.f, 0.1f }, 40.f, pct);
    F ("mono", "Paella Mono bass", { 30.f, 250.f, 1.f }, 120.f, [] (float x, int) { return x < 40.f ? String ("Off") : hz (x, 0); });
    F ("empenta", "Al punt Drive", { 0.f, 9.f, 0.05f }, 3.f, db1);
    F ("ceiling", "Al punt Ceiling", { -2.f, 0.f, 0.1f }, -1.f, [] (float x, int) { return num (x, 1) + " dBTP"; });
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "objectiu", 1 }, "Al punt Target",
        StringArray { String::fromUTF8 (u8"Spotify −14"), String::fromUTF8 (u8"Apple −16"), String::fromUTF8 (u8"YouTube −14"),
                      String::fromUTF8 (u8"Fort −10"), "Off" }, 0));
    F ("reposar", "Release", skewed (50.f, 1200.f, 300.f, 1.f), 300.f, [] (float x, int)
       { return x >= 1000.f ? num (x / 1000.0, 2) + " s" : String (roundToInt (x)) + " ms"; });
    v.push_back (std::make_unique<AudioParameterBool> (ParameterID { "reposarAuto", 1 }, "Release Auto", true));
    F ("out", "Output", { -12.f, 12.f, 0.1f }, 0.f, db1);
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "quality", 1 }, "Quality", StringArray { "1x", "2x", "4x" }, 1));
    v.push_back (std::make_unique<AudioParameterBool> (ParameterID { "llimona", 1 }, "Llimona", false));
    v.push_back (std::make_unique<AudioParameterBool> (ParameterID { "diumenge", 1 }, "Mode Diumenge", false));
    v.push_back (std::make_unique<AudioParameterBool> (ParameterID { "foc", 1 }, "Apagar el foc", false));
    F ("llenya", "Llenya", { 0.f, 100.f, 0.1f }, 45.f, pct);
    return { v.begin(), v.end() };
}

PaellaProcessor::PaellaProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PAELLA", createLayout())
{
    for (int i = 0; i < numIds; ++i) p[i] = apvts.getRawParameterValue (kIds[i]);
    for (auto& d : dry) d.assign ((size_t) kDelay, 0.f);

    const auto sys = juce::SystemStats::getUserLanguage().toLowerCase();
    apvts.state.setProperty ("lang", sys.startsWith ("es") ? 1 : (sys.startsWith ("en") ? 2 : 0), nullptr);
    startTimerHz (10);
}

PaellaProcessor::~PaellaProcessor() { stopTimer(); }

bool PaellaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return l.getMainInputChannelSet() == out;
}

int PaellaProcessor::qualityIndex() const { return juce::jlimit (0, 2, (int) std::lround (p[quality]->load())); }

paella::Settings PaellaProcessor::readSettings() const
{
    paella::Settings s;
    s.coccio    = p[coccio]->load() / 100.0;
    s.hpfHz     = p[hpf]->load();
    s.tiltDb    = p[tilt]->load();
    s.brou      = p[brou]->load() / 100.0;
    s.ratio     = kRatios[juce::jlimit (0, 3, (int) std::lround (p[ratio]->load()))];
    s.attackMs  = p[attack]->load();
    s.scHpfHz   = p[sc]->load();
    s.mix       = p[mix]->load() / 100.0;
    s.soc       = p[soc]->load() / 100.0;
    s.socHz     = p[socHz]->load();
    s.tube      = p[socChar]->load() > 0.5f;
    s.safra     = p[safra]->load() / 100.0;
    s.safraHz   = p[safraHz]->load();
    s.mojo      = p[width]->load() / 100.0;
    s.width     = 1.0;
    s.monoHz    = p[mono]->load();
    s.empentaDb = p[empenta]->load();
    s.ceilingDb = p[ceiling]->load();
    s.releaseMs = p[reposar]->load();
    s.autoRelease = p[reposarAuto]->load() > 0.5f;
    s.outDb     = p[out]->load();
    s.llenya    = p[llenya]->load() / 100.0;
    s.llimona   = p[llimona]->load() > 0.5f;
    s.diumenge  = p[diumenge]->load() > 0.5f;
    return s;
}

void PaellaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxBlock = std::max (64, samplesPerBlock);
    for (int k = 0; k < 3; ++k)
    {
        os[(size_t) k] = std::make_unique<juce::dsp::Oversampling<float>> (2, (size_t) k,
            juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
        os[(size_t) k]->initProcessing ((size_t) maxBlock);
    }
    work.setSize (2, maxBlock, false, true, false);
    activeQuality = qualityIndex();
    engine.prepare (sr, sr * (1 << activeQuality));
    for (auto& d : dry) std::fill (d.begin(), d.end(), 0.f);
    dryPos = 0;
    wetMix = (p[foc]->load() > 0.5f || xorico.load()) ? 0.f : 1.f;
    updateLatency();
}

void PaellaProcessor::updateLatency()
{
    const int q = juce::jlimit (0, 2, activeQuality);
    const int osLat = os[(size_t) q] ? (int) std::lround (os[(size_t) q]->getLatencyInSamples()) : 0;
    latencyNow = juce::jlimit (0, kDelay - 1, osLat + engine.latency());
    setLatencySamples (latencyNow);
}

void PaellaProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // El bypass del DAW també respecta la latència, perquè res no es desquadri
    const int n = buffer.getNumSamples(), nch = std::min (2, buffer.getNumChannels());
    const int mask = kDelay - 1;
    for (int c = 0; c < nch; ++c)
    {
        float* x = buffer.getWritePointer (c);
        auto& d = dry[(size_t) c];
        for (int i = 0; i < n; ++i)
        {
            const int w = (dryPos + i) & mask;
            const float delayed = d[(size_t) ((w - latencyNow) & mask)];
            d[(size_t) w] = x[i];
            x[i] = delayed;
        }
    }
    dryPos = (dryPos + n) & mask;
}

void PaellaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    const int nch = std::min (2, buffer.getNumChannels());
    if (nch == 0) return;

    if (meterResetRequest.exchange (false)) engine.resetMeters();
    if (tasteResetRequest.exchange (false)) { engine.outMeter.resetTaste(); tasteGrSum = 0; tasteGrN = 0; }

    const int q = qualityIndex();
    if (q != activeQuality)
    {
        activeQuality = q;
        os[(size_t) q]->reset();
        engine.setColorRate (sr * (1 << q));
        updateLatency();
    }

    const auto s = readSettings();
    const bool offline = isNonRealtime();
    const float wetTarget = (p[foc]->load() > 0.5f || xorico.load()) ? 0.f : 1.f;
    const float wetStep = (float) (1.0 / (0.02 * sr));
    const int mask = kDelay - 1;
    juce::dsp::AudioBlock<float> whole (buffer);

    for (int start = 0; start < buffer.getNumSamples(); start += maxBlock)
    {
        const int n = std::min (maxBlock, buffer.getNumSamples() - start);
        float* L = buffer.getWritePointer (0, start);
        float* R = nch > 1 ? buffer.getWritePointer (1, start) : nullptr;

        // senyal sec retardat (per al bypass i la fosa)
        for (int c = 0; c < nch; ++c)
        {
            const float* x = buffer.getReadPointer (c, start);
            float* wd = work.getWritePointer (c);
            auto& d = dry[(size_t) c];
            for (int i = 0; i < n; ++i)
            {
                const int w = (dryPos + i) & mask;
                wd[i] = d[(size_t) ((w - latencyNow) & mask)];
                d[(size_t) w] = x[i];
            }
        }
        dryPos = (dryPos + n) & mask;

        // la paella sempre cuina, encara que estigui apagada, perquè tornar-la a encendre no peti
        engine.processPre (L, R, n, s);
        auto sub = whole.getSubBlock ((size_t) start, (size_t) n).getSubsetChannelBlock (0, (size_t) nch);
        auto up = os[(size_t) q]->processSamplesUp (sub);
        engine.processColor (up.getChannelPointer (0), nch > 1 ? up.getChannelPointer (1) : nullptr, (int) up.getNumSamples(), s);
        os[(size_t) q]->processSamplesDown (sub);
        engine.processPost (L, R, n, s, offline);

        if (tasteMeasuring.load()) { tasteGrSum += engine.mLimGr.load() * n; tasteGrN += n; }

        // fosa entre la paella i el senyal sec
        if (wetMix != 1.f || wetTarget != 1.f)
        {
            for (int i = 0; i < n; ++i)
            {
                wetMix = wetMix < wetTarget ? std::min (wetTarget, wetMix + wetStep) : std::max (wetTarget, wetMix - wetStep);
                L[i] = work.getSample (0, i) + wetMix * (L[i] - work.getSample (0, i));
                if (R) R[i] = work.getSample (1, i) + wetMix * (R[i] - work.getSample (1, i));
            }
        }
    }

    tasteBlocks = engine.outMeter.tasteBlocks;
    tasteLufs = (float) engine.outMeter.tasteLoudness();
    tasteGr = tasteGrN > 0 ? (float) (tasteGrSum / (double) tasteGrN) : 0.f;
}

// ============================================================================ Tastar
void PaellaProcessor::setParam (const char* id, float plainValue)
{
    if (auto* prm = apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (plainValue));
        prm->endChangeGesture();
    }
}

void PaellaProcessor::startTasting()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    tasteChangedMs = now;
    if ((int) std::lround (p[objectiu]->load()) >= 4) { tasteStateNow = Taste::noTarget; return; }
    tasteRound = 0;
    tasteSettleUntil = now + 300;
    tasteMeasuring = false;
    tasteProgressNow = 0;
    tasteStateNow = Taste::tasting;
}

void PaellaProcessor::timerCallback()
{
    if (tasteStateNow.load() != Taste::tasting) return;
    const double now = juce::Time::getMillisecondCounterHiRes();
    constexpr int kRounds = 4, kBlocks = 40; // 4 rondes de 4 s de música com a màxim

    if (now < tasteSettleUntil) return;
    if (! tasteMeasuring.load()) { tasteResetRequest = true; tasteMeasuring = true; return; }
    if (tasteResetRequest.load()) return; // l'àudio encara no ha començat la ronda

    const int blocks = tasteBlocks.load();
    tasteProgressNow = (float) juce::jlimit (0.0, 1.0, (tasteRound + std::min (1.0, blocks / (double) kBlocks)) / kRounds);
    if (blocks < kBlocks) return;

    const int ti = juce::jlimit (0, 3, (int) std::lround (p[objectiu]->load()));
    const double target = kTargets[ti], measured = tasteLufs.load();
    const double delta = target - measured;
    const double emp = p[empenta]->load();
    const double newEmp = juce::jlimit (0.0, 12.0, emp + 0.9 * delta);
    if (std::abs (newEmp - emp) > 0.04) setParam ("empenta", (float) newEmp);
    ++tasteRound;
    tasteMeasuring = false;

    const bool stuck = newEmp >= 11.99 && delta > 0.5;
    if (tasteRound >= kRounds || std::abs (delta) < 0.3 || stuck)
    {
        const bool noFit = stuck || tasteGr.load() > 6.f || (std::abs (delta) > 1.0 && newEmp > 0.01);
        tasteResultNow = (float) (std::abs (delta) < 0.3 ? measured : measured + (newEmp - emp) * 0.7);
        tasteProgressNow = 1.f;
        tasteChangedMs = now;
        tasteStateNow = noFit ? Taste::noFit : Taste::done;
    }
    else tasteSettleUntil = now + 600;
}

// ============================================================================ Receptes
int PaellaProcessor::getNumPrograms() { return (int) recipes().size(); }

const juce::String PaellaProcessor::getProgramName (int i)
{
    return juce::isPositiveAndBelow (i, (int) recipes().size()) ? juce::String::fromUTF8 (kRecipeNames[i]) : juce::String();
}

void PaellaProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) recipes().size())) return;
    currentProgram = i;
    const auto& r = recipes()[(size_t) i];
    for (auto* id : kRecipeParams)
        if (auto* prm = apvts.getParameter (id))
        {
            float val = prm->convertFrom0to1 (prm->getDefaultValue());
            for (const auto& kv : r.values) if (juce::String (kv.first) == id) val = kv.second;
            setParam (id, val);
        }
    for (const auto& kv : r.values)
        if (juce::String (kv.first) == "objectiu") setParam ("objectiu", kv.second);
    xorico = r.xorico;
    apvts.state.setProperty ("xorico", r.xorico, nullptr);
    apvts.state.setProperty ("program", i, nullptr);
}

// ============================================================================ Estat
void PaellaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    apvts.state.setProperty ("xorico", xorico.load(), nullptr);
    apvts.state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void PaellaProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            xorico = (bool) apvts.state.getProperty ("xorico", false);
            currentProgram = (int) apvts.state.getProperty ("program", 0);
        }
}

juce::AudioProcessorEditor* PaellaProcessor::createEditor() { return new PaellaEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PaellaProcessor(); }
