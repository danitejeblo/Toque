// Master Check — motor de analisis (C++ puro, sin JUCE, para poder testearlo aparte)
// Loudness segun ITU-R BS.1770-4 / EBU R128 (M, S, I, LRA), true peak 4x,
// balance tonal en tercios de octava, imagen estereo, compatibilidad mono,
// recortes, DC offset.
#pragma once
#include <vector>
#include <array>
#include <cmath>
#include <complex>
#include <algorithm>
#include <cstdint>
#include <string>

namespace mc
{
constexpr int kNumBands   = 31;   // 20 Hz .. 20 kHz en tercios de octava
constexpr int kNumMacro   = 7;
constexpr int kHistoryLen = 6000; // 10 minutos de short-term a 10 Hz
constexpr int kGonioLen   = 1024;
constexpr int kHistBins   = 800;  // -70 .. +10 LUFS en pasos de 0.1
constexpr double kHistMin = -70.0;
constexpr float kSilence  = -100.0f;

inline const char* bandLabel (int b)
{
    static const char* l[kNumBands] = { "20","25","31","40","50","63","80","100","125","160","200","250","315","400","500","630","800",
                                        "1k","1k2","1k6","2k","2k5","3k1","4k","5k","6k3","8k","10k","12k","16k","20k" };
    return l[b];
}
inline double bandCenter (int b) { return 1000.0 * std::pow (2.0, (b - 17) / 3.0); }

inline const char* macroName (int m)
{
    static const char* n[kNumMacro] = { "Sub", "Graves", "Med-graves", "Medios", "Med-agudos", "Presencia", "Aire" };
    return n[m];
}
inline const char* macroRange (int m)
{
    static const char* n[kNumMacro] = { "20-60", "60-200", "200-500", "500-2k", "2k-5k", "5k-10k", "10k-20k" };
    return n[m];
}
inline int macroOfBand (int b)
{
    static const double edges[kNumMacro + 1] = { 0, 60, 200, 500, 2000, 5000, 10000, 1e9 };
    const double f = bandCenter (b);
    for (int m = 0; m < kNumMacro; ++m)
        if (f >= edges[m] && f < edges[m + 1]) return m;
    return kNumMacro - 1;
}

inline double energyToLufs (double e) { return e > 1e-20 ? -0.691 + 10.0 * std::log10 (e) : -200.0; }
inline float toDb (double x) { return x > 1e-10 ? (float) (20.0 * std::log10 (x)) : kSilence; }

// Curva guia generica: caida de ~4.5 dB/oct en FFT (= -1.5 dB/oct en tercios de octava)
constexpr double kGuideSlopeBand = -1.5;

//==============================================================================
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline double process (double x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void clear() { z1 = z2 = 0; }

    void setHighpass (double fs, double f0, double q)
    {
        const double w = 2.0 * M_PI * f0 / fs, cw = std::cos (w), al = std::sin (w) / (2.0 * q);
        const double a0 = 1 + al;
        b0 = (1 + cw) / 2 / a0; b1 = -(1 + cw) / a0; b2 = b0;
        a1 = -2 * cw / a0; a2 = (1 - al) / a0;
    }

    void setLowpass (double fs, double f0, double q)
    {
        const double w = 2.0 * M_PI * f0 / fs, cw = std::cos (w), al = std::sin (w) / (2.0 * q);
        const double a0 = 1 + al;
        b0 = (1 - cw) / 2 / a0; b1 = (1 - cw) / a0; b2 = b0;
        a1 = -2 * cw / a0; a2 = (1 - al) / a0;
    }
};

// Pre-filtro K de BS.1770 para cualquier frecuencia de muestreo
inline void makeKWeighting (double fs, Biquad& shelf, Biquad& hp)
{
    {
        const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
        const double K = std::tan (M_PI * f0 / fs);
        const double Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
        const double a0 = 1.0 + K / Q + K * K;
        shelf.b0 = (Vh + Vb * K / Q + K * K) / a0;
        shelf.b1 = 2.0 * (K * K - Vh) / a0;
        shelf.b2 = (Vh - Vb * K / Q + K * K) / a0;
        shelf.a1 = 2.0 * (K * K - 1.0) / a0;
        shelf.a2 = (1.0 - K / Q + K * K) / a0;
    }
    {
        const double f0 = 38.13547087602444, Q = 0.5003270373238773;
        const double K = std::tan (M_PI * f0 / fs);
        const double a0 = 1.0 + K / Q + K * K;
        hp.b0 = 1.0; hp.b1 = -2.0; hp.b2 = 1.0;
        hp.a1 = 2.0 * (K * K - 1.0) / a0;
        hp.a2 = (1.0 - K / Q + K * K) / a0;
    }
}

//==============================================================================
// Detector de true peak: sobremuestreo 4x polifasico (FIR sinc con ventana Kaiser)
struct TruePeak
{
    static constexpr int P = 4, T = 16;
    std::array<float, P * T> h {};
    std::array<float, 2 * T> hist {};
    int pos = 0;

    static double bessI0 (double x)
    {
        double s = 1, t = 1;
        for (int k = 1; k < 30; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; }
        return s;
    }
    void design()
    {
        const int N = P * T;
        const double fc = 0.5 / P * 0.95, c = (N - 1) / 2.0, beta = 7.0;
        double sum = 0;
        for (int n = 0; n < N; ++n)
        {
            const double x = n - c;
            const double s = x == 0 ? 2 * fc : std::sin (2 * M_PI * fc * x) / (M_PI * x);
            const double r = 2.0 * n / (N - 1) - 1.0;
            const double w = bessI0 (beta * std::sqrt (std::max (0.0, 1 - r * r))) / bessI0 (beta);
            h[(size_t) n] = (float) (s * w);
            sum += s * w;
        }
        for (auto& v : h) v = (float) (v * P / sum);
        clear();
    }
    void clear() { hist.fill (0); pos = 0; }

    inline float process (float x)
    {
        hist[(size_t) pos] = hist[(size_t) (pos + T)] = x;
        const float* xp = hist.data() + pos + T;  // xp[-k] = x[n-k]
        float m = std::abs (x);
        for (int p = 0; p < P; ++p)
        {
            float y = 0;
            for (int k = 0; k < T; ++k) y += h[(size_t) (p + P * k)] * xp[-k];
            m = std::max (m, std::abs (y));
        }
        pos = (pos + 1) % T;
        return m;
    }
};

//==============================================================================
struct SimpleFFT
{
    int n = 0, logN = 0;
    std::vector<std::complex<float>> tw;
    std::vector<int> rev;

    void prepare (int size)
    {
        n = size; logN = 0;
        while ((1 << logN) < n) ++logN;
        tw.resize ((size_t) n / 2);
        for (int i = 0; i < n / 2; ++i) tw[(size_t) i] = std::polar (1.0f, (float) (-2.0 * M_PI * i / n));
        rev.resize ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            int r = 0;
            for (int b = 0; b < logN; ++b) if (i & (1 << b)) r |= 1 << (logN - 1 - b);
            rev[(size_t) i] = r;
        }
    }
    void perform (std::vector<std::complex<float>>& d) const
    {
        for (int i = 0; i < n; ++i) if (i < rev[(size_t) i]) std::swap (d[(size_t) i], d[(size_t) rev[(size_t) i]]);
        for (int len = 2; len <= n; len <<= 1)
        {
            const int half = len / 2, step = n / len;
            for (int i = 0; i < n; i += len)
                for (int j = 0; j < half; ++j)
                {
                    auto u = d[(size_t) (i + j)];
                    auto v = d[(size_t) (i + j + half)] * tw[(size_t) (j * step)];
                    d[(size_t) (i + j)] = u + v;
                    d[(size_t) (i + j + half)] = u - v;
                }
        }
    }
};

//==============================================================================
struct Results
{
    double sampleRate = 48000;
    double measuredSeconds = 0;

    // Loudness
    float momentary = kSilence, shortTerm = kSilence, integrated = kSilence, lra = 0;
    float maxMomentary = kSilence, maxShortTerm = kSilence;
    bool integratedValid = false;

    // Picos
    float truePeakMax = kSilence, samplePeakMax = kSilence;
    float truePeakLive[2] { kSilence, kSilence };
    float plr = 0;
    int clipEvents = 0;       // tramos planos (recorte duro) a cualquier nivel
    int overSamples = 0;      // muestras > 0 dBFS
    int truePeakOvers = 0;    // eventos > 0 dBTP
    float dcOffset[2] { 0, 0 };

    // Estereo
    float corrLive = 1, corrLong = 1, corrLowLong = 1, corrMin = 1;
    float fracNegative = 0;   // fraccion de ventanas de 400 ms con correlacion < 0
    float sideLowDb = kSilence; // energia Side / Mid por debajo de 150 Hz
    float widthOverall = 0;   // S / (M+S) en energia, 0..1

    // Espectro
    bool spectrumValid = false;
    float bandsDb[kNumBands] {};      // largo plazo, normalizado
    float liveBandsDb[kNumBands] {};  // en vivo, normalizado
    float widthMacro[kNumMacro] {};   // 0..1
    float monoLossMacro[kNumMacro] {};// dB (<= 0)
    float tiltPerOct = 0;             // pendiente en tercios de octava (dB/oct)

    // Historia por bloques de 100 ms (anillo: historyStart, historyCount)
    std::array<float, kHistoryLen> history {};   // short-term
    std::array<float, kHistoryLen> histMom {};   // momentary
    std::array<float, kHistoryLen> histTp {};    // true peak del bloque (dBTP)
    std::array<float, kHistoryLen> histCorr {};  // correlacion 400 ms (2 = sin dato)
    std::array<float, kHistoryLen> histSib {};   // energia 5-9.5 kHz relativa (dB)
    std::array<uint8_t, kHistoryLen> histFlags {}; // 1 recorte, 2 over > 0 dB, 4 corte/clic
    int historyCount = 0, historyStart = 0;
    double historyFirstTime = 0; // segundos del primer bloque guardado

    // Sibilancias / platos
    float sibMedian = kSilence, sibSpikeFrac = 0;
    int sibSpikes = 0, sibValidBlocks = 0;
    std::array<float, 8> sibTimes {}; int sibTimesCount = 0;

    // Momentos de los eventos (primeros 8)
    std::array<float, 8> clipTimes {}; int clipTimesCount = 0;
    std::array<float, 8> cutTimes {};  int cutTimesCount = 0;
    int clickEvents = 0, cutEvents = 0;

    // Inicio y final
    bool soundStarted = false, songEnded = false;
    float headSilence = 0, tailSilence = 0, endMomentary = kSilence;

    // Goniometro
    std::array<float, kGonioLen> gonioL {}, gonioR {};
};

struct Reference
{
    bool valid = false;
    std::string name;
    float bandsDb[kNumBands] {};
    float widthMacro[kNumMacro] {};
    float integrated = kSilence, lra = 0, truePeakMax = kSilence, plr = 0, corrLong = 1, tiltPerOct = 0;

    static Reference fromResults (const Results& r, const std::string& nm)
    {
        Reference ref;
        ref.valid = r.spectrumValid;
        ref.name = nm;
        std::copy (std::begin (r.bandsDb), std::end (r.bandsDb), ref.bandsDb);
        std::copy (std::begin (r.widthMacro), std::end (r.widthMacro), ref.widthMacro);
        ref.integrated = r.integrated; ref.lra = r.lra; ref.truePeakMax = r.truePeakMax;
        ref.plr = r.plr; ref.corrLong = r.corrLong; ref.tiltPerOct = r.tiltPerOct;
        return ref;
    }
};

inline Reference averageReferences (const std::vector<Reference>& refs, const std::string& name)
{
    Reference a;
    if (refs.empty()) return a;
    a.valid = true; a.name = name;
    a.integrated = a.lra = a.truePeakMax = a.plr = a.corrLong = a.tiltPerOct = 0;
    const float n = (float) refs.size();
    for (auto& r : refs)
    {
        for (int b = 0; b < kNumBands; ++b) a.bandsDb[b] += r.bandsDb[b] / n;
        for (int m = 0; m < kNumMacro; ++m) a.widthMacro[m] += r.widthMacro[m] / n;
        a.integrated += r.integrated / n; a.lra += r.lra / n; a.truePeakMax += r.truePeakMax / n;
        a.plr += r.plr / n; a.corrLong += r.corrLong / n; a.tiltPerOct += r.tiltPerOct / n;
    }
    return a;
}

// Normaliza potencias por banda a dB relativos a la media 100 Hz - 10 kHz
inline void normalizeBands (const double* P, float* out)
{
    double sum = 0; int cnt = 0;
    for (int b = 0; b < kNumBands; ++b)
    {
        out[b] = (float) (10.0 * std::log10 (std::max (P[b], 1e-30)));
        const double f = bandCenter (b);
        if (f >= 95 && f <= 10500) { sum += out[b]; ++cnt; }
    }
    const float mean = (float) (sum / std::max (1, cnt));
    for (int b = 0; b < kNumBands; ++b) out[b] = std::max (out[b] - mean, -60.0f);
}

inline float computeTilt (const float* db)
{
    double sx = 0, sy = 0, sxx = 0, sxy = 0; int n = 0;
    for (int b = 0; b < kNumBands; ++b)
    {
        const double f = bandCenter (b);
        if (f < 60 || f > 10500) continue;
        const double x = std::log2 (f / 1000.0), y = db[b];
        sx += x; sy += y; sxx += x * x; sxy += x * y; ++n;
    }
    const double d = n * sxx - sx * sx;
    return d != 0 ? (float) ((n * sxy - sx * sy) / d) : 0.0f;
}

inline void guideCurve (float* out)
{
    double P[kNumBands];
    for (int b = 0; b < kNumBands; ++b) P[b] = std::pow (10.0, kGuideSlopeBand * std::log2 (bandCenter (b) / 1000.0) / 10.0);
    normalizeBands (P, out);
}

//==============================================================================
class MasterAnalyzer
{
public:
    void prepare (double fs)
    {
        sr = fs;
        subBlockLen = std::max (1, (int) std::lround (fs / 10.0));
        for (int c = 0; c < 2; ++c)
        {
            makeKWeighting (fs, kShelf[c], kHp[c]);
            lp1[c].setLowpass (fs, 150.0, 0.70710678);
            lp2[c].setLowpass (fs, 150.0, 0.70710678);
            sibHp[c].setHighpass (fs, 5000.0, 0.70710678);
            tp[c].design();
        }
        sibLp.setLowpass (fs, std::min (9500.0, fs * 0.45), 0.70710678);
        fftSize = fs <= 50000 ? 16384 : (fs <= 100000 ? 32768 : 65536);
        hop = fftSize / 4;
        fft.prepare (fftSize);
        fftBuf.assign ((size_t) fftSize, {});
        ringL.assign ((size_t) fftSize, 0.0f);
        ringR.assign ((size_t) fftSize, 0.0f);
        window.resize ((size_t) fftSize);
        for (int i = 0; i < fftSize; ++i) window[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * M_PI * i / fftSize));

        binBand.assign ((size_t) fftSize / 2 + 1, -1);
        for (int b = 0; b < kNumBands; ++b)
        {
            const double lo = bandCenter (b) * std::pow (2.0, -1.0 / 6.0), hi = bandCenter (b) * std::pow (2.0, 1.0 / 6.0);
            bool any = false;
            for (int k = 1; k <= fftSize / 2; ++k)
            {
                const double f = k * fs / fftSize;
                if (f >= lo && f < hi && f < fs / 2) { binBand[(size_t) k] = b; any = true; }
            }
            if (! any)
            {
                const int k = std::clamp ((int) std::lround (bandCenter (b) * fftSize / fs), 1, fftSize / 2);
                if (k * fs / fftSize < fs / 2) binBand[(size_t) k] = b;
            }
        }
        liveAlpha = std::exp (-(hop / fs) / 0.6);
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c) { kShelf[c].clear(); kHp[c].clear(); lp1[c].clear(); lp2[c].clear(); tp[c].clear();
                                      clipRun[c] = 0; lastSample[c] = 0; dcSum[c] = 0; tpLive[c] = 0; overFlag[c] = false; }
        subPos = 0; subEnergy = 0; subCount = 0; subRingPos = 0; corrRingPos = 0;
        subRing.fill (0);
        for (auto& s : corrRing) s = {};
        cur = {};
        histI.fill ({}); histS.fill ({});
        totalSamples = 0;
        tpMax = 0; spMax = 0; tpOverFlag = false; tpLiveOut[0] = tpLiveOut[1] = 0; clipEvents = 0; overSamples = 0; tpOvers = 0;
        sLL = sRR = sLR = 0; lLL = lRR = lLR = 0; liveLL = liveRR = liveLR = 0;
        corrMin = 1; corrWindows = 0; corrNegWindows = 0;
        maxM = -200; maxS = -200; momentary = -200; shortTerm = -200;
        std::fill (std::begin (PM), std::end (PM), 0.0); std::fill (std::begin (PS), std::end (PS), 0.0);
        std::fill (std::begin (liveP), std::end (liveP), 0.0);
        spectrumFrames = 0; ringPos = 0; hopCount = 0; ringFilled = 0;
        history.fill (kSilence); histMom.fill (kSilence); histTp.fill (kSilence); histCorr.fill (2.0f); histSib.fill (kSilence); histFlags.fill (0);
        historyCount = 0; historyPos = 0; totalBlocks = 0;
        sibHp[0].clear(); sibHp[1].clear(); sibLp.clear(); sibE = midE = 0;
        blockTpMax = 0; blockFlags = 0; blockHasSound = false;
        firstSound = -1; lastSound = -1; quietRun = 0; pendingCut = false; pendingCutSample = 0; prevA = 0;
        clickEvents = cutEvents = 0; clipTimesCount = cutTimesCount = 0;
        lastSoundMom1 = lastSoundMom2 = -200;
        gonioPos = 0; gonioL.fill (0); gonioR.fill (0);
    }

    void process (const float* L, const float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float l = L[i], r = R ? R[i] : L[i];

            // K-weighting y energia
            const double kl = kHp[0].process (kShelf[0].process (l));
            const double kr = kHp[1].process (kShelf[1].process (r));
            subEnergy += kl * kl + kr * kr;

            // true peak / sample peak
            const float t0 = tp[0].process (l), t1 = tp[1].process (r);
            tpLive[0] = std::max (tpLive[0], t0); tpLive[1] = std::max (tpLive[1], t1);
            const float tpm = std::max (t0, t1);
            if (tpm > 1.0f) { if (! tpOverFlag) { ++tpOvers; tpOverFlag = true; } } else tpOverFlag = false;
            tpMax = std::max (tpMax, tpm);
            blockTpMax = std::max (blockTpMax, tpm);
            if (tpm > 1.0f) blockFlags |= 2;

            // eses / platos: energia 5-9.5 kHz del Mid
            {
                const double mid = 0.5 * ((double) l + (double) r);
                const double sb = sibLp.process (sibHp[1].process (sibHp[0].process (mid)));
                sibE += sb * sb; midE += mid * mid;
            }

            // silencios, cortes y clics
            {
                const float a = std::max (std::abs (l), std::abs (r));
                if (a > 0.001f)
                {
                    if (firstSound < 0) firstSound = (int64_t) totalSamples;
                    lastSound = (int64_t) totalSamples;
                    blockHasSound = true;
                }
                if (a < 0.0005f)
                {
                    if (prevA > 0.05f) { pendingCut = true; pendingCutSample = totalSamples; quietRun = 0; }
                    ++quietRun;
                    if (pendingCut && quietRun >= 10) { registerCut (pendingCutSample, false); pendingCut = false; }
                }
                else
                {
                    if (quietRun >= 10 && a > 0.05f) registerCut (totalSamples, true);
                    quietRun = 0; pendingCut = false;
                }
                prevA = a;
            }
            spMax = std::max (spMax, std::max (std::abs (l), std::abs (r)));

            // recortes: tramos planos de >= 4 muestras a nivel alto, y overs > 0 dBFS
            detectClip (0, l); detectClip (1, r);
            dcSum[0] += l; dcSum[1] += r;

            // estereo
            sLL += (double) l * l; sRR += (double) r * r; sLR += (double) l * r;
            const double ll = lp2[0].process (lp1[0].process (l)), lr = lp2[1].process (lp1[1].process (r));
            lLL += ll * ll; lRR += lr * lr; lLR += ll * lr;
            cur.ll += (double) l * l; cur.rr += (double) r * r; cur.lr += (double) l * r;

            // espectro
            ringL[(size_t) ringPos] = l; ringR[(size_t) ringPos] = r;
            ringPos = (ringPos + 1) % fftSize;
            ringFilled = std::min (ringFilled + 1, fftSize);
            if (++hopCount >= hop) { hopCount = 0; if (ringFilled == fftSize) analyseFrame(); }

            // goniometro (decimado x2)
            if ((totalSamples & 1) == 0)
            {
                gonioL[(size_t) gonioPos] = l; gonioR[(size_t) gonioPos] = r;
                gonioPos = (gonioPos + 1) % kGonioLen;
            }

            ++totalSamples;
            if (++subPos >= subBlockLen) finishSubBlock();
        }
    }

    void getResults (Results& out) const
    {
        out.sampleRate = sr;
        out.measuredSeconds = (double) totalSamples / sr;
        out.momentary = (float) std::max (momentary, (double) kSilence);
        out.shortTerm = (float) std::max (shortTerm, (double) kSilence);
        out.maxMomentary = (float) std::max (maxM, (double) kSilence);
        out.maxShortTerm = (float) std::max (maxS, (double) kSilence);

        double I = integratedLoudness();
        out.integratedValid = I > -70;
        out.integrated = out.integratedValid ? (float) I : kSilence;
        out.lra = (float) loudnessRange();

        out.truePeakMax = toDb (tpMax);
        out.samplePeakMax = toDb (spMax);
        out.truePeakLive[0] = toDb (tpLiveOut[0]);
        out.truePeakLive[1] = toDb (tpLiveOut[1]);
        out.plr = out.integratedValid ? out.truePeakMax - out.integrated : 0.0f;
        out.clipEvents = clipEvents;
        out.overSamples = overSamples;
        out.truePeakOvers = tpOvers;
        for (int c = 0; c < 2; ++c) out.dcOffset[c] = totalSamples > 0 ? (float) (dcSum[c] / (double) totalSamples) : 0.0f;

        auto corr = [] (double a, double b, double ab) { return (a > 1e-12 && b > 1e-12) ? (float) (ab / std::sqrt (a * b)) : 1.0f; };
        out.corrLive = corr (liveLL, liveRR, liveLR);
        out.corrLong = corr (sLL, sRR, sLR);
        out.corrLowLong = corr (lLL, lRR, lLR);
        out.corrMin = (float) corrMin;
        out.fracNegative = corrWindows > 0 ? (float) corrNegWindows / (float) corrWindows : 0.0f;
        {
            const double mLow = (lLL + lRR + 2 * lLR) / 4, sLow = (lLL + lRR - 2 * lLR) / 4;
            out.sideLowDb = (mLow > 1e-12) ? (float) (10 * std::log10 (std::max (sLow, 1e-20) / mLow)) : kSilence;
            const double m = (sLL + sRR + 2 * sLR) / 4, s = (sLL + sRR - 2 * sLR) / 4;
            out.widthOverall = (m + s) > 1e-12 ? (float) (s / (m + s)) : 0.0f;
        }

        out.spectrumValid = spectrumFrames > 0;
        if (out.spectrumValid)
        {
            double P[kNumBands];
            for (int b = 0; b < kNumBands; ++b) P[b] = PM[b] + PS[b];
            normalizeBands (P, out.bandsDb);
            out.tiltPerOct = computeTilt (out.bandsDb);
            for (int m = 0; m < kNumMacro; ++m)
            {
                double pm = 0, ps = 0;
                for (int b = 0; b < kNumBands; ++b) if (macroOfBand (b) == m) { pm += PM[b]; ps += PS[b]; }
                out.widthMacro[m] = (pm + ps) > 1e-30 ? (float) (ps / (pm + ps)) : 0.0f;
                out.monoLossMacro[m] = (pm + ps) > 1e-30 ? std::max (-40.0f, (float) (10 * std::log10 (std::max (pm, 1e-30) / (pm + ps)))) : 0.0f;
            }
        }
        normalizeBands (liveP, out.liveBandsDb);

        out.historyCount = historyCount;
        out.historyStart = (historyPos - historyCount + kHistoryLen) % kHistoryLen;
        out.historyFirstTime = (double) (totalBlocks - (uint64_t) historyCount) * subBlockLen / sr;
        out.history = history; out.histMom = histMom; out.histTp = histTp; out.histCorr = histCorr;
        out.histSib = histSib; out.histFlags = histFlags;

        // eses / platos: picos de agudos 6 dB por encima de la mediana del tema
        {
            std::vector<float> v;
            v.reserve ((size_t) historyCount);
            for (int i = 0; i < historyCount; ++i)
            {
                const float x = histSib[(size_t) ((out.historyStart + i) % kHistoryLen)];
                if (x > kSilence + 1) v.push_back (x);
            }
            out.sibValidBlocks = (int) v.size();
            out.sibSpikes = 0; out.sibTimesCount = 0; out.sibSpikeFrac = 0;
            if (v.size() >= 50)
            {
                std::nth_element (v.begin(), v.begin() + (long) v.size() / 2, v.end());
                const float med = v[v.size() / 2];
                out.sibMedian = med;
                struct Ev { float t, excess; };
                std::vector<Ev> evs;
                int spikeBlocks = 0; bool in = false;
                for (int i = 0; i < historyCount; ++i)
                {
                    const float x = histSib[(size_t) ((out.historyStart + i) % kHistoryLen)];
                    const bool spike = x > kSilence + 1 && x > med + 6.0f;
                    if (spike)
                    {
                        ++spikeBlocks;
                        const float t = (float) (out.historyFirstTime + i * 0.1);
                        if (! in) evs.push_back ({ t, x - med });
                        else evs.back().excess = std::max (evs.back().excess, x - med);
                    }
                    in = spike;
                }
                out.sibSpikes = (int) evs.size();
                out.sibSpikeFrac = (float) spikeBlocks / (float) v.size();
                std::sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b) { return a.excess > b.excess; });
                std::vector<float> ts;
                for (auto& e : evs)
                {
                    bool near = false;
                    for (float t : ts) if (std::abs (t - e.t) < 3.0f) near = true;
                    if (! near) ts.push_back (e.t);
                    if (ts.size() == 8) break;
                }
                std::sort (ts.begin(), ts.end());
                for (float t : ts) out.sibTimes[(size_t) out.sibTimesCount++] = t;
            }
        }

        out.clipTimes = clipTimes; out.clipTimesCount = clipTimesCount;
        out.cutTimes = cutTimes; out.cutTimesCount = cutTimesCount;
        out.clickEvents = clickEvents; out.cutEvents = cutEvents;

        out.soundStarted = firstSound >= 0;
        out.headSilence = (float) ((firstSound >= 0 ? (double) firstSound : (double) totalSamples) / sr);
        out.tailSilence = lastSound >= 0 ? (float) ((double) (totalSamples - 1 - (uint64_t) lastSound) / sr) : 0.0f;
        out.songEnded = out.soundStarted && out.tailSilence >= 1.0f;
        out.endMomentary = (float) std::max ({ lastSoundMom1, lastSoundMom2, (double) kSilence });
        for (int i = 0; i < kGonioLen; ++i)
        {
            const int k = (gonioPos + i) % kGonioLen;
            out.gonioL[(size_t) i] = gonioL[(size_t) k];
            out.gonioR[(size_t) i] = gonioR[(size_t) k];
        }
    }

    double getSampleRate() const { return sr; }

private:
    struct HistBin { uint32_t count = 0; double energy = 0; };
    struct CorrSums { double ll = 0, rr = 0, lr = 0; };

    void registerCut (uint64_t sample, bool isClick)
    {
        if (isClick) ++clickEvents; else ++cutEvents;
        blockFlags |= 4;
        const float t = (float) (sample / sr);
        if (cutTimesCount < 8 && (cutTimesCount == 0 || t - cutTimes[(size_t) cutTimesCount - 1] > 0.5f))
            cutTimes[(size_t) cutTimesCount++] = t;
    }

    void detectClip (int c, float x)
    {
        const float a = std::abs (x);
        if (a > 1.0001f)
        {
            ++overSamples;
            blockFlags |= 2;
            if (! overFlag[c]) overFlag[c] = true;
        }
        else overFlag[c] = false;

        if (a > 0.3f && std::abs (x - lastSample[c]) < 2e-7f)
        {
            if (++clipRun[c] == 3) // 4 muestras identicas seguidas
            {
                ++clipEvents;
                blockFlags |= 1;
                const float t = (float) (totalSamples / sr);
                if (clipTimesCount < 8 && (clipTimesCount == 0 || t - clipTimes[(size_t) clipTimesCount - 1] > 1.0f))
                    clipTimes[(size_t) clipTimesCount++] = t;
            }
        }
        else clipRun[c] = 0;
        lastSample[c] = x;
    }

    static void histAdd (std::array<HistBin, kHistBins>& h, double e)
    {
        const double l = energyToLufs (e);
        if (l < kHistMin) return;
        const int i = std::clamp ((int) ((l - kHistMin) * 10.0), 0, kHistBins - 1);
        h[(size_t) i].count++;
        h[(size_t) i].energy += e;
    }
    static double binCenter (int i) { return kHistMin + (i + 0.5) * 0.1; }

    double integratedLoudness() const
    {
        double E = 0; uint64_t N = 0;
        for (auto& b : histI) { E += b.energy; N += b.count; }
        if (N == 0) return -200;
        const double gate = energyToLufs (E / (double) N) - 10.0;
        E = 0; N = 0;
        for (int i = 0; i < kHistBins; ++i)
            if (binCenter (i) >= gate) { E += histI[(size_t) i].energy; N += histI[(size_t) i].count; }
        return N ? energyToLufs (E / (double) N) : -200;
    }

    double loudnessRange() const
    {
        double E = 0; uint64_t N = 0;
        for (auto& b : histS) { E += b.energy; N += b.count; }
        if (N < 2) return 0;
        const double gate = energyToLufs (E / (double) N) - 20.0;
        uint64_t total = 0;
        for (int i = 0; i < kHistBins; ++i) if (binCenter (i) >= gate) total += histS[(size_t) i].count;
        if (total < 2) return 0;
        auto percentile = [&] (double p)
        {
            const double target = p * (double) (total - 1);
            uint64_t acc = 0;
            for (int i = 0; i < kHistBins; ++i)
            {
                if (binCenter (i) < gate) continue;
                acc += histS[(size_t) i].count;
                if ((double) acc > target) return binCenter (i);
            }
            return binCenter (kHistBins - 1);
        };
        return std::max (0.0, percentile (0.95) - percentile (0.10));
    }

    void finishSubBlock()
    {
        // energia media por canal (suma de canales con peso 1)
        subRing[(size_t) subRingPos] = subEnergy / (double) subPos;
        corrRing[(size_t) corrRingPos] = cur;
        corrRingPos = (corrRingPos + 1) % 4;
        subRingPos = (subRingPos + 1) % 30;
        subCount = std::min (subCount + 1, 30);
        subEnergy = 0; subPos = 0;

        float blockCorr = 2.0f;
        auto meanLast = [&] (int k)
        {
            double s = 0;
            for (int j = 1; j <= k; ++j) s += subRing[(size_t) ((subRingPos - j + 30) % 30)];
            return s / k;
        };
        if (subCount >= 4)
        {
            const double e = meanLast (4);
            momentary = energyToLufs (e);
            maxM = std::max (maxM, momentary);
            histAdd (histI, e);

            // correlacion en ventana de 400 ms (solo si hay senal)
            CorrSums w;
            for (auto& s : corrRing) { w.ll += s.ll; w.rr += s.rr; w.lr += s.lr; }
            if (momentary > -40 && w.ll > 1e-9 && w.rr > 1e-9)
            {
                const double c = w.lr / std::sqrt (w.ll * w.rr);
                blockCorr = (float) c;
                corrMin = std::min (corrMin, c);
                ++corrWindows;
                if (c < 0) ++corrNegWindows;
            }
        }
        if (subCount >= 30)
        {
            const double e = meanLast (30);
            shortTerm = energyToLufs (e);
            maxS = std::max (maxS, shortTerm);
            histAdd (histS, e);
        }
        // historia (short-term, o momentary mientras no hay 3 s)
        history[(size_t) historyPos] = (float) std::max (subCount >= 30 ? shortTerm : momentary, (double) kSilence);
        histMom[(size_t) historyPos] = subCount >= 4 ? (float) std::max (momentary, (double) kSilence) : kSilence;
        histTp[(size_t) historyPos] = toDb (blockTpMax);
        histCorr[(size_t) historyPos] = blockCorr;
        histSib[(size_t) historyPos] = (subCount >= 4 && momentary > -35 && midE > 1e-12 && sibE > 1e-20)
                                           ? (float) (10.0 * std::log10 (sibE / midE)) : kSilence;
        histFlags[(size_t) historyPos] = blockFlags;
        if (blockHasSound && subCount >= 4) { lastSoundMom2 = lastSoundMom1; lastSoundMom1 = momentary; }
        sibE = midE = 0; blockTpMax = 0; blockFlags = 0; blockHasSound = false;
        ++totalBlocks;
        historyPos = (historyPos + 1) % kHistoryLen;
        historyCount = std::min (historyCount + 1, kHistoryLen);

        // correlacion en vivo (suavizado ~300 ms)
        liveLL = 0.7 * liveLL + cur.ll; liveRR = 0.7 * liveRR + cur.rr; liveLR = 0.7 * liveLR + cur.lr;
        cur = {};

        tpLiveOut[0] = tpLive[0]; tpLiveOut[1] = tpLive[1];
        tpLive[0] = tpLive[1] = 0;
    }

    void analyseFrame()
    {
        double frameEnergy = 0;
        for (int i = 0; i < fftSize; ++i)
        {
            const int k = (ringPos + i) % fftSize;
            const float w = window[(size_t) i];
            fftBuf[(size_t) i] = { ringL[(size_t) k] * w, ringR[(size_t) k] * w };
            frameEnergy += (double) (ringL[(size_t) k] * ringL[(size_t) k] + ringR[(size_t) k] * ringR[(size_t) k]) * w * w;
        }
        fft.perform (fftBuf);

        double fm[kNumBands] {}, fs_[kNumBands] {};
        for (int k = 1; k <= fftSize / 2; ++k)
        {
            const int b = binBand[(size_t) k];
            if (b < 0) continue;
            const auto Z = fftBuf[(size_t) k], Zc = std::conj (fftBuf[(size_t) ((fftSize - k) % fftSize)]);
            const auto Lk = (Z + Zc) * 0.5f;
            const auto Rk = (Z - Zc) * std::complex<float> (0.0f, -0.5f);
            const auto M = (Lk + Rk) * 0.5f, S = (Lk - Rk) * 0.5f;
            fm[b] += std::norm (M);
            fs_[b] += std::norm (S);
        }
        const double meanSq = frameEnergy / (fftSize * 0.375 * 2); // ventana Hann: media w^2 = 0.375
        if (meanSq > 1e-6) // > -60 dBFS: solo se acumula musica, no silencio
        {
            for (int b = 0; b < kNumBands; ++b) { PM[b] += fm[b]; PS[b] += fs_[b]; }
            ++spectrumFrames;
        }
        for (int b = 0; b < kNumBands; ++b) liveP[b] = liveAlpha * liveP[b] + (1 - liveAlpha) * (fm[b] + fs_[b]);
    }

    double sr = 48000;
    int subBlockLen = 4800, subPos = 0, subCount = 0, subRingPos = 0, corrRingPos = 0;
    double subEnergy = 0;
    std::array<double, 30> subRing {};
    std::array<CorrSums, 4> corrRing {};
    CorrSums cur;

    Biquad kShelf[2], kHp[2], lp1[2], lp2[2];
    TruePeak tp[2];
    std::array<HistBin, kHistBins> histI {}, histS {};

    uint64_t totalSamples = 0;
    float tpMax = 0, spMax = 0, tpLive[2] {}, tpLiveOut[2] {};
    bool tpOverFlag = false, overFlag[2] {};
    int clipEvents = 0, overSamples = 0, tpOvers = 0, clipRun[2] {};
    float lastSample[2] {};
    double dcSum[2] {};

    double sLL = 0, sRR = 0, sLR = 0, lLL = 0, lRR = 0, lLR = 0, liveLL = 0, liveRR = 0, liveLR = 0;
    double corrMin = 1; int corrWindows = 0, corrNegWindows = 0;
    double momentary = -200, shortTerm = -200, maxM = -200, maxS = -200;

    int fftSize = 16384, hop = 4096, ringPos = 0, hopCount = 0, ringFilled = 0;
    SimpleFFT fft;
    std::vector<std::complex<float>> fftBuf;
    std::vector<float> ringL, ringR, window;
    std::vector<int> binBand;
    double PM[kNumBands] {}, PS[kNumBands] {}, liveP[kNumBands] {};
    double liveAlpha = 0.9;
    int spectrumFrames = 0;

    std::array<float, kHistoryLen> history {}, histMom {}, histTp {}, histCorr {}, histSib {};
    std::array<uint8_t, kHistoryLen> histFlags {};
    int historyCount = 0, historyPos = 0;
    uint64_t totalBlocks = 0;

    Biquad sibHp[2], sibLp;
    double sibE = 0, midE = 0;
    float blockTpMax = 0;
    uint8_t blockFlags = 0;
    bool blockHasSound = false;
    int64_t firstSound = -1, lastSound = -1;
    int quietRun = 0;
    bool pendingCut = false;
    uint64_t pendingCutSample = 0;
    float prevA = 0;
    int clickEvents = 0, cutEvents = 0;
    std::array<float, 8> clipTimes {}, cutTimes {};
    int clipTimesCount = 0, cutTimesCount = 0;
    double lastSoundMom1 = -200, lastSoundMom2 = -200;
    std::array<float, kGonioLen> gonioL {}, gonioR {};
    int gonioPos = 0;
};
} // namespace mc
