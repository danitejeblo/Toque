// =============================================================================
//  Abismo — reverb de espacios enormes (algoritmo propio)
//  Dani Tejedor
//
//  Esquema de señal (mono in -> estéreo out, solo señal húmeda):
//
//   in ─► Pre-delay ─► [Gravedad < 0: "swell" de 24 taps crecientes] ─►
//        4 allpass de difusión ─► FDN 8 líneas (Hadamard, moduladas,
//        allpass interno, filtros graves/agudos en el lazo) ─► L/R ─► Anchura
//
//  Gravedad > 0  : más difusión y densidad (cola "normal" muy densa)
//  Gravedad < 0  : la energía entra al tanque en crescendo (efecto "swell"
//                  invertido) y la cola se acorta para que se oiga la subida
//  Infinito      : realimentación = 1, filtros fuera del lazo, entrada cerrada
// =============================================================================
#pragma once

#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <atomic>

namespace abismo
{

constexpr float kTwoPi = 6.283185307179586f;

inline int nextPow2 (int n)
{
    int p = 1;
    while (p < n) p <<= 1;
    return p;
}

// -----------------------------------------------------------------------------
class DelayLine
{
public:
    void prepare (int maxSamples)
    {
        size = nextPow2 (maxSamples + 8);
        mask = size - 1;
        buf.assign ((size_t) size, 0.0f);
        w = 0;
    }

    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }

    inline void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }

    // d = 1 -> última muestra escrita
    inline float readInt (int d) const { return buf[(size_t) ((w - d) & mask)]; }

    inline float readLinear (float d) const
    {
        d = std::clamp (d, 1.0f, (float) (size - 4));
        const int   di = (int) d;
        const float f  = d - (float) di;
        const float a  = readInt (di);
        const float b  = readInt (di + 1);
        return a + f * (b - a);
    }

    int capacity() const { return size - 4; }

private:
    std::vector<float> buf { 0.0f };
    int size = 1, mask = 0, w = 0;
};

// -----------------------------------------------------------------------------
class Allpass
{
public:
    void prepare (int maxSamples) { line.prepare (maxSamples + 4); }
    void clear() { line.clear(); }

    inline float process (float x, float delaySamples, float g)
    {
        const float d = line.readLinear (delaySamples);
        const float v = x + g * d;
        line.push (v);
        return d - g * v;
    }

private:
    DelayLine line;
};

// -----------------------------------------------------------------------------
inline void hadamard8 (float* x)
{
    for (int h = 1; h < 8; h <<= 1)
        for (int i = 0; i < 8; i += h * 2)
            for (int j = i; j < i + h; ++j)
            {
                const float a = x[j], b = x[j + h];
                x[j]     = a + b;
                x[j + h] = a - b;
            }

    constexpr float s = 0.35355339059327373f; // 1/sqrt(8)
    for (int k = 0; k < 8; ++k) x[k] *= s;
}

inline float softClip (float x)
{
    const float a = std::abs (x);
    if (a < 0.8f) return x;
    const float y = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f);
    return x < 0.0f ? -y : y;
}

// -----------------------------------------------------------------------------
class Reverb
{
public:
    static constexpr int N = 8;
    static constexpr int kSwellTaps = 24;

    struct Params
    {
        float size       = 0.6f;   // 0..1
        float gravity    = 0.0f;   // -1..1
        float predelayMs = 0.0f;   // 0..2000
        float feedback   = 0.6f;   // 0..1
        float modDepth   = 0.3f;   // 0..1
        float modRate    = 0.4f;   // Hz
        float lowCut     = 80.0f;  // Hz (en el lazo)
        float highCut    = 9000.0f;// Hz (en el lazo)
        float width      = 1.0f;   // 0..1.5
        bool  freeze     = false;
    };

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;

        const float maxScale = scaleFromSize (1.0f);
        for (int j = 0; j < N; ++j)
        {
            lines[j].prepare ((int) std::ceil ((baseMs[j] * maxScale + 15.0f) * 0.001f * sr));
            inner[j].prepare ((int) std::ceil (baseMs[j] * 0.23f * maxScale * 0.001f * sr) + 8);
        }
        for (int k = 0; k < 4; ++k)
            diff[k].prepare ((int) std::ceil (diffMs[k] * 1.6f * 0.001f * sr) + 8);

        pre.prepare ((int) std::ceil (2.05f * sr));
        swell.prepare ((int) std::ceil (2.0f * sr));

        // jitter fijo para los taps del swell (evita patrón regular de ecos)
        unsigned int seed = 0x9e3779b9u;
        for (int k = 0; k < kSwellTaps; ++k)
        {
            seed = seed * 1664525u + 1013904223u;
            swellJitter[k] = ((float) (seed >> 8) / 16777216.0f - 0.5f) * 0.8f;
        }

        reset();
        setParams (params, true);
    }

    void reset()
    {
        for (auto& l : lines) l.clear();
        for (auto& a : inner) a.clear();
        for (auto& a : diff)  a.clear();
        pre.clear();
        swell.clear();
        lp.fill (0.0f);
        hp.fill (0.0f);
        for (int j = 0; j < N; ++j) phase[j] = (float) j / (float) N * kTwoPi;
        level.store (0.0f);
    }

    // Llamar una vez por bloque
    void setParams (const Params& p, bool snap = false)
    {
        params = p;

        targetScale    = scaleFromSize (p.size);
        targetPredelay = std::clamp (p.predelayMs * 0.001f * sr, 0.0f, (float) pre.capacity() - 2.0f);
        targetFreeze   = p.freeze ? 1.0f : 0.0f;
        targetModDepth = p.freeze ? 0.0f : p.modDepth * p.modDepth * 0.006f * sr;

        const float g = std::clamp (p.gravity, -1.0f, 1.0f);
        swellAmt  = g < 0.0f ? -g : 0.0f;
        diffG     = g >= 0.0f ? 0.5f + 0.25f * g : 0.6f;
        innerG    = g >= 0.0f ? 0.35f + 0.3f * g : 0.5f;

        // RT60: 0.3 s .. 60 s; la gravedad negativa acorta la cola
        rt60 = 0.3f * std::pow (200.0f, std::clamp (p.feedback, 0.0f, 1.0f));
        rt60 *= (1.0f - 0.55f * swellAmt);

        aLP = 1.0f - std::exp (-kTwoPi * std::clamp (p.highCut, 200.0f, 0.45f * sr) / sr);
        aHP = 1.0f - std::exp (-kTwoPi * std::clamp (p.lowCut, 10.0f, 2000.0f) / sr);

        modInc = kTwoPi * std::clamp (p.modRate, 0.01f, 10.0f) / sr;

        // taps del swell: ventana de 0.15 s a ~1.9 s
        const float winMs = (150.0f + 1350.0f * p.size) * (0.45f + 0.55f * swellAmt);
        const float win   = winMs * 0.001f * sr;
        float sumSq = 0.0f;
        for (int k = 0; k < kSwellTaps; ++k)
        {
            const float t = ((float) k + 1.0f + swellJitter[k]) / (float) kSwellTaps;
            swellTap[k]  = std::clamp ((int) (t * win), 1, swell.capacity() - 2);
            swellGain[k] = t * t; // crece con el tiempo -> crescendo
            sumSq += swellGain[k] * swellGain[k];
        }
        const float norm = 1.0f / std::sqrt (std::max (sumSq, 1.0e-9f));
        for (int k = 0; k < kSwellTaps; ++k) swellGain[k] *= norm * 1.6f;

        if (snap)
        {
            scale = targetScale; predelay = targetPredelay;
            freezeAmt = targetFreeze; modDepth = targetModDepth;
        }
    }

    // Entrada estéreo (se suma a mono), salida húmeda estéreo
    void process (const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        const float kScale  = 1.0f - std::exp (-1.0f / (0.35f * sr)); // cambios de tamaño "con glide"
        const float kFast   = 1.0f - std::exp (-1.0f / (0.05f * sr));
        const float kPre    = 1.0f - std::exp (-1.0f / (0.12f * sr));

        // ganancias por línea según RT60 (con el tamaño actual al inicio del bloque)
        std::array<float, N> gLine;
        for (int j = 0; j < N; ++j)
        {
            const float lenSec = baseMs[j] * scale * 0.001f;
            gLine[j] = std::pow (10.0f, -3.0f * lenSec / std::max (rt60, 0.05f));
        }

        float sumSq = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            scale     += kScale * (targetScale - scale);
            predelay  += kPre   * (targetPredelay - predelay);
            freezeAmt += kFast  * (targetFreeze - freezeAmt);
            modDepth  += kFast  * (targetModDepth - modDepth);

            const float inGain = 1.0f - freezeAmt;
            float x = 0.5f * (inL[i] + inR[i]) * inGain;

            // Pre-delay
            pre.push (x);
            float p = predelay < 1.0f ? x : pre.readLinear (predelay);

            // Swell (gravedad invertida)
            swell.push (p);
            if (swellAmt > 0.0f)
            {
                float s = 0.0f;
                for (int k = 0; k < kSwellTaps; ++k)
                    s += swell.readInt (swellTap[k]) * swellGain[k];
                p = p * (1.0f - swellAmt) + s * swellAmt;
            }

            // Difusión de entrada
            const float dScale = 0.7f + 0.3f * std::min (scale, 2.0f) / 2.0f;
            for (int k = 0; k < 4; ++k)
                p = diff[k].process (p, diffMs[k] * dScale * 0.001f * sr, diffG);

            // FDN
            float o[N], v[N];
            for (int j = 0; j < N; ++j)
            {
                phase[j] += modInc * (1.0f + 0.131f * (float) j);
                if (phase[j] > kTwoPi) phase[j] -= kTwoPi;

                const float d = baseMs[j] * scale * 0.001f * sr + modDepth * (1.0f + std::sin (phase[j]));
                // en Infinito leemos en muestras enteras: sin pérdidas por interpolación
                o[j] = freezeAmt > 0.995f ? lines[j].readInt ((int) std::lround (d + 2.0f))
                                          : lines[j].readLinear (d + 2.0f);
            }

            for (int j = 0; j < N; ++j)
            {
                float y = o[j];

                lp[j] += aLP * (y - lp[j]);
                hp[j] += aHP * (lp[j] - hp[j]);
                const float filtered = lp[j] - hp[j];

                y = freezeAmt * y + (1.0f - freezeAmt) * filtered;

                float innerD = baseMs[j] * 0.23f * scale * 0.001f * sr;
                if (freezeAmt > 0.995f) innerD = std::round (innerD);
                y = inner[j].process (y, innerD, innerG);

                const float g = freezeAmt + (1.0f - freezeAmt) * gLine[j];
                v[j] = y * g;
            }

            hadamard8 (v);

            for (int j = 0; j < N; ++j)
                lines[j].push (v[j] + p * inSign[j] * 0.5f);

            float L = (o[0] - o[2] + o[4] - o[6]) + 0.5f * (o[1] - o[5]);
            float R = (o[1] - o[3] + o[5] - o[7]) + 0.5f * (o[2] - o[6]);
            L *= 0.3f; R *= 0.3f;

            const float M = 0.5f * (L + R);
            const float S = 0.5f * (L - R) * params.width;
            L = softClip (M + S);
            R = softClip (M - S);

            outL[i] = L;
            outR[i] = R;
            sumSq += L * L + R * R;
        }

        const float rms = std::sqrt (sumSq / (2.0f * (float) std::max (n, 1)));
        level.store (0.8f * level.load() + 0.2f * rms);
    }

    float getLevel() const { return level.load(); }

private:
    static float scaleFromSize (float s)
    {
        s = std::clamp (s, 0.0f, 1.0f);
        return 0.25f + 4.25f * std::pow (s, 1.5f);
    }

    float sr = 44100.0f;
    Params params;

    // longitudes base (ms) — mutuamente "incómodas" para evitar resonancias
    static constexpr float baseMs[N] = { 31.7f, 37.9f, 44.3f, 52.1f, 59.9f, 68.3f, 77.7f, 89.3f };
    static constexpr float diffMs[4] = { 4.77f, 3.59f, 12.73f, 9.31f };
    static constexpr float inSign[N] = { 1, -1, 1, 1, -1, 1, -1, -1 };

    std::array<DelayLine, N> lines;
    std::array<Allpass, N>   inner;
    std::array<Allpass, 4>   diff;
    DelayLine pre, swell;

    std::array<float, N> lp {}, hp {}, phase {};
    std::array<int,   kSwellTaps> swellTap {};
    std::array<float, kSwellTaps> swellGain {}, swellJitter {};

    float scale = 1.0f, targetScale = 1.0f;
    float predelay = 0.0f, targetPredelay = 0.0f;
    float freezeAmt = 0.0f, targetFreeze = 0.0f;
    float modDepth = 0.0f, targetModDepth = 0.0f;
    float swellAmt = 0.0f, diffG = 0.6f, innerG = 0.5f;
    float rt60 = 3.0f, aLP = 0.5f, aHP = 0.01f, modInc = 0.0f;

    std::atomic<float> level { 0.0f };
};

} // namespace abismo
