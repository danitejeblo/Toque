// ChampinAudio Pimentó · DSP (C++ pur, sense JUCE)
#pragma once
#include <cmath>
#include <algorithm>

namespace pimento
{
constexpr int kBands = 4;                       // Terra, Fusta, Cara, Aire (Aire = prestatge d'aguts)
constexpr float kPi = 3.14159265358979f;

// màscares d'escala (bit 0 = tònica): Lliure, Major, Menor, Frigi, Flamenc, Dòric
inline int scaleMask (int s)
{
    const int m[6] = { 0xfff, 0xab5, 0x5ad, 0x5ab, 0x5b3, 0x6ad };
    return m[std::clamp (s, 0, 5)];
}

// porta la freqüència a la nota més propera de l'escala (scale 0 = lliure)
inline float snapToScale (float hz, int key, int scale)
{
    if (scale <= 0) return hz;
    const float midi = 69.0f + 12.0f * std::log2 (hz / 440.0f);
    const int mask = scaleMask (scale), centre = (int) std::lround (midi);
    float best = midi, dist = 100.0f;
    for (int n = centre - 2; n <= centre + 2; ++n)
        if (mask & (1 << (((n - key) % 12 + 12) % 12)))
            if (std::abs ((float) n - midi) < dist) { dist = std::abs ((float) n - midi); best = (float) n; }
    return 440.0f * std::pow (2.0f, (best - 69.0f) / 12.0f);
}

// SVF TPT (A. Simper). process() torna la sortida; added = el que la banda ha sumat
struct Band
{
    float a1 = 0, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0, z1 = 0, z2 = 0;
    bool boost = false;

    void set (double fs, float hz, float db, float q, bool shelf)
    {
        const float A = std::pow (10.0f, db / 40.0f);
        float g = std::tan (kPi * std::min (hz, (float) fs * 0.45f) / (float) fs);
        float k;
        if (shelf) { g *= std::sqrt (A); k = 1.0f / q; m0 = A * A; m1 = k * (1.0f - A) * A; m2 = 1.0f - A * A; }
        else       { k = 1.0f / (q * A);              m0 = 1.0f;  m1 = k * (A * A - 1.0f);  m2 = 0.0f; }
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
        boost = db > 0.0f;
    }
    float process (float v0, float& added)
    {
        const float v3 = v0 - z2, v1 = a1 * z1 + a2 * v3, v2 = z2 + a2 * z1 + a3 * v3;
        z1 = 2.0f * v1 - z1; z2 = 2.0f * v2 - z2;
        const float out = m0 * v0 + m1 * v1 + m2 * v2;
        if (boost) added += out - v0;
        return out;
    }
    // k = quanta banda s'aplica ara mateix (Colp i cos). part = el que ha sumat, només si realça
    float process (float v0, float k, float& part)
    {
        const float v3 = v0 - z2, v1 = a1 * z1 + a2 * v3, v2 = z2 + a2 * z1 + a3 * v3;
        z1 = 2.0f * v1 - z1; z2 = 2.0f * v2 - z2;
        const float d = k * ((m0 - 1.0f) * v0 + m1 * v1 + m2 * v2);
        part = boost ? d : 0.0f;
        return v0 + d;
    }
    void reset() { z1 = z2 = 0; }
};

// filtre de neteja: 12 dB/octava (Butterworth), passaalts o passabaixos
struct Cut
{
    float a1 = 0, a2 = 0, a3 = 0, k = 1.41421356f, z1 = 0, z2 = 0;
    void set (double fs, float hz)
    {
        const float g = std::tan (kPi * std::min (hz, (float) fs * 0.45f) / (float) fs);
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    float process (float v0, bool high)
    {
        const float v3 = v0 - z2, v1 = a1 * z1 + a2 * v3, v2 = z2 + a2 * z1 + a3 * v3;
        z1 = 2.0f * v1 - z1; z2 = 2.0f * v2 - z2;
        return high ? v0 - k * v1 - v2 : v2;
    }
    void reset() { z1 = z2 = 0; }
};

// quant de colp hi ha ara (0 = cos, 1 = atac): una envolupant ràpida contra una de lenta
struct Hit
{
    float fastUp = 0, fastDown = 0, slowUp = 0, slowDown = 0, up = 0, down = 0, fast = 0, slow = 0, c = 0;
    void prepare (double fs)
    {
        auto t = [fs] (double ms) { return (float) (1.0 - std::exp (-1.0 / (fs * ms * 0.001))); };
        fastUp = t (0.4); fastDown = t (45.0); slowUp = t (32.0); slowDown = t (140.0); up = t (0.3); down = t (12.0);
        fast = slow = c = 0;
    }
    float process (float x)
    {
        x = std::abs (x);
        fast += (x > fast ? fastUp : fastDown) * (x - fast);
        slow += (fast > slow ? slowUp : slowDown) * (fast - slow);
        const float r = std::clamp ((fast / (slow + 1.0e-5f) - 1.25f) / 0.9f, 0.0f, 1.0f);
        const float t = r * r * (3.0f - 2.0f * r);
        c += (t > c ? up : down) * (t - c);
        return c;
    }
};
// m: -1 = només colp, 0 = tot, +1 = només cos
inline float share (float m, float hit) { return 1.0f - std::abs (m) * (m < 0 ? 1.0f - hit : hit); }

// Pimentó Dolç: vàlvula asimètrica. Torna NOMÉS els harmònics nous (0 si amt = 0)
inline float dolcResidue (float x, float amt)
{
    constexpr float bias = 0.28f;
    const float t = std::tanh (bias), drive = 1.0f + 15.0f * amt;
    const float y = (std::tanh (drive * x + bias) - t) / (drive * (1.0f - t * t));
    return (y - x) * std::min (1.0f, amt * 4.0f);
}
} // namespace pimento
