#pragma once
// ============================================================================
//  VOLTA — motor de cambra d'eco
//  Cadena: Cinta d'enviament → Altaveu → Cambra (primeres reflexions per imatges,
//  cua FDN, la Porta acoblada, ressonàncies i campanes) → Micros → Vàlvula →
//  EQ de retorn → Edat (amplada de banda, brunzit, soroll) → Ambient
// ============================================================================
#include <cmath>
#include <cstdint>
#include <vector>
#include <array>
#include <algorithm>
#include <complex>
#include "Spaces.h"

namespace volta
{

constexpr float kPi    = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;
constexpr float kSoundSpeed = 343.0f;

inline float clampf (float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

// ───────────────────────────────── primitives ─────────────────────────────────
struct Noise
{
    uint32_t s = 0x9E3779B9u;
    void seed (uint32_t v) { s = v ? v : 1u; }
    inline float next()
    {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return (float) (int32_t) s * (1.0f / 2147483648.0f);
    }
};

struct OnePoleLP
{
    float a = 0.0f, z = 0.0f;
    void set (float fc, float fs) { a = std::exp (-kTwoPi * clampf (fc, 5.0f, fs * 0.49f) / fs); }
    inline float process (float x) { z = x + a * (z - x); return z; }
    void reset() { z = 0.0f; }
};

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0.0f; }
    void setNorm (double B0, double B1, double B2, double A0, double A1, double A2)
    {
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0);
        a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
    }
    void setIdentity() { b0 = 1; b1 = b2 = a1 = a2 = 0; }
    void lowPass (double f, double q, double fs)
    {
        f = std::min (f, fs * 0.45);
        const double w = 2.0 * M_PI * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNorm ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highPass (double f, double q, double fs)
    {
        f = std::min (f, fs * 0.45);
        const double w = 2.0 * M_PI * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNorm ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void peak (double f, double q, double db, double fs)
    {
        f = std::min (f, fs * 0.45);
        const double A = std::pow (10.0, db / 40.0), w = 2.0 * M_PI * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNorm (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void lowShelf (double f, double db, double fs)
    {
        f = std::min (f, fs * 0.45);
        const double A = std::pow (10.0, db / 40.0), w = 2.0 * M_PI * f / fs, c = std::cos (w);
        const double al = std::sin (w) / 2.0 * std::sqrt (2.0), sA = 2.0 * std::sqrt (A) * al;
        setNorm (A * ((A + 1) - (A - 1) * c + sA), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sA),
                 (A + 1) + (A - 1) * c + sA, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sA);
    }
    void highShelf (double f, double db, double fs)
    {
        f = std::min (f, fs * 0.45);
        const double A = std::pow (10.0, db / 40.0), w = 2.0 * M_PI * f / fs, c = std::cos (w);
        const double al = std::sin (w) / 2.0 * std::sqrt (2.0), sA = 2.0 * std::sqrt (A) * al;
        setNorm (A * ((A + 1) + (A - 1) * c + sA), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sA),
                 (A + 1) - (A - 1) * c + sA, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sA);
    }
};

// Ressonador de dos pols amb guany unitari al pic i T60 donat
struct Resonator
{
    float b0 = 0, a1 = 0, a2 = 0, y1 = 0, y2 = 0;
    bool active = false;
    void set (float freq, float t60, float fs)
    {
        if (freq <= 0.0f || freq > fs * 0.45f) { active = false; return; }
        active = true;
        const double r = std::exp (-6.907755 / ((double) t60 * fs));
        const double w = 2.0 * M_PI * freq / fs;
        a1 = (float) (-2.0 * r * std::cos (w));
        a2 = (float) (r * r);
        const std::complex<double> z1 = std::polar (1.0, -w), z2 = std::polar (1.0, -2.0 * w);
        const double mag = std::abs (1.0 / (1.0 + (double) a1 * z1 + (double) a2 * z2));
        b0 = (float) (1.0 / mag);
    }
    inline float process (float x)
    {
        const float y = b0 * x - a1 * y1 - a2 * y2;
        y2 = y1; y1 = y;
        return y;
    }
    void reset() { y1 = y2 = 0.0f; }
};

struct DelayLine
{
    std::vector<float> buf;
    int mask = 0, w = 0;
    void setMaxSamples (int n)
    {
        int size = 1;
        while (size < n + 4) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        mask = size - 1; w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    inline void write (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    inline float read (int d) const { return buf[(size_t) ((w - d) & mask)]; }   // d >= 1
    inline float readFrac (float d) const
    {
        const int i = (int) d;
        const float f = d - (float) i;
        const float a = read (i), b = read (i + 1);
        return a + f * (b - a);
    }
};

struct Allpass
{
    DelayLine line; int len = 1; float g = 0.5f;
    inline float process (float x)
    {
        const float d = line.read (len);
        const float v = x + g * d;
        line.write (v);
        return d - g * v;
    }
};

// ─────────────────────────── xarxa de retards (FDN 8) ───────────────────────────
class Fdn
{
public:
    static constexpr int N = 8;

    void prepare (double sampleRate, float maxSeconds)
    {
        fs = (float) sampleRate;
        for (auto& l : lines) l.setMaxSamples ((int) (maxSeconds * fs) + 64);
        for (int i = 0; i < N; ++i)
        {
            lo[i].set (250.0f, fs);
            hi[i].set (3200.0f, fs);
            const float rate = 0.11f + 0.083f * (float) i;
            lfoC[i] = std::cos ((float) i * 0.9f); lfoS[i] = std::sin ((float) i * 0.9f);
            const float w = kTwoPi * rate / fs;
            rotC[i] = std::cos (w); rotS[i] = std::sin (w);
        }
        clear();
    }

    void clear()
    {
        for (auto& l : lines) l.clear();
        for (int i = 0; i < N; ++i) { lo[i].reset(); hi[i].reset(); }
    }

    void setLengths (const float* samples)
    {
        for (int i = 0; i < N; ++i)
            len[i] = clampf (samples[i], 8.0f, (float) lines[i].mask - 80.0f);
    }

    void setDecay (float rtMid, float hfRatio, float lfRatio)
    {
        const float rtM = std::max (0.05f, rtMid);
        const float rtH = std::max (0.04f, rtMid * hfRatio);
        const float rtL = std::max (0.05f, rtMid * lfRatio);
        for (int i = 0; i < N; ++i)
        {
            const float t = len[i] / fs;
            gM[i] = std::min (0.9995f, std::pow (10.0f, -3.0f * t / rtM));
            gH[i] = std::min (0.9990f, std::pow (10.0f, -3.0f * t / rtH));
            gL[i] = std::min (0.9995f, std::pow (10.0f, -3.0f * t / rtL));
        }
    }

    void setModDepth (float samples) { depth = clampf (samples, 0.0f, 40.0f); }

    inline void process (float in, float& outL, float& outR)
    {
        float y[N], f[N];
        float sum = 0.0f;
        for (int i = 0; i < N; ++i)
        {
            // oscil·lador en quadratura (barat i estable)
            const float c = lfoC[i] * rotC[i] - lfoS[i] * rotS[i];
            const float s = lfoS[i] * rotC[i] + lfoC[i] * rotS[i];
            lfoC[i] = c; lfoS[i] = s;
            const float d = len[i] + depth * (1.0f + s);
            y[i] = lines[i].readFrac (d);
            const float low  = lo[i].process (y[i]);
            const float hp   = hi[i].process (y[i]);
            const float high = y[i] - hp;
            const float mid  = hp - low;
            f[i] = gL[i] * low + gM[i] * mid + gH[i] * high;
            sum += f[i];
        }
        sum *= 2.0f / (float) N;   // Householder
        static constexpr float inSign[N] = { 1, -1, 1, 1, -1, 1, -1, -1 };
        for (int i = 0; i < N; ++i)
            lines[i].write (f[i] - sum + in * inSign[i]);

        outL = (y[0] - y[1] + y[2] + y[3] - y[4] - y[5] + y[6] - y[7]) * 0.35f;
        outR = (y[0] + y[1] - y[2] + y[3] + y[4] - y[5] - y[6] - y[7]) * 0.35f;

        // renormalitza els oscil·ladors de tant en tant
        if (++renorm >= 4096)
        {
            renorm = 0;
            for (int i = 0; i < N; ++i)
            {
                const float m = 1.0f / std::sqrt (lfoC[i] * lfoC[i] + lfoS[i] * lfoS[i]);
                lfoC[i] *= m; lfoS[i] *= m;
            }
        }
    }

private:
    float fs = 48000.0f;
    DelayLine lines[N];
    float len[N] {};
    float gL[N] {}, gM[N] {}, gH[N] {};
    OnePoleLP lo[N], hi[N];
    float lfoC[N] {}, lfoS[N] {}, rotC[N] {}, rotS[N] {};
    float depth = 0.0f;
    int renorm = 0;
};

// ─────────────────────── primeres reflexions (fonts imatge) ───────────────────────
struct Tap { int d; float g; };

struct TapSet
{
    static constexpr int kMax = 320;
    std::array<Tap, kMax> L {}, R {}, eL {}, eR {};
    int nL = 0, nR = 0, neL = 0, neR = 0;
    void clear() { nL = nR = neL = neR = 0; }
};

struct Geometry
{
    float mida = 1.0f, spkX = 0.25f, spkY = 0.5f, micX = 0.72f, micY = 0.5f;
};

// Espai a l'aire lliure: sense parets ni sostre
inline bool isOpenAir (const SpaceDef& sp) { return sp.rWall <= 0.0f && sp.rCeil <= 0.0f; }

inline float directDistance (const SpaceDef& sp, const Geometry& g)
{
    const float m  = clampf (g.mida, 0.5f, 2.0f);
    const float Lr = sp.L * m, Wr = sp.W * m, Hr = sp.H * m;
    const float dx = Lr * (clampf (g.spkX, 0.04f, 0.96f) - clampf (g.micX, 0.04f, 0.96f));
    const float dy = Wr * (clampf (g.spkY, 0.04f, 0.96f) - clampf (g.micY, 0.04f, 0.96f));
    const float dz = std::min (1.3f, Hr * 0.5f) - std::min (1.7f, Hr * 0.6f);
    return std::max (0.5f, std::sqrt (dx * dx + dy * dy + dz * dz));
}

inline void computeTapsRaw (const SpaceDef& sp, int spaceIndex, const Geometry& g, float fs, int maxDelay, TapSet& out, float refDist)
{
    out.clear();
    const float m  = clampf (g.mida, 0.5f, 2.0f);
    const float Lr = sp.L * m, Wr = sp.W * m, Hr = sp.H * m;
    const float sx = Lr * clampf (g.spkX, 0.04f, 0.96f);
    const float sy = Wr * clampf (g.spkY, 0.04f, 0.96f);
    const float sz = std::min (1.3f, Hr * 0.5f);
    const float mx = Lr * clampf (g.micX, 0.04f, 0.96f);
    const float my = Wr * clampf (g.micY, 0.04f, 0.96f);
    const float mz = std::min (1.7f, Hr * 0.6f);
    const float spacing = clampf (0.15f * Wr, 0.25f, 1.5f);
    const float micYs[2] = { clampf (my - spacing * 0.5f, 0.02f * Wr, 0.98f * Wr),
                             clampf (my + spacing * 0.5f, 0.02f * Wr, 0.98f * Wr) };

    auto imagePos = [] (int n, float len, float p) -> float
    {
        return (float) n * len + ((n & 1) ? (len - p) : p);
    };

    const float dDirect = std::max (0.5f, std::sqrt ((sx - mx) * (sx - mx) + (sy - my) * (sy - my) + (sz - mz) * (sz - mz)));
    const float t0 = dDirect / kSoundSpeed;
    const float refG = 1.0f / refDist;   // les reflexions de la sala no depenen de la distància altaveu-micro

    for (int side = 0; side < 2; ++side)
    {
        Noise rng; rng.seed (1234u + (uint32_t) spaceIndex * 97u + (uint32_t) side * 13u);
        auto rnd01 = [&rng] { return 0.5f + 0.5f * rng.next(); };

        auto& taps = side == 0 ? out.L : out.R;
        int&  n    = side == 0 ? out.nL : out.nR;
        auto push = [&] (float seconds, float gain)
        {
            if (n >= TapSet::kMax || std::abs (gain) < 1.0e-5f) return;
            const int d = std::clamp ((int) std::lround (seconds * fs), 1, maxDelay);
            taps[(size_t) n++] = { d, gain };
        };

        const float myS = micYs[side];
        for (int nx = -2; nx <= 2; ++nx)
            for (int ny = -2; ny <= 2; ++ny)
                for (int nz = -1; nz <= 1; ++nz)
                {
                    const int ord = std::abs (nx) + std::abs (ny);
                    float coef = std::pow (sp.rWall, (float) ord);
                    if (nz < 0) coef *= sp.rFloor;
                    if (nz > 0) coef *= sp.rCeil;
                    const bool direct = (nx == 0 && ny == 0 && nz == 0);
                    if (direct) coef = 0.6f;
                    const float jr1 = rnd01(), jr2 = rnd01();   // sempre consumim aleatoris: sèrie estable
                    if (coef < 1.0e-3f) continue;
                    const float ix = imagePos (nx, Lr, sx), iy = imagePos (ny, Wr, sy);
                    const float iz = nz == 0 ? sz : (nz > 0 ? 2.0f * Hr - sz : -sz);
                    float d = std::sqrt ((ix - mx) * (ix - mx) + (iy - myS) * (iy - myS) + (iz - mz) * (iz - mz));
                    float gain = coef / std::max (0.3f, d);
                    if (! direct && sp.jitter > 0.0f)
                    {
                        d    *= 1.0f + sp.jitter * 0.25f * (jr1 - 0.5f);
                        gain *= 1.0f - sp.jitter * 0.4f * jr2;
                    }
                    push (d / kSoundSpeed, gain);
                }

        // dispersió (fulles, columnes, pedres, estalactites)
        for (int i = 0; i < sp.scatterN; ++i)
        {
            const float u = rnd01();
            const float t = (sp.scatterMin + (sp.scatterMax - sp.scatterMin) * u * u) * 0.001f * m;
            const float env = std::exp (-1.6f * u);
            const float sgn = rng.next() < 0.0f ? -1.0f : 1.0f;
            push (t0 + t, sgn * sp.scatterGain * refG * (0.3f + 0.7f * rnd01()) * env);
        }

        // eco aleteig o focus de cúpula/cercle
        if (sp.flutter > 0.0f)
        {
            const float step = sp.flutterMs * 0.001f * m * (side == 0 ? 1.0f : 1.021f);
            float gg = sp.flutter * refG;
            for (int k = 1; k <= 24; ++k) { gg *= 0.82f; push (t0 + step * (float) k, gg); }
        }

        // arcs periòdics
        if (sp.arches > 0.0f)
        {
            const float step = sp.archMs * 0.001f * m * (side == 0 ? 1.0f : 1.033f);
            float gg = sp.arches * refG;
            for (int k = 1; k <= 16; ++k) { gg *= 0.86f; push (t0 + step * (float) k, (k & 1) ? gg : gg * 0.8f); }
        }

        // ecos llunyans (grup separat, més foscos)
        auto& et = side == 0 ? out.eL : out.eR;
        int&  en = side == 0 ? out.neL : out.neR;
        for (int i = 0; i < 3; ++i)
            if (sp.echoMs[i] > 0.0f && sp.echoGain[i] > 0.0f && en < TapSet::kMax)
            {
                // a l'aire lliure, cada eco torna rebotar entre les parets de la vall (2 repeticions més)
                const int repeats = isOpenAir (sp) ? 3 : 1;
                for (int r = 1; r <= repeats && en < TapSet::kMax; ++r)
                {
                    const float t = t0 + sp.echoMs[i] * 0.001f * m * (float) r * (side == 0 ? 1.0f : 1.012f + 0.006f * (float) r);
                    const int d = std::clamp ((int) std::lround (t * fs), 1, maxDelay);
                    et[(size_t) en++] = { d, sp.echoGain[i] * refG * std::pow (0.4f, (float) (r - 1)) };
                }
            }
    }

}

// Reflexions per a la geometria actual, normalitzades amb l'energia de la posició per defecte
// de la cambra: així totes les cambres arriben amb un nivell semblant, però moure el micro
// o l'altaveu sí que canvia el so (més a prop = més directe; lluny = més sala).
inline void computeTaps (const SpaceDef& sp, int spaceIndex, const Geometry& g, float fs, int maxDelay, TapSet& out)
{
    Geometry gd; gd.mida = g.mida; gd.spkX = sp.spkX; gd.spkY = sp.spkY; gd.micX = sp.micX; gd.micY = sp.micY;
    const float refDist = directDistance (sp, gd);
    computeTapsRaw (sp, spaceIndex, gd, fs, maxDelay, out, refDist);
    double e = 0.0;
    for (int i = 0; i < out.nL; ++i) e += (double) out.L[(size_t) i].g * out.L[(size_t) i].g;
    for (int i = 0; i < out.nR; ++i) e += (double) out.R[(size_t) i].g * out.R[(size_t) i].g;
    e = std::sqrt (std::max (1.0e-12, e * 0.5));
    const float k = (float) (sp.erGain * 0.55 / e);

    computeTapsRaw (sp, spaceIndex, g, fs, maxDelay, out, refDist);
    // limita el directe si el micro toca l'altaveu (evita salts de nivell exagerats)
    for (int i = 0; i < out.nL; ++i)  out.L[(size_t) i].g  = clampf (out.L[(size_t) i].g * k, -1.2f, 1.2f);
    for (int i = 0; i < out.nR; ++i)  out.R[(size_t) i].g  = clampf (out.R[(size_t) i].g * k, -1.2f, 1.2f);
    for (int i = 0; i < out.neL; ++i) out.eL[(size_t) i].g *= k;
    for (int i = 0; i < out.neR; ++i) out.eR[(size_t) i].g *= k;
}

// Reforç de greus quan el micro és a prop d'una paret o en un racó (0 a ~8 dB)
inline float wallBassBoostDb (const SpaceDef& sp, const Geometry& g)
{
    if (sp.rWall <= 0.0f) return 0.0f;
    const float m  = clampf (g.mida, 0.5f, 2.0f);
    const float dx = std::min (clampf (g.micX, 0.04f, 0.96f), 1.0f - clampf (g.micX, 0.04f, 0.96f)) * sp.L * m;
    const float dy = std::min (clampf (g.micY, 0.04f, 0.96f), 1.0f - clampf (g.micY, 0.04f, 0.96f)) * sp.W * m;
    const float near = std::exp (-dx / 1.2f) + std::exp (-dy / 1.2f);   // 2 = racó
    return std::min (8.0f, 4.5f * near) * sp.rWall;
}

// ─────────────────────────────── paràmetres ───────────────────────────────
struct EngineParams
{
    int   sala = 0;
    float predelayMs = 20.0f, durada = 1.0f, mida = 1.0f, porta = 0.0f;
    float spkX = 0.25f, spkY = 0.5f, micX = 0.72f, micY = 0.5f;
    int   altaveu = 2, micro = 1;
    float cinta = 0.3f, wow = 0.2f, valvula = 0.3f;
    float greusDb = 0.0f, agutsDb = 0.0f, edat = 0.25f;
    bool  ambient = false;
    float ress = 0.5f;
    int   nota = 7;
};

inline constexpr float kRtComp = 1.035f;
inline constexpr float kWetGain = 2.0f;   // la part humida arriba al mateix nivell que l'entrada
inline constexpr float kHfComp = 0.85f;

// Igualació de nivell entre cambres (mesurada amb soroll blanc a -12 dBFS; vegeu Tests/)
inline constexpr float kLevelTrim[kNumSpaces] = { 0.299f, 0.463f, 0.363f, 0.662f, 0.348f, 0.544f, 0.401f, 0.769f, 0.637f, 0.442f, 0.658f, 0.847f, 0.502f, 0.533f, 0.411f, 0.551f, 0.535f, 0.444f, 0.478f, 0.578f, 0.456f, 0.459f, 0.508f, 0.485f, 0.800f, 0.625f, 0.580f, 0.418f, 0.605f, 0.413f, 0.537f, 0.450f, 0.524f, 0.366f, 0.502f, 0.494f, 0.520f, 0.667f, 0.474f, 0.602f, 0.647f, 0.377f, 0.699f, 0.602f, 0.537f, 0.476f, 0.494f, 0.504f, 0.615f, 0.487f, 0.558f };

// ─────────────────────────────── el motor ───────────────────────────────
class ChamberEngine
{
public:
    void prepare (double sampleRate, int /*maxBlock*/)
    {
        fs = (float) sampleRate;
        predelay.setMaxSamples ((int) (0.40f * fs));
        erLine.setMaxSamples ((int) (2.6f * fs));
        erMaxDelay = erLine.mask - 4;
        for (auto& a : diff) a.line.setMaxSamples ((int) (0.05f * fs));
        late.prepare (fs, 1.3f);
        porta.prepare (fs, 1.3f);
        portaDelay.setMaxSamples ((int) (0.6f * fs));

        noiseA.seed (0x1234567u); noiseB.seed (0x7654321u); noiseC.seed (0x2468ACEu);
        dcL.highPass (15.0, 0.707, fs); dcR = dcL;
        fadeStep = 1.0f / (0.02f * fs);
        erFadeStep = 1.0f / (0.04f * fs);
        breathInc = kTwoPi * 0.11f / fs;
        gustInc1 = kTwoPi * 0.07f / fs; gustInc2 = kTwoPi * 0.23f / fs;
        wowInc = kTwoPi * 0.55f / fs; flutInc = kTwoPi * 6.3f / fs;
        humInc = kTwoPi * 50.0f / fs;
        initialised = false;
        reset();
    }

    void reset()
    {
        predelay.clear(); erLine.clear(); portaDelay.clear();
        for (auto& a : diff) a.line.clear();
        late.clear(); porta.clear();
        for (auto* b : allBiquads()) b->reset();
        sigEnv = 0; noiseGate = 0; tailEnv = 0;
        for (auto& r : modes) r.reset();
        for (auto& r : bells) r.reset();
        erLPL.reset(); erLPR.reset(); echoLPL.reset(); echoLPR.reset(); tapeLP.reset();
        wetFade = 1.0f; fading = 0;
    }

    void process (const float* inL, const float* inR, float* wetL, float* wetR, int numSamples, const EngineParams& p)
    {
        // ── configuració de sala/mida (amb fosa per evitar clics)
        const int midaKey = (int) std::lround (p.mida * 200.0f);
        if (! initialised)
        {
            applyConfig (p);
            initialised = true;
        }
        else if ((p.sala != cfgSala || midaKey != cfgMida) && fading == 0)
            fading = -1;

        updateBlockParams (p);

        const SpaceDef& sp = getSpaces()[cfgSala];
        const float pdSamples = clampf (p.predelayMs, 0.0f, 300.0f) * 0.001f * fs;
        const float wowDepth  = p.wow * (0.004f + 0.004f * p.edat) * fs;
        const float flutDepth = p.wow * 0.0006f * fs;
        // Cinta: fins a +20 dB d'empenta cap a la saturació, amb compensació parcial de nivell
        const float gTape   = dbToGain (20.0f * p.cinta);
        const float tapeOut = std::pow (gTape, 0.4f) / gTape;
        const float bTape   = 0.08f * p.cinta;                   // lleugera asimetria (harmònics parells)
        const float tTapeB  = std::tanh (bTape);
        // Vàlvula: fins a +22 dB d'empenta, asimètrica
        const float gValve   = dbToGain (22.0f * p.valvula);
        const float valveOut = std::pow (gValve, 0.4f) / gValve;
        const float bValve   = 0.2f * p.valvula;
        const float tBias    = std::tanh (bValve);
        const float sendHiss = std::pow (p.edat, 1.5f) * 0.008f;
        const float retHiss  = std::pow (p.edat, 1.5f) * 0.004f;
        const float humLvl   = p.edat * p.edat * 0.004f;
        const float ambLvl   = p.ambient ? (0.5f + 0.5f * p.edat) : 0.0f;
        const float levelTrim = kLevelTrim[cfgSala] * kWetGain;
        // Porta de soroll de l'Edat: el soroll de cinta i el brunzit només hi són mentre sona
        // alguna cosa (l'entrada o la cua de la cambra) i s'esvaeixen quan s'acaba la cua.
        const float gateRelSec = 0.1f + 1.3f * sp.rt * clampf (p.durada, 0.2f, 3.0f) / 6.9f; // l'envolupant cau al ritme de la cua
        const float gateRel = std::exp (-1.0f / (gateRelSec * fs));
        const float gateSm  = 1.0f - std::exp (-1.0f / (0.03f * fs));

        for (int i = 0; i < numSamples; ++i)
        {
            // fosa de reconfiguració
            if (fading < 0)
            {
                wetFade -= fadeStep;
                if (wetFade <= 0.0f) { wetFade = 0.0f; applyConfig (p); updateBlockParams (p); fading = 1; }
            }
            else if (fading > 0)
            {
                wetFade += fadeStep;
                if (wetFade >= 1.0f) { wetFade = 1.0f; fading = 0; }
            }

            // ── respiració (onades) i oscil·ladors
            breathPh += breathInc; if (breathPh > kTwoPi) breathPh -= kTwoPi;
            const float wave = std::pow (0.5f - 0.5f * std::cos (breathPh), 1.5f);
            wowPh += wowInc;   if (wowPh > kTwoPi) wowPh -= kTwoPi;
            flutPh += flutInc; if (flutPh > kTwoPi) flutPh -= kTwoPi;

            // ── enviament: cinta
            const float mono = 0.5f * (inL[i] + inR[i]);
            {
                const float a = std::abs (mono);
                sigEnv = a > sigEnv ? a : sigEnv * gateRel;
                // obert del tot per damunt de -54 dBFS, tancat per sota de -78 dBFS
                const float db = 20.0f * std::log10 (sigEnv + 1.0e-9f);
                const float tgt = clampf ((db + 78.0f) / 24.0f, 0.0f, 1.0f);
                noiseGate += gateSm * (tgt - noiseGate);
            }
            predelay.write (mono);
            const float pd = std::max (1.0f, pdSamples + wowDepth * (1.0f + std::sin (wowPh)) + flutDepth * (1.0f + std::sin (flutPh)));
            float x = predelay.readFrac (pd);
            if (p.cinta > 0.001f) x = (std::tanh (gTape * x + bTape) - tTapeB) * tapeOut;
            x = tapeLP.process (x) + noiseA.next() * sendHiss * noiseGate;

            // ── altaveu
            x = spk1.process (x); x = spk2.process (x); x = spk3.process (x);
            x = 0.85f * std::tanh (x / 0.85f);

            // ── primeres reflexions
            erLine.write (x);
            float eL = 0.0f, eR = 0.0f, ecL = 0.0f, ecR = 0.0f;
            {
                const TapSet& A = taps[curSet];
                for (int t = 0; t < A.nL; ++t)  eL  += erLine.read (A.L[(size_t) t].d)  * A.L[(size_t) t].g;
                for (int t = 0; t < A.nR; ++t)  eR  += erLine.read (A.R[(size_t) t].d)  * A.R[(size_t) t].g;
                for (int t = 0; t < A.neL; ++t) ecL += erLine.read (A.eL[(size_t) t].d) * A.eL[(size_t) t].g;
                for (int t = 0; t < A.neR; ++t) ecR += erLine.read (A.eR[(size_t) t].d) * A.eR[(size_t) t].g;
                if (erFading)
                {
                    const TapSet& B = taps[1 - curSet];
                    float bL = 0, bR = 0, bcL = 0, bcR = 0;
                    for (int t = 0; t < B.nL; ++t)  bL  += erLine.read (B.L[(size_t) t].d)  * B.L[(size_t) t].g;
                    for (int t = 0; t < B.nR; ++t)  bR  += erLine.read (B.R[(size_t) t].d)  * B.R[(size_t) t].g;
                    for (int t = 0; t < B.neL; ++t) bcL += erLine.read (B.eL[(size_t) t].d) * B.eL[(size_t) t].g;
                    for (int t = 0; t < B.neR; ++t) bcR += erLine.read (B.eR[(size_t) t].d) * B.eR[(size_t) t].g;
                    erFadePos += erFadeStep;
                    const float gB = clampf (erFadePos, 0.0f, 1.0f), gA = 1.0f - gB;
                    eL = gA * eL + gB * bL; eR = gA * eR + gB * bR;
                    ecL = gA * ecL + gB * bcL; ecR = gA * ecR + gB * bcR;
                    if (erFadePos >= 1.0f) { erFading = false; curSet = 1 - curSet; }
                }
            }
            eL = erLPL.process (eL); eR = erLPR.process (eR);
            ecL = echoLPL.process (ecL); ecR = echoLPR.process (ecR);

            // ── cua
            float d = x;
            for (auto& a : diff) d = a.process (d);
            const float breathMod = 1.0f + sp.breath * 0.6f * (wave - 0.4f);
            float lL, lR;
            late.process ((d * lateInGain + echoToLate * (ecL + ecR)) * breathMod, lL, lR);

            // ── la Porta
            float pL = 0.0f, pR = 0.0f;
            portaDelay.write ((lL + lR) * 0.5f + 0.25f * (eL + eR) * 0.5f);
            if (portaGain > 1.0e-4f || portaActive)
            {
                portaActive = portaGain > 1.0e-4f;
                porta.process (portaDelay.read (portaDelaySamples) * portaInGain, pL, pR);
            }

            const float mainLate = lateOutGain * (1.0f - 0.25f * portaGainSm);
            portaGainSm += 0.001f * (portaGain - portaGainSm);
            float wL = eL + ecL + lL * mainLate + pL * portaGainSm;
            float wR = eR + ecR + lR * mainLate + pR * portaGainSm;

            // ── ressonàncies de la sala i campanes
            const float wm = 0.5f * (wL + wR);
            if (modeLevel > 0.0f)
            {
                const float mg = modeLevel * ((1.0f - sp.breath) + sp.breath * (0.2f + 1.4f * wave));
                float r = 0.0f;
                for (auto& m : modes) if (m.active) r += m.process (wm);
                wL += r * mg; wR += r * mg;
            }
            if (bellLevel > 0.0f)
            {
                float bl = 0.0f, br = 0.0f;
                for (int b = 0; b < kNumBells; ++b)
                {
                    const float v = bells[(size_t) b].process (wm * 0.25f) * bellGains[b];
                    if (b & 1) { bl += v * 0.8f; br += v * 0.45f; } else { bl += v * 0.45f; br += v * 0.8f; }
                }
                wL += bl * bellLevel; wR += br * bellLevel;
            }

            // ── posició del micro: proximitat a parets i racons
            if (posBoostDb > 0.05f) { wL = posLsL.process (wL); wR = posLsR.process (wR); }

            // ── micros
            wL = micL1.process (wL); wL = micL2.process (wL); wL = micL3.process (wL);
            wR = micR1.process (wR); wR = micR2.process (wR); wR = micR3.process (wR);

            // ── soroll segueix la cua real: zero exacte quan la sala és muda
            {
                const float tailA = std::max (std::abs (wL), std::abs (wR));
                tailEnv = tailA > tailEnv ? tailA : tailEnv * gateRel;
            }
            const float gEff = noiseGate * std::min (1.0f, tailEnv * 100.0f);  // ple a -40 dBFS de cua

            // ── ambient del lloc
            if (ambLvl > 0.0f)
            {
                float aL = 0.0f, aR = 0.0f;
                const float nL = noiseB.next(), nR = noiseC.next();
                if (sp.ambience == AmbWind)
                {
                    gustPh1 += gustInc1; if (gustPh1 > kTwoPi) gustPh1 -= kTwoPi;
                    gustPh2 += gustInc2; if (gustPh2 > kTwoPi) gustPh2 -= kTwoPi;
                    const float gust = 0.45f + 0.35f * std::sin (gustPh1) + 0.2f * std::sin (gustPh2 + 1.0f);
                    aL = ambFL.process (nL) * gust * 0.020f; aR = ambFR.process (nR) * gust * 0.020f;
                }
                else if (sp.ambience == AmbSea)
                {
                    const float w2 = sp.breath > 0.0f ? wave : std::pow (0.5f - 0.5f * std::cos (breathPh * 0.8f), 1.5f);
                    aL = ambFL.process (nL) * (0.12f + 0.88f * w2) * 0.05f;
                    aR = ambFR.process (nR) * (0.12f + 0.88f * w2) * 0.05f;
                }
                else if (sp.ambience == AmbCave)
                {
                    aL = ambFL.process (nL) * 0.08f; aR = ambFR.process (nR) * 0.08f;
                }
                else
                {
                    aL = ambFL.process (nL) * 0.01f; aR = ambFR.process (nR) * 0.01f;
                }
                wL += aL * ambLvl * gEff; wR += aR * ambLvl * gEff;
            }

            // ── vàlvula de retorn
            if (p.valvula > 0.001f)
            {
                wL = (std::tanh (gValve * wL + bValve) - tBias) * valveOut;
                wR = (std::tanh (gValve * wR + bValve) - tBias) * valveOut;
            }
            wL = dcL.process (wL); wR = dcR.process (wR);

            // ── EQ de retorn
            wL = eqLoL.process (wL); wL = eqHiL.process (wL);
            wR = eqLoR.process (wR); wR = eqHiR.process (wR);

            // ── Edat: amplada de banda, brunzit i soroll
            wL = bwLPL.process (bwHPL.process (wL));
            wR = bwLPR.process (bwHPR.process (wR));
            humPh += humInc; if (humPh > kTwoPi) humPh -= kTwoPi;
            const float hum = (std::sin (humPh) + 0.5f * std::sin (3.0f * humPh) + 0.3f * std::sin (5.0f * humPh)) * humLvl;
            wL += (hum + noiseB.next() * retHiss) * gEff;
            wR += (hum + noiseC.next() * retHiss) * gEff;

            if (! std::isfinite (wL) || ! std::isfinite (wR)) { reset(); wL = wR = 0.0f; }

            wetL[i] = wL * wetFade * levelTrim;
            wetR[i] = wR * wetFade * levelTrim;
        }
    }

    // info per a la interfície
    int activeSala() const { return cfgSala; }

private:
    static constexpr int kNumBells = 7;

    void applyConfig (const EngineParams& p)
    {
        cfgSala = std::clamp (p.sala, 0, kNumSpaces - 1);
        cfgMida = (int) std::lround (p.mida * 200.0f);
        const SpaceDef& sp = getSpaces()[cfgSala];
        const float m = clampf (p.mida, 0.5f, 2.0f);
        const float Lr = sp.L * m, Wr = sp.W * m, Hr = sp.H * m;
        const float V = Lr * Wr * Hr, S = 2.0f * (Lr * Wr + Lr * Hr + Wr * Hr);
        const float mfp = 4.0f * V / S;

        static constexpr float ratios[Fdn::N] = { 1.0f, 1.13f, 1.29f, 1.42f, 1.59f, 1.77f, 1.97f, 2.21f };
        static constexpr float offs[Fdn::N]   = { 0, 3, 7, 11, 13, 17, 19, 23 };
        const float dmin = clampf (0.006f + 1.2f * mfp / kSoundSpeed, 0.009f, 0.075f) * sp.density;
        float lens[Fdn::N], plens[Fdn::N];
        const float dminP = clampf (dmin * sp.pSize, 0.009f, 0.11f);
        for (int i = 0; i < Fdn::N; ++i)
        {
            lens[i]  = dmin  * ratios[i] * fs + offs[i];
            plens[i] = dminP * ratios[i] * fs * 1.07f + offs[i] * 2.0f;
        }
        late.clear(); porta.clear();
        late.setLengths (lens);
        porta.setLengths (plens);
        portaDelaySamples = std::clamp ((int) (sp.pDelay * 0.001f * fs * m), 1, portaDelay.mask - 4);
        portaDelay.clear();

        const float dscale = clampf (std::cbrt (V) / 15.0f, 0.4f, 1.6f);
        static constexpr float dms[4] = { 4.77f, 3.59f, 12.73f, 9.31f };
        for (int i = 0; i < 4; ++i)
        {
            diff[(size_t) i].len = std::max (1, (int) (dms[i] * 0.001f * fs * dscale));
            diff[(size_t) i].g = isOpenAir (sp) ? 0.25f : 0.42f + 0.3f * sp.diffusion;
            diff[(size_t) i].line.clear();
        }

        // ressonàncies
        for (int i = 0; i < 3; ++i)
        {
            const float f = sp.modeHz[i] * (sp.modeHz[i] > 0 ? 1.0f / m : 0.0f);
            const float bw = std::max (1.0f, f / std::max (1.0f, sp.modeQ));
            modes[(size_t) i].set (f, 6.9f / (kPi * bw), fs);
            modes[(size_t) i].reset();
        }
        cfgNota = -1;   // força recàlcul de campanes

        erLPL.set (sp.erLP, fs); erLPR.set (sp.erLP, fs);
        // els ecos llunyans perden aguts amb la distància (absorció de l'aire)
        const float echoFc = isOpenAir (sp) ? 3200.0f : std::min (sp.erLP, 4500.0f);
        echoLPL.set (echoFc, fs); echoLPR.set (echoFc, fs);
        echoToLate = isOpenAir (sp) ? 0.02f : 0.15f;
        switch (sp.ambience)
        {
            case AmbWind: ambFL.peak (650, 0.5, 9, fs); ambFR = ambFL; break;
            case AmbSea:  ambFL.lowPass (420, 0.6, fs); ambFR = ambFL; break;
            case AmbCave: ambFL.lowPass (110, 0.7, fs); ambFR = ambFL; break;
            default:      ambFL.lowPass (2000, 0.7, fs); ambFR = ambFL; break;
        }

        // primeres reflexions sense fosa (la fosa global ja tapa el canvi)
        geo = geometryFrom (p);
        computeTaps (sp, cfgSala, geo, fs, erMaxDelay, taps[curSet]);
        erFading = false;
        updatePositionBass (sp);
    }

    void updatePositionBass (const SpaceDef& sp)
    {
        posBoostDb = wallBassBoostDb (sp, geo);
        Biquad t; t.lowShelf (180.0, posBoostDb, fs);
        auto keep = [] (Biquad& dst, const Biquad& src) { const float a = dst.z1, b = dst.z2; dst = src; dst.z1 = a; dst.z2 = b; };
        keep (posLsL, t); keep (posLsR, t);
    }

    static Geometry geometryFrom (const EngineParams& p)
    {
        Geometry g; g.mida = p.mida; g.spkX = p.spkX; g.spkY = p.spkY; g.micX = p.micX; g.micY = p.micY;
        return g;
    }

    void updateBlockParams (const EngineParams& p)
    {
        const SpaceDef& sp = getSpaces()[cfgSala];

        // geometria → noves reflexions amb fosa creuada
        const Geometry g = geometryFrom (p);
        const bool geoChanged = std::abs (g.spkX - geo.spkX) > 1e-4f || std::abs (g.spkY - geo.spkY) > 1e-4f
                             || std::abs (g.micX - geo.micX) > 1e-4f || std::abs (g.micY - geo.micY) > 1e-4f;
        if (geoChanged && ! erFading && fading == 0)
        {
            geo = g; geo.mida = (float) cfgMida / 200.0f;
            computeTaps (sp, cfgSala, geo, fs, erMaxDelay, taps[1 - curSet]);
            erFading = true; erFadePos = 0.0f;
            updatePositionBass (sp);
        }

        const float dur = clampf (p.durada, 0.1f, 4.0f);
        const float rtEff = clampf (sp.rt * dur, 0.12f, 25.0f);
        if (std::abs (rtEff - lastRt) > 1e-4f || cfgSala != lastSalaDecay)
        {
            // Correccions mesurades amb Tests/t30_bandes.py perquè el T30 per bandes d'octava
            // (500 Hz-1 kHz i 4 kHz) coincidisca amb els valors de Spaces.h
            late.setDecay (rtEff * kRtComp, sp.hf * kHfComp, sp.lf);
            porta.setDecay (clampf (sp.pRT * dur, 0.12f, 25.0f) * kRtComp, sp.pHF * kHfComp, 1.0f);
            lastRt = rtEff; lastSalaDecay = cfgSala;
        }
        lateInGain  = 0.55f * sp.lateGain / std::pow (rtEff, 0.32f);
        lateOutGain = 1.0f;
        portaInGain = 0.9f / std::pow (clampf (sp.pRT * dur, 0.12f, 25.0f), 0.32f);
        portaGain   = std::pow (clampf (p.porta, 0.0f, 1.0f), 0.8f);

        const float modDepth = (sp.mod + 0.8f * p.edat + 0.3f * sp.breath) * 0.00022f * fs;
        late.setModDepth (modDepth);
        porta.setModDepth (modDepth * 1.3f);

        modeLevel = sp.modeGain * 1.6f * p.ress;
        bellLevel = sp.bells * 1.2f * p.ress;
        if (sp.bells > 0.0f && p.nota != cfgNota)
        {
            cfgNota = p.nota;
            static constexpr float ratio[kNumBells] = { 0.5f, 1.0f, 1.2f, 1.5f, 2.0f, 2.5f, 3.0f };
            static constexpr float t60[kNumBells]   = { 7.0f, 5.0f, 4.0f, 3.5f, 3.5f, 2.5f, 2.0f };
            const float prime = 261.63f * std::pow (2.0f, (float) std::clamp (p.nota, 0, 11) / 12.0f);
            for (int b = 0; b < kNumBells; ++b) { bells[(size_t) b].set (prime * ratio[b], t60[b], fs); bells[(size_t) b].reset(); }
        }

        if (p.altaveu != cfgSpk)
        {
            cfgSpk = p.altaveu;
            switch (cfgSpk)
            {
                case 0:  spk1.highPass (190, 0.8, fs); spk2.peak (1500, 1.0, 5.0, fs); spk3.lowPass (5000, 0.9, fs); break; // Ràdio
                case 1:  spk1.highPass (330, 0.7, fs); spk2.peak (2500, 1.2, 4.0, fs); spk3.lowPass (9000, 0.8, fs); break; // Botzina
                default: spk1.highPass (55, 0.7, fs);  spk2.peak (120, 0.9, 2.0, fs);  spk3.lowPass (13000, 0.7, fs); break; // Cinema
            }
        }
        if (p.micro != cfgMic)
        {
            cfgMic = p.micro;
            switch (cfgMic)
            {
                case 0:  micL1.lowShelf (160, 2.5, fs); micL2.lowPass (7800, 0.6, fs); micL3.peak (900, 0.8, 1.0, fs); break; // Cinta
                case 1:  micL1.highPass (40, 0.7, fs);  micL2.peak (5200, 0.9, 3.0, fs); micL3.highShelf (11000, 1.5, fs); break; // Vàlvules
                default: micL1.highPass (90, 0.7, fs);  micL2.peak (4200, 1.1, 4.0, fs); micL3.lowPass (11000, 0.7, fs); break; // Dinàmic
            }
            micR1 = micL1; micR2 = micL2; micR3 = micL3;
        }
        if (std::abs (p.greusDb - cfgGreus) > 0.01f)
        {
            cfgGreus = p.greusDb; eqLoL.lowShelf (120, cfgGreus, fs);
            const float z1 = eqLoR.z1, z2 = eqLoR.z2; eqLoR = eqLoL; eqLoR.z1 = z1; eqLoR.z2 = z2;
        }
        if (std::abs (p.agutsDb - cfgAguts) > 0.01f)
        {
            cfgAguts = p.agutsDb; eqHiL.highShelf (9000, cfgAguts, fs);
            const float z1 = eqHiR.z1, z2 = eqHiR.z2; eqHiR = eqHiL; eqHiR.z1 = z1; eqHiR.z2 = z2;
        }
        if (std::abs (p.edat - cfgEdat) > 0.002f)
        {
            cfgEdat = p.edat;
            const float lp = 18000.0f * std::pow (4500.0f / 18000.0f, cfgEdat);
            const float hp = 20.0f * std::pow (5.5f, cfgEdat);
            auto keep = [] (Biquad& dst, const Biquad& src) { const float a = dst.z1, b = dst.z2; dst = src; dst.z1 = a; dst.z2 = b; };
            Biquad t; t.lowPass (lp, 0.707, fs); keep (bwLPL, t); keep (bwLPR, t);
            t.highPass (hp, 0.707, fs); keep (bwHPL, t); keep (bwHPR, t);
        }
        if (std::abs (p.cinta - cfgCinta) > 0.002f || std::abs (p.edat - cfgEdatTape) > 0.002f)
        {
            cfgCinta = p.cinta; cfgEdatTape = p.edat;
            tapeLP.set (16000.0f - 8000.0f * p.edat - 3500.0f * p.cinta, fs);
        }
    }

    std::vector<Biquad*> allBiquads()
    {
        return { &spk1, &spk2, &spk3, &micL1, &micL2, &micL3, &micR1, &micR2, &micR3,
                 &eqLoL, &eqLoR, &eqHiL, &eqHiR, &bwLPL, &bwLPR, &bwHPL, &bwHPR, &dcL, &dcR, &ambFL, &ambFR, &posLsL, &posLsR };
    }

    float fs = 48000.0f;
    bool initialised = false;

    DelayLine predelay, erLine, portaDelay;
    int erMaxDelay = 1000;
    std::array<Allpass, 4> diff;
    Fdn late, porta;
    TapSet taps[2];
    int curSet = 0;
    bool erFading = false;
    float erFadePos = 0.0f, erFadeStep = 0.001f;
    Geometry geo;

    std::array<Resonator, 3> modes;
    std::array<Resonator, kNumBells> bells;
    float bellGains[kNumBells] = { 0.6f, 0.8f, 0.7f, 0.4f, 0.9f, 0.4f, 0.3f };

    OnePoleLP erLPL, erLPR, echoLPL, echoLPR, tapeLP;
    Biquad spk1, spk2, spk3, micL1, micL2, micL3, micR1, micR2, micR3;
    Biquad eqLoL, eqLoR, eqHiL, eqHiR, bwLPL, bwLPR, bwHPL, bwHPR, dcL, dcR, ambFL, ambFR, posLsL, posLsR;
    float posBoostDb = 0.0f;
    float echoToLate = 0.15f;
    Noise noiseA, noiseB, noiseC;

    // estat de configuració
    int cfgSala = 0, cfgMida = 200, cfgSpk = -1, cfgMic = -1, cfgNota = -1, lastSalaDecay = -1;
    float cfgGreus = 999, cfgAguts = 999, cfgEdat = -1, cfgCinta = -1, cfgEdatTape = -1, lastRt = -1;

    float lateInGain = 0.3f, lateOutGain = 1.0f, portaInGain = 0.3f, portaGain = 0.0f, portaGainSm = 0.0f;
    bool  portaActive = false;
    int   portaDelaySamples = 100;
    float modeLevel = 0.0f, bellLevel = 0.0f;

    float wetFade = 1.0f, fadeStep = 0.001f;
    int   fading = 0;   // -1 sortint, +1 entrant

    float breathPh = 0, breathInc = 0, gustPh1 = 0, gustPh2 = 0, gustInc1 = 0, gustInc2 = 0;
    float wowPh = 0, wowInc = 0, flutPh = 0, flutInc = 0, humPh = 0, humInc = 0;
    float sigEnv = 0, noiseGate = 0, tailEnv = 0;
};

} // namespace volta
