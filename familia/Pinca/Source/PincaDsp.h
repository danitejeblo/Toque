// ChampinAudio Pinça — compressor amb quatre mans
// Detecció (amb filtre de cadena lateral) → càlcul de guany (genoll suau) → suavitzat segons la mà
// → compensació fixa → color (saturació a 4x) → mescla paral·lela → sortida.
#pragma once
#include <JuceHeader.h>
#include <cmath>

namespace pinca
{
enum Hand { hSuau = 0, hOpto, hFet, hBus, kNumHands };

// releaseMs = etapa ràpida; la lenta (slowAtt, slowRel) pesa "share" (0 = una sola etapa)
struct HandModel { float ratio, kneeDb, attackMs, releaseMs, rmsMs, drive, asym, slowAttMs, slowRelMs, share; };
inline constexpr HandModel kHands[kNumHands] = {
    { 2.0f, 10.0f, 15.0f,       150.0f,      12.0f, 0.6f, 0.05f,   0.0f,    0.0f, 0.0f },   // Suau: VCA amable, genoll ample
    { 3.0f,  8.0f, 1.0f, 170.0f, 3.0f, 0.8f, 0.10f, 200.0f, 1000.0f, 0.4f },   // Opto: ràpid al principi i cua lenta
    { 6.0f,  2.0f,  0.4f,  400.0f,       0.0f, 1.4f, 0.25f, 200.0f, 1200.0f, 0.5f },   // FET: ràpid, agressiu, amb color
    { 4.0f,  4.0f, 18.0f, 300.0f,     5.0f, 0.9f, 0.08f, 300.0f, 1500.0f, 1.0f },   // Bus: cola, alliberament en dues etapes
};

// Sobremostreig 4x per al color (FIR de fase lineal): sense ell els harmònics es repleguen i sona brut
struct Over4
{
    static constexpr int kN = 129, kDelay = 32;   // retard total (pujada + baixada) a la freqüència base
    float h[kN] {};
    float in[64] {}, out[256] {};
    int ip = 0, op = 0;
    Over4()
    {
        auto bessel = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
        double sum = 0;
        for (int i = 0; i < kN; ++i)
        {
            const double t = i - (kN - 1) * 0.5, fc = 0.48 / 4.0, r = 2.0 * i / (kN - 1) - 1.0;
            const double sinc = t == 0 ? 2 * fc : std::sin (2 * 3.14159265358979323846 * fc * t) / (3.14159265358979323846 * t);
            h[i] = (float) (sinc * bessel (8.0 * std::sqrt (std::max (0.0, 1 - r * r))) / bessel (8.0));
            sum += h[i];
        }
        for (auto& v : h) v = (float) (v / sum);
    }
    void reset() { for (auto& v : in) v = 0; for (auto& v : out) v = 0; ip = op = 0; }
    template <class Fn> float process (float x, Fn&& shape)
    {
        in[ip] = x;
        float result = 0;
        for (int ph = 0; ph < 4; ++ph)
        {
            float u = 0;
            for (int k = 0; 4 * k + ph < kN; ++k) u += h[4 * k + ph] * in[(ip - k) & 63];
            out[op] = shape (4.0f * u);
            if (ph == 0) for (int j = 0; j < kN; ++j) result += h[j] * out[(op - j) & 255];
            op = (op + 1) & 255;
        }
        ip = (ip + 1) & 63;
        return result;
    }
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
    bool  lateral = false;  // qui mana és la pista del Side Chain
};

class Engine
{
public:
    std::atomic<float> uiGr { 0.0f }, uiIn { -100.0f }, uiOut { -100.0f };

    static constexpr int latency() { return Over4::kDelay; }

    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        reset();
    }
    void reset()
    {
        for (int c = 0; c < 2; ++c) { fast[c] = 0; grDb[c] = 0; slow[c] = 0; over[c].reset();
            for (int i = 0; i < kRing; ++i) dryD[c][i] = wetD[c][i] = 0; hpx[c] = hpy[c] = 0; rms[c] = 0; }
        uiGr.store (0.0f); makeup = 0; dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0; wp = 0; first = true;
    }

    // key: senyal del Side Chain (dos canals) o nullptr. Amb p.lateral i sense senyal, no estreny
    void process (juce::AudioBuffer<float>& buf, const Params& p, const float* const* key = nullptr)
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
        const float sAC = std::exp (-1.0f / (juce::jmax (0.05f, h.slowAttMs * p.atac) * 0.001f * fs));
        const float sRC = std::exp (-1.0f / (juce::jmax (5.0f, h.slowRelMs * p.allib) * 0.001f * fs));
        const float mkC = std::exp (-1.0f / (0.03f * fs));
        // compensació fixa: un senyal a -12 dBFS (FET, -6) surt igual que entra, i no persegueix la reducció
        float autoDb = 0.0f;
        if (p.autoGain && ! p.lateral)      // quan mana una altra pista, tornar el guany desfaria el forat
        {
            const float o = (p.hand == hFet ? -6.0f : -12.0f) - thr, slope = 1.0f - 1.0f / ratio;
            if (2.0f * std::abs (o) <= knee) autoDb = slope * (o + knee * 0.5f) * (o + knee * 0.5f) / (2.0f * knee);
            else if (o > 0) autoDb = slope * o;
            autoDb = juce::jmin (24.0f, autoDb);
        }
        if (first) { makeup = autoDb; first = false; }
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
                const float k = p.lateral ? (key != nullptr ? key[c][i] : 0.0f) : x;
                const float y = hpC * (hpy[c] + k - hpx[c]); hpx[c] = k; hpy[c] = y;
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
                float& f = fast[c];
                f = target < f ? aC * f + (1 - aC) * target : rC * f + (1 - rC) * target;
                float& g = grDb[c];
                g = f;
                if (h.share > 0)
                {
                    float& sl = slow[c];
                    sl = target < sl ? sAC * sl + (1 - sAC) * target : sRC * sl + (1 - sRC) * target;
                    g = juce::jmin (f, h.share * sl);
                }
                grMax = std::min (grMax, g);
            }
            if (nch == 1) grDb[1] = grDb[0];

            makeup = mkC * makeup + (1 - mkC) * autoDb;
            const float mk = juce::Decibels::decibelsToGain (makeup);

            for (int c = 0; c < nch; ++c)
            {
                const float x = ch[c][i];
                float y = x * juce::Decibels::decibelsToGain (grDb[c]) * mk;
                wetD[c][wp] = y; dryD[c][wp] = x;
                const int rd = (wp - Over4::kDelay) & (kRing - 1);
                y = wetD[c][rd];
                // el sobremostreig corre sempre, perquè moure el Color no faci clics
                const float sat = over[c].process (wetD[c][wp], [&] (float v) { return std::tanh (drive * (v + asym * v * v)) * satNorm; });
                if (p.color > 0.001f)
                {
                    // treu la continua que genera l'asimetria
                    const float dcO = sat - dcX[c] + 0.9995f * dcY[c]; dcX[c] = sat; dcY[c] = dcO;
                    y = y + (dcO - y) * juce::jmin (1.0f, p.color * 1.5f);
                }
                y = dryD[c][rd] * (1.0f - wet) + y * wet;
                y *= outG;
                ch[c][i] = y;
                pkOut = std::max (pkOut, std::abs (y));
            }
            wp = (wp + 1) & (kRing - 1);
        }
        uiGr.store (std::min (grMax, uiGr.load() * 0.9f));
        uiIn.store (juce::Decibels::gainToDecibels (pkIn, -100.0f));
        uiOut.store (juce::Decibels::gainToDecibels (pkOut, -100.0f));
    }

private:
    float fs = 48000;
    float fast[2] {}, grDb[2] {}, slow[2] {}, hpx[2] {}, hpy[2] {}, rms[2] {}, dcX[2] {}, dcY[2] {};
    float makeup = 0;
    bool first = true;
    static constexpr int kRing = 64;
    float dryD[2][kRing] {}, wetD[2][kRing] {};
    int wp = 0;
    Over4 over[2];
};
} // namespace pinca
