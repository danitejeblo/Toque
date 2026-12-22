// ChampinAudio Pinça — compressor amb quatre mans
// Detecció (amb filtre de cadena lateral) → càlcul de guany (genoll suau) → suavitzat segons la mà
// → guany de compensació automàtic → color (saturació) → mescla paral·lela → sortida.
#pragma once
#include <JuceHeader.h>
#include <cmath>

namespace pinca
{
enum Hand { hSuau = 0, hOpto, hFet, hBus, kNumHands };

struct HandModel { float ratio, kneeDb, attackMs, releaseMs, rmsMs, drive, asym; };
inline constexpr HandModel kHands[kNumHands] = {
    { 2.0f, 10.0f, 15.0f, 150.0f, 12.0f, 0.6f, 0.05f },   // Suau: VCA amable, genoll ample
    { 3.0f,  8.0f, 10.0f, 300.0f, 20.0f, 0.8f, 0.10f },   // Opto: lent, de dues etapes
    { 6.0f,  2.0f,  0.4f,  80.0f,  0.0f, 1.4f, 0.25f },   // FET: ràpid, agressiu, amb color
    { 4.0f,  4.0f, 10.0f, 200.0f,  5.0f, 0.9f, 0.08f },   // Bus: cola per a la mescla, alliberament automàtic
};

struct Params
{
    float pinca = 0.4f;     // 0..1: quant estreny
    int   hand = hOpto;
    float color = 0.2f;     // 0..1
    float mescla = 1.0f;    // 0..1 (paral·lel)
    float forca = 1.0f;     // multiplicador de ràtio (0,5..2)
    float atac = 1.0f, allib = 1.0f;   // multiplicadors de temps (0,25..4)
    float scHz = 60.0f;     // filtre de la cadena lateral
    bool  autoGain = true;
    float link = 1.0f;      // 0 = canals separats, 1 = lligats
    float sortidaDb = 0.0f;
};

class Engine
{
public:
    std::atomic<float> uiGr { 0.0f }, uiIn { -100.0f }, uiOut { -100.0f };

    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        reset();
    }
    void reset()
    {
        for (int c = 0; c < 2; ++c) { env[c] = 0; grDb[c] = 0; slow[c] = 0; hpx[c] = hpy[c] = 0; rms[c] = 0; }
        uiGr.store (0.0f); makeup = 0; dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0; over = 0;
    }

    void process (juce::AudioBuffer<float>& buf, const Params& p)
    {
        const int n = buf.getNumSamples(), nch = juce::jmin (2, buf.getNumChannels());
        if (n == 0 || nch == 0) return;
        const auto& h = kHands[juce::jlimit (0, kNumHands - 1, p.hand)];
        const float amount = juce::jlimit (0.0f, 1.0f, p.pinca);
        const float thr = -6.0f - 34.0f * amount;                           // llindar (dBFS)
        // amb la pinça a zero no estreny gens: la ràtio puja des d'1 en el primer tram
        const float ratio = 1.0f + (juce::jlimit (1.2f, 20.0f, h.ratio * p.forca * (0.75f + 0.5f * amount)) - 1.0f) * juce::jmin (1.0f, amount * 5.0f);
        const float knee = h.kneeDb;
        const float aT = juce::jmax (0.05f, h.attackMs * p.atac) * 0.001f, rT = juce::jmax (5.0f, h.releaseMs * p.allib) * 0.001f;
        const float aC = std::exp (-1.0f / (aT * fs)), rC = std::exp (-1.0f / (rT * fs));
        const float rmsC = h.rmsMs > 0 ? std::exp (-1.0f / (h.rmsMs * 0.001f * fs)) : 0.0f;
        const float hpC = std::exp (-2.0f * juce::MathConstants<float>::pi * juce::jlimit (20.0f, 500.0f, p.scHz) / fs);
        const float slowC = std::exp (-1.0f / (1.5f * fs)), mkC = std::exp (-1.0f / (0.8f * fs));
        const float drive = 1.0f + p.color * 4.0f * h.drive, asym = h.asym * p.color;
        const float satNorm = 0.25f / std::tanh (drive * 0.25f);   // a -12 dBFS el color no canvia el volum
        const float wet = juce::jlimit (0.0f, 1.0f, p.mescla), outG = juce::Decibels::decibelsToGain (p.sortidaDb);
        float* ch[2] = { buf.getWritePointer (0), buf.getWritePointer (nch > 1 ? 1 : 0) };
        float pkIn = 0, pkOut = 0, grMax = 0;

        for (int i = 0; i < n; ++i)
        {
            float det[2];
            for (int c = 0; c < nch; ++c)
            {
                const float x = ch[c][i];
                // filtre de la cadena lateral (pas alt d'un pol): el bombo no fa bombejar
                const float y = hpC * (hpy[c] + x - hpx[c]); hpx[c] = x; hpy[c] = y;
                float d = y * y;
                if (rmsC > 0) { rms[c] = rmsC * rms[c] + (1 - rmsC) * d; d = rms[c]; }
                det[c] = 10.0f * std::log10 (d + 1.0e-12f);
                pkIn = std::max (pkIn, std::abs (x));
            }
            if (nch == 1) det[1] = det[0];
            const float lk = juce::jlimit (0.0f, 1.0f, p.link), dmax = std::max (det[0], det[1]);
            for (int c = 0; c < 2; ++c) det[c] = det[c] + (dmax - det[c]) * lk;

            for (int c = 0; c < nch; ++c)
            {
                // genoll suau
                const float o = det[c] - thr;
                float target;
                if (2.0f * o < -knee) target = 0.0f;
                else if (2.0f * std::abs (o) <= knee) target = (1.0f / ratio - 1.0f) * (o + knee * 0.5f) * (o + knee * 0.5f) / (2.0f * knee);
                else target = (1.0f / ratio - 1.0f) * o;
                // target <= 0: reducció en dB
                float& g = grDb[c];
                float rel = rC;
                if (p.hand == hOpto)
                {
                    // opto: si fa estona que comprimeix, s'allibera més a poc a poc
                    slow[c] = slowC * slow[c] + (1 - slowC) * (target < -1.0f ? 1.0f : 0.0f);
                    rel = std::pow (rC, 1.0f / (1.0f + 3.0f * slow[c]));
                }
                else if (p.hand == hBus)
                {
                    // bus: alliberament automàtic segons com de dens és el senyal
                    const float dens = juce::jlimit (0.0f, 1.0f, (det[c] + 30.0f) / 24.0f);
                    rel = std::pow (rC, 0.5f + 1.5f * (1.0f - dens));
                }
                g = target < g ? aC * g + (1 - aC) * target : rel * g + (1 - rel) * target;
                grMax = std::min (grMax, g);
            }
            if (nch == 1) grDb[1] = grDb[0];

            // compensació automàtica: segueix la reducció mitjana
            if (p.autoGain) { const float avg = -(grDb[0] + grDb[1]) * 0.5f; makeup = mkC * makeup + (1 - mkC) * avg; }
            else makeup *= mkC;
            const float mk = juce::Decibels::decibelsToGain (makeup * 1.1f);

            for (int c = 0; c < nch; ++c)
            {
                const float x = ch[c][i];
                float y = x * juce::Decibels::decibelsToGain (grDb[c]) * mk;
                if (p.color > 0.001f)
                {
                    const float s = std::tanh (drive * (y + asym * y * y)) * satNorm;
                    // treu la continua que genera l'asimetria
                    const float dcO = s - dcX[c] + 0.9995f * dcY[c]; dcX[c] = s; dcY[c] = dcO;
                    y = y + (dcO - y) * juce::jmin (1.0f, p.color * 1.5f);
                }
                y = x * (1.0f - wet) + y * wet;
                y *= outG;
                ch[c][i] = y;
                pkOut = std::max (pkOut, std::abs (y));
            }
        }
        uiGr.store (std::min (grMax, uiGr.load() * 0.9f));
        uiIn.store (juce::Decibels::gainToDecibels (pkIn, -100.0f));
        uiOut.store (juce::Decibels::gainToDecibels (pkOut, -100.0f));
    }

private:
    float fs = 48000;
    float env[2] {}, grDb[2] {}, slow[2] {}, hpx[2] {}, hpy[2] {}, rms[2] {}, dcX[2] {}, dcY[2] {};
    float makeup = 0, over = 0;
};
} // namespace pinca
