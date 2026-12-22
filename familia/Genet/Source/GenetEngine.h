// ChampinAudio Genet — motor (sense dependències de JUCE)
// Rider de veu amb "lookahead infinit" sense ARA:
//   - Cada vegada que la pista sona, Genet analitza l'entrada en frames de 10 ms
//     lligats a la posició del timeline (no guarda àudio, només descriptors).
//   - Un fil de fons calcula la corba de guany amb tota la presa a la vista
//     (passat i futur): rider, alens, porta de veu.
//   - Mentre sona, s'aplica la corba apresa; on encara no hi ha res après
//     s'usa un rider en temps real. Latència zero.
#pragma once
#include <atomic>
#include <vector>
#include <cmath>
#include <memory>
#include <thread>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <climits>

namespace genet
{
constexpr double kHopSec   = 0.01;           // 10 ms per frame
constexpr int    kMaxFrames = 100 * 60 * 90; // 90 minuts de timeline
constexpr float  kUnknown  = -1000.f;

enum Cls : uint8_t { cUnknown = 0, cSilence, cBreath, cSibilant, cVoice, cConsonant };
enum Mode : int    { mAuto = 0, mFreeze = 1, mWrite = 2, mRead = 3 };

//==============================================================================
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    static Biquad make (double sr, double f, double q, bool high)
    {
        Biquad b;
        f = std::min (f, sr * 0.45);
        const double w = 2.0 * M_PI * f / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        const double a0 = 1.0 + al;
        if (high) { b.b0 = (1 + c) / 2; b.b1 = -(1 + c); b.b2 = (1 + c) / 2; }
        else      { b.b0 = (1 - c) / 2; b.b1 =  (1 - c); b.b2 = (1 - c) / 2; }
        b.a1 = -2 * c; b.a2 = 1 - al;
        b.b0 /= a0; b.b1 /= a0; b.b2 /= a0; b.a1 /= a0; b.a2 /= a0;
        return b;
    }
    inline float process (float x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
    void copyCoeffs (const Biquad& o) { b0 = o.b0; b1 = o.b1; b2 = o.b2; a1 = o.a1; a2 = o.a2; }
};

inline float dbToLin (float db) noexcept { return std::pow (10.f, db / 20.f); }

//==============================================================================
// Paràmetres que llegeixen tant l'àudio com el fil de fons
struct Params
{
    std::atomic<float> targetDb { -20.f }, targetAuto { 1.f }, rangeDb { 9.f }, speedMs { 250.f },
                       breathDb { 8.f }, gateDb { 6.f }, sensDb { 8.f };
};

//==============================================================================
// Memòria de la presa: descriptors i corba per frame
struct Store
{
    std::unique_ptr<std::atomic<float>[]>   level { new std::atomic<float>[kMaxFrames] };
    std::unique_ptr<std::atomic<float>[]>   gain  { new std::atomic<float>[kMaxFrames] };
    std::unique_ptr<std::atomic<uint8_t>[]> hf    { new std::atomic<uint8_t>[kMaxFrames] };
    std::unique_ptr<std::atomic<uint8_t>[]> voi   { new std::atomic<uint8_t>[kMaxFrames] };
    std::unique_ptr<std::atomic<uint8_t>[]> cls   { new std::atomic<uint8_t>[kMaxFrames] };
    // retocs a mà (dB que se sumen a la corba apresa), independents de l'aprenentatge
    std::unique_ptr<std::atomic<float>[]>   edit  { new std::atomic<float>[kMaxFrames] };
    std::atomic<int> editMin { INT_MAX }, editMax { -1 };

    std::atomic<int> minF { INT_MAX }, maxF { -1 };
    std::atomic<bool> dirty { false };
    std::atomic<float> floorDb { -70.f }, voiceDb { -20.f };
    std::atomic<int> knownFrames { 0 }, voiceFrames { 0 };
    std::atomic<bool> hasStats { false };

    Store()
    {
        clearRange (0, kMaxFrames - 1);
        for (int i = 0; i < kMaxFrames; ++i) edit[i].store (0.f, std::memory_order_relaxed);
    }

    float getEdit (int i) const { return (i >= 0 && i < kMaxFrames) ? edit[i].load (std::memory_order_relaxed) : 0.f; }
    void setEdit (int i, float db)
    {
        if (i < 0 || i >= kMaxFrames) return;
        edit[i].store (db, std::memory_order_relaxed);
        if (db != 0.f)
        {
            if (i < editMin.load()) editMin.store (i);
            if (i > editMax.load()) editMax.store (i);
        }
    }
    void clearEdits()
    {
        const int lo = editMin.load(), hi = editMax.load();
        for (int i = std::max (0, lo); i <= std::min (hi, kMaxFrames - 1); ++i) edit[i].store (0.f, std::memory_order_relaxed);
        editMin = INT_MAX; editMax = -1;
    }
    bool hasEdits() const { return editMax.load() >= 0; }

    void clearRange (int a, int b)
    {
        a = std::max (a, 0); b = std::min (b, kMaxFrames - 1);
        for (int i = a; i <= b; ++i)
        {
            level[i].store (kUnknown, std::memory_order_relaxed);
            gain[i].store (kUnknown, std::memory_order_relaxed);
            hf[i].store (0, std::memory_order_relaxed);
            voi[i].store (0, std::memory_order_relaxed);
            cls[i].store (cUnknown, std::memory_order_relaxed);
        }
    }

    void clearAll()
    {
        const int lo = minF.load(), hi = maxF.load();
        if (hi >= lo) clearRange (lo, hi);
        minF = INT_MAX; maxF = -1; knownFrames = 0; voiceFrames = 0; hasStats = false;
        dirty = true;
    }

    void write (int i, float lv, float h, float v)
    {
        level[i].store (lv, std::memory_order_relaxed);
        hf[i].store ((uint8_t) std::clamp ((int) std::lround (h * 255.f), 0, 255), std::memory_order_relaxed);
        voi[i].store ((uint8_t) std::clamp ((int) std::lround (v * 255.f), 0, 255), std::memory_order_relaxed);
        if (i < minF.load (std::memory_order_relaxed)) minF.store (i);
        if (i > maxF.load (std::memory_order_relaxed)) maxF.store (i);
        dirty.store (true, std::memory_order_relaxed);
    }

    // Serialització compacta: [minF int32][n int32] i per frame: int16 nivell*100, u8 hf, u8 veu
    std::vector<uint8_t> serialize() const
    {
        std::vector<uint8_t> out;
        const int hi = maxF.load();
        const int lo = hi >= 0 ? minF.load() : 0;
        const int n = hi >= lo ? hi - lo + 1 : 0;
        out.resize (8 + (size_t) n * 4);
        std::memcpy (out.data(), &lo, 4); std::memcpy (out.data() + 4, &n, 4);
        uint8_t* p = out.data() + 8;
        for (int i = 0; i < n; ++i, p += 4)
        {
            const float lv = level[lo + i].load (std::memory_order_relaxed);
            const int16_t q = lv <= kUnknown + 1 ? (int16_t) INT16_MIN
                                                 : (int16_t) std::clamp ((int) std::lround (lv * 100.f), -32000, 32000);
            std::memcpy (p, &q, 2);
            p[2] = hf[lo + i].load (std::memory_order_relaxed);
            p[3] = voi[lo + i].load (std::memory_order_relaxed);
        }
        // secció de retocs: "EDT1" [lo][n] int16 dB*100
        const int elo = editMin.load(), ehi = editMax.load();
        if (ehi >= elo)
        {
            const int en = ehi - elo + 1;
            const size_t base = out.size();
            out.resize (base + 12 + (size_t) en * 2);
            std::memcpy (out.data() + base, "EDT1", 4);
            std::memcpy (out.data() + base + 4, &elo, 4); std::memcpy (out.data() + base + 8, &en, 4);
            uint8_t* q2 = out.data() + base + 12;
            for (int i = 0; i < en; ++i, q2 += 2)
            {
                const int16_t q = (int16_t) std::clamp ((int) std::lround (edit[elo + i].load() * 100.f), -6000, 6000);
                std::memcpy (q2, &q, 2);
            }
        }
        return out;
    }

    bool deserialize (const uint8_t* d, size_t size)
    {
        if (size < 8) return false;
        int lo, n; std::memcpy (&lo, d, 4); std::memcpy (&n, d + 4, 4);
        if (n < 0 || lo < 0 || (size_t) n * 4 + 8 > size || lo + n > kMaxFrames) return false;
        clearAll();
        const uint8_t* p = d + 8;
        for (int i = 0; i < n; ++i, p += 4)
        {
            int16_t q; std::memcpy (&q, p, 2);
            if (q == INT16_MIN) continue;
            write (lo + i, q / 100.f, p[2] / 255.f, p[3] / 255.f);
        }
        clearEdits();
        const size_t used = 8 + (size_t) n * 4;
        if (size >= used + 12 && std::memcmp (d + used, "EDT1", 4) == 0)
        {
            int elo, en; std::memcpy (&elo, d + used + 4, 4); std::memcpy (&en, d + used + 8, 4);
            if (elo >= 0 && en >= 0 && elo + en <= kMaxFrames && size >= used + 12 + (size_t) en * 2)
                for (int i = 0; i < en; ++i)
                {
                    int16_t q; std::memcpy (&q, d + used + 12 + (size_t) i * 2, 2);
                    if (q != 0) setEdit (elo + i, q / 100.f);
                }
        }
        dirty = true;
        return true;
    }
};

//==============================================================================
// Analitzador per frames (fil d'àudio)
struct Frame { int64_t idx; float level, hf, voi; bool onTimeline; };

class Analyzer
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        hop = std::max (1, (int) std::lround (sr * kHopSec));
        hpf = Biquad::make (sr, 80, 0.7071, true);
        hfA = Biquad::make (sr, 4500, 0.7071, true); hfB = hfA;
        lpA = Biquad::make (sr, 900, 0.7071, false); lpB = lpA;
        decim = std::max (1, (int) std::lround (sr / 8000.0));
        const double dsr = sr / decim;
        lagMin = std::max (2, (int) (dsr / 600.0));
        lagMax = std::min (kWin - 32, (int) (dsr / 65.0));
        reset();
    }

    void reset()
    {
        hpf.reset(); hfA.reset(); hfB.reset(); lpA.reset(); lpB.reset();
        cur = INT64_MIN; cnt = 0; sumF = sumH = 0; ringFill = 0; ringPos = 0; decCount = 0; lastT = INT64_MIN;
    }

    int getHop() const { return hop; }

    // Empenta una mostra (mono). t = posició al timeline (o comptador lliure si !onTimeline).
    // Torna true si s'ha completat un frame (a 'out').
    inline bool push (float x, int64_t t, bool onTimeline, Frame& out)
    {
        bool done = false;
        if (t != lastT + 1)
        {
            // salt al timeline: el frame en curs ja no és fiable
            cnt = 0; sumF = sumH = 0; ringFill = 0;
            cur = floorDiv (t, hop);
            curOnTimeline = onTimeline;
        }
        lastT = t;
        const int64_t f = floorDiv (t, hop);
        if (f != cur)
        {
            if (cnt >= (hop * 8) / 10) { finalize (out); done = true; }
            cur = f; cnt = 0; sumF = sumH = 0; curOnTimeline = onTimeline;
        }

        const float y = hpf.process (x);
        const float h = hfB.process (hfA.process (y));
        sumF += (double) y * y; sumH += (double) h * h; ++cnt;

        const float l = lpB.process (lpA.process (y));
        if (++decCount >= decim)
        {
            decCount = 0;
            ring[ringPos] = l; ringPos = (ringPos + 1) % kRing;
            ringFill = std::min (ringFill + 1, kRing);
        }
        return done;
    }

private:
    static int64_t floorDiv (int64_t a, int64_t b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

    void finalize (Frame& out)
    {
        out.idx = cur; out.onTimeline = curOnTimeline;
        const double ms = sumF / std::max (1, cnt);
        out.level = (float) (10.0 * std::log10 (ms + 1e-14));
        out.hf = (float) std::clamp (sumH / (sumF + 1e-20), 0.0, 1.0);
        out.voi = ringFill >= kWin ? voicing() : 0.f;
    }

    float voicing()
    {
        // autocorrelació normalitzada dels últims kWin punts (a ~8 kHz)
        float x[kWin];
        double mean = 0;
        for (int i = 0; i < kWin; ++i) { x[i] = ring[(ringPos - kWin + i + kRing) % kRing]; mean += x[i]; }
        mean /= kWin;
        double pre[kWin + 1]; pre[0] = 0;
        for (int i = 0; i < kWin; ++i) { x[i] -= (float) mean; pre[i + 1] = pre[i] + (double) x[i] * x[i]; }
        if (pre[kWin] < 1e-12) return 0.f;
        double best = 0;
        for (int L = lagMin; L <= lagMax; ++L)
        {
            double r = 0;
            const int N = kWin - L;
            for (int i = 0; i < N; ++i) r += (double) x[i] * x[i + L];
            const double e1 = pre[N], e2 = pre[kWin] - pre[L];
            const double nr = r / std::sqrt (e1 * e2 + 1e-20);
            if (nr > best) best = nr;
        }
        return (float) std::clamp (best, 0.0, 1.0);
    }

    static constexpr int kRing = 512, kWin = 288;
    double sr = 48000; int hop = 480, decim = 6, lagMin = 13, lagMax = 123;
    Biquad hpf, hfA, hfB, lpA, lpB;
    int64_t cur = INT64_MIN, lastT = INT64_MIN; int cnt = 0; bool curOnTimeline = false;
    double sumF = 0, sumH = 0;
    float ring[kRing] {}; int ringPos = 0, ringFill = 0, decCount = 0;
};

//==============================================================================
// Càlcul de la corba amb tota la presa a la vista (fil de fons)
class CurveBuilder
{
public:
    void build (Store& s, const Params& p)
    {
        const int lo = s.minF.load(), hi = s.maxF.load();
        if (hi < lo) { s.knownFrames = 0; s.hasStats = false; return; }
        const int n = hi - lo + 1;
        L.resize (n); H.resize (n); V.resize (n); C.resize (n); R.resize (n); T.resize (n);
        fw.resize (n); fp.resize (n);

        // 1) llegir + estadístiques
        int hist[130] = {}; int known = 0;
        for (int i = 0; i < n; ++i)
        {
            L[i] = s.level[lo + i].load (std::memory_order_relaxed);
            H[i] = s.hf[lo + i].load (std::memory_order_relaxed) / 255.f;
            V[i] = s.voi[lo + i].load (std::memory_order_relaxed) / 255.f;
            if (L[i] > -125.f) { hist[std::clamp ((int) (L[i] + 129.5f), 0, 129)]++; ++known; }
        }
        s.knownFrames = known;
        if (known < 20) { s.hasStats = false; for (int i = 0; i < n; ++i) s.gain[lo + i].store (kUnknown); return; }

        const float floorDb = std::max (percentile (hist, known, 0.05f), -100.f);
        int vh[130] = {}; int vc = 0;
        for (int i = 0; i < n; ++i)
            if (L[i] > -125.f && V[i] >= kVoiced && L[i] > floorDb + 12.f) { vh[std::clamp ((int) (L[i] + 129.5f), 0, 129)]++; ++vc; }
        const float voiceDb = vc > 10 ? percentile (vh, vc, 0.5f) : percentile (hist, known, 0.75f);
        s.floorDb = floorDb; s.voiceDb = voiceDb; s.voiceFrames = vc; s.hasStats = true;

        const float sens   = p.sensDb.load();
        const float target = p.targetAuto.load() > 0.5f ? voiceDb : p.targetDb.load();
        const float range  = p.rangeDb.load();
        const float gate   = p.gateDb.load(), breath = p.breathDb.load();
        const float gateTh = floorDb + sens;

        // 2) classificació
        for (int i = 0; i < n; ++i)
        {
            if (L[i] <= -125.f) { C[i] = cUnknown; continue; }
            if (L[i] < gateTh)                                   C[i] = cSilence;
            else if (V[i] >= kVoiced)                            C[i] = cVoice;
            else if (H[i] >= 0.35f && L[i] > voiceDb - 30.f)     C[i] = cSibilant;
            else if (L[i] < voiceDb - 9.f)                       C[i] = cBreath;
            else                                                 C[i] = cConsonant;
        }
        // un alè dura com a mínim 80 ms; si és més curt és consonant
        fixRuns (cBreath, 8, cConsonant);
        // silencis molt curts dins d'una paraula: no tanquem la porta
        fixShortSilences (6);

        // 3) nivell de veu suavitzat cap endavant i cap enrere (lookahead real)
        const double a = std::exp (-1.0 / std::max (1.0, p.speedMs.load() / (kHopSec * 1000.0)));
        double w = 0, pw = 0;
        for (int i = 0; i < n; ++i)
        {
            const bool use = C[i] == cVoice;
            w  = a * w  + (1 - a) * (use ? 1.0 : 0.0);
            pw = a * pw + (1 - a) * (use ? std::pow (10.0, L[i] / 10.0) : 0.0);
            fw[i] = w; fp[i] = pw;
        }
        w = 0; pw = 0;
        for (int i = n - 1; i >= 0; --i)
        {
            w  = a * w  + (1 - a) * fw[i];
            pw = a * pw + (1 - a) * fp[i];
            fw[i] = w; fp[i] = pw;
        }

        // 4) guany total: rider + alens + porta
        for (int i = 0; i < n; ++i)
        {
            float ride = 0.f;
            if (fw[i] > 1e-4)
                ride = std::clamp (target - (float) (10.0 * std::log10 (fp[i] / fw[i] + 1e-20)), -range, range);
            const bool speech = C[i] == cVoice || C[i] == cConsonant || C[i] == cSibilant;
            T[i] = speech ? ride : std::min (ride, 0.f);
            R[i] = C[i] == cSilence ? gate : (C[i] == cBreath ? breath : 0.f);
        }
        // la reducció es retira 20 ms abans i després de la veu (no talla atacs ni finals)
        erode (R, 2);
        for (int i = 0; i < n; ++i) T[i] -= R[i];

        // 5) suavitzat curt simètric (sense clics) i escriptura
        const float b = (float) std::exp (-1.0 / 1.6);
        float st = 0; bool on = false;
        for (int i = 0; i < n; ++i)
        {
            if (C[i] == cUnknown) { on = false; continue; }
            st = on ? b * st + (1 - b) * T[i] : T[i]; on = true; T[i] = st;
        }
        on = false;
        for (int i = n - 1; i >= 0; --i)
        {
            if (C[i] == cUnknown) { on = false; continue; }
            st = on ? b * st + (1 - b) * T[i] : T[i]; on = true; T[i] = st;
        }
        for (int i = 0; i < n; ++i)
        {
            s.cls[lo + i].store (C[i], std::memory_order_relaxed);
            s.gain[lo + i].store (C[i] == cUnknown ? kUnknown : T[i], std::memory_order_relaxed);
        }
    }

    static constexpr float kVoiced = 0.5f;

private:
    static float percentile (const int* h, int total, float q)
    {
        const int want = std::max (1, (int) (total * q));
        int acc = 0;
        for (int b = 0; b < 130; ++b) { acc += h[b]; if (acc >= want) return (float) b - 129.f; }
        return 0.f;
    }

    void fixRuns (uint8_t c, int minLen, uint8_t repl)
    {
        const int n = (int) C.size();
        for (int i = 0; i < n;)
        {
            if (C[i] != c) { ++i; continue; }
            int j = i; while (j < n && C[j] == c) ++j;
            if (j - i < minLen) for (int k = i; k < j; ++k) C[k] = repl;
            i = j;
        }
    }

    void fixShortSilences (int minLen)
    {
        const int n = (int) C.size();
        auto isSpeech = [] (uint8_t c) { return c == cVoice || c == cConsonant || c == cSibilant; };
        for (int i = 0; i < n;)
        {
            if (C[i] != cSilence) { ++i; continue; }
            int j = i; while (j < n && C[j] == cSilence) ++j;
            if (j - i < minLen && i > 0 && j < n && isSpeech (C[i - 1]) && isSpeech (C[j]))
                for (int k = i; k < j; ++k) C[k] = cConsonant;
            i = j;
        }
    }

    void erode (std::vector<float>& r, int rad)
    {
        const int n = (int) r.size();
        tmp.assign (r.begin(), r.end());
        for (int i = 0; i < n; ++i)
        {
            float m = tmp[i];
            for (int k = std::max (0, i - rad); k <= std::min (n - 1, i + rad); ++k) m = std::min (m, tmp[k]);
            r[i] = m;
        }
    }

    std::vector<float> L, H, V, R, T, tmp;
    std::vector<uint8_t> C;
    std::vector<double> fw, fp;
};

//==============================================================================
class Engine
{
public:
    Store store;
    Params params;

    // per a la interfície
    std::atomic<float> curGainDb { 0.f };
    std::atomic<int>   curFrame  { -1 };
    std::atomic<bool>  curLearned { false };
    std::atomic<bool>  playingNow { false };

    Engine() = default;
    ~Engine() { stopWorker(); }

    void startWorker()
    {
        if (worker.joinable()) return;
        running = true;
        worker = std::thread ([this]
        {
            float last[7] = {};
            while (running.load())
            {
                float now[7] = { params.targetDb.load(), params.targetAuto.load(), params.rangeDb.load(),
                                 params.speedMs.load(), params.breathDb.load(), params.gateDb.load(), params.sensDb.load() };
                const bool changed = std::memcmp (now, last, sizeof (now)) != 0;
                if (clearRequest.exchange (false)) store.clearAll();
                if (store.dirty.exchange (false) || changed)
                {
                    std::memcpy (last, now, sizeof (now));
                    builder.build (store, params);
                }
                for (int i = 0; i < 10 && running.load(); ++i)
                    std::this_thread::sleep_for (std::chrono::milliseconds (10));
            }
        });
    }

    void stopWorker()
    {
        running = false;
        if (worker.joinable()) worker.join();
    }

    void requestClear() { clearRequest = true; }

    // per als tests (sense fil)
    void rebuildNow() { store.dirty = false; builder.build (store, params); }

    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        an.prepare (sr);
        hop = an.getHop();
        mono.assign ((size_t) std::max (maxBlock, 64), 0.f);
        gDb = 0; rtInit = false; rtRed = 0; mm = 0; freeT = 0;
        envCoefA = (float) std::exp (-1.0 / (0.0005 * sr));
        envCoefR = (float) std::exp (-1.0 / (0.060 * sr));
        smooth   = (float) std::exp (-1.0 / (0.004 * sr));
        env = 0;
    }

    // ch: canals (in-place). timelineStart: posició en mostres. playing: transport en marxa.
    void process (float* const* ch, int nch, int n, int64_t timelineStart, bool playing, int mode, float readParamDb)
    {
        int off = 0;
        while (off < n)
        {
            const int m = std::min (n - off, (int) mono.size());
            processChunk (ch, nch, off, m, timelineStart + off, playing, mode, readParamDb);
            off += m;
        }
        playingNow = playing;
    }

private:
    void processChunk (float* const* ch, int nch, int off, int n, int64_t t0, bool playing, int mode, float readDb)
    {
        const float inv = 1.f / (float) std::max (1, nch);
        for (int i = 0; i < n; ++i)
        {
            float s = 0; for (int c = 0; c < nch; ++c) s += ch[c][off + i];
            mono[i] = s * inv;
        }
        const bool learn = playing && (mode == mAuto || mode == mWrite);
        const bool timeline = playing && t0 >= 0;
        int lastFrameShown = -1; bool learnedShown = false;

        for (int i = 0; i < n; ++i)
        {
            const int64_t t = timeline ? t0 + i : (freeT++ + ((int64_t) 1 << 40));
            Frame fr;
            if (an.push (mono[i], t, timeline, fr)) onFrame (fr, learn);

            // envolupant ràpida per obrir la porta a l'instant en temps real
            const float a = std::fabs (mono[i]);
            env = a > env ? envCoefA * env + (1 - envCoefA) * a : envCoefR * env + (1 - envCoefR) * a;

            float tgt;
            bool learned = false;
            if (mode == mRead) tgt = readDb;
            else
            {
                tgt = realtimeTarget();
                if (timeline)
                {
                    const int64_t f0 = t / hop;
                    if (f0 >= 0 && f0 + 1 < kMaxFrames)
                    {
                        const float g0 = store.gain[f0].load (std::memory_order_relaxed);
                        const float g1 = store.gain[f0 + 1].load (std::memory_order_relaxed);
                        if (g0 > kUnknown + 1 && g1 > kUnknown + 1)
                        {
                            const float fr2 = (float) (t - f0 * hop) / (float) hop;
                            tgt = g0 + (g1 - g0) * fr2; learned = true;
                        }
                    }
                    if (f0 >= 0 && f0 + 1 < kMaxFrames)
                    {
                        const float e0 = store.edit[f0].load (std::memory_order_relaxed);
                        const float e1 = store.edit[f0 + 1].load (std::memory_order_relaxed);
                        if (e0 != 0.f || e1 != 0.f)
                            tgt += e0 + (e1 - e0) * (float) (t - f0 * hop) / (float) hop;
                    }
                    lastFrameShown = (int) std::min<int64_t> (f0, INT_MAX);
                }
            }
            gDb = smooth * gDb + (1 - smooth) * tgt;
            const float g = dbToLin (gDb);
            for (int c = 0; c < nch; ++c) ch[c][off + i] *= g;
            learnedShown = learned;
        }
        curGainDb = gDb;
        curFrame = timeline ? lastFrameShown : -1;
        curLearned = learnedShown;
    }

    float realtimeTarget()
    {
        // obertura instantània: si hi ha senyal clar, sense reducció de porta/alè
        const float envDb = 20.f * std::log10 (env + 1e-9f);
        const float floorDb = store.hasStats ? store.floorDb.load() : rtFloor;
        const bool open = envDb > floorDb + params.sensDb.load() + 9.f;
        return rtBase - (open ? 0.f : rtRed);
    }

    void onFrame (const Frame& f, bool learn)
    {
        // 1) memòria al timeline
        if (learn && f.onTimeline && f.idx >= 0 && f.idx < kMaxFrames)
        {
            const int i = (int) f.idx;
            const float old = store.level[i].load (std::memory_order_relaxed);
            const float fl = store.hasStats ? store.floorDb.load() : rtFloor;
            if (old > kUnknown + 1)
            {
                if (std::max (old, f.level) > fl + 10.f && std::fabs (old - f.level) > 6.f) ++mm; else mm = 0;
                if (mm >= 6)
                {
                    // la presa ha canviat (editada o moguda): oblidem el que ve al davant
                    for (int k = i + 1; k <= std::min (i + 300, kMaxFrames - 1); ++k)
                    {
                        store.level[k].store (kUnknown, std::memory_order_relaxed);
                        store.gain[k].store (kUnknown, std::memory_order_relaxed);
                    }
                    mm = 0;
                }
            }
            store.write (i, f.level, f.hf, f.voi);
        }

        // 2) rider en temps real (quan no hi ha res après)
        if (! rtInit) { rtFloor = f.level; rtLev = f.level; rtInit = true; }
        if (f.level < rtFloor) rtFloor = 0.7f * rtFloor + 0.3f * f.level; else rtFloor += 0.02f;
        rtFloor = std::max (rtFloor, -100.f);
        const float floorDb = store.hasStats ? store.floorDb.load() : rtFloor;
        const float sens = params.sensDb.load();
        const bool voiced = f.voi >= CurveBuilder::kVoiced && f.level > floorDb + sens;
        const double a = std::exp (-1.0 / std::max (1.0, params.speedMs.load() / (kHopSec * 1000.0)));
        if (voiced)
        {
            rtLev = (float) (a * rtLev + (1 - a) * f.level);
            if (! rtVoiceInit) { rtVoice = f.level; rtVoiceInit = true; }
            rtVoice = 0.995f * rtVoice + 0.005f * f.level;
        }
        const float target = params.targetAuto.load() > 0.5f ? (store.hasStats ? store.voiceDb.load() : rtVoice)
                                                            : params.targetDb.load();
        const float range = params.rangeDb.load();
        const float ride = std::clamp (target - rtLev, -range, range);

        if (f.level < floorDb + sens)              { rtUnv = 0; rtBase = std::min (ride, 0.f); rtRed = params.gateDb.load(); }
        else if (! voiced && f.hf < 0.35f && f.level < rtLev - 9.f)
        {
            ++rtUnv;
            rtBase = std::min (ride, 0.f);
            rtRed = rtUnv >= 5 ? params.breathDb.load() : 0.f;
        }
        else { rtUnv = 0; rtBase = ride; rtRed = 0.f; }
    }

    Analyzer an;
    CurveBuilder builder;
    std::thread worker;
    std::atomic<bool> running { false }, clearRequest { false };

    double sr = 48000; int hop = 480;
    std::vector<float> mono;
    float gDb = 0, smooth = 0.99f, env = 0, envCoefA = 0.9f, envCoefR = 0.999f;
    int64_t freeT = 0; int mm = 0;
    bool rtInit = false, rtVoiceInit = false;
    float rtFloor = -70, rtLev = -20, rtVoice = -20, rtBase = 0, rtRed = 0; int rtUnv = 0;
};

//==============================================================================
// De-esser de banda partida (Linkwitz-Riley 4t ordre), detecció enllaçada
class DeEsser
{
public:
    void prepare (double sampleRate, int channels)
    {
        sr = sampleRate; nch = std::min (channels, 8);
        setFreq (freq, true);
        attack  = (float) std::exp (-1.0 / (0.0005 * sr));
        release = (float) std::exp (-1.0 / (0.060 * sr));
        grSmooth = (float) std::exp (-1.0 / (0.002 * sr));
        envF = envH = 0; gr = 0;
    }

    void setFreq (float f, bool force = false)
    {
        if (! force && std::fabs (f - freq) < 1.f) return;
        freq = f;
        const Biquad lp = Biquad::make (sr, f, 0.7071, false), hp = Biquad::make (sr, f, 0.7071, true);
        for (int c = 0; c < 8; ++c)
        {
            lp1[c].copyCoeffs (lp); lp2[c].copyCoeffs (lp);
            hp1[c].copyCoeffs (hp); hp2[c].copyCoeffs (hp);
            if (force) { lp1[c].reset(); lp2[c].reset(); hp1[c].reset(); hp2[c].reset(); }
        }
    }

    // amount 0..1
    void process (float* const* ch, int nc, int n, float amount)
    {
        nc = std::min (nc, nch);
        lastGr = 0;
        const float thr = -4.f - 12.f * amount;          // ràtio aguts/total (dB) on comença a actuar
        const float maxRed = 3.f + 15.f * amount;
        float lo[8], hi[8];
        for (int i = 0; i < n; ++i)
        {
            float pf = 0, ph = 0;
            for (int c = 0; c < nc; ++c)
            {
                const float x = ch[c][i];
                lo[c] = lp2[c].process (lp1[c].process (x));
                hi[c] = hp2[c].process (hp1[c].process (x));
                pf = std::max (pf, std::fabs (x)); ph = std::max (ph, std::fabs (hi[c]));
            }
            envF = pf > envF ? attack * envF + (1 - attack) * pf : release * envF + (1 - release) * pf;
            envH = ph > envH ? attack * envH + (1 - attack) * ph : release * envH + (1 - release) * ph;
            float want = 0;
            if (amount > 0.001f && envF > 0.001f)
            {
                const float r = 20.f * std::log10 ((envH + 1e-9f) / (envF + 1e-9f));
                want = std::clamp ((r - thr) * 2.f, 0.f, maxRed);
            }
            gr = grSmooth * gr + (1 - grSmooth) * want;
            const float g = dbToLin (-gr);
            for (int c = 0; c < nc; ++c) ch[c][i] = lo[c] + hi[c] * g;
            lastGr = std::max (lastGr, gr);
        }
    }

    float lastGr = 0;

private:
    double sr = 48000; int nch = 2; float freq = 6500;
    Biquad lp1[8], lp2[8], hp1[8], hp2[8];
    float attack = 0.9f, release = 0.999f, grSmooth = 0.99f, envF = 0, envH = 0, gr = 0;
};
} // namespace genet
