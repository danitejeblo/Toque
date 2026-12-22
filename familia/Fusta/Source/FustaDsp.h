// ChampinAudio Fusta 3 — DSP (C++ pur, sense JUCE)
// Canal per salvar guitarres acústiques mal gravades. Tot en temps real i sense latència:
// un analitzador intern escolta la presa i col·loca els filtres al lloc exacte
// (el greu que retumba, les ressonàncies de capsa de la sala, la presència que falta).
#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <complex>
#include <algorithm>
#include <atomic>
#include <cstring>

namespace fusta
{
constexpr double kPi = 3.14159265358979323846;
inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
inline float powToDb (double p)  { return (float) (10.0 * std::log10 (std::max (p, 1.0e-20))); }

// ---------------------------------------------------------------- Biquad (RBJ)
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    inline float process (float xin) noexcept
    {
        const double x = xin, y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
    void set (double nb0, double nb1, double nb2, double na0, double na1, double na2)
    {
        b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0;
    }
    void identity() { b0 = 1; b1 = b2 = a1 = a2 = 0; }
    static double w0 (double sr, double f) { return 2 * kPi * std::min (f, sr * 0.49) / sr; }
    void highPass (double sr, double f, double q)
    {
        const double w = w0 (sr, f), c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void lowPass (double sr, double f, double q)
    {
        const double w = w0 (sr, f), c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void bandPass (double sr, double f, double q)
    {
        const double w = w0 (sr, f), c = std::cos (w), al = std::sin (w) / (2 * q);
        set (al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
    void notch (double sr, double f, double q)
    {
        const double w = w0 (sr, f), c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1, -2 * c, 1, 1 + al, -2 * c, 1 - al);
    }
    void peak (double sr, double f, double q, double db)
    {
        if (std::abs (db) < 1e-4) { identity(); return; }
        const double A = std::pow (10.0, db / 40.0), w = w0 (sr, f), c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void lowShelf (double sr, double f, double q, double db)
    {
        if (std::abs (db) < 1e-4) { identity(); return; }
        const double A = std::pow (10.0, db / 40.0), w = w0 (sr, f), c = std::cos (w), s2 = 2 * std::sqrt (A) * std::sin (w) / (2 * q);
        set (A * ((A + 1) - (A - 1) * c + s2), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - s2),
             (A + 1) + (A - 1) * c + s2, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - s2);
    }
    void highShelf (double sr, double f, double q, double db)
    {
        if (std::abs (db) < 1e-4) { identity(); return; }
        const double A = std::pow (10.0, db / 40.0), w = w0 (sr, f), c = std::cos (w), s2 = 2 * std::sqrt (A) * std::sin (w) / (2 * q);
        set (A * ((A + 1) + (A - 1) * c + s2), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - s2),
             (A + 1) - (A - 1) * c + s2, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - s2);
    }
    double magDb (double f, double sr) const
    {
        const std::complex<double> z = std::polar (1.0, -2 * kPi * f / sr);
        const auto num = b0 + b1 * z + b2 * z * z, den = 1.0 + a1 * z + a2 * z * z;
        return 20 * std::log10 (std::max (std::abs (num / den), 1e-9));
    }
};

// ---------------------------------------------------------------- FFT radix-2 (per a l'analitzador)
inline void fftInPlace (std::vector<std::complex<float>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const float ang = (float) (-2 * kPi / (double) len);
        const std::complex<float> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<float> w (1, 0);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v; a[i + k + len / 2] = u - v;
                w *= wl;
            }
        }
    }
}

// ---------------------------------------------------------------- Corba objectiu
// Espectre mitjà d'acústiques ben gravades (dB per octava, relatiu), 63 Hz – 16 kHz.
constexpr int kNumPoints = 9;
constexpr std::array<float, kNumPoints> kPointFreqs { 63.f, 125.f, 250.f, 500.f, 1000.f, 2000.f, 4000.f, 8000.f, 16000.f };
constexpr std::array<float, kNumPoints> kTarget { -11.6f, -2.8f, 0.4f, -1.2f, -4.4f, -8.3f, -12.5f, -18.6f, -28.6f };

inline float curveAt (const std::array<float, kNumPoints>& c, float f)
{
    if (f <= kPointFreqs[0]) return c[0];
    if (f >= kPointFreqs[kNumPoints - 1]) return c[kNumPoints - 1];
    const float lf = std::log2 (f);
    for (int i = 0; i < kNumPoints - 1; ++i)
    {
        const float a = std::log2 (kPointFreqs[(size_t) i]), b = std::log2 (kPointFreqs[(size_t) i + 1]);
        if (lf <= b) { const float t = (lf - a) / (b - a); return c[(size_t) i] + t * (c[(size_t) i + 1] - c[(size_t) i]); }
    }
    return c[kNumPoints - 1];
}

// ---------------------------------------------------------------- Analitzador de llarg termini
// Acumula l'espectre de la presa (només quan sona) i en treu el diagnòstic.
struct Diagnosis
{
    bool valid = false;
    float boomFreq = 140, boomExcess = 0;       // dB per damunt de l'objectiu a 80-250 Hz
    float presenceDeficit = 0;                  // dB que falten a 2-5 kHz
    float airDeficit = 0;                       // dB que falten a 8-14 kHz
    float thinness = 0;                         // dB que falten a 100-300 Hz
    float lowCutHz = 0;                         // si la presa ja ve tallada (mòbil)
    float topCutHz = 0;                         // si la presa no té aguts per damunt d'aquí
    float quack = 0;                            // indici de piezo
    float boxExcess = 0, boxFreq = 400;         // zona de capsa massa alta (250-800 Hz)
    // Corba de correcció cap a una acústica ben gravada, per mitges octaves (63 Hz – 16 kHz)
    static constexpr int kMatchN = 17;
    std::array<float, kMatchN> matchDb {};
    // Ressonàncies fixes i estretes de la sala o del micro (les notes canvien; aquestes no)
    static constexpr int kRes = 4;
    std::array<float, kRes> resFreq {}, resDb {};
    float severity = 0;   // dB rms dels problemes reals (sense comptar la inclinació general)
    float crestDb = 18;   // factor de cresta mitjà: com de comprimida ja ve la presa
    float tilt = 0;       // dB per octava que li falten (+) o li sobren (-) per sonar equilibrada
};
inline float matchFreq (int i) { return 63.f * std::pow (2.f, (float) i * 0.5f); }

class Analyzer
{
public:
    static constexpr int kOrder = 13, kN = 1 << kOrder; // 8192 (resolució ~6 Hz a 48 kHz)
    void prepare (double fs)
    {
        sr = fs;
        win.resize (kN); for (int i = 0; i < kN; ++i) win[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * kPi * i / (kN - 1)));
        buf.assign (kN, 0.f); spec.assign (kN, {}); avg.assign (kN / 2 + 1, 0.0);
        pos = 0; hopCount = 0; frames = 0; gateLevel = 1e-9; framesSinceDiag = 0;
    }
    void reset() { std::fill (avg.begin(), avg.end(), 0.0); frames = 0; framesSinceDiag = 0; crestAvg = 18; }
    // retorna true quan hi ha un diagnòstic nou
    bool push (float x)
    {
        buf[(size_t) pos] = x;
        if (++pos >= kN) pos = 0;
        // finestra amb mig solapament: s'analitza cada kN/2 mostres
        if (++hopCount < kN / 2) return false;
        hopCount = 0;
        return frame();
    }
    const Diagnosis& get() const { return diag; }
    long getFrames() const { return frames; }
    const std::vector<double>& longSpectrum() const { return avg; }
    double binHz() const { return sr / kN; }

private:
    bool frame()
    {
        // agafa les últimes kN mostres del buffer circular
        double e = 0, pk = 0;
        for (int i = 0; i < kN; ++i)
        {
            const float v = buf[(size_t) ((pos + i) % kN)];
            e += (double) v * v; pk = std::max (pk, (double) std::abs (v));
            spec[(size_t) i] = { v * win[(size_t) i], 0.f };
        }
        e /= kN;
        // porta: només els trossos que sonen (no els silencis ni el soroll)
        gateLevel = std::max (gateLevel * 0.97, e);
        if (e < gateLevel * 0.02 || e < 1e-8) return false;
        {
            const double cr = 20 * std::log10 (pk / std::sqrt (e + 1e-20) + 1e-9);
            crestAvg += std::max (1.0 / (frames + 1), 0.004) * (cr - crestAvg);
        }
        fftInPlace (spec);
        const double a = std::max (1.0 / (frames + 1), 0.004); // mitjana de tota la presa (fins a ~20 s), després memòria lenta
        for (int k = 0; k <= kN / 2; ++k)
            avg[(size_t) k] += a * ((double) std::norm (spec[(size_t) k]) - avg[(size_t) k]);
        ++frames;
        if (++framesSinceDiag >= 6 && frames >= 6) { framesSinceDiag = 0; diagnose(); return true; }
        return false;
    }

  private:
    double bandDb (double f0, double f1) const
    {
        const int a = std::max (1, (int) (f0 / binHz())), b = std::min (kN / 2, (int) (f1 / binHz()));
        double s = 0; for (int k = a; k <= b; ++k) s += avg[(size_t) k];
        return 10 * std::log10 (s / std::max (1, b - a + 1) + 1e-30);
    }
    // nivell mitjà (dB) en un ample de "oct" octaves al voltant de f
    double smoothDb (double f, double oct) const { return bandDb (f * std::pow (2.0, -oct / 2), f * std::pow (2.0, oct / 2)); }

    void diagnose()
    {
        Diagnosis d; d.valid = true;
        // Espectre per octaves normalitzat (mitjana 250 Hz–4 kHz = 0), com l'objectiu
        std::array<float, kNumPoints> m {};
        for (int i = 0; i < kNumPoints; ++i) m[(size_t) i] = (float) smoothDb (kPointFreqs[(size_t) i], 1.0);
        auto norm = [] (std::array<float, kNumPoints> c) { float s = 0; for (int i = 2; i <= 6; ++i) s += c[(size_t) i]; s /= 5; for (auto& v : c) v -= s; return c; };
        m = norm (m);
        const auto t = norm (kTarget);
        auto dev = [&] (float f) { return curveAt (m, f) - curveAt (t, f); };

        // desviació ampla (2/3 d'octava): prou ampla perquè les notes de la cançó no enganyin
        float mOff = 0, tOff = 0;
        { std::array<float, kNumPoints> raw {}; for (int i = 0; i < kNumPoints; ++i) raw[(size_t) i] = (float) smoothDb (kPointFreqs[(size_t) i], 1.0);
          for (int i = 2; i <= 6; ++i) { mOff += raw[(size_t) i]; tOff += kTarget[(size_t) i]; } mOff /= 5; tOff /= 5; }
        auto devWide = [&] (float f) { return (float) smoothDb (f, 2.0 / 3) - mOff - (curveAt (kTarget, f) - tOff); };

        // Greu que retumba
        {
            float best = -1e9f, bf = 140;
            for (float f = 90; f <= 220; f *= 1.04f) { const float v = devWide (f); if (v > best) { best = v; bf = f; } }
            d.boomFreq = bf;
            d.boomExcess = std::max (0.f, 0.5f * best + 0.5f * 0.5f * (dev (125) + dev (180)));
        }
        // So de capsa (250-700 Hz massa alts)
        {
            float best = -1e9f, bf = 400;
            for (float f = 280; f <= 700; f *= 1.04f) { const float v = devWide (f); if (v > best) { best = v; bf = f; } }
            d.boxFreq = bf;
            d.boxExcess = std::max (0.f, 0.5f * best + 0.5f * 0.5f * (dev (300) + dev (450)) - 0.5f);
        }
        d.presenceDeficit = std::max (0.f, -0.5f * (dev (2500) + dev (4000)));
        d.thinness = std::max (0.f, -0.5f * (dev (125) + dev (250)));
        // aguts: si la presa en té (no ve tallada), quant en falta
        {
            const double ref = bandDb (500, 2000);
            float top = 0;
            for (double f = 6000; f < std::min (20000.0, sr * 0.45); f *= 1.06)
                if (smoothDb (f, 1.0 / 3) > ref - 42) top = (float) f;
            d.topCutHz = top;
            d.airDeficit = std::max (0.f, -0.5f * (dev (8000) + dev (11000)));
            if (top > 0 && top < 9000) d.airDeficit = std::min (d.airDeficit, 3.f); // no inventis el que no hi és
        }
        // greu ja retallat (mòbil): energia sota 100 Hz molt baixa
        d.lowCutHz = dev (63) < -14.f ? (dev (125) < -8.f ? 160.f : 100.f) : 0.f;
        // piezo: falta greu-mig, pic nasal a 1-2 kHz i poc aire
        d.quack = std::max (0.f, 0.5f * (dev (1000) + dev (2000)) - 0.5f * (dev (250) + dev (8000)) - 4.f);

        // Corba de correcció (match EQ): què separa aquesta presa d'una acústica ben gravada.
        // Mitja octava d'amplada: prou fina per trobar la capsa i la nasalitat, prou ampla perquè
        // les notes de la cançó no la confonguin.
        {
            constexpr int N = Diagnosis::kMatchN;
            std::array<float, N> mm {}, tt {}, df {};
            float ms = 0, ts = 0; int cnt = 0;
            for (int i = 0; i < N; ++i)
            {
                const float f = matchFreq (i);
                mm[(size_t) i] = (float) smoothDb (f, 0.5);
                tt[(size_t) i] = curveAt (kTarget, f);
                if (f >= 250.f && f <= 4000.f) { ms += mm[(size_t) i]; ts += tt[(size_t) i]; ++cnt; }
            }
            ms /= (float) cnt; ts /= (float) cnt;
            for (int i = 0; i < N; ++i)
                df[(size_t) i] = (tt[(size_t) i] - ts) - (mm[(size_t) i] - ms);
            const std::array<float, N> dfRaw = df;
            for (int pass = 0; pass < 2; ++pass)
            {
            df = dfRaw;
            // si la presa té defectes clars, la inclinació també ho és: es tolera molt menys
            const float hiKeep = pass == 0 ? 0.7f : 0.2f, loKeep = pass == 0 ? -1.2f : -0.6f;
            // La inclinació general (més fosc o més brillant) és una decisió de so dins d'un marge:
            // fins a 1,2 dB/oct més brillant o 0,7 dB/oct més fosc es respecta. El que passa d'aquí
            // ja és un defecte (micro tapat, mòbil) i sí que es corregeix.
            float slope = 0;
            {
                double sx = 0, sy = 0, sxx = 0, sxy = 0; int nn = 0;
                for (int i = 0; i < N; ++i)
                {
                    const float f = matchFreq (i);
                    if (f < 120.f || f > 9000.f) continue;
                    const double x = std::log2 (f / 1000.0), y = df[(size_t) i];
                    sx += x; sy += y; sxx += x * x; sxy += x * y; ++nn;
                }
                const double den = nn * sxx - sx * sx;
                slope = (float) (den != 0 ? (nn * sxy - sx * sy) / den : 0);
                const double icpt = (sy - slope * sx) / std::max (1, nn);
                const float keep = std::max (loKeep, std::min (hiKeep, slope));
                for (int i = 0; i < N; ++i)
                    df[(size_t) i] -= (float) (keep * std::log2 (matchFreq (i) / 1000.0) + icpt);
                d.tilt = slope;
            }
            double sev = 0; int sn = 0;
            for (int i = 0; i < N; ++i)
            {
                const float f = matchFreq (i);
                if (f >= 120.f && f <= 9000.f) { sev += (double) df[(size_t) i] * df[(size_t) i]; ++sn; }
            }
            // Gravetat: forma estranya + inclinació fora de marge + ressonàncies de sala + retumb + mòbil
            const bool phoneLike = d.lowCutHz > 0.f && d.topCutHz > 0.f && d.topCutHz < 13500.f;
            d.severity = (float) std::sqrt (sev / std::max (1, sn))
                       + 2.f * std::max (0.f, slope - 0.7f) + 2.f * std::max (0.f, -slope - 1.2f)
                       + std::max (0.f, d.boomExcess - 1.5f) + std::max (0.f, d.boxExcess - 1.0f)
                       + (phoneLike ? 2.f : 0.f) + 0.5f * d.quack;
            if (d.severity < 3.5f) break;
            }
            // zona morta: en una presa bona les diferències petites són caràcter; en una de dolenta, no
            const float dz = 1.0f;   // les diferències més petites són el caràcter de la guitarra
            for (int i = 0; i < N; ++i)
            {
                const float f = matchFreq (i);
                float v = df[(size_t) i];
                v = v > 0 ? std::max (0.f, v - dz) : std::min (0.f, v + dz);
                if (v > 0) v *= 0.75f;                                                  // treure molesta menys que inventar
                if (f < 95.f) v = std::min (v, 0.f);
                if (d.lowCutHz > 0.f && f < d.lowCutHz) v = std::min (v, 1.f);
                if (d.topCutHz > 0.f && f > d.topCutHz * 1.1f) v = std::min (v, 1.f);
                df[(size_t) i] = v;
            }
            for (int i = 0; i < N; ++i)
            {
                const float a2 = df[(size_t) std::max (0, i - 1)], b2 = df[(size_t) i], c2 = df[(size_t) std::min (N - 1, i + 1)];
                d.matchDb[(size_t) i] = std::max (-12.f, std::min (6.f, 0.25f * a2 + 0.5f * b2 + 0.25f * c2));
            }
            d.crestDb = (float) crestAvg;
        }
        diag = d;
    }

    double sr = 48000, gateLevel = 1e-9, crestAvg = 18;
    std::vector<float> win, buf;
    std::vector<std::complex<float>> spec;
    std::vector<double> avg;
    int pos = 0, framesSinceDiag = 0, hopCount = 0;
    long frames = 0;
    Diagnosis diag;
};

// ---------------------------------------------------------------- Domador de ressonàncies
// Deu bandes d'1/3 d'octava (150 Hz – 1,2 kHz). Quan una banda sobresurt de les veïnes més
// del que és habitual en aquesta presa (una nota que fa ressonar la sala, el micro massa a prop
// de la boca), la baixa al moment i la torna a deixar quan passa. No toca el to general.
class ResonanceTamer
{
public:
    static constexpr int kN = 10;
    void prepare (double fs)
    {
        sr = fs;
        for (int i = 0; i < kN; ++i)
        {
            freq[i] = 150.f * std::pow (2.f, i / 3.f);
            det[i].bandPass (fs, freq[i], 4.3); det[i].reset();
            env[i] = 1e-9; lt[i] = 0; cut[i] = 0; shown[i] = 0;
            for (int c = 0; c < 2; ++c) { eq[c][i].identity(); eq[c][i].reset(); }
        }
        envC = std::exp (-1.0 / (0.025 * fs));
        ltC = 1.0 - std::exp (-32.0 / (3.0 * fs));
        warm = 0;
    }
    inline void detect (float x) noexcept
    {
        for (int i = 0; i < kN; ++i) { const float v = det[i].process (x); env[i] = envC * env[i] + (1 - envC) * v * v; }
    }
    // cada 32 mostres
    void update (float depth, double levelDb)
    {
        float L[kN];
        for (int i = 0; i < kN; ++i) L[i] = powToDb (env[i]);
        bool active = false;
        for (int i = 0; i < kN; ++i) if (L[i] > levelDb - 45) active = true;
        if (warm < 1.f && active) warm = std::min (1.f, warm + (float) ltC * 0.5f);
        for (int i = 0; i < kN; ++i)
        {
            const float nb = i == 0 ? L[1] : (i == kN - 1 ? L[kN - 2] : 0.5f * (L[i - 1] + L[i + 1]));
            const float diff = L[i] - nb;
            if (active) lt[i] += (float) ltC * (diff - lt[i]);
            const float ex = active ? diff - lt[i] - 2.5f : 0.f;
            const float tgt = std::min (6.f, std::max (0.f, ex * 0.9f)) * depth * warm;
            cut[i] += (tgt > cut[i] ? 0.4f : 0.05f) * (tgt - cut[i]);
            if (std::abs (cut[i] - shown[i]) > 0.1f)
            {
                shown[i] = cut[i];
                for (int c = 0; c < 2; ++c) eq[c][i].peak (sr, freq[i], 4.3, -cut[i]);
            }
        }
    }
    inline float process (int c, float v) noexcept
    {
        for (int i = 0; i < kN; ++i) if (shown[i] > 0.05f) v = eq[c][i].process (v);
        return v;
    }
    float maxCut() const { float m = 0; for (int i = 0; i < kN; ++i) m = std::max (m, shown[i]); return m; }
    float cutAt (int i) const { return shown[i]; }
    float freqAt (int i) const { return freq[i]; }
private:
    double sr = 48000, envC = 0.99, ltC = 0.001;
    float freq[kN] {}, lt[kN] {}, cut[kN] {}, shown[kN] {}, warm = 0;
    double env[kN] {};
    Biquad det[kN], eq[2][kN];
};

// ---------------------------------------------------------------- Compressor òptic
class OptoComp
{
public:
    void prepare (double fs)
    {
        sr = fs; env = 0; gr = 0; memory = 0;
        atk = std::exp (-1.0f / (0.010f * (float) sr));
        rmsC = std::exp (-1.0f / (0.006f * (float) sr));
    }
    inline float gain (float x, float thresholdDb, float ratio) noexcept
    {
        env = rmsC * env + (1.f - rmsC) * x * x;
        const float lvl = powToDb (env + 1.0e-12f), knee = 8.f, over = lvl - thresholdDb;
        float target = 0.f;
        if (over > knee * 0.5f) target = over * (1.f - 1.f / ratio);
        else if (over > -knee * 0.5f) { const float t = over + knee * 0.5f; target = (1.f - 1.f / ratio) * t * t / (2.f * knee); }
        memory = 0.9999f * memory + 0.0001f * target;
        const float relT = 0.07f + 0.06f * std::min (memory, 8.f);
        const float rel = std::exp (-1.0f / (relT * (float) sr));
        gr = (target > gr) ? atk * gr + (1.f - atk) * target : rel * gr + (1.f - rel) * target;
        return dbToGain (-gr);
    }
    float getGrDb() const { return gr; }
private:
    double sr = 48000;
    float env = 0, gr = 0, memory = 0, atk = 0.99f, rmsC = 0.99f;
};

// ---------------------------------------------------------------- Paràmetres
enum Source { Mic = 0, Phone, Piezo, NumSources };

struct Params
{
    float correccio = 0.7f;   // 0..1  quant s'acosta a una acústica ben gravada (ESCOLTA)
    float greus = 0.3f;       // 0..1  domar el greu que retumba
    float calidesa = 0.f;     // 0..1  cos i saturació de cinta
    float brillantor = 0.5f;  // 0..1  0,5 = neutre; per sota més fosc, per sobre presència, aire i excitador
    float control = 0.2f;     // 0..1  compressió amb l'atac preservat
    float amplada = 0.f;      // 0..1  estèreo compatible amb mono
    float lowCut = 0.f;       // Hz (0 = automàtic)
    int source = Mic;
    int hum = 0;              // 0 no, 1 = 50 Hz, 2 = 60 Hz
};

// Ajustos que proposa ESCOLTA a partir del diagnòstic
inline Params suggest (const Diagnosis& d, const Params& base)
{
    Params p = base;
    auto clampf = [] (float v, float a, float b) { return std::min (b, std::max (a, v)); };
    // Com més problemes reals té la presa, més correcció. Una presa bona o ja mesclada
    // es toca poc: el que l'allunya de la mitjana sovint és una decisió, no un error.
    p.correccio  = clampf ((d.severity - 1.9f) / 2.0f, 0.2f, 1.0f);
    p.greus      = d.boomExcess > 2.f ? clampf (0.35f + d.boomExcess / 8.f, 0.3f, 1.f) : 0.2f;
    p.calidesa   = clampf (d.thinness / 40.f, 0.f, 0.3f);
    p.brillantor = 0.5f;
    p.control    = d.crestDb < 13.f ? 0.f : (d.crestDb < 16.f ? 0.2f : 0.4f);   // si ja ve comprimida, no la tornis a aixafar
    p.amplada    = 0.f;
    if (d.lowCutHz > 0.f && d.topCutHz > 0.f && d.topCutHz < 13500.f) p.source = Phone;
    else if (d.quack > 2.f && d.lowCutHz <= 0.f) p.source = Piezo;
    else p.source = Mic;
    return p;
}

// Descripció d'una banda per dibuixar-la a la interfície
struct BandInfo { int type = 0; float f = 1000, q = 1, db = 0; }; // 0 pic, 1 prestatge greu, 2 prestatge agut, 3 passaaltes

// ---------------------------------------------------------------- Línia de retard fraccionària
struct DelayLine
{
    std::vector<float> b; int w = 0;
    void init (int n) { b.assign ((size_t) std::max (4, n), 0.f); w = 0; }
    inline void push (float x) noexcept { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
    inline float tap (float d) const noexcept   // d en mostres (>= 1)
    {
        const int n = (int) b.size();
        float r = (float) w - d; while (r < 0) r += (float) n;
        const int i0 = (int) r; const float fr = r - (float) i0;
        const float a = b[(size_t) (i0 % n)], c = b[(size_t) ((i0 + 1) % n)];
        return a + fr * (c - a);
    }
};

// ---------------------------------------------------------------- Canal complet
class Channel
{
public:
    static constexpr int kBands = 12;
    static constexpr int kM = Diagnosis::kMatchN;

    void prepare (double fs, int numCh)
    {
        sr = fs; channels = std::max (1, std::min (2, numCh));
        analyzer.prepare (fs);
        comp.prepare (fs);
        tamer.prepare (fs);
        for (auto& ch : eq) for (auto& b : ch) { b.identity(); b.reset(); }
        for (auto& ch : match) for (auto& b : ch) { b.identity(); b.reset(); }
        for (auto& ch : hpf) for (auto& b : ch) { b.identity(); b.reset(); }
        for (auto& ch : humF) for (auto& b : ch) { b.identity(); b.reset(); }
        for (auto& ch : exHp) for (auto& b : ch) { b.reset(); }
        for (int c = 0; c < 2; ++c) { exHp[c][0].highPass (fs, 2800, 0.7); exHp[c][1].highPass (fs, 2800, 0.7); exPost[c].highPass (fs, 5500, 0.7); exPost[c].reset(); }
        harshDet[0].reset();
        boomDet.reset(); boxDet.reset();
        for (auto& b : dc) b.reset();
        for (int c = 0; c < 2; ++c) dc[c].highPass (fs, 12.0, 0.707);
        // amplada: doblador de dues línies curtes modulades
        dubL.init ((int) (0.03 * fs)); dubR.init ((int) (0.03 * fs));
        sideHp.highPass (fs, 260, 0.707); sideLp.lowPass (fs, 11000, 0.6); sideHp.reset(); sideLp.reset();
        modPh = 0;
        harshEnvF = harshEnvS = boomEnvF = boomEnvB = 1e-9;
        trF = trS = 1e-9;
        harshGr = boomGr = 0; levelLong = 1e-4;
        current = {}; dirty = true; matchAmt = -1;
        envC = std::exp (-1.0 / (0.008 * fs)); envS = std::exp (-1.0 / (0.35 * fs));
        levelC = std::exp (-1.0 / (3.0 * fs));
        trFa = std::exp (-1.0 / (0.0007 * fs)); trFr = std::exp (-1.0 / (0.030 * fs));
        trSa = std::exp (-1.0 / (0.025 * fs));  trSr = std::exp (-1.0 / (0.250 * fs));
        // matriu d'interacció de les bandes del match (dB al centre de j per 1 dB a la banda i)
        for (int i = 0; i < kM; ++i)
        {
            Biquad b; b.peak (fs, matchFreq (i), kMatchQ, 6.0);
            for (int j = 0; j < kM; ++j) H[i][j] = (float) (b.magDb (matchFreq (j), fs) / 6.0);
        }
    }

    void setParams (const Params& p) { target = p; dirty = true; }
    const Diagnosis& diagnosis() const { return analyzer.get(); }
    void resetLearning() { analyzer.reset(); learned = Diagnosis {}; dirty = true; matchAmt = -1; }
    void setLearned (const Diagnosis& d) { learned = d; dirty = true; matchAmt = -1; }
    void setFrozen (bool f) { frozen = f; dirty = true; matchAmt = -1; }
    const Diagnosis& getLearned() const { return learned; }
    float getCompGrDb() const { return comp.getGrDb(); }
    float getHarshGrDb() const { return harshGr; }
    float getBoomGrDb() const { return boomGr; }
    const ResonanceTamer& getTamer() const { return tamer; }
    std::array<BandInfo, kBands + 2> bands() const { return info; }
    double getSampleRate() const { return sr; }
    const Analyzer& getAnalyzer() const { return analyzer; }

    // processa en lloc (l, r: r pot ser nullptr). inStereo: l'entrada ja és estèreo
    void process (float* l, float* r, int n, bool inStereo)
    {
        for (int i0 = 0; i0 < n; i0 += kSub)
        {
            const int m = std::min (kSub, n - i0);
            updateFilters();
            tamer.update (0.35f + 0.65f * current.correccio, powToDb (levelLong));
            const float bb = 2.f * current.brillantor - 1.f;
            const float exAmt = std::max (0.f, bb) * exBoost;
            const float ctl = current.control;
            const float trK = (current.source == Piezo ? -0.30f : 0.45f) * ctl;   // el piezo és massa ràpid: s'arrodoneix
            const float wid = current.amplada;
            for (int i = i0; i < i0 + m; ++i)
            {
                float x[2] = { l[i], (r && inStereo) ? r[i] : l[i] };
                const float mono = inStereo ? 0.5f * (x[0] + x[1]) : x[0];
                if (analyzer.push (mono) && ! frozen) { learned = analyzer.get(); dirty = true; }
                levelLong = levelC * levelLong + (1 - levelC) * (double) mono * mono;

                const float dBoom = boomDet.process (mono);
                boomEnvF = envC * boomEnvF + (1 - envC) * dBoom * dBoom;
                boomEnvB = envS * boomEnvB + (1 - envS) * dBoom * dBoom;
                tamer.detect (mono);
                const float dh = harshDet[0].process (mono);
                harshEnvF = envC * harshEnvF + (1 - envC) * dh * dh;
                harshEnvS = envS * harshEnvS + (1 - envS) * dh * dh;

                const int chans = inStereo ? 2 : 1;
                float y[2] = { x[0], x[1] };
                for (int c = 0; c < chans; ++c)
                {
                    float v = x[c];
                    for (auto& b : hpf[c]) v = b.process (v);
                    if (current.hum > 0) for (auto& b : humF[c]) v = b.process (v);
                    for (auto& b : match[c]) v = b.process (v);
                    for (auto& b : eq[c]) v = b.process (v);
                    v = tamer.process (c, v);
                    if (satAmt > 0.001f)
                    {
                        const float drive = 1.f + 3.f * satAmt;
                        const float s = std::tanh (drive * (v + 0.08f * satAmt)) / drive;
                        v = dc[c].process (v + satAmt * 0.9f * (s - v));
                    }
                    // excitador: harmònics nous a dalt, on una presa apagada no en té
                    if (exAmt > 0.001f)
                    {
                        float h = exHp[c][1].process (exHp[c][0].process (v));
                        h = std::tanh (5.f * h) - 0.6f * std::tanh (2.f * h);
                        v += exAmt * 0.32f * exPost[c].process (h);
                    }
                    y[c] = v;
                }
                float mid = chans > 1 ? 0.5f * (y[0] + y[1]) : y[0];
                float side = chans > 1 ? 0.5f * (y[0] - y[1]) : 0.f;

                // control: compressor òptic + l'atac de la pua preservat
                if (ctl > 0.001f)
                {
                    const float thr = powToDb (levelLong) + 5.f - 15.f * ctl;
                    const float g = comp.gain (mid, thr, 1.5f + 3.5f * ctl);
                    mid *= g; side *= g;
                    const double e = (double) mid * mid;
                    trF = (e > trF ? trFa : trFr) * trF + (1 - (e > trF ? trFa : trFr)) * e;
                    trS = (e > trS ? trSa : trSr) * trS + (1 - (e > trS ? trSa : trSr)) * e;
                    const float ratio = (float) std::sqrt ((trF + 1e-12) / (trS + 1e-12));
                    const float tg = std::min (1.9f, std::max (0.6f, std::pow (std::max (0.2f, ratio), trK)));
                    mid *= tg; side *= tg;
                }
                // amplada: doblador ample (mono compatible: només va al costat)
                if (wid > 0.001f)
                {
                    const float d = sideLp.process (sideHp.process (mid));
                    dubL.push (d); dubR.push (d);
                    modPh += (float) (2 * kPi * 0.31 / sr); if (modPh > 2 * kPi) modPh -= (float) (2 * kPi);
                    const float a = dubL.tap ((float) (sr * (0.0093 + 0.00012 * std::sin (modPh))));
                    const float b = dubR.tap ((float) (sr * (0.0151 + 0.00015 * std::sin (modPh * 1.23f + 1.f))));
                    side += wid * 0.55f * (a - b);
                }
                const float L = mid + side, R = mid - side;
                l[i] = L;
                if (r) r[i] = R;
            }
        }
    }

    // resposta total de l'EQ (dB) per dibuixar-la
    double responseDb (double f) const
    {
        double db = 0;
        for (const auto& b : hpf[0]) db += b.magDb (f, sr);
        for (const auto& b : match[0]) db += b.magDb (f, sr);
        for (const auto& b : eq[0]) db += b.magDb (f, sr);
        for (int i = 0; i < ResonanceTamer::kN; ++i)
            if (tamer.cutAt (i) > 0.05f) { Biquad b; b.peak (sr, tamer.freqAt (i), 4.3, -tamer.cutAt (i)); db += b.magDb (f, sr); }
        return db;
    }

private:
    static constexpr int kSub = 32;
    static constexpr double kMatchQ = 2.2;

    void updateMatch()
    {
        const float amt = (learned.valid && frozen) ? current.correccio : 0.f;   // només després d'ESCOLTA
        if (std::abs (amt - matchAmt) < 0.003f) return;
        matchAmt = amt;
        // ajusta els guanys perquè la suma de bandes encaixi amb la corba demanada
        float want[kM], gdb[kM];
        for (int i = 0; i < kM; ++i) { want[i] = amt * learned.matchDb[(size_t) i]; gdb[i] = want[i]; }
        for (int it = 0; it < 10; ++it)
        {
            for (int j = 0; j < kM; ++j)
            {
                float rsp = 0; for (int i = 0; i < kM; ++i) rsp += gdb[i] * H[i][j];
                gdb[j] += 0.55f * (want[j] - rsp);
                gdb[j] = std::max (-15.f, std::min (12.f, gdb[j]));
            }
        }
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < kM; ++i) match[c][(size_t) i].peak (sr, matchFreq (i), kMatchQ, gdb[i]);
    }

    void updateFilters()
    {
        auto glide = [] (float& a, float b) { a += 0.25f * (b - a); if (std::abs (b - a) < 1e-3f) a = b; };
        const Params prev = current;
        glide (current.correccio, target.correccio); glide (current.greus, target.greus); glide (current.calidesa, target.calidesa);
        glide (current.brillantor, target.brillantor); glide (current.control, target.control);
        glide (current.amplada, target.amplada);
        current.lowCut = target.lowCut; current.source = target.source;
        if (current.hum != target.hum) { current.hum = target.hum; setupHum(); }
        const bool changed = dirty || std::memcmp (&prev, &current, sizeof (Params)) != 0;
        if (changed) updateMatch();

        // dinàmica: greu que retumba en notes concretes i duresa de la pua
        {
            const float boomRatio = powToDb (boomEnvF) - powToDb (boomEnvB);
            const float over = std::max (0.f, boomRatio - 2.f);
            const float tgt = std::min (10.f, over * 1.3f) * current.greus;
            boomGr += (tgt > boomGr ? 0.35f : 0.04f) * (tgt - boomGr);
            const float hr = powToDb (harshEnvF) - powToDb (harshEnvS);
            const float ho = std::max (0.f, hr - 4.f);
            const float ht = std::min (7.f, ho * 0.8f) * (0.5f + 0.5f * current.brillantor);
            harshGr += (ht > harshGr ? 0.5f : 0.06f) * (ht - harshGr);
        }
        const bool dyn = std::abs (boomGr - lastBoomGr) > 0.05f || std::abs (harshGr - lastHarshGr) > 0.05f;
        if (! changed && ! dyn) return;
        lastBoomGr = boomGr; lastHarshGr = harshGr;
        dirty = false;

        const Diagnosis& d = learned;
        const bool know = d.valid;
        int bi = 0;
        auto setBand = [&] (int type, float f, float q, float db)
        {
            for (int c = 0; c < 2; ++c)
            {
                auto& b = eq[c][(size_t) bi];
                if (type == 0) b.peak (sr, f, q, db);
                else if (type == 1) b.lowShelf (sr, f, q, db);
                else b.highShelf (sr, f, q, db);
            }
            info[(size_t) bi] = { type, f, q, db };
            ++bi;
        };

        // 1) Talla greus
        float hp = current.lowCut;
        if (hp < 1.f)
        {
            hp = current.source == Phone ? 110.f : (current.source == Piezo ? 70.f : 75.f);
            if (know && d.boomExcess > 4.f) hp += 15.f;
        }
        for (int c = 0; c < 2; ++c) { hpf[c][0].highPass (sr, hp, 0.54); hpf[c][1].highPass (sr, hp, 1.31); }
        info[kBands] = { 3, hp, 0.7f, 0 };

        // 2) Greus: el retumb estàtic (si encara en queda) + el dinàmic de les notes greus
        {
            const float f = know ? d.boomFreq : 130.f;
            const float stat = (know ? std::min (4.f, std::max (0.f, d.boomExcess - 2.f)) : 3.f) * current.greus;
            setBand (0, f, 1.4f, -(stat + boomGr));
            boomDet.bandPass (sr, f, 1.6);
        }
        // 3) Calidesa: cos real (prestatge ample) + la cinta
        {
            const float db = 6.f * current.calidesa + (current.source == Phone ? 2.f * current.calidesa : 0.f);
            setBand (1, 210.f, 0.65f, db);
            setBand (0, 2600.f, 0.9f, -1.5f * current.calidesa);   // la calidesa també treu una mica de vidre
            satAmt = 0.6f * current.calidesa;
        }
        // 4) Brillantor: presència i aire en un sol gest, menys la duresa dinàmica
        {
            const float bb = 2.f * current.brillantor - 1.f;
            setBand (0, 3600.f, 0.8f, 4.f * bb - harshGr);
            setBand (2, current.source == Phone ? 9000.f : 10500.f, 0.65f, 6.5f * bb);
            harshDet[0].bandPass (sr, 3000, 1.0);
            exBoost = (know && d.topCutHz > 0.f && d.topCutHz < 12000.f) || current.source == Phone ? 1.6f : 1.f;
        }
        // 6) Font: només el que la corba de correcció no pot saber
        if (current.source == Piezo)
        {
            const float q = know ? std::min (1.f, 0.6f + d.quack * 0.1f) : 0.8f;
            setBand (0, 1250.f, 1.1f, -3.0f * q);
        }
        else if (current.source == Phone)
        {
            setBand (0, 6500.f, 2.0f, -2.0f);      // agut digital "de llauna"
        }
        while (bi < kBands) setBand (0, 1000.f, 1.f, 0.f);
        info[kBands + 1] = { 0, 0, 0, 0 };
    }

    void setupHum()
    {
        const double base = current.hum == 2 ? 60.0 : 50.0;
        for (int c = 0; c < 2; ++c)
            for (int h = 0; h < 5; ++h) { humF[c][(size_t) h].notch (sr, base * (h + 1), 18.0 + 6.0 * h); humF[c][(size_t) h].reset(); }
    }

    double sr = 48000;
    int channels = 1;
    Analyzer analyzer;
    Diagnosis learned;
    OptoComp comp;
    ResonanceTamer tamer;
    Params target, current;
    bool dirty = true, frozen = false;
    std::array<std::array<Biquad, kBands>, 2> eq {};
    std::array<std::array<Biquad, kM>, 2> match {};
    std::array<std::array<Biquad, 2>, 2> hpf {};
    std::array<std::array<Biquad, 5>, 2> humF {};
    std::array<std::array<Biquad, 2>, 2> exHp {};
    Biquad exPost[2];
    std::array<Biquad, 1> harshDet {};
    Biquad boomDet, boxDet, dc[2], sideHp, sideLp;
    std::array<BandInfo, kBands + 2> info {};
    DelayLine dubL, dubR;
    float H[kM][kM] {};
    float modPh = 0, matchAmt = -1, exBoost = 1;
    double harshEnvF, harshEnvS, boomEnvF, boomEnvB, envC = 0.99, envS = 0.9999, levelLong = 1e-4, levelC = 0.9999;
    double trF = 1e-9, trS = 1e-9, trFa = 0.9, trFr = 0.99, trSa = 0.99, trSr = 0.999;
    float harshGr = 0, boomGr = 0, lastHarshGr = -1, lastBoomGr = -1, satAmt = 0;
};
} // namespace fusta
