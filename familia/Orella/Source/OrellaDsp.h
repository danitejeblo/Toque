// ChampinAudio Orella — DSP pur (sense JUCE): correcció d'auriculars + crossfeed
// Corbes: AutoEQ (Jaakko Pasanen), objectiu Harman o Harman sense greus. Mesures d'oratory1990 i Rtings.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include <algorithm>

namespace orella
{
constexpr double kPi = 3.14159265358979323846;

enum class FType { Peak, LowShelf, HighShelf };

struct Band { FType type; double fc, gainDb, q; };

constexpr int kMaxBands = 10;

struct Headphone
{
    const char* name;      // nom que es mostra
    const char* source;    // qui l'ha mesurat
    int noteKey;           // índex de la nota (Strings)
    int numBands;
    std::array<Band, kMaxBands> bands;
    bool inEar = false;    // els de botó tenen un altre objectiu (Harman in-ear 2019)
};

// Presets paramètrics d'AutoEQ (10 filtres, objectiu Harman)
inline const std::vector<Headphone>& headphones()
{
    using F = FType;
    static const std::vector<Headphone> list =
    {
        { "Sennheiser HD 280 Pro", "oratory1990", 0, 10, {{
            { F::LowShelf,   105, -4.2, 0.70 },
            { F::Peak,       475, -2.1, 0.42 },
            { F::Peak,      3946,  5.9, 1.82 },
            { F::Peak,        77,  4.7, 2.17 },
            { F::Peak,        41, -3.0, 1.35 },
            { F::HighShelf, 10000,  3.0, 0.70 },
            { F::Peak,       126, -3.7, 3.71 },
            { F::Peak,       178,  2.3, 3.81 },
            { F::Peak,       101,  2.7, 6.00 },
            { F::Peak,      7834,  1.1, 3.95 } }} },
        { "Steven Slate VSX", "oratory1990", 1, 10, {{
            { F::LowShelf,   105,  3.9, 0.70 },
            { F::Peak,       123, -6.1, 1.03 },
            { F::Peak,      7622,  5.7, 1.35 },
            { F::Peak,       965, -2.6, 1.17 },
            { F::Peak,      4109,  5.3, 2.77 },
            { F::HighShelf, 10000, -0.9, 0.70 },
            { F::Peak,       322,  3.0, 2.44 },
            { F::Peak,       201, -1.5, 2.90 },
            { F::Peak,        44, -0.8, 2.67 },
            { F::Peak,       535, -1.1, 2.23 } }} },
        { "Sony WF-C700N", "Rtings", 2, 10, {{
            { F::LowShelf,   105,  7.5, 0.70 },
            { F::Peak,      4513,  2.2, 1.15 },
            { F::Peak,      1318, -2.5, 1.79 },
            { F::Peak,        44, -9.3, 0.49 },
            { F::Peak,       640,  1.2, 1.08 },
            { F::HighShelf, 10000,  6.5, 0.70 },
            { F::Peak,      9238, -4.5, 2.54 },
            { F::Peak,      2641,  0.6, 3.25 },
            { F::Peak,      3992, -0.6, 3.63 },
            { F::Peak,      5588,  0.9, 4.62 } }}, true },
        { "-", "", 3, 0, {} },
    };
    return list;
}

// Coeficients biquad (RBJ, igual que EqualizerAPO/AutoEQ), normalitzats a a0 = 1
struct Coefs { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };

inline Coefs makeCoefs (const Band& b, double fs)
{
    Coefs c;
    if (std::abs (b.gainDb) < 1e-6) return c;
    const double A = std::pow (10.0, b.gainDb / 40.0);
    const double w0 = 2.0 * kPi * std::min (b.fc, fs * 0.49) / fs;
    const double cw = std::cos (w0), sw = std::sin (w0);
    const double alpha = sw / (2.0 * b.q);
    double b0, b1, b2, a0, a1, a2;
    switch (b.type)
    {
        case FType::Peak:
            b0 = 1 + alpha * A; b1 = -2 * cw; b2 = 1 - alpha * A;
            a0 = 1 + alpha / A; a1 = -2 * cw; a2 = 1 - alpha / A;
            break;
        case FType::LowShelf:
        {
            const double s = 2 * std::sqrt (A) * alpha;
            b0 = A * ((A + 1) - (A - 1) * cw + s);
            b1 = 2 * A * ((A - 1) - (A + 1) * cw);
            b2 = A * ((A + 1) - (A - 1) * cw - s);
            a0 = (A + 1) + (A - 1) * cw + s;
            a1 = -2 * ((A - 1) + (A + 1) * cw);
            a2 = (A + 1) + (A - 1) * cw - s;
            break;
        }
        case FType::HighShelf:
        default:
        {
            const double s = 2 * std::sqrt (A) * alpha;
            b0 = A * ((A + 1) + (A - 1) * cw + s);
            b1 = -2 * A * ((A - 1) + (A + 1) * cw);
            b2 = A * ((A + 1) + (A - 1) * cw - s);
            a0 = (A + 1) - (A - 1) * cw + s;
            a1 = 2 * ((A - 1) - (A + 1) * cw);
            a2 = (A + 1) - (A - 1) * cw - s;
            break;
        }
    }
    c.b0 = b0 / a0; c.b1 = b1 / a0; c.b2 = b2 / a0; c.a1 = a1 / a0; c.a2 = a2 / a0;
    return c;
}

// Magnitud (dB) d'un biquad a la freqüència f
inline double magDb (const Coefs& c, double f, double fs)
{
    const double w = 2.0 * kPi * f / fs;
    const double cr1 = std::cos (w), ci1 = -std::sin (w), cr2 = std::cos (2 * w), ci2 = -std::sin (2 * w);
    const double nr = c.b0 + c.b1 * cr1 + c.b2 * cr2, ni = c.b1 * ci1 + c.b2 * ci2;
    const double dr = 1 + c.a1 * cr1 + c.a2 * cr2,   di = c.a1 * ci1 + c.a2 * ci2;
    const double num = nr * nr + ni * ni, den = dr * dr + di * di;
    return 10.0 * std::log10 (std::max (num, 1e-30) / std::max (den, 1e-30));
}

// Ajustos que defineixen la corba total
struct Settings
{
    int headphone = 0;
    double amount = 1.0;   // 0..1
    double bassDb = 0.0;   // prestatge a 105 Hz
    double trebleDb = 0.0; // prestatge a 10 kHz
    int target = 0;        // 0 Harman, 1 Estudi (Harman sense el realç de greus, com a AutoEQ)
};

// Objectiu "Estudi": AutoEQ defineix el Harman sense greus com el Harman menys un prestatge
// a 105 Hz (Q 0,7): -6 dB en auriculars de diadema (over-ear 2018) i -9 dB en els de botó (in-ear 2019).
inline double studioShelfDb (const Headphone& h) { return h.inEar ? -9.0 : -6.0; }

constexpr int kNumStages = kMaxBands + 3; // filtres de l'auricular + objectiu + greus + aguts

inline std::array<Band, kNumStages> stagesFor (const Settings& s)
{
    std::array<Band, kNumStages> st {};
    const auto& list = headphones();
    const auto& hp = list[(size_t) std::clamp (s.headphone, 0, (int) list.size() - 1)];
    for (int i = 0; i < kMaxBands; ++i)
    {
        if (i < hp.numBands) { st[(size_t) i] = hp.bands[(size_t) i]; st[(size_t) i].gainDb *= s.amount; }
        else st[(size_t) i] = { FType::Peak, 1000, 0, 1 };
    }
    st[kMaxBands]     = { FType::LowShelf, 105, s.bassDb, 0.70 };
    st[kMaxBands + 1] = { FType::HighShelf, 10000, s.trebleDb, 0.70 };
    st[kMaxBands + 2] = { FType::LowShelf, 105, (s.target == 1 && hp.numBands > 0) ? studioShelfDb (hp) * s.amount : 0.0, 0.70 };
    return st;
}

// Resposta total (dB) a la freqüència f
inline double responseDb (const Settings& s, double f, double fs = 48000.0)
{
    double db = 0;
    for (const auto& b : stagesFor (s)) db += magDb (makeCoefs (b, fs), f, fs);
    return db;
}

// Guany de sortida: amb "iguala volum", compensa la mitjana 100 Hz–8 kHz (la zona que
// determina la sonoritat); sense, deixa marge perquè el pic de la corba no satura.
inline double outputGainDb (const Settings& s, bool levelMatch)
{
    double sum = 0, peak = -100; int n = 0;
    for (int i = 0; i <= 120; ++i)
    {
        const double f = 20.0 * std::pow (1000.0, i / 120.0); // 20 Hz – 20 kHz
        const double d = responseDb (s, f);
        peak = std::max (peak, d);
        if (f >= 100.0 && f <= 8000.0) { sum += d; ++n; }
    }
    if (levelMatch) return -(sum / std::max (n, 1));
    return -std::max (0.0, peak);
}

// Biquad TDF-II per a un canal
struct Biquad
{
    Coefs c; double z1 = 0, z2 = 0;
    inline float process (float xin)
    {
        const double x = xin;
        const double y = c.b0 * x + z1;
        z1 = c.b1 * x - c.a1 * y + z2;
        z2 = c.b2 * x - c.a2 * y;
        return (float) y;
    }
    void reset() { z1 = z2 = 0; }
};

// Crossfeed que no toca el mono: cada canal rep la part greu de l'altre (retardada ~0,3 ms)
// i perd la mateixa quantitat de la seua. Un senyal centrat surt idèntic.
struct Crossfeed
{
    void prepare (double fs)
    {
        sampleRate = fs;
        const double fc = 700.0;
        lpA = std::exp (-2.0 * kPi * fc / fs);
        delaySamples = std::max (1, (int) std::lround (0.0003 * fs));
        bufL.assign ((size_t) delaySamples + 1, 0.f);
        bufR.assign ((size_t) delaySamples + 1, 0.f);
        reset();
    }
    void reset()
    {
        std::fill (bufL.begin(), bufL.end(), 0.f);
        std::fill (bufR.begin(), bufR.end(), 0.f);
        pos = 0; lpL = lpR = 0;
    }
    // amount 0..1 → guany creuat 0..0,5 (−6 dB)
    inline void process (float& l, float& r, float amount)
    {
        const size_t len = bufL.size();
        bufL[pos] = l; bufR[pos] = r;
        const size_t rd = (pos + 1) % len; // la mostra més antiga = retard de delaySamples
        const float dl = bufL[rd], dr = bufR[rd];
        pos = rd;
        lpL = (1.0 - lpA) * dl + lpA * lpL;
        lpR = (1.0 - lpA) * dr + lpA * lpR;
        const float g = 0.5f * amount;
        const float d = (float) (lpR - lpL);
        l += g * d;
        r -= g * d;
    }
    double sampleRate = 48000, lpA = 0, lpL = 0, lpR = 0;
    int delaySamples = 14;
    std::vector<float> bufL, bufR;
    size_t pos = 0;
};

// Motor estèreo complet
class Engine
{
public:
    void prepare (double fs)
    {
        sampleRate = fs;
        gainCoef = 1.0 - std::exp (-1.0 / (0.010 * fs));
        relCoef  = 1.0 - std::exp (-1.0 / (0.150 * fs));
        xfeed.prepare (fs);
        reset();
        dirty = true;
    }
    void reset()
    {
        for (auto& ch : filters) for (auto& b : ch) b.reset();
        xfeed.reset();
        limGain = 1; gain = targetGain;
    }
    void setSettings (const Settings& s, bool levelMatch)
    {
        if (! dirty && s.headphone == cur.headphone && s.amount == cur.amount
            && s.bassDb == cur.bassDb && s.trebleDb == cur.trebleDb && levelMatch == curMatch)
            return;
        cur = s; curMatch = levelMatch; dirty = false;
        const auto st = stagesFor (s);
        for (int i = 0; i < kNumStages; ++i)
        {
            const auto c = makeCoefs (st[(size_t) i], sampleRate);
            filters[0][(size_t) i].c = c;
            filters[1][(size_t) i].c = c;
        }
        targetGain = std::pow (10.0, outputGainDb (s, levelMatch) / 20.0);
    }
    double getTargetGain() const { return targetGain; }

    // Processa en lloc. Retorna true si ha calgut limitar (pic > 0 dBFS).
    bool process (float* l, float* r, int n, float xfeedAmount, bool mono)
    {
        bool clipped = false;
        for (int i = 0; i < n; ++i)
        {
            float a = l[i], b = r ? r[i] : l[i];
            if (mono) { const float m = 0.5f * (a + b); a = b = m; }
            for (auto& f : filters[0]) a = f.process (a);
            for (auto& f : filters[1]) b = f.process (b);
            if (xfeedAmount > 0.001f) xfeed.process (a, b, xfeedAmount);
            gain += (targetGain - gain) * gainCoef; // suavitzat (~10 ms)
            a *= (float) gain; b *= (float) gain;
            // Limitador de seguretat (sostre −0,3 dBFS): només actua si la correcció
            // empenta un pic per damunt de 0 dBFS. Atac instantani, alliberament ~150 ms.
            const double p = std::max (std::abs (a), std::abs (b)) * limGain;
            if (p > kCeiling) { limGain *= kCeiling / p; clipped = true; }
            else limGain += (1.0 - limGain) * relCoef;
            a *= (float) limGain; b *= (float) limGain;
            l[i] = std::clamp (a, -1.f, 1.f);
            if (r) r[i] = std::clamp (b, -1.f, 1.f);
        }
        return clipped;
    }
private:
    static constexpr double kCeiling = 0.966; // −0,3 dBFS
    double sampleRate = 48000, targetGain = 1, gain = 1, limGain = 1;
    double gainCoef = 0.002, relCoef = 0.0001;
    Settings cur; bool curMatch = true, dirty = true;
    std::array<std::array<Biquad, kNumStages>, 2> filters {};
    Crossfeed xfeed;
};
} // namespace orella
