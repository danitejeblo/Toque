#pragma once
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>

namespace toque
{
constexpr float kPi = 3.14159265358979f;

inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g)  { return 20.0f * std::log10 (std::abs (g) + 1.0e-9f); }

inline float smoothstep (float x, float a, float b)
{
    const float t = std::clamp ((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

struct OnePole
{
    float a = 0.0f, z = 0.0f;
    void setCutoff (float hz, float sr) { a = std::exp (-2.0f * 3.14159265f * hz / sr); }
    float lp (float x) { z = x + a * (z - x); return z; }
    float hp (float x) { return x - lp (x); }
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
inline float powToDb (float p)   { return 10.0f * std::log10 (p + 1.0e-12f); }

// ----------------------------------------------------------------------------
//  Biquad RBJ (shelving)
// ----------------------------------------------------------------------------
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;      // doble precisión: a 4x, un filtro grave en float mete ruido
    double z1 = 0, z2 = 0;

    void reset() { z1 = z2 = 0; }

    float process (float x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }

    void setShelf (bool high, float freq, float gainDb, float sr)
    {
        const float A  = std::pow (10.0f, gainDb / 40.0f);
        const float w0 = 2.0f * kPi * freq / sr;
        const float cw = std::cos (w0), sw = std::sin (w0);
        const float S = 0.8f;
        const float alpha = sw / 2.0f * std::sqrt ((A + 1.0f / A) * (1.0f / S - 1.0f) + 2.0f);
        const float sa = 2.0f * std::sqrt (A) * alpha;
        float B0, B1, B2, A0, A1, A2;
        if (high)
        {
            B0 =        A * ((A + 1) + (A - 1) * cw + sa);
            B1 = -2.0f * A * ((A - 1) + (A + 1) * cw);
            B2 =        A * ((A + 1) + (A - 1) * cw - sa);
            A0 =             (A + 1) - (A - 1) * cw + sa;
            A1 =  2.0f *    ((A - 1) - (A + 1) * cw);
            A2 =             (A + 1) - (A - 1) * cw - sa;
        }
        else
        {
            B0 =        A * ((A + 1) - (A - 1) * cw + sa);
            B1 =  2.0f * A * ((A - 1) - (A + 1) * cw);
            B2 =        A * ((A + 1) - (A - 1) * cw - sa);
            A0 =             (A + 1) + (A - 1) * cw + sa;
            A1 = -2.0f *    ((A - 1) + (A + 1) * cw);
            A2 =             (A + 1) + (A - 1) * cw - sa;
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }

    void setPeak (float freq, float q, float gainDb, float sr)
    {
        const double A  = std::pow (10.0, gainDb / 40.0);
        const double w0 = 2.0 * 3.14159265358979323846 * freq / sr;
        const double alpha = std::sin (w0) / (2.0 * q);
        const double cw = std::cos (w0);
        const double A0 = 1 + alpha / A;
        b0 = (1 + alpha * A) / A0;
        b1 = (-2 * cw) / A0;
        b2 = (1 - alpha * A) / A0;
        a1 = (-2 * cw) / A0;
        a2 = (1 - alpha / A) / A0;
    }
};

// ----------------------------------------------------------------------------
//  Línea de retardo simple
// ----------------------------------------------------------------------------
struct Delay
{
    std::vector<float> buf;
    int w = 0;
    void setMax (int n) { buf.assign ((size_t) std::max (1, n), 0.0f); w = 0; }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
    void push (float x) { buf[(size_t) w] = x; if (++w >= (int) buf.size()) w = 0; }
    float read (int d) const
    {
        int r = w - 1 - d;
        while (r < 0) r += (int) buf.size();
        return buf[(size_t) r];
    }
};

// ----------------------------------------------------------------------------
//  Sala FDN de 8 líneas (Hadamard) con difusión previa y amortiguación.
//  Pensada para guitarra: cálida, sin metalizar los ataques.
// ----------------------------------------------------------------------------
class FdnRoom
{
public:
    void prepare (double sampleRate, float size = 1.0f, float predelayMs = 14.0f)
    {
        sr = (float) sampleRate;
        static const float ms[8] = { 31.7f, 37.9f, 41.3f, 46.1f, 52.9f, 59.3f, 66.7f, 73.1f };
        for (int i = 0; i < 8; ++i)
        {
            len[i] = std::max (8, (int) (ms[i] * size * 0.001f * sr));
            lines[i].setMax (len[i] + 4);
        }
        static const float apMs[4] = { 4.7f, 6.1f, 3.3f, 5.3f };
        for (int i = 0; i < 4; ++i)
        {
            apLen[i] = (int) (apMs[i] * 0.001f * sr);
            ap[i].setMax (apLen[i] + 2);
        }
        preLen = std::max (1, (int) (predelayMs * 0.001f * sr));
        preL.setMax (preLen + 2); preR.setMax (preLen + 2);
        setParams (1.4f, 0.5f);
        reset();
    }

    void reset()
    {
        for (auto& l : lines) l.reset();
        for (auto& a : ap) a.reset();
        preL.reset(); preR.reset();
        damp.fill (0.0f);
    }

    // t60 en segundos, tone 0 (oscura) .. 1 (brillante)
    void setParams (float t60, float tone)
    {
        for (int i = 0; i < 8; ++i)
            g[i] = std::pow (10.0f, -3.0f * (float) len[i] / (std::max (0.1f, t60) * sr));
        const float fc = 2500.0f + 9000.0f * tone;
        dampCoef = std::exp (-2.0f * kPi * fc / sr);
    }

    void process (float inL, float inR, float& outL, float& outR)
    {
        preL.push (inL); preR.push (inR);
        float l = preL.read (preLen), r = preR.read (preLen);

        l = allpass (0, l); l = allpass (1, l);
        r = allpass (2, r); r = allpass (3, r);

        float x[8];
        for (int i = 0; i < 8; ++i)
        {
            float v = lines[i].read (len[i] - 1);
            damp[(size_t) i] = v + dampCoef * (damp[(size_t) i] - v);
            x[i] = damp[(size_t) i] * g[i];
        }

        hadamard8 (x);

        for (int i = 0; i < 8; ++i)
            lines[i].push (x[i] + ((i & 1) ? r : l) * 0.5f);

        outL = (x[0] + x[2] + x[4] + x[6]) * 0.5f;
        outR = (x[1] + x[3] + x[5] + x[7]) * 0.5f;
    }

private:
    float allpass (int i, float in)
    {
        const float k = 0.6f;
        const float d = ap[i].read (apLen[i] - 1);
        const float v = in + k * d;
        ap[i].push (v);
        return d - k * v;
    }

    static void hadamard8 (float* x)
    {
        for (int h = 1; h < 8; h <<= 1)
            for (int i = 0; i < 8; i += h << 1)
                for (int j = i; j < i + h; ++j)
                {
                    const float a = x[j], b = x[j + h];
                    x[j] = a + b; x[j + h] = a - b;
                }
        const float n = 0.35355339f; // 1/sqrt(8)
        for (int i = 0; i < 8; ++i) x[i] *= n;
    }

    float sr = 48000.0f;
    Delay lines[8], ap[4], preL, preR;
    int len[8] {}, apLen[4] {}, preLen = 0;
    float g[8] {};
    std::array<float, 8> damp {};
    float dampCoef = 0.5f;
};
} // namespace toque
