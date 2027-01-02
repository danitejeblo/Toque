// ChampinAudio Mocadors — multibanda de quatre bandes
// Creuaments Linkwitz-Riley de 4t ordre en arbre (amb passa-tot de compensació: les bandes sumen pla),
// un compressor per banda, domador de greus i desesser a la banda d'aire, compensació i mescla en fase.
#pragma once
#include <JuceHeader.h>
#include <cmath>

namespace mocadors
{
constexpr int kBands = 4;

struct Params
{
    float forca = 0.35f, greus = 0.3f, sibil = 0.3f, mescla = 1.0f;
    float x[3] { 150.0f, 1000.0f, 5500.0f };
    float amt[kBands] { 1, 1, 1, 1 }, gainDb[kBands] {};
    bool solo[kBands] {};
    bool autoGain = true;
    float sortidaDb = 0;
};

// filtre d'estat variable (TPT): sortides passa-baix i passa-alt alhora
struct Svf
{
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    inline void tick (float x, float g, float k, float& lp, float& hp)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        lp = v2; hp = x - k * v1 - v2;
    }
};

// Linkwitz-Riley 4t ordre = dos Butterworth de 2n en sèrie
struct LR4
{
    Svf l1, l2, h1, h2;
    void reset() { l1.reset(); l2.reset(); h1.reset(); h2.reset(); }
    inline void split (float x, float g, float& lo, float& hi)
    {
        constexpr float k = 1.41421356f;   // Q = 0,707
        float a, b, c, d;
        l1.tick (x, g, k, a, b); l2.tick (a, g, k, lo, c);
        h1.tick (x, g, k, c, d); h2.tick (d, g, k, c, hi);
    }
    inline float allpass (float x, float g) { float lo, hi; split (x, g, lo, hi); return lo + hi; }
};

class Engine
{
public:
    std::atomic<float> uiGr[kBands] {}, uiLevel[kBands] {};

    void prepare (double sampleRate) { fs = (float) sampleRate; reset(); }
    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            for (auto& f : xo[c]) f.reset();
            for (auto& f : apB[c]) f.reset();
            for (int b = 0; b < kBands; ++b) { env[c][b] = 0; gr[c][b] = 0; }
        }
        for (int b = 0; b < kBands; ++b) { makeup[b] = 0; uiGr[b].store (0); uiLevel[b].store (0); }
        first = true;
    }

    void process (juce::AudioBuffer<float>& buf, const Params& p)
    {
        const int n = buf.getNumSamples(), nch = juce::jmin (2, buf.getNumChannels());
        if (n == 0 || nch == 0) return;
        const float pi = juce::MathConstants<float>::pi;
        float xf[3];
        xf[0] = juce::jlimit (30.0f, 600.0f, p.x[0]);
        xf[1] = juce::jlimit (xf[0] * 1.5f, 6000.0f, p.x[1]);
        xf[2] = juce::jlimit (xf[1] * 1.5f, juce::jmin (16000.0f, fs * 0.42f), p.x[2]);
        float g[3]; for (int i = 0; i < 3; ++i) g[i] = std::tan (pi * xf[i] / fs);

        // cada banda: llindar, ràtio, atac i alliberament (els greus lents, l'aire ràpid)
        static constexpr float atkMs[kBands] = { 25.0f, 12.0f, 6.0f, 1.5f }, relMs[kBands] = { 220.0f, 160.0f, 110.0f, 70.0f };
        float thr[kBands], ratio[kBands], aC[kBands], rC[kBands], bandG[kBands], autoDb[kBands];
        const float F = juce::jlimit (0.0f, 1.0f, p.forca);
        bool anySolo = false;
        for (int b = 0; b < kBands; ++b)
        {
            const float a = juce::jlimit (0.0f, 2.0f, p.amt[b]) * F;
            thr[b] = -8.0f - 26.0f * a;
            ratio[b] = 1.0f + 3.0f * a;
            // guany automàtic fix: el que aquesta banda perdria amb un nivell de treball normal. Només compta la Força:
            // el que treuen el domador de greus i el desesser no es torna (abans es tornava, i els desfeia)
            autoDb[b] = p.autoGain ? -curve (kRefDb[b] - thr[b], ratio[b]) : 0.0f;
            float at = atkMs[b];
            if (b == 0) { thr[b] -= 14.0f * p.greus; ratio[b] += 5.0f * p.greus; }            // domador de greus
            if (b == 3) { thr[b] -= 30.0f * p.sibil; ratio[b] += 8.0f * p.sibil; at = 0.3f + (1 - p.sibil) * 1.2f; }  // desesser
            aC[b] = std::exp (-1.0f / (at * 0.001f * fs)); rC[b] = std::exp (-1.0f / (relMs[b] * 0.001f * fs));
            bandG[b] = juce::Decibels::decibelsToGain (p.gainDb[b]);
            anySolo |= p.solo[b];
        }
        const float mkC = std::exp (-1.0f / (0.03f * fs));
        if (first) { for (int b = 0; b < kBands; ++b) makeup[b] = autoDb[b]; first = false; }
        const float wet = juce::jlimit (0.0f, 1.0f, p.mescla), outG = juce::Decibels::decibelsToGain (p.sortidaDb);
        float* ch[2] = { buf.getWritePointer (0), buf.getWritePointer (nch > 1 ? 1 : 0) };
        float grMin[kBands] {}, pk[kBands] {};

        for (int i = 0; i < n; ++i)
        {
            float band[2][kBands];
            for (int c = 0; c < nch; ++c)
            {
                const float x = ch[c][i];
                float lo, hi, b0, b1, b2, b3;
                xo[c][0].split (x, g[1], lo, hi);                 // mig
                xo[c][1].split (lo, g[0], b0, b1);                // greus | mitjos
                xo[c][2].split (hi, g[2], b2, b3);                // presència | aire
                band[c][0] = b0; band[c][1] = b1; band[c][2] = b2; band[c][3] = b3;
            }
            // compensació de fase: cada banda passa pel passa-tot del creuament de l'altre costat de l'arbre
            for (int c = 0; c < nch; ++c)
            {
                band[c][0] = apB[c][0].allpass (band[c][0], g[2]);
                band[c][1] = apB[c][1].allpass (band[c][1], g[2]);
                band[c][2] = apB[c][2].allpass (band[c][2], g[0]);
                band[c][3] = apB[c][3].allpass (band[c][3], g[0]);
            }
            if (nch == 1) for (int b = 0; b < kBands; ++b) band[1][b] = band[0][b];

            float outS[2] = { 0, 0 }, dryS[2] = { 0, 0 };
            for (int b = 0; b < kBands; ++b)
            {
                // detecció enllaçada en estèreo (els mocadors no es mouen cadascun pel seu cantó)
                const float d = std::max (std::abs (band[0][b]), std::abs (band[1][b]));
                float& e = env[0][b];
                e = d > e ? aC[b] * e + (1 - aC[b]) * d : rC[b] * e + (1 - rC[b]) * d;
                const float lvl = juce::Decibels::gainToDecibels (e, -120.0f);
                const float target = curve (lvl - thr[b], ratio[b]);
                float& gg = gr[0][b];
                gg = target < gg ? aC[b] * gg + (1 - aC[b]) * target : rC[b] * gg + (1 - rC[b]) * target;
                grMin[b] = std::min (grMin[b], gg);
                makeup[b] = mkC * makeup[b] + (1 - mkC) * autoDb[b];
                const float gain = juce::Decibels::decibelsToGain (gg + makeup[b]) * bandG[b];
                const bool audible = ! anySolo || p.solo[b];
                for (int c = 0; c < 2; ++c)
                {
                    const float y = band[c][b] * gain;
                    pk[b] = std::max (pk[b], std::abs (y));
                    if (audible) { outS[c] += y; dryS[c] += band[c][b]; }
                }
            }
            for (int c = 0; c < nch; ++c)
            {
                const float w = anySolo ? 1.0f : wet;
                ch[c][i] = (dryS[c] * (1 - w) + outS[c] * w) * outG;
            }
        }
        for (int b = 0; b < kBands; ++b)
        {
            uiGr[b].store (std::min (grMin[b], uiGr[b].load() * 0.85f));
            uiLevel[b].store (std::max (pk[b], uiLevel[b].load() * 0.85f));
        }
    }

private:
    // nivell de treball de cada banda (dBFS) amb què es calcula el guany automàtic
    static constexpr float kRefDb[kBands] = { -15.5f, -15.5f, -20.5f, -26.5f };
    // corba del compressor amb genoll de 6 dB: dB de reducció (<= 0) quan el nivell passa «o» dB del llindar
    static float curve (float o, float ratio)
    {
        constexpr float knee = 6.0f;
        if (2 * o < -knee) return 0.0f;
        const float s = 1.0f / ratio - 1.0f;
        return 2 * o > knee ? s * o : s * (o + knee * 0.5f) * (o + knee * 0.5f) / (2 * knee);
    }
    bool first = true;
    float fs = 48000;
    LR4 xo[2][3], apB[2][kBands];
    float env[2][kBands] {}, gr[2][kBands] {}, makeup[kBands] {};
};
} // namespace mocadors
