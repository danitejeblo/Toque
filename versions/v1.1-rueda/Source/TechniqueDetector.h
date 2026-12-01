#pragma once
#include <array>
#include <cmath>
#include <algorithm>

// ============================================================================
//  TOQUE · Detector de técnica flamenca en tiempo real
//  Analiza cada ataque durante una ventana corta y decide, con lógica difusa,
//  cuánto tiene de golpe, rasgueo, picado, alzapúa, trémolo o arpegio.
// ============================================================================
namespace toque
{
enum Technique { Golpe = 0, Rasgueo, Picado, Alzapua, Tremolo, Arpegio, NumTechniques };

inline float smoothstep (float x, float a, float b)
{
    const float t = std::clamp ((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
inline float invstep (float x, float a, float b) { return 1.0f - smoothstep (x, a, b); }

struct OnePole
{
    float a = 0.0f, z = 0.0f;
    void setCutoff (float hz, float sr) { a = std::exp (-2.0f * 3.14159265f * hz / sr); }
    float lp (float x) { z = x + a * (z - x); return z; }
    void reset() { z = 0.0f; }
};

struct EnvFollower
{
    float att = 0.0f, rel = 0.0f, v = 0.0f;
    void set (float attMs, float relMs, float sr)
    {
        att = std::exp (-1.0f / (0.001f * attMs * sr));
        rel = std::exp (-1.0f / (0.001f * relMs * sr));
    }
    float process (float x)
    {
        const float c = x > v ? att : rel;
        v = x + c * (v - x);
        return v;
    }
    void reset() { v = 0.0f; }
};

struct DetectionInfo
{
    bool  newDecision = false;
    std::array<float, NumTechniques> weights {};
    int   dominant = Arpegio;
    float accent = 0.0f;
};

class TechniqueDetector
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        lowLP.setCutoff (260.0f, sr);
        midLP.setCutoff (3200.0f, sr);
        pitchLP1.setCutoff (900.0f, sr); pitchLP2.setCutoff (900.0f, sr);
        bandLP[0].setCutoff (800.0f, sr);
        bandLP[1].setCutoff (2000.0f, sr);
        bandLP[2].setCutoff (5000.0f, sr);
        for (auto& e : bandEnv) e.set (0.7f, 25.0f, sr);
        fluxHop = std::max (8, (int) std::round (0.00067f * sr));
        envFast.set (0.5f, 20.0f, sr);
        envVeryFast.set (0.3f, 2.5f, sr);     // sobre la banda aguda
        envSlowH.set (25.0f, 90.0f, sr);
        windowLen   = (int) std::round (0.020f * sr);
        refractory  = (int) std::round (0.035f * sr);
        rasgueoHold = (int) std::round (0.060f * sr);
        microGap    = (int) std::round (0.003f * sr);
        blockLen    = windowLen / 4;
        reset();
    }

    void reset()
    {
        lowLP.reset(); midLP.reset(); pitchLP1.reset(); pitchLP2.reset();
        envFast.reset(); envVeryFast.reset(); envSlowH.reset();
        zcrHist.fill (0.0f);
        for (auto& b : bandLP) b.reset();
        for (auto& e : bandEnv) e.reset();
        for (auto& r : bandHist) r.fill (-120.0f);
        histPos = 0; hopPos = 0; onsetArmed = true;
        currentRefractory = refractory;
        inWindow = false;
        sinceOnset = 1 << 28;
        avgPeak = 1.0e-4f;
        ioiHist.fill (1.0f);
        current.fill (0.0f);
        current[Arpegio] = 1.0f;
    }

    int getWindowLength() const { return windowLen; }

    void setSensitivity (float s)
    {
        s = std::clamp (s, 0.0f, 1.0f);
        fluxThresh = 7.0f - 4.5f * s;                 // dB de subida en 10 ms
        floorPow   = std::pow (10.0f, (-48.0f - 18.0f * s) / 10.0f);
    }

    DetectionInfo process (float x)
    {
        DetectionInfo info;

        const float low  = lowLP.lp (x);
        const float lm   = midLP.lp (x);
        const float mid  = lm - low;
        const float high = x - lm;
        const float pz   = pitchLP2.lp (pitchLP1.lp (x - low * 0.5f));

        const float p  = x * x;
        const float ef = envFast.process (p);
        const float ev = envVeryFast.process (high * high);
        const float hs = envSlowH.process (high * high);

        ++sinceOnset;

        // --- Ataque: subida en dB por bandas (flujo espectral) ---
        const float b800 = bandLP[0].lp (x), b2k = bandLP[1].lp (x), b5k = bandLP[2].lp (x);
        const float bands[4] = { b800 - low, b2k - b800, b5k - b2k, x - b5k };
        float bandPow[4];
        for (int k = 0; k < 4; ++k) bandPow[k] = bandEnv[k].process (bands[k] * bands[k]);

        bool trigger = false;
        if (++hopPos >= fluxHop)
        {
            hopPos = 0;
            float flux = 0.0f;
            const int old = (histPos + 1) % histLen;
            for (int k = 0; k < 4; ++k)
            {
                const float db = 10.0f * std::log10 (bandPow[k] + 1.0e-14f);
                flux += std::max (0.0f, db - std::max (bandHist[(size_t) k][(size_t) old], -90.0f)) * fluxWeight[k];
                bandHist[(size_t) k][(size_t) old] = db;
            }
            histPos = old;

            if (! onsetArmed && flux < fluxThresh * 0.35f) onsetArmed = true;
            trigger = onsetArmed && flux > fluxThresh && ef > floorPow;
        }

        if (trigger && ! inWindow && sinceOnset > currentRefractory)
        {
            onsetArmed = false;
            inWindow = true;
            winPos = 0;
            eLow = eMid = eHigh = 0.0f;
            peak = 0.0f;
            micro = 1; lastMicro = 0; armed = false; localMax = ev; localMin = ev; localMaxAll = ev;
            zc = 0; prevSign = pz >= 0.0f;
            blockAcc = blockMax = blockLast = 0.0f; blockPos = 0; blockIdx = 0; blockPeakIdx = 0;
            hfAcc = 0.0f; hfBlocks.fill (0.0f);
            hfBase = hs * (float) blockLen;

            const float ioi = (float) sinceOnset / sr;
            for (int i = (int) ioiHist.size() - 1; i > 0; --i) ioiHist[(size_t) i] = ioiHist[(size_t) i - 1];
            ioiHist[0] = std::min (ioi, 2.0f);
            sinceOnset = 0;
        }

        if (inWindow)
        {
            eLow  += low * low;
            eMid  += mid * mid;
            eHigh += high * high;
            peak = std::max (peak, ef);

            const float nl = x - low;
            blockAcc += nl * nl;
            hfAcc += high * high;
            if (++blockPos >= blockLen)
            {
                if (blockAcc > blockMax) { blockMax = blockAcc; blockPeakIdx = blockIdx; }
                if (blockIdx < 4) hfBlocks[(size_t) blockIdx] = hfAcc;
                hfAcc = 0.0f;
                ++blockIdx;
                blockLast = blockAcc;
                blockAcc = 0.0f; blockPos = 0;
            }

            const bool sg = pz >= 0.0f;
            if (sg != prevSign) { ++zc; prevSign = sg; }

            localMax = std::max (localMax, ev);
            localMaxAll = std::max (localMaxAll, ev);
            if (! armed && ev < localMax * 0.35f && winPos - lastMicro > microGap) { armed = true; localMin = ev; }
            if (armed)
            {
                localMin = std::min (localMin, ev);
                if (ev > localMin * 3.0f && ev > localMaxAll * 0.2f) { ++micro; armed = false; localMax = ev; lastMicro = winPos; }
            }

            if (++winPos >= windowLen)
            {
                inWindow = false;
                decide (info);
            }
        }

        return info;
    }

private:
    void decide (DetectionInfo& info)
    {
        const float tot   = eLow + eMid + eHigh + 1.0e-12f;
        const float lowR  = eLow / tot;
        const float highR = eHigh / tot;
        const float brightR = (eMid + eHigh) / tot;

        float hfMax = 1.0e-12f;
        for (auto& v : hfBlocks) { v = std::max (0.0f, v - hfBase); hfMax = std::max (hfMax, v); }
        float hfSpread = 0.0f;
        for (auto v : hfBlocks) hfSpread += (v > hfMax * 0.5f) ? 0.25f : 0.0f;

        const float rise   = (float) blockPeakIdx / 3.0f;
        const float decay  = blockLast / (blockMax + 1.0e-12f);
        const float accent = std::sqrt (peak / (avgPeak + 1.0e-12f));
        avgPeak = 0.85f * avgPeak + 0.15f * peak;
        const float ioi = ioiHist[0];

        // huella de altura: en el trémolo, 3 de cada 4 notas son la misma
        const float zcr = (float) zc / (float) windowLen;
        for (int i = (int) zcrHist.size() - 1; i > 0; --i) zcrHist[(size_t) i] = zcrHist[(size_t) i - 1];
        zcrHist[0] = zcr;
        std::array<float, 4> z4 = zcrHist;
        std::sort (z4.begin(), z4.end());
        const float spreadTop = (z4[3] - z4[1]) / (z4[3] + 1.0e-6f);
        const float samePitch = invstep (spreadTop, 0.04f, 0.12f);

        // regularidad (tolera algún ataque perdido)
        float base = 10.0f;
        for (int i = 0; i < 4; ++i) base = std::min (base, ioiHist[(size_t) i]);
        float worst = 0.0f;
        for (int i = 0; i < 4; ++i)
        {
            const float r = ioiHist[(size_t) i] / (base + 1.0e-6f);
            worst = std::max (worst, std::min (std::abs (r - 1.0f), std::abs (r - 2.0f) * 0.5f));
        }
        const float reg = invstep (worst, 0.10f, 0.25f) * invstep (base, 0.12f, 0.17f);

        std::array<float, NumTechniques> s {};
        const float m = (float) micro;

        s[Rasgueo] = std::max ({ smoothstep (m, 1.5f, 3.5f),
                                 0.75f * smoothstep (rise, 0.50f, 0.90f),
                                 smoothstep (hfSpread, 0.55f, 0.95f) })
                     * (0.45f + 0.55f * smoothstep (accent, 0.8f, 1.5f))
                     * (0.4f + 0.6f * smoothstep (brightR, 0.35f, 0.65f));

        s[Golpe]   = invstep (decay, 0.10f, 0.30f)
                     * (0.5f + 0.5f * smoothstep (highR, 0.12f, 0.35f))
                     * invstep (m, 2.5f, 4.5f);

        s[Alzapua] = smoothstep (lowR, 0.25f, 0.50f)
                     * (0.30f + 0.70f * smoothstep (accent, 0.9f, 1.4f))
                     * (0.40f + 0.60f * invstep (ioi, 0.25f, 0.50f))
                     * invstep (m, 2.0f, 3.5f)
                     * smoothstep (decay, 0.15f, 0.40f);

        s[Tremolo] = reg * (0.25f + 0.75f * samePitch) * invstep (accent, 1.4f, 2.2f) * invstep (m, 2.0f, 3.5f);

        s[Picado]  = invstep (ioi, 0.16f, 0.30f)
                     * smoothstep (brightR, 0.45f, 0.75f)
                     * invstep (m, 1.5f, 3.0f)
                     * (1.0f - 0.85f * reg * samePitch)
                     * smoothstep (decay, 0.12f, 0.35f);

        s[Arpegio] = 0.30f;

        float sum = 0.0f;
        int best = Arpegio; float bestV = -1.0f;
        for (int k = 0; k < NumTechniques; ++k)
        {
            s[(size_t) k] *= s[(size_t) k];
            sum += s[(size_t) k];
            if (s[(size_t) k] > bestV) { bestV = s[(size_t) k]; best = k; }
        }
        for (int k = 0; k < NumTechniques; ++k)
            current[(size_t) k] = s[(size_t) k] / (sum + 1.0e-9f);

        currentRefractory = (best == Rasgueo) ? rasgueoHold : refractory;

        info.newDecision = true;
        info.weights = current;
        info.dominant = best;
        info.accent = accent;
    }

    float sr = 48000.0f;
    OnePole lowLP, midLP, pitchLP1, pitchLP2, bandLP[3];
    EnvFollower envFast, envVeryFast, envSlowH, bandEnv[4];
    static constexpr int histLen = 16;
    std::array<std::array<float, histLen>, 4> bandHist {};
    int histPos = 0, hopPos = 0, fluxHop = 32;
    float fluxThresh = 4.5f;
    const float fluxWeight[4] = { 0.40f, 0.50f, 0.60f, 0.50f };

    float floorPow = 1.0e-6f;
    int windowLen = 960, refractory = 1680, rasgueoHold = 2880, currentRefractory = 1680;
    int zc = 0, lastMicro = 0, microGap = 144;
    bool prevSign = true;
    std::array<float, 4> zcrHist {};

    bool inWindow = false, onsetArmed = true;
    int winPos = 0, sinceOnset = 0, micro = 1;
    bool armed = false;
    float localMax = 0.0f, localMin = 0.0f, localMaxAll = 0.0f;
    float eLow = 0, eMid = 0, eHigh = 0, peak = 0, avgPeak = 1.0e-4f;
    float blockAcc = 0, blockMax = 0, blockLast = 0;
    float hfAcc = 0, hfBase = 0;
    std::array<float, 4> hfBlocks {};
    int blockPos = 0, blockLen = 240, blockIdx = 0, blockPeakIdx = 0;
    std::array<float, 6> ioiHist {};
    std::array<float, NumTechniques> current {};
};
} // namespace toque
