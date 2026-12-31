#include "PluginProcessor.h"
#include "PluginEditor.h"

using Params = juce::AudioProcessorValueTreeState;

Params::ParameterLayout PimentoAudioProcessor::layout()
{
    Params::ParameterLayout l;
    auto flt = [&l] (const juce::String& id, const juce::String& name, float lo, float hi, float centre, float def)
    {
        juce::NormalisableRange<float> r (lo, hi);
        if (centre > lo) r.setSkewForCentre (centre);
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def));
    };
    const char* id[4] = { "terra", "fusta", "cara", "aire" };
    const char* nm[4] = { "Fumet", "Sofregit", "Sal", "Aire" };
    const float lo[4] = { 30, 200, 900, 5000 }, hi[4] = { 200, 900, 5000, 20000 }, def[4] = { 80, 400, 2500, 10000 };
    for (int i = 0; i < 4; ++i)
    {
        const juce::String s (id[i]), n (nm[i]);
        flt (s + "G", n + " dB", -12.0f, 12.0f, -12.0f, 0.0f);
        flt (s + "F", n + " Hz", lo[i], hi[i], std::sqrt (lo[i] * hi[i]), def[i]);
        flt (s + "Q", n + " Q", 0.3f, 6.0f, 1.2f, i == 3 ? 0.7f : 0.9f);
    }
    flt ("pim", juce::String::fromUTF8 ("Piment\xc3\xb3"), 0.0f, 1.0f, 0.0f, 0.3f);
    flt ("out", "Sortida", -18.0f, 18.0f, -18.0f, 0.0f);
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "key", 1 }, "To",
           juce::StringArray { "Do", "Do#", "Re", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "scale", 1 }, "Escala",
           juce::StringArray { "Lliure", "Major", "Menor", "Frigi", "Flamenc", juce::String::fromUTF8 ("D\xc3\xb2ric") }, 0));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "comp", 1 }, "Compensa el volum", true));

    // 0.5: van al final i amb versió 2, perquè les sessions velles no es moguin
    auto flt2 = [&l] (const juce::String& pid, const juce::String& name, juce::NormalisableRange<float> r, float d)
    { l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { pid, 2 }, name, r, d)); };
    for (int i = 0; i < 4; ++i)
    {
        flt2 (juce::String (id[i]) + "T", juce::String (nm[i]) + " Colp-Cos", { -1.0f, 1.0f }, 0.0f);
        if (i > 0) flt2 (juce::String (id[i]) + "W", juce::String (nm[i]) + " Escampa", { 0.0f, 1.0f }, 0.0f);
    }
    juce::NormalisableRange<float> lo2 (30.0f, 400.0f), hi2 (3000.0f, 20000.0f);
    lo2.setSkewForCentre (110.0f); hi2.setSkewForCentre (7750.0f);
    flt2 ("locut", "Filtre greus", lo2, 30.0f);
    flt2 ("hicut", "Filtre aguts", hi2, 20000.0f);
    return l;
}

PimentoAudioProcessor::PimentoAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PIMENTO", layout())
{
    const char* id[4] = { "terra", "fusta", "cara", "aire" };
    for (int i = 0; i < 4; ++i)
    {
        const juce::String s (id[i]);
        pF[(size_t) i] = apvts.getRawParameterValue (s + "F");
        pG[(size_t) i] = apvts.getRawParameterValue (s + "G");
        pQ[(size_t) i] = apvts.getRawParameterValue (s + "Q");
        pT[(size_t) i] = apvts.getRawParameterValue (s + "T");
        if (i > 0) pW[(size_t) i] = apvts.getRawParameterValue (s + "W");
    }
    pPim = apvts.getRawParameterValue ("pim");   pOut = apvts.getRawParameterValue ("out");
    pKey = apvts.getRawParameterValue ("key");   pScale = apvts.getRawParameterValue ("scale");
    pComp = apvts.getRawParameterValue ("comp");
    pLoCut = apvts.getRawParameterValue ("locut"); pHiCut = apvts.getRawParameterValue ("hicut");
}

bool PimentoAudioProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (in == mono && (out == mono || out == stereo)) || (in == stereo && out == stereo);      // mono a estèreo: per a Escampa
}

void PimentoAudioProcessor::prepareToPlay (double sampleRate, int block)
{
    sr = sampleRate;
    const int ch = juce::jmax (1, getTotalNumOutputChannels());
    os = std::make_unique<juce::dsp::Oversampling<float>> ((size_t) ch, 2,
             juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    os->initProcessing ((size_t) kChunk);
    const int lat = juce::roundToInt (os->getLatencyInSamples());
    delay.prepare ({ sampleRate, (juce::uint32) juce::jmax (block, kChunk), (juce::uint32) ch });
    delay.setDelay ((float) lat);
    setLatencySamples (lat);
    added.setSize (ch, kChunk);

    for (int i = 0; i < 4; ++i)
    {
        freqSm[(size_t) i].reset (sampleRate / kChunk, 0.05);
        gainSm[(size_t) i].reset (sampleRate / kChunk, 0.03);
        qSm[(size_t) i].reset (sampleRate / kChunk, 0.03);
        freqSm[(size_t) i].setCurrentAndTargetValue (pF[(size_t) i]->load());
        gainSm[(size_t) i].setCurrentAndTargetValue (pG[(size_t) i]->load());
        qSm[(size_t) i].setCurrentAndTargetValue (pQ[(size_t) i]->load());
    }
    for (int i = 0; i < 4; ++i)
    {
        const auto k = (size_t) i;
        hitSm[k].reset (sampleRate / kChunk, 0.03);  hitSm[k].setCurrentAndTargetValue (pT[k]->load());
        wideSm[k].reset (sampleRate / kChunk, 0.05); wideSm[k].setCurrentAndTargetValue (i > 0 ? pW[k]->load() : 0.0f);
    }
    loCutSm.reset (sampleRate / kChunk, 0.05); loCutSm.setCurrentAndTargetValue (pLoCut->load());
    hiCutSm.reset (sampleRate / kChunk, 0.05); hiCutSm.setCurrentAndTargetValue (pHiCut->load());
    for (int c = 0; c < 2; ++c) { loCut[c].reset(); hiCut[c].reset(); }
    loMix = pLoCut->load() > 30.5f ? 1.0f : 0.0f; hiMix = pHiCut->load() < 19900.0f ? 1.0f : 0.0f;
    hitDet.prepare (sampleRate); hit.store (0.0f);
    sideBuf.fill (0.0f); sidePos = 0; sidePhase = 0;
    pimSm.reset (sampleRate / kChunk, 0.03); pimSm.setCurrentAndTargetValue (pPim->load());
    outSm.reset (sampleRate, 0.02);          outSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOut->load()));
    for (auto& c : bands) for (auto& b : c) b.reset();
    dcR = 1.0f - (float) (2.0 * juce::MathConstants<double>::pi * 15.0 / sampleRate);
    dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0;
    inPow = outPow = 0; comp = 1.0f;
    tasteMix = 0; taste.store (-1);
}

void PimentoAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin (2, buffer.getNumChannels(), added.getNumChannels());
    if (getTotalNumInputChannels() == 1 && channels == 2) buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());
    for (int start = 0; start < buffer.getNumSamples(); start += kChunk)
        processChunk (buffer, start, juce::jmin (kChunk, buffer.getNumSamples() - start), channels);
}

void PimentoAudioProcessor::processChunk (juce::AudioBuffer<float>& buffer, int start, int n, int channels)
{
    const int key = (int) pKey->load(), scale = (int) pScale->load();
    for (int i = 0; i < 4; ++i)
    {
        const auto k = (size_t) i;
        const bool shelf = i == 3;
        freqSm[k].setTargetValue (shelf ? pF[k]->load() : pimento::snapToScale (pF[k]->load(), key, scale));
        gainSm[k].setTargetValue (pG[k]->load());
        qSm[k].setTargetValue (pQ[k]->load());
        const float f = freqSm[k].getNextValue(), g = gainSm[k].getNextValue(), q = qSm[k].getNextValue();
        for (auto& c : bands) c[k].set (sr, f, g, q, shelf);
    }
    pimSm.setTargetValue (pPim->load());
    const float amt = pimSm.getNextValue();

    float mode[4], wide[4];
    for (int i = 0; i < 4; ++i)
    {
        const auto k = (size_t) i;
        hitSm[k].setTargetValue (pT[k]->load()); mode[i] = hitSm[k].getNextValue();
        wideSm[k].setTargetValue (i > 0 ? pW[k]->load() : 0.0f); wide[i] = channels == 2 ? wideSm[k].getNextValue() : 0.0f;
    }
    // filtres de neteja: parats del tot quan són a la vora
    loCutSm.setTargetValue (pLoCut->load()); hiCutSm.setTargetValue (pHiCut->load());
    const float loHz = loCutSm.getNextValue(), hiHz = hiCutSm.getNextValue();
    const bool loOn = pLoCut->load() > 30.5f, hiOn = pHiCut->load() < 19900.0f;
    const float fade = (float) (1.0 / (0.02 * sr));
    for (int c = 0; c < channels; ++c)
    {
        if (loOn || loMix > 0) loCut[c].set (sr, loHz);
        if (hiOn || hiMix > 0) hiCut[c].set (sr, hiHz);
    }

    float inSum = 0, top = 0;
    const float each = 1.0f / (float) channels;
    for (int s = 0; s < n; ++s)
    {
        float peak = 0;
        for (int c = 0; c < channels; ++c) peak = juce::jmax (peak, std::abs (buffer.getSample (c, start + s)));
        const float now = hitDet.process (peak);
        top = juce::jmax (top, now);
        float share[4]; for (int i = 0; i < 4; ++i) share[i] = pimento::share (mode[i], now);
        loMix = juce::jlimit (0.0f, 1.0f, loMix + (loOn ? fade : -fade));
        hiMix = juce::jlimit (0.0f, 1.0f, hiMix + (hiOn ? fade : -fade));

        float side = 0;
        for (int c = 0; c < channels; ++c)
        {
            float v = buffer.getSample (c, start + s), sum = 0;
            inSum += v * v;
            if (loMix > 0) v += loMix * (loCut[c].process (v, true) - v);
            if (hiMix > 0) v += hiMix * (hiCut[c].process (v, false) - v);
            for (int i = 0; i < 4; ++i)
            {
                float part = 0;
                v = bands[(size_t) c][(size_t) i].process (v, share[i], part);
                sum += part; side += part * wide[i] * each;
            }
            buffer.setSample (c, start + s, v); added.setSample (c, s, sum);
        }
        sideIn[(size_t) s] = side;
    }
    float seen = hit.load(); while (top > seen && ! hit.compare_exchange_weak (seen, top)) {}

    // el color: només sobre el que els realços han sumat, amb sobremostreig 4x
    juce::dsp::AudioBlock<float> addBlock (added.getArrayOfWritePointers(), (size_t) channels, (size_t) n);
    auto up = os->processSamplesUp (addBlock);
    float hot = 0;
    for (size_t c = 0; c < up.getNumChannels(); ++c)
    {
        auto* u = up.getChannelPointer (c);
        for (size_t s = 0; s < up.getNumSamples(); ++s)
        {
            const float r = pimento::dolcResidue (u[s], amt);
            hot = juce::jmax (hot, std::abs (r));
            u[s] = r;
        }
    }
    os->processSamplesDown (addBlock);

    float outSum = 0;
    const float ms = (float) (0.001 * sr), turn = (float) (0.27 / sr);
    for (int s = 0; s < n; ++s)
    {
        const float gain = outSm.getNextValue();
        // Escampa: dues còpies tardanes del que has realçat, iguals i contràries a cada costat. En mono s'anul·len.
        float side = 0;
        if (channels == 2)
        {
            sideBuf[(size_t) sidePos] = sideIn[(size_t) s];
            auto tap = [this] (float d)
            {
                const float p = (float) sidePos - d + (float) kSide; const int i = (int) p; const float f = p - (float) i;
                const float a = sideBuf[(size_t) (i & (kSide - 1))], b = sideBuf[(size_t) ((i + 1) & (kSide - 1))];
                return a + f * (b - a);
            };
            sidePhase += turn; if (sidePhase >= 1.0f) sidePhase -= 1.0f;
            const float w = 0.7f * std::sin (sidePhase * juce::MathConstants<float>::twoPi);
            side = 0.95f * (tap ((11.3f + w) * ms) - tap ((19.7f - w) * ms));
            sidePos = (sidePos + 1) & (kSide - 1);
        }
        for (int c = 0; c < channels; ++c)
        {
            auto* x = buffer.getWritePointer (c, start);
            delay.pushSample (c, x[s]);
            const float r = added.getSample (c, s);
            const float hp = r - dcX[c] + dcR * dcY[c];      // sense contínua
            dcX[c] = r; dcY[c] = hp;
            const float v = delay.popSample (c) + hp + (c == 0 ? side : -side);
            outSum += v * v;
            x[s] = v * comp * gain;
        }
    }
    outSm.setTargetValue (juce::Decibels::decibelsToGain (pOut->load()));

    // «Tasta»: només l'ingredient triat, amb entrada i eixida suaus
    const int want = taste.load();
    if (want >= 0 && tasteMix < 1.0e-3f) { tasteBand = want; tasteZ[0][0] = tasteZ[0][1] = tasteZ[1][0] = tasteZ[1][1] = 0; }
    const bool on = want >= 0 && want == tasteBand;
    if (on || tasteMix > 1.0e-3f)
    {
        const auto k = (size_t) tasteBand;
        const float g = std::tan (pimento::kPi * juce::jmin (freqSm[k].getCurrentValue(), (float) sr * 0.45f) / (float) sr);
        const float q = juce::jmax (1.0f, qSm[k].getCurrentValue()), kk = tasteBand == 3 ? 1.414f : 1.0f / q;
        const float a1 = 1.0f / (1.0f + g * (g + kk)), a2 = g * a1, a3 = g * a2, step = (float) (1.0 / (0.02 * sr));
        for (int s = 0; s < n; ++s)
        {
            tasteMix = juce::jlimit (0.0f, 1.0f, tasteMix + (on ? step : -step));
            for (int c = 0; c < channels; ++c)
            {
                auto* x = buffer.getWritePointer (c, start); auto* z = tasteZ[c];
                const float v3 = x[s] - z[1], v1 = a1 * z[0] + a2 * v3, v2 = z[1] + a2 * z[0] + a3 * v3;
                z[0] = 2.0f * v1 - z[0]; z[1] = 2.0f * v2 - z[1];
                const float solo = tasteBand == 3 ? x[s] - kk * v1 - v2 : kk * v1;
                x[s] += tasteMix * (solo - x[s]);
            }
        }
    }
    else tasteMix = 0;

    // cap a la finestra, sense bloquejar
    {
        const auto w = fifo.write (juce::jmin (n, fifo.getFreeSpace()));
        int s = 0;
        w.forEach ([&] (int i) { float m = 0; for (int c = 0; c < channels; ++c) m += buffer.getSample (c, start + s); fifoData[(size_t) i] = m / (float) channels; ++s; });
    }

    // compensació lenta de volum (es congela en silenci)
    const float coef = 1.0f - std::exp (-(float) n / (float) (0.4 * sr));
    const float inMean = inSum / (float) (n * channels), outMean = outSum / (float) (n * channels);
    if (inMean > 1.0e-6f) { inPow += coef * (inMean - inPow); outPow += coef * (outMean - outPow); }
    const float target = (pComp->load() > 0.5f && outPow > 1.0e-8f) ? juce::jlimit (0.355f, 2.82f, std::sqrt (inPow / outPow)) : 1.0f;
    comp += coef * (target - comp);

    burn.store (juce::jlimit (0.0f, 1.0f, (amt - 0.7f) / 0.3f) * juce::jmin (1.0f, hot * 12.0f));
}

int PimentoAudioProcessor::pull (float* history, int size)
{
    const int ready = fifo.getNumReady();
    if (ready == 0) return 0;
    const int skip = juce::jmax (0, ready - size), n = ready - skip;
    if (skip > 0) fifo.finishedRead (skip);
    std::memmove (history, history + n, (size_t) (size - n) * sizeof (float));
    float* d = history + size - n;
    fifo.read (n).forEach ([&] (int i) { *d++ = fifoData[(size_t) i]; });
    return n;
}

void PimentoAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}
void PimentoAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* PimentoAudioProcessor::createEditor() { return new PimentoAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PimentoAudioProcessor(); }
