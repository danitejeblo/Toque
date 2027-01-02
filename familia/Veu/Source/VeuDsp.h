// Veu 2.0 — motor de la cadena de veu (C++17 pur, sense JUCE, per poder-lo provar sol)
#pragma once
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>
#include <cstring>
#include <atomic>

namespace veu {

constexpr float kPi = 3.14159265358979f;
inline float dbToLin (float d) { return std::pow (10.0f, d * 0.05f); }
inline float linToDb (float l) { return 20.0f * std::log10 (std::max (l, 1.0e-9f)); }
inline float clampf (float v, float a, float b) { return std::min (b, std::max (a, v)); }
inline float coefMs (float ms, float sr) { return ms <= 0.0f ? 0.0f : std::exp (-1.0f / (0.001f * ms * sr)); }

// ---------------------------------------------------------------- biquad (RBJ)
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline float process (float x) { float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
    void set (float nb0, float nb1, float nb2, float na0, float na1, float na2)
    { b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0; }
    void hp (float f, float q, float sr) { float w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q); set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
    void lp (float f, float q, float sr) { float w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q); set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
    void bp (float f, float q, float sr) { float w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q); set (al, 0, -al, 1 + al, -2 * c, 1 - al); }
    void peak (float f, float q, float g, float sr)
    { float A = std::pow (10.0f, g / 40), w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
      set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); }
    void lowShelf (float f, float g, float sr)
    { float A = std::pow (10.0f, g / 40), w = 2 * kPi * f / sr, c = std::cos (w), s = std::sin (w), al = s / 2 * std::sqrt (2.0f), sq = 2 * std::sqrt (A) * al;
      set (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq), (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq); }
    void highShelf (float f, float g, float sr)
    { float A = std::pow (10.0f, g / 40), w = 2 * kPi * f / sr, c = std::cos (w), s = std::sin (w), al = s / 2 * std::sqrt (2.0f), sq = 2 * std::sqrt (A) * al;
      set (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq), (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq); }
};

struct OnePole { float a = 0, z = 0; void lp (float f, float sr) { a = std::exp (-2 * kPi * f / sr); } inline float process (float x) { z = x + a * (z - x); return z; } void reset() { z = 0; } };

// ---------------------------------------------------------------- delay line
struct DelayLine
{
    std::vector<float> buf; int w = 0, mask = 0;
    void prepare (int maxSamples) { int n = 1; while (n < maxSamples + 4) n <<= 1; buf.assign ((size_t) n, 0.0f); mask = n - 1; w = 0; }
    inline void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    inline float read (float d) const   // d en mostres (>=1), interpolació cúbica
    { float rp = (float) w - d; int i = (int) std::floor (rp); float f = rp - (float) i;
      float y0 = buf[(size_t) ((i - 1) & mask)], y1 = buf[(size_t) (i & mask)], y2 = buf[(size_t) ((i + 1) & mask)], y3 = buf[(size_t) ((i + 2) & mask)];
      float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
      return ((c3 * f + c2) * f + c1) * f + y1; }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
};

// ---------------------------------------------------------------- paràmetres
struct Params
{
    // Entrada
    float inGain = 0;  bool phase = false;
    // Neteja
    bool clOn = true; float hpf = 80; int slope = 0;           // 0 = 12 dB/oct, 1 = 24
    float gateThr = -80; float gateRange = 12; float gateRel = 120; // -80 = apagada
    float cut1F = 300, cut1G = 0, cut1Q = 1.2f, cut2F = 2500, cut2G = 0, cut2Q = 2.0f;
    // Rider (nou a la 2.0)
    bool rideOn = false; float rideTarget = -20; float rideRange = 6; float rideSpeed = 0.5f;
    // De-esser
    bool dsOn = true; float dsFreq = 5500; float dsThr = -10; float dsRange = 8; int dsMode = 0; bool dsListen = false;
    // Suau (supressor de ressonàncies)
    bool suOn = false; float suDepth = 0.4f, suSharp = 0.5f, suSel = 0.5f, suLow = 200, suHigh = 6000, suAtt = 5, suRel = 80, suMix = 1; bool suDelta = false;
    // FET
    bool fetOn = true; float fetThr = -18, fetRatio = 4, fetAtt = 0.3f, fetRel = 80, fetMakeup = 0, fetColor = 0.2f, fetMix = 1; bool fetAuto = true;
    // Opto
    bool optoOn = true; float optoAmt = 0.35f, optoGain = 0, optoMix = 1; bool optoAuto = true, optoLimit = false;
    int compOrder = 0; // 0 = FET → Opto, 1 = Opto → FET
    // Saturació
    bool satOn = false; int satMode = 0; float satDrive = 4, satTone = 0, satMix = 1;
    // Color (EQ)
    bool eqOn = true; float eqLf = 120, eqLg = 0, eqBf = 400, eqBq = 1, eqBg = 0, eqPf = 3500, eqPq = 1, eqPg = 0, eqAf = 12000, eqAg = 0, eqLpf = 20000;
    // Doblador
    bool dblOn = false; float dblAmt = 0.3f, dblDet = 8, dblDly = 18, dblWidth = 0.8f;
    // Eco
    bool dlyOn = false; int dlyMode = 1; float dlyTime = 250; int dlySync = 0; float dlyFb = 0.25f, dlyHp = 300, dlyLp = 6000, dlyDuck = 0.5f, dlyRev = 0.2f, dlyLevel = 0.2f;
    // Espai
    bool rvOn = false; int rvType = 0; float rvSize = 0.5f, rvDecay = 1.6f, rvPre = 20, rvDamp = 0.5f, rvLowcut = 200, rvWidth = 1, rvMod = 0.3f, rvDuck = 0.3f, rvLevel = 0.18f;
    // Sortida
    float outGain = 0, outMix = 1; bool outLim = true; float outCeil = -1;
};

// ---------------------------------------------------------------- mòduls
struct Gate
{
    float env = 0, g = 1, hold = 0, sr = 48000;
    void prepare (float s) { sr = s; env = 0; g = 1; hold = 0; }
    inline float process (float det, float thr, float range, float relMs)
    {
        if (thr <= -79.5f) return 1.0f;
        float a = std::abs (det); env = a > env ? a : env * 0.9995f;
        float lvl = linToDb (env);
        float target;
        if (lvl > thr) { target = 1; hold = 0.03f * sr; }
        else if (hold > 0) { hold -= 1; target = 1; }
        else target = dbToLin (-range);
        float c = target > g ? coefMs (0.5f, sr) : coefMs (relMs, sr);
        g = target + c * (g - target);
        return g;
    }
};

// De-esser relatiu: compara l'energia de les esses (5 ms) amb el nivell de la veu dels últims 300 ms.
// dsThr = quant per sota de la veu pot arribar una essa abans d'actuar (dB, p. ex. -10)
struct DeEsser
{
    Biquad lrLo[2][2], lrHi[2][2], detHi[2], detLo[2]; float hiMs = 0, voiceMs = 1e-6f, sr = 48000, red = 0, gs = 1;
    void prepare (float s) { sr = s; hiMs = 0; voiceMs = 1e-6f; red = 0; gs = 1; for (int c = 0; c < 2; ++c) for (int k = 0; k < 2; ++k) { lrLo[c][k].reset(); lrHi[c][k].reset(); } for (int k = 0; k < 2; ++k) { detHi[k].reset(); detLo[k].reset(); } }
    void process (float* L, float* R, int n, const Params& p)
    {
        // crossover Linkwitz-Riley de 4t ordre: les dues bandes sumen pla, i atenuar l'alta l'atenua de debò
        for (int c = 0; c < 2; ++c) for (int k = 0; k < 2; ++k) { lrLo[c][k].lp (p.dsFreq, 0.707f, sr); lrHi[c][k].hp (p.dsFreq, 0.707f, sr); }
        // detecció separada i més pronunciada: esses = >freq (4t ordre), veu = <0,7·freq (4t ordre)
        for (int k = 0; k < 2; ++k) { detHi[k].hp (p.dsFreq, 0.707f, sr); detLo[k].lp (0.7f * p.dsFreq, 0.707f, sr); }
        float ch = coefMs (5, sr), cv = coefMs (300, sr), ca = coefMs (0.5f, sr), cr = coefMs (40, sr);
        for (int i = 0; i < n; ++i)
        {
            float hi0 = lrHi[0][1].process (lrHi[0][0].process (L[i])), hi1 = lrHi[1][1].process (lrHi[1][0].process (R[i]));
            float lo0 = lrLo[0][1].process (lrLo[0][0].process (L[i])), lo1 = lrLo[1][1].process (lrLo[1][0].process (R[i]));
            float m = 0.5f * (L[i] + R[i]);
            float dh = detHi[1].process (detHi[0].process (m)), dl = detLo[1].process (detLo[0].process (m));
            float h2 = dh * dh, v2 = dl * dl;
            hiMs = h2 + ch * (hiMs - h2);
            voiceMs = v2 + cv * (voiceMs - v2);
            float over = 10 * std::log10 ((hiMs + 1e-12f) / (voiceMs + 1e-12f)) - p.dsThr;
            if (voiceMs < 1e-7f) over = 0;                       // silenci: no hi ha res a comparar
            float target = dbToLin (-(over > 0 ? std::min (p.dsRange, over) : 0.0f));
            gs = target < gs ? target + ca * (gs - target) : target + cr * (gs - target);
            red = -linToDb (gs);
            if (p.dsListen) { L[i] = hi0; R[i] = hi1; continue; }
            if (p.dsMode == 0) { L[i] = lo0 + hi0 * gs; R[i] = lo1 + hi1 * gs; }
            else { L[i] *= gs; R[i] *= gs; }
        }
    }
};

// Suau: sis bandes dinàmiques. Cada banda es compara amb les veïnes; si sobresurt, s'atenua.
struct Suau
{
    static constexpr int K = 10;
    Biquad det[K], cut[2][K]; float env[K] {}, gain[K] {}, sr = 48000;
    void prepare (float s) { sr = s; for (int k = 0; k < K; ++k) { env[k] = 1e-6f; gain[k] = 0; det[k].reset(); cut[0][k].reset(); cut[1][k].reset(); } }
    float freq (int k, const Params& p) const { float lo = std::log (p.suLow), hi = std::log (std::max (p.suLow * 1.5f, p.suHigh)); return std::exp (lo + (hi - lo) * (float) k / (K - 1)); }
    void process (float* L, float* R, int n, const Params& p)
    {
        float q = 1.0f + 5.0f * p.suSharp;
        for (int k = 0; k < K; ++k) det[k].bp (freq (k, p), q, sr);
        float ca = coefMs (p.suAtt, sr), cr = coefMs (p.suRel, sr);
        const int blk = 32;
        for (int s = 0; s < n; s += blk)
        {
            int m = std::min (blk, n - s);
            float pk[K] {};
            for (int i = 0; i < m; ++i)
            { float x = 0.5f * (L[s + i] + R[s + i]);
              for (int k = 0; k < K; ++k) { float y = std::abs (det[k].process (x)); pk[k] = std::max (pk[k], y); } }
            float d[K];
            for (int k = 0; k < K; ++k) { float c = pk[k] > env[k] ? ca : cr; c = std::pow (c, (float) m); env[k] = pk[k] + c * (env[k] - pk[k]); d[k] = linToDb (env[k]); }
            for (int k = 0; k < K; ++k)
            {
                float acc = 0; int c = 0;
                for (int j : { k - 2, k + 2 }) if (j >= 0 && j < K) { acc += d[j]; ++c; }
                float ref = acc / (float) c;
                float excess = d[k] - ref - (1.0f + 5.0f * p.suSel);
                float target = d[k] < -60 ? 0.0f : clampf (excess * 1.5f * p.suDepth, 0.0f, 12.0f);
                gain[k] += 0.3f * (target - gain[k]);
                for (int c = 0; c < 2; ++c) cut[c][k].peak (freq (k, p), q, -gain[k], sr);
            }
            for (int i = 0; i < m; ++i)
            {
                float x0 = L[s + i], x1 = R[s + i], y0 = x0, y1 = x1;
                for (int k = 0; k < K; ++k) { y0 = cut[0][k].process (y0); y1 = cut[1][k].process (y1); }
                y0 = x0 + p.suMix * (y0 - x0); y1 = x1 + p.suMix * (y1 - x1);
                if (p.suDelta) { y0 = x0 - y0; y1 = x1 - y1; }
                L[s + i] = y0; R[s + i] = y1;
            }
        }
    }
    float maxCut() const { float m = 0; for (float g : gain) m = std::max (m, g); return m; }
};

// temps i color ajustats mesurant contra un 1176 i un LA-2A (v2.1)
constexpr float FET_AK = 3.7f;
constexpr float FET_RK = 4.06f;
constexpr float FET_SA = 200.0f;
constexpr float FET_SR = 9.5f;
constexpr float FET_SH = 0.62f;
constexpr float FET_CMIN = 0.3f;
constexpr float OP_THR = -2.0f;
constexpr float OP_ATT = 0.35f;
constexpr float OP_REL = 182.0f;
constexpr float OP_SR = 968.0f;
constexpr float OP_SH = 0.34f;
constexpr float OP_RMS = 2.86f;
constexpr float OP_K3 = 0.2f;

// sobremostreig 4x (FIR lineal) perquè el color no faci aliàsing; sempre afegeix Over4::kDelay mostres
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

struct FetComp
{
    float fast = 0, slow = 0, gr = 0, sr = 48000;
    Over4 over[2]; float dry[2][64] {}; int wp = 0;
    static constexpr int latency() { return Over4::kDelay; }
    void prepare (float s) { sr = s; fast = slow = gr = 0; wp = 0; for (int c = 0; c < 2; ++c) { over[c].reset(); for (auto& v : dry[c]) v = 0; } }
    void process (float* L, float* R, int n, const Params& p)   // s'ha de cridar sempre: amb el mòdul apagat només retarda
    {
        const bool on = p.fetOn;
        // dues etapes, com l'1176: una de ràpida i una de lenta que hi pesa menys
        float ca = coefMs (p.fetAtt * FET_AK, sr), cr = coefMs (p.fetRel * FET_RK, sr), knee = 6;
        float sa = coefMs (FET_SA, sr), srl = coefMs (std::min (p.fetRel * FET_SR, 4000.0f), sr);
        float makeup = p.fetMakeup + (p.fetAuto ? -p.fetThr * (1 - 1 / p.fetRatio) * 0.6f : 0.0f);
        const float col = on ? p.fetColor * (FET_CMIN + (1 - FET_CMIN) * p.fetColor) : 0.0f;   // més suau a la meitat baixa
        float mk = on ? dbToLin (makeup) : 1.0f, drive = 1 + 3 * p.fetColor, mix = on ? p.fetMix : 1.0f;
        for (int i = 0; i < n; ++i)
        {
            float g = 1.0f;
            if (on)
            {
                float x = std::max (std::abs (L[i]), std::abs (R[i]));
                float xd = linToDb (x), over_ = xd - p.fetThr, want;
                if (over_ <= -knee / 2) want = 0;
                else if (over_ >= knee / 2) want = over_ * (1 - 1 / p.fetRatio);
                else { float t = over_ + knee / 2; want = (1 - 1 / p.fetRatio) * t * t / (2 * knee); }
                fast = want + (want > fast ? ca : cr) * (fast - want);
                slow = want + (want > slow ? sa : srl) * (slow - want);
                gr = std::max (fast, FET_SH * slow);
                g = dbToLin (-gr) * mk;
            }
            else fast = slow = gr = 0;
            int c = 0;
            for (float* ch : { L, R })
            {
                const float d = ch[i];
                dry[c][wp] = d;
                const float y = over[c].process (d * g, [&] (float v)
                { if (col <= 0) return v; float sat = std::tanh (v * drive) / drive + 0.06f * p.fetColor * v * v; return v + col * (sat - v); });
                const float dd = dry[c][(wp - Over4::kDelay) & 63];
                ch[i] = dd + mix * (y - dd);
                ++c;
            }
            wp = (wp + 1) & 63;
        }
    }
};

// Opto: atac curt i alliberament en dues fases (ràpid i després lent), com un LA-2A
struct OptoComp
{
    float fast = 0, slow = 0, ms2 = 0, gr = 0, sr = 48000;
    Over4 over[2]; float dry[2][64] {}; int wp = 0;
    static constexpr int latency() { return Over4::kDelay; }
    void prepare (float s) { sr = s; fast = slow = ms2 = gr = 0; wp = 0; for (int c = 0; c < 2; ++c) { over[c].reset(); for (auto& v : dry[c]) v = 0; } }
    void process (float* L, float* R, int n, const Params& p)
    {
        const bool on = p.optoOn;
        float thr = -6 - 34 * p.optoAmt + OP_THR, ratio = p.optoLimit ? 20.0f : 3.0f;
        float ca = coefMs (OP_ATT, sr), cr = coefMs (OP_REL, sr), sa = coefMs (200, sr), srl = coefMs (OP_SR, sr), rc = coefMs (OP_RMS, sr);
        float makeup = p.optoGain + (p.optoAuto ? (34 * p.optoAmt) * (1 - 1 / ratio) * 0.55f : 0.0f), mk = on ? dbToLin (makeup) : 1.0f;
        const float mix = on ? p.optoMix : 1.0f, k3 = on ? OP_K3 : 0.0f;
        for (int i = 0; i < n; ++i)
        {
            float g = 1.0f;
            if (on)
            {
                float x = std::max (std::abs (L[i]), std::abs (R[i]));
                ms2 = x * x + rc * (ms2 - x * x);
                float over_ = 10.0f * std::log10 (ms2 + 1.0e-18f) - thr, want = over_ > 0 ? over_ * (1 - 1 / ratio) : 0.0f;
                fast = want + (want > fast ? ca : cr) * (fast - want);
                slow = want + (want > slow ? sa : srl) * (slow - want);
                gr = std::max (fast, OP_SH * slow);
                g = dbToLin (-gr) * mk;
            }
            else fast = slow = ms2 = gr = 0;
            int c = 0;
            for (float* ch : { L, R })
            {
                const float d = ch[i];
                dry[c][wp] = d;
                const float y = over[c].process (d * g, [&] (float v) { const float z = clampf (v, -1.2f, 1.2f); return v - k3 * z * z * z; });
                const float dd = dry[c][(wp - Over4::kDelay) & 63];
                ch[i] = dd + mix * (y - dd);
                ++c;
            }
            wp = (wp + 1) & 63;
        }
    }
};

struct Saturator
{
    Biquad tone[2]; float sr = 48000;
    void prepare (float s) { sr = s; tone[0].reset(); tone[1].reset(); wp = 0; onSm = 0; for (int c = 0; c < 2; ++c) { over[c].reset(); for (auto& v : dry[c]) v = 0; } }
    static inline float shape (float x, int mode)
    {
        switch (mode)
        {
            case 0:  return std::tanh (x + 0.1f * x * x) - std::tanh (0.0f);           // cinta
            case 1:  { float y = x + 0.25f * x * x; return y / (1 + std::abs (y)); }    // vàlvula (2n harmònic)
            case 2:  return clampf (x * 1.2f, -1, 1) * 0.9f;                            // transistor
            default: return std::sin (clampf (x, -1.5f, 1.5f));                         // ràdio
        }
    }
    // Sobremostreig 4x: sense ell la vàlvula i el transistor replegaven harmònics i embrutaven els aguts.
    // S'ha de cridar sempre: amb el mòdul apagat només retarda, i encendre'l fa una fosa de 10 ms.
    Over4 over[2]; float dry[2][64] {}; int wp = 0; float onSm = 0;
    static constexpr int latency() { return Over4::kDelay; }
    void process (float* L, float* R, int n, const Params& p)
    {
        float tg = p.satTone * 6;
        tone[0].highShelf (2500, tg, sr); tone[1].highShelf (2500, tg, sr);
        float drv = dbToLin (p.satDrive), comp = 1.0f / std::sqrt (drv);
        const float target = p.satOn ? 1.0f : 0.0f, step = 1.0f / (0.01f * sr);
        const bool run = p.satOn || onSm > 0;
        for (int i = 0; i < n; ++i)
        {
            onSm = target > onSm ? std::min (target, onSm + step) : std::max (target, onSm - step);
            int c = 0;
            for (float* ch : { L, R })
            {
                dry[c][wp] = ch[i];
                const float d = dry[c][(wp - Over4::kDelay) & 63];
                float y = d;
                if (run) y = tone[c].process (over[c].process (ch[i], [&] (float v) { return shape (v * drv, p.satMode) * comp; }));
                ch[i] = d + p.satMix * onSm * (y - d);
                ++c;
            }
            wp = (wp + 1) & 63;
        }
    }
};

struct ColorEq
{
    Biquad f[2][5]; float sr = 48000;
    void prepare (float s) { sr = s; for (auto& c : f) for (auto& b : c) b.reset(); }
    void process (float* L, float* R, int n, const Params& p)
    {
        for (int c = 0; c < 2; ++c)
        { f[c][0].lowShelf (p.eqLf, p.eqLg, sr); f[c][1].peak (p.eqBf, p.eqBq, p.eqBg, sr); f[c][2].peak (p.eqPf, p.eqPq, p.eqPg, sr);
          f[c][3].highShelf (p.eqAf, p.eqAg, sr); f[c][4].lp (std::min (p.eqLpf, 0.45f * sr), 0.707f, sr); }
        for (int i = 0; i < n; ++i)
        { float a = L[i], b = R[i]; for (int k = 0; k < 5; ++k) { a = f[0][k].process (a); b = f[1][k].process (b); } L[i] = a; R[i] = b; }
    }
};

struct Doubler
{
    DelayLine d[2]; float ph = 0, sr = 48000;
    void prepare (float s) { sr = s; d[0].prepare ((int) (0.08f * s)); d[1].prepare ((int) (0.08f * s)); ph = 0; }
    void process (float* L, float* R, int n, const Params& p)
    {
        const float f = 0.31f; float dev = std::pow (2.0f, p.dblDet / 1200.0f) - 1.0f;
        float A = dev * sr / (2 * kPi * f), base = p.dblDly * 0.001f * sr + A + 2;
        for (int i = 0; i < n; ++i)
        {
            float m = 0.5f * (L[i] + R[i]);
            d[0].push (m); d[1].push (m);
            float v0 = d[0].read (base + A * std::sin (ph)), v1 = d[1].read (base * 1.37f + A * std::sin (ph * 1.13f + 1.7f));
            ph += 2 * kPi * f / sr; if (ph > 2 * kPi * 100) ph -= 2 * kPi * 100;
            float w = p.dblWidth;
            L[i] += p.dblAmt * (v0 * (0.5f + 0.5f * w) + v1 * (0.5f - 0.5f * w));
            R[i] += p.dblAmt * (v1 * (0.5f + 0.5f * w) + v0 * (0.5f - 0.5f * w));
        }
    }
};

struct Echo
{
    DelayLine d[2]; Biquad hp[2], lp[2]; float duckEnv = 0, sr = 48000;
    void prepare (float s) { sr = s; d[0].prepare ((int) (2.1f * s)); d[1].prepare ((int) (2.1f * s)); duckEnv = 0; for (int c = 0; c < 2; ++c) { hp[c].reset(); lp[c].reset(); } }
    static float syncMs (int idx, double bpm)
    { static const float beats[] = { 0, 0.25f, 0.375f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };   // 1/16, 1/16·, 1/8, 1/8·, 1/4, 1/4·, 1/2
      idx = std::max (0, std::min (7, idx)); return (float) (60000.0 / std::max (40.0, bpm)) * beats[idx]; }
    // retorna l'eco en eL/eR (sense sec)
    void process (const float* L, const float* R, float* eL, float* eR, int n, const Params& p, double bpm)
    {
        float ms = p.dlySync > 0 ? syncMs (p.dlySync, bpm) : p.dlyTime;
        if (p.dlyMode == 3) ms = 110;
        float t0 = std::max (1.0f, ms * 0.001f * sr), t1 = p.dlyMode == 1 ? t0 * 1.5f : t0;
        t1 = std::min (t1, 2.0f * sr);
        float fb = p.dlyMode == 3 ? 0.0f : clampf (p.dlyFb, 0, 0.95f);
        for (int c = 0; c < 2; ++c) { hp[c].hp (p.dlyHp, 0.707f, sr); lp[c].lp (std::min (p.dlyLp, 0.45f * sr), 0.707f, sr); }
        float cd = coefMs (200, sr);
        for (int i = 0; i < n; ++i)
        {
            float a = d[0].read (t0), b = d[1].read (t1);
            float fa = lp[0].process (hp[0].process (a)), fb2 = lp[1].process (hp[1].process (b));
            float in = 0.5f * (L[i] + R[i]);
            if (p.dlyMode == 2) { d[0].push (in + fb * fb2); d[1].push (fb * fa); }   // ping-pong
            else { d[0].push (in + fb * fa); d[1].push (in + fb * fb2); }
            float lv = std::abs (in); duckEnv = lv > duckEnv ? lv : lv + cd * (duckEnv - lv);
            float duck = 1.0f - p.dlyDuck * clampf (duckEnv * 6, 0, 0.85f);
            float g = p.dlyLevel * duck;
            if (p.dlyMode == 0 || p.dlyMode == 3) { float m = 0.5f * (fa + fb2); eL[i] = m * g; eR[i] = m * g; }
            else { eL[i] = fa * g; eR[i] = fb2 * g; }
        }
    }
};

// Espai: FDN de 8 línies (matriu de Hadamard), amb predelay, damping i ducking
struct Space
{
    static constexpr int N = 8;
    DelayLine line[N], pre; OnePole damp[N]; Biquad lowcut[2]; float g[N] {}, len[N] {}, ph = 0, duckEnv = 0, sr = 48000;
    void prepare (float s) { sr = s; for (auto& l : line) l.prepare ((int) (0.35f * s)); pre.prepare ((int) (0.25f * s)); for (auto& d : damp) d.reset(); duckEnv = 0; }
    void process (const float* L, const float* R, float* oL, float* oR, int n, const Params& p, const float* extraL, const float* extraR, float extraAmt)
    {
        static const float baseMs[5][N] = {
            { 7.1f, 9.3f, 11.7f, 13.9f, 16.1f, 18.7f, 21.1f, 23.9f },        // placa
            { 11.3f, 14.9f, 19.1f, 23.3f, 27.7f, 31.1f, 35.9f, 41.3f },      // sala
            { 23.1f, 29.7f, 37.3f, 43.9f, 52.1f, 59.3f, 67.1f, 75.7f },      // hall
            { 15.3f, 19.7f, 24.1f, 28.9f, 33.7f, 38.1f, 43.3f, 47.9f },      // cambra
            { 31.3f, 41.9f, 53.1f, 61.7f, 73.3f, 83.9f, 97.1f, 109.3f } };   // ambient
        int t = std::max (0, std::min (4, p.rvType));
        float scale = 0.6f + 0.9f * p.rvSize;
        for (int k = 0; k < N; ++k)
        {
            len[k] = std::min (0.33f * sr, baseMs[t][k] * scale * 0.001f * sr);
            g[k] = std::pow (10.0f, -3.0f * len[k] / (std::max (0.2f, p.rvDecay) * sr));
            damp[k].lp (2000 + 16000 * (1 - p.rvDamp), sr);
        }
        lowcut[0].hp (p.rvLowcut, 0.707f, sr); lowcut[1].hp (p.rvLowcut, 0.707f, sr);
        float preS = std::max (1.0f, p.rvPre * 0.001f * sr), cd = coefMs (250, sr);
        for (int i = 0; i < n; ++i)
        {
            float in = 0.5f * (L[i] + R[i]) + (extraL ? extraAmt * 0.5f * (extraL[i] + extraR[i]) : 0.0f);
            pre.push (in);
            float x = lowcut[0].process (pre.read (preS));
            float v[N];
            ph += 2 * kPi * 0.7f / sr; if (ph > 2 * kPi * 100) ph -= 2 * kPi * 100;
            for (int k = 0; k < N; ++k)
            { float mod = (k < 2) ? p.rvMod * 12.0f * std::sin (ph + (float) k * 2.1f) : 0.0f;
              v[k] = damp[k].process (line[k].read (len[k] + mod + 2)) * g[k]; }
            // Hadamard 8x8 ràpid
            for (int h = 1; h < N; h <<= 1)
                for (int a = 0; a < N; a += 2 * h)
                    for (int b = a; b < a + h; ++b) { float u = v[b], w = v[b + h]; v[b] = u + w; v[b + h] = u - w; }
            const float norm = 0.35355339f;
            for (int k = 0; k < N; ++k) line[k].push (v[k] * norm + x * ((k & 1) ? -0.5f : 0.5f));
            float wl = (v[0] + v[2] + v[4] + v[6]) * norm, wr = (v[1] + v[3] + v[5] + v[7]) * norm;
            float mid = 0.5f * (wl + wr), side = 0.5f * (wl - wr) * p.rvWidth;
            float lv = std::abs (0.5f * (L[i] + R[i])); duckEnv = lv > duckEnv ? lv : lv + cd * (duckEnv - lv);
            float duck = 1.0f - p.rvDuck * clampf (duckEnv * 6, 0, 0.85f);
            oL[i] = (mid + side) * p.rvLevel * duck; oR[i] = (mid - side) * p.rvLevel * duck;
        }
    }
};

// Limitador amb mirada endavant de 1,5 ms
struct Limiter
{
    DelayLine d[2]; std::vector<float> peakBuf; int pw = 0, la = 72; float g = 1, sr = 48000, gr = 0;
    void prepare (float s) { sr = s; la = (int) (0.0015f * s); d[0].prepare (la + 8); d[1].prepare (la + 8); peakBuf.assign ((size_t) la + 1, 0.0f); pw = 0; g = 1; }
    void process (float* L, float* R, int n, float ceilDb)
    {
        float ceil = dbToLin (ceilDb), cr = coefMs (60, sr);
        for (int i = 0; i < n; ++i)
        {
            float pk = std::max (std::abs (L[i]), std::abs (R[i]));
            peakBuf[(size_t) pw] = pk; pw = (pw + 1) % (int) peakBuf.size();
            float m = 0; for (float v : peakBuf) m = std::max (m, v);
            float target = m > ceil ? ceil / m : 1.0f;
            if (target < g) g += (target - g) * 0.25f; else g = target + cr * (g - target);
            d[0].push (L[i]); d[1].push (R[i]);
            float a = d[0].read ((float) la) * g, b = d[1].read ((float) la) * g;
            L[i] = clampf (a, -ceil, ceil); R[i] = clampf (b, -ceil, ceil);
            gr = -linToDb (g);
        }
    }
    int latency() const { return la; }
};

// Rider lleuger: porta la veu cap a un nivell objectiu, a poc a poc, només quan canta
struct Rider
{
    float ms = 1e-6f, g = 0, sr = 48000;
    void prepare (float s) { sr = s; ms = 1e-6f; g = 0; }
    void process (float* L, float* R, int n, const Params& p)
    {
        float cw = coefMs (300, sr), cg = coefMs (80 + 900 * (1 - p.rideSpeed), sr);
        for (int i = 0; i < n; ++i)
        {
            float x = 0.5f * (L[i] + R[i]); ms = x * x + cw * (ms - x * x);
            float lvl = 10 * std::log10 (std::max (ms, 1e-12f));
            float target = lvl < p.rideTarget - 22 ? g : clampf (p.rideTarget - lvl, -p.rideRange, p.rideRange);
            g = target + cg * (g - target);
            float gl = dbToLin (g); L[i] *= gl; R[i] *= gl;
        }
    }
};

// ---------------------------------------------------------------- ESCOLTA: escolta la veu i proposa ajustos
struct Listener
{
    static constexpr int NB = 22;                       // terços d'octava de 125 Hz a 16 kHz
    Biquad band[NB], rum1, rum2; float fc[NB] {}; double e[NB] {}, eRum = 0, eAll = 0;
    float sr = 48000; std::vector<float> st; double blockAcc = 0; int blockN = 0, blockLen = 4800; double peakMax = 0; int activeN = 0;
    void prepare (float s) { sr = s; blockLen = (int) (0.1f * s); reset(); }
    void reset()
    {
        for (int k = 0; k < NB; ++k) { fc[k] = 125.0f * std::pow (2.0f, (float) k / 3.0f); band[k].bp (std::min (fc[k], 0.45f * sr), 4.32f, sr); band[k].z1 = band[k].z2 = 0; e[k] = 0; }
        rum1.lp (70, 0.707f, sr); rum2.lp (70, 0.707f, sr); rum1.z1 = rum1.z2 = rum2.z1 = rum2.z2 = 0;
        eRum = eAll = 0; st.clear(); blockAcc = 0; blockN = 0; peakMax = 0; activeN = 0;
    }
    void push (const float* L, const float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            float x = 0.5f * (L[i] + R[i]);
            blockAcc += (double) x * x; ++blockN; peakMax = std::max (peakMax, (double) std::abs (x));
            float r = rum2.process (rum1.process (x));
            float y[NB]; for (int k = 0; k < NB; ++k) y[k] = band[k].process (x);
            if (blockN >= blockLen) { st.push_back ((float) (10 * std::log10 (blockAcc / blockN + 1e-12))); blockAcc = 0; blockN = 0; }
            if (std::abs (x) > 0.003f) { for (int k = 0; k < NB; ++k) e[k] += (double) y[k] * y[k]; eRum += (double) r * r; eAll += (double) x * x; ++activeN; }
        }
    }
    struct Result { bool valid = false; float level = -60, range = 0, crest = 0, rumble = 0, box = 0, boxF = 350, harsh = 0, harshF = 3000, sib = 0; Params suggested; };
    Result analyse (const Params& base) const
    {
        Result r; r.suggested = base;
        if (activeN < (int) sr || st.size() < 20) return r;
        std::vector<float> s; for (float v : st) if (v > -55) s.push_back (v);
        if (s.size() < 10) return r;
        r.valid = true;
        std::sort (s.begin(), s.end());
        float p10 = s[s.size() / 10], p50 = s[s.size() / 2], p90 = s[s.size() * 9 / 10];
        r.level = p50; r.range = p90 - p10;
        float rmsDb = (float) (10 * std::log10 (eAll / activeN + 1e-12));
        r.crest = linToDb ((float) peakMax) - rmsDb;
        float d[NB]; for (int k = 0; k < NB; ++k) d[k] = (float) (10 * std::log10 (e[k] / (eAll + 1e-12) + 1e-12));
        // corba suavitzada (±1 octava) i excés de cada banda sobre ella
        float ex[NB];
        for (int k = 0; k < NB; ++k) { float acc = 0; int c = 0; for (int j = k - 5; j <= k + 5; ++j) if (j >= 0 && j < NB && std::abs (j - k) >= 2) { acc += d[j]; ++c; } ex[k] = d[k] - acc / (float) c; }
        auto peakIn = [&] (float lo, float hi, float& f) { float m = -99; for (int k = 0; k < NB; ++k) if (fc[k] >= lo && fc[k] <= hi && ex[k] > m) { m = ex[k]; f = fc[k]; } return m; };
        r.box = peakIn (200, 650, r.boxF); r.harsh = peakIn (1800, 4600, r.harshF);
        double hiE = 0; for (int k = 0; k < NB; ++k) if (fc[k] >= 5000) hiE += e[k];
        r.sib = (float) (10 * std::log10 (hiE / (eAll + 1e-12) + 1e-12));
        r.rumble = (float) (10 * std::log10 (eRum / (eAll + 1e-12) + 1e-12));
        Params& q = r.suggested;
        q.inGain = clampf (-18.0f - p50, -24, 24);
        q.clOn = true; q.hpf = r.rumble > -20 ? 110.0f : r.rumble > -32 ? 90.0f : 75.0f; q.slope = r.rumble > -20 ? 1 : 0;
        q.gateThr = clampf (p10 + q.inGain - 12, -70, -42); q.gateRange = 8;
        q.cut1F = r.boxF;   q.cut1Q = 1.4f; q.cut1G = r.box   > 4.0f ? -clampf ((r.box - 3.0f) * 1.2f, 0, 6) : 0.0f;
        q.cut2F = r.harshF; q.cut2Q = 2.0f; q.cut2G = r.harsh > 3.0f ? -clampf ((r.harsh - 2.0f) * 1.2f, 0, 5) : 0.0f;
        q.suOn = true; q.suDepth = clampf (0.25f + 0.06f * std::max (r.box, r.harsh), 0.25f, 0.6f);
        q.dsOn = true; q.dsFreq = 5500; q.dsThr = -11; q.dsRange = r.sib > -14 ? 12.0f : 9.0f;
        // FET només per als pics (3-6 dB); l'opto fa la feina d'anivellar suau (2-4 dB de mitjana)
        q.fetOn = true; q.fetThr = clampf (-18.0f + 0.55f * r.crest - 2.0f, -16, -4); q.fetRatio = r.crest > 18 ? 5.0f : 4.0f; q.fetAtt = 0.3f; q.fetRel = 70;
        q.optoOn = true; q.optoAmt = clampf (0.2f + 0.006f * r.range, 0.2f, 0.36f);
        q.rideOn = r.range > 9; q.rideTarget = -18; q.rideRange = clampf (r.range * 0.5f, 3, 9);
        return r;
    }
};

// ---------------------------------------------------------------- cadena
// ------------------------------------------------------------------ memòria de veu: els últims 6 s on algú canta
// El fil d'àudio hi escriu (sense reservar ni bloquejar) i la interfície en fa una còpia per ajustar el volum del preset.
struct VoiceMemory
{
    std::vector<std::atomic<float>> buf; std::atomic<int> count { 0 }; int w = 0, blockN = 0, hang = 0; float blockMs = 0, sr = 48000;
    std::vector<float> block;
    void prepare (float s)
    {
        if (s == sr && ! buf.empty()) { blockN = 0; blockMs = 0; return; }      // mateixa freqüència: no oblida la veu
        sr = s; std::vector<std::atomic<float>> n ((size_t) (6 * s)); buf.swap (n); block.assign ((size_t) (0.05f * s), 0.0f); w = 0; count = 0; blockN = 0; blockMs = 0;
    }
    void push (const float* L, const float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float x = 0.5f * (L[i] + R[i]); block[(size_t) blockN] = x; blockMs += x * x;
            if (++blockN < (int) block.size()) continue;
            const bool sung = blockMs > 1.0e-5f * (float) blockN;      // per damunt de -50 dBFS: hi ha veu
            hang = sung ? 10 : std::max (0, hang - 1);
            if (sung || hang > 0)                          // les pauses curtes també: és on se senten la reverb i l'eco
            {
                for (float v : block) { buf[(size_t) w].store (v, std::memory_order_relaxed); if (++w == (int) buf.size()) w = 0; }
                count.store (std::min ((int) buf.size(), count.load() + blockN));
            }
            blockN = 0; blockMs = 0;
        }
    }
    float seconds() const { return (float) count.load() / sr; }
    std::vector<float> copy() const      // fil de la interfície
    {
        const int n = count.load(); std::vector<float> v ((size_t) n);
        for (int i = 0; i < n; ++i) v[(size_t) i] = buf[(size_t) i].load (std::memory_order_relaxed);
        return v;
    }
};

// sonoritat (BS.1770, amb porta relativa) d'un senyal estèreo, en LUFS
inline float loudness (const float* L, const float* R, int n, float sr)
{
    Biquad sh[2], hp[2]; const int hop = (int) (0.1f * sr); std::vector<double> e;
    for (int c = 0; c < 2; ++c) { sh[c].highShelf (1680, 4.0f, sr); hp[c].hp (38, 0.5f, sr); }
    double a = 0; int k = 0;
    for (int i = 0; i < n; ++i)
    {
        const float l = hp[0].process (sh[0].process (L[i])), r = hp[1].process (sh[1].process (R[i]));
        a += (double) l * l + (double) r * r; if (++k == hop) { e.push_back (a / hop); a = 0; k = 0; }
    }
    auto mean = [&e] (double gate) { double s = 0; int c = 0; for (double v : e) if (v > gate) { s += v; ++c; } return c > 0 ? s / c : 0.0; };
    const double m = mean (1.0e-7), g = mean (m * 0.1);
    return (float) (-0.691 + 10 * std::log10 (g + 1e-12));
}

class Engine
{
public:
    VoiceMemory memory;
    Params p;
    void prepare (double sampleRate, int maxBlock)
    {
        sr = (float) sampleRate;
        for (auto* v : { &dryL, &dryR, &eL, &eR, &rL, &rR }) v->assign ((size_t) maxBlock, 0.0f);
        dryOut.assign (2, std::vector<float> ((size_t) maxBlock, 0.0f));
        for (int c = 0; c < 2; ++c) { hp1[c].reset(); hp2[c].reset(); cut1[c].reset(); cut2[c].reset(); }
        gate.prepare (sr); ride.prepare (sr); ds.prepare (sr); su.prepare (sr); fet.prepare (sr); opto.prepare (sr);
        sat.prepare (sr); eq.prepare (sr); dbl.prepare (sr); echo.prepare (sr); space.prepare (sr); lim.prepare (sr); listener.prepare (sr); memory.prepare (sr);
        dryDelay[0].prepare (latency() + 8); dryDelay[1].prepare (latency() + 8);
    }
    int latency() const { return lim.latency() + FetComp::latency() + OptoComp::latency() + Saturator::latency(); }
    std::atomic<bool> listening { false };
    float dryOutL = 0, dryOutR = 0;
    Listener listener;
    // mesures per a la interfície
    std::vector<std::vector<float>> dryOut;   // el senyal original retardat, per a l'A/B
    float meterIn = -90, meterOut = -90, grFet = 0, grOpto = 0, grDs = 0, grSu = 0, grLim = 0, gateGain = 1;

    void process (float* L, float* R, int n, double bpm = 120)
    {
        std::copy (L, L + n, dryL.data()); std::copy (R, R + n, dryR.data());
        memory.push (L, R, n);
        float ig = dbToLin (p.inGain) * (p.phase ? -1.0f : 1.0f);
        float pin = 0;
        if (igNow < -1.0e8f) igNow = ig;
        const float igStep = (ig - igNow) / (float) std::max (1, n);      // rampa: moure el guany no fa clics
        for (int i = 0; i < n; ++i) { igNow += igStep; L[i] *= igNow; R[i] *= igNow; pin = std::max (pin, std::max (std::abs (L[i]), std::abs (R[i]))); }
        meterIn = linToDb (pin);
        if (listening) listener.push (L, R, n);

        if (p.clOn)
        {
            for (int c = 0; c < 2; ++c)
            { hp1[c].hp (p.hpf, 0.707f, sr); hp2[c].hp (p.hpf, 0.707f, sr);
              cut1[c].peak (p.cut1F, p.cut1Q, p.cut1G, sr); cut2[c].peak (p.cut2F, p.cut2Q, p.cut2G, sr); }
            for (int i = 0; i < n; ++i)
            {
                float a = hp1[0].process (L[i]), b = hp1[1].process (R[i]);
                if (p.slope) { a = hp2[0].process (a); b = hp2[1].process (b); }
                a = cut2[0].process (cut1[0].process (a)); b = cut2[1].process (cut1[1].process (b));
                float g = gate.process (std::max (std::abs (a), std::abs (b)), p.gateThr, p.gateRange, p.gateRel);
                gateGain = g; L[i] = a * g; R[i] = b * g;
            }
        }
        if (p.rideOn) ride.process (L, R, n, p);
        if (p.suOn) { su.process (L, R, n, p); grSu = su.maxCut(); } else grSu = 0;
        auto runFet  = [&] { fet.process (L, R, n, p); grFet = fet.gr; };
        auto runOpto = [&] { opto.process (L, R, n, p); grOpto = opto.gr; };
        if (p.compOrder == 0) { runFet(); runOpto(); } else { runOpto(); runFet(); }
        if (p.dsOn) { ds.process (L, R, n, p); grDs = ds.red; } else grDs = 0;
        sat.process (L, R, n, p);
        if (p.eqOn) eq.process (L, R, n, p);
        if (p.dblOn) dbl.process (L, R, n, p);

        bool anyEcho = p.dlyOn, anySpace = p.rvOn;
        if (anyEcho) echo.process (L, R, eL.data(), eR.data(), n, p, bpm);
        if (anySpace) space.process (L, R, rL.data(), rR.data(), n, p, anyEcho ? eL.data() : nullptr, anyEcho ? eR.data() : nullptr, p.dlyRev);
        for (int i = 0; i < n; ++i)
        {
            if (anyEcho)  { L[i] += eL[i]; R[i] += eR[i]; }
            if (anySpace) { L[i] += rL[i]; R[i] += rR[i]; }
        }
        float og = dbToLin (p.outGain);
        igNow = ig;
        if (ogNow < 0) ogNow = og;
        const float ogStep = (og - ogNow) / (float) std::max (1, n);
        for (int i = 0; i < n; ++i) { ogNow += ogStep; L[i] *= ogNow; R[i] *= ogNow; }
        ogNow = og;
        lim.process (L, R, n, p.outLim ? p.outCeil : 24.0f); grLim = p.outLim ? lim.gr : 0.0f;
        // mescla global (paral·lel de tota la cadena); el sec va retardat la latència total
        float pout = 0;
        for (int i = 0; i < n; ++i)
        {
            dryDelay[0].push (dryL[(size_t) i]); dryDelay[1].push (dryR[(size_t) i]);
            float dl = dryDelay[0].read ((float) latency()), dr = dryDelay[1].read ((float) latency());
            dryOutL = dl; dryOutR = dr;
            if (! dryOut.empty()) { dryOut[0][(size_t) i] = dl; dryOut[1][(size_t) i] = dr; }
            L[i] = dl + p.outMix * (L[i] - dl); R[i] = dr + p.outMix * (R[i] - dr);
            if (! std::isfinite (L[i])) L[i] = 0; if (! std::isfinite (R[i])) R[i] = 0;
            pout = std::max (pout, std::max (std::abs (L[i]), std::abs (R[i])));
        }
        meterOut = linToDb (pout);
    }

private:
    float sr = 48000, igNow = -1.0e9f, ogNow = -1;
    std::vector<float> dryL, dryR, eL, eR, rL, rR;
    Biquad hp1[2], hp2[2], cut1[2], cut2[2];
    Gate gate; Rider ride; DeEsser ds; Suau su; FetComp fet; OptoComp opto; Saturator sat; ColorEq eq; Doubler dbl; Echo echo; Space space; Limiter lim;
    DelayLine dryDelay[2];
};

// Ajusta un preset a la veu que ha sonat: posa l'entrada al nivell per al qual està pensat (kWorkLufs) i iguala la sortida
// amb l'original. wantIn = el guany d'entrada que demana el preset mateix (Xiuxiueig en vol més).
constexpr float kWorkLufs = -20.0f, kFitTrim = 1.0f;      // +1 dB: mesurat, amb frases senceres tot sortia un pèl per sota
struct Fit { bool valid = false; float inGain = 0, outGain = 0; };
inline Fit fitToVoice (Params p, float wantIn, const std::vector<float>& voice, float sr, double bpm)
{
    Fit f; const int n = (int) voice.size();
    if (n < (int) (2 * sr)) return f;
    const float in = loudness (voice.data(), voice.data(), n, sr);
    if (in < -60) return f;
    p.inGain = clampf (wantIn + kWorkLufs - in, -24, 24); p.outGain = 0; p.outMix = 1;
    for (int pass = 0; pass < 2; ++pass)          // la segona passada corregeix el que retalla el limitador
    {
        Engine e; e.prepare (sr, 512); e.p = p;
        // escalfa amb els dos últims segons: el rider i els alliberaments lents han d'estar assentats abans de mesurar
        std::vector<float> wl (voice.end() - (int) (2 * sr), voice.end()), wr = wl;
        for (int i = 0; i < (int) wl.size(); i += 512) e.process (wl.data() + i, wr.data() + i, std::min (512, (int) wl.size() - i), bpm);
        auto l = voice, r = voice;
        for (int i = 0; i < n; i += 512) e.process (l.data() + i, r.data() + i, std::min (512, n - i), bpm);
        p.outGain = clampf (p.outGain + in - loudness (l.data(), r.data(), n, sr), -24, 12);
    }
    f.valid = true; f.inGain = p.inGain; f.outGain = clampf (p.outGain + kFitTrim, -24, 12);
    return f;
}
} // namespace veu
