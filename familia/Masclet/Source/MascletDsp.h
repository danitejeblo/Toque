// ChampinAudio Masclet — motor: set veus de percussió sintetitzada amb corbes dibuixables
// Sense JUCE: es pot provar sol. Res de memòria ni de locks al fil d'àudio.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace masclet
{
enum VoiceId { bombo, caixa, toms, clap, xarles, plats, barregeta, numVoices };
enum CurveId { cFoc, cMetxa, cBombeta, numCurves };          // to, volum, cop

// Invents: a cada veu n'hi caben quatre, triats d'aquesta llista
enum Invent { iRes, iRebot, iRedoble, iGola, iTrenca, iAnell, iBoomerang, iMareig, iArcade, iEscala, iCorda, iGir, iAtzar, numInvents };
constexpr int kSlots = 4;

constexpr float kPi = 3.14159265358979f;
constexpr float kAbsMs = 4000.0f;                            // abast de les corbes de to i de cop (temps absolut)

inline float hzOfY (float y) { return 20.0f * std::pow (1000.0f, y); }              // 0..1 -> 20 Hz..20 kHz
inline float yOfHz (float hz) { return std::log (std::max (hz, 20.0f) / 20.0f) / std::log (1000.0f); }
inline float xOfMs (float ms, float span) { return std::sqrt (std::max (0.0f, ms) / span); }   // l'eix obre l'atac
inline float msOfX (float x, float span) { return x * x * span; }

// ------------------------------------------------------------------ corbes
struct Node { float x = 0, y = 0, bend = 0; };               // bend: -1..1, corba del tram que surt del punt
using Nodes = std::vector<Node>;

inline float shape (float u, float bend)
{
    const float k = bend * 8.0f;
    return std::abs (k) < 0.02f ? u : (1.0f - std::exp (-k * u)) / (1.0f - std::exp (-k));
}
inline float evalNodes (const Nodes& n, float x)
{
    if (n.empty()) return 0;
    if (x <= n.front().x) return n.front().y;
    for (size_t i = 0; i + 1 < n.size(); ++i)
        if (x <= n[i + 1].x)
        {
            const float w = n[i + 1].x - n[i].x;
            return w < 1.0e-6f ? n[i + 1].y : n[i].y + (n[i + 1].y - n[i].y) * shape ((x - n[i].x) / w, n[i].bend);
        }
    return n.back().y;
}

// Taula que llegeix l'àudio mentre la interfície la redibuixa: cada valor és atòmic, sense esperes
struct CurveTable
{
    static constexpr int N = 1024;
    std::array<std::atomic<float>, N + 1> v {};
    void set (const Nodes& n) { for (int i = 0; i <= N; ++i) v[(size_t) i].store (evalNodes (n, (float) i / N), std::memory_order_relaxed); }
    float at (float x) const
    {
        const float p = std::min (std::max (x, 0.0f), 1.0f) * N; const int i = std::min ((int) p, N - 1); const float f = p - (float) i;
        const float a = v[(size_t) i].load (std::memory_order_relaxed), b = v[(size_t) i + 1].load (std::memory_order_relaxed);
        return a + (b - a) * f;
    }
};

// ------------------------------------------------------------------ paràmetres d'una veu
struct VoiceParams
{
    int model = 0, clickType = 0;
    float foc = 0;                    // semitons
    float metxa = 400;                // ms
    float bombeta = 0.5f, fum = 0.2f, cos = 0.3f, brill = 1.0f, vel = 0.7f, ample = 0.5f, sala = 0, gain = 1, pan = 0;
    float inv[numInvents] {};         // quantitat de cada invent, 0..1
};

// ------------------------------------------------------------------ peces
struct Rng { std::uint32_t s = 0x1234567u; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (std::int32_t) s * 4.656612873e-10f; } };

struct Svf
{
    float a = 0, b = 0, g = 0.1f, k = 1, d = 1, lp = 0, bp = 0, hp = 0;
    void set (float hz, float q, float sr) { g = std::tan (kPi * std::min (hz, sr * 0.45f) / sr); k = 1.0f / q; d = 1.0f / (1.0f + g * (g + k)); }
    void tick (float x) { hp = (x - (g + k) * a - b) * d; bp = g * hp + a; a = g * hp + bp; lp = g * bp + b; b = g * bp + lp; }
    void reset() { a = b = 0; }
};

inline float polyBlep (float p, float dp)
{
    if (p < dp) { const float t = p / dp; return t + t - t * t - 1.0f; }
    if (p > 1.0f - dp) { const float t = (p - 1.0f) / dp; return t * t + t + t + 1.0f; }
    return 0;
}

// saturació amb antialiàsing (ADAA de primer ordre)
struct Drive
{
    double x1 = 0, f1 = 0.6931471805599453;                                     // en doble precisió: amb float, la resta deixava un sospir de soroll
    static double F (double x) { const double a = std::abs (x); return a + std::log1p (std::exp (-2.0 * a)); }
    void reset() { x1 = 0; f1 = F (0); }
    float tick (float in) { const double x = in, f = F (x), dx = x - x1; const double y = std::abs (dx) > 1.0e-5 ? (f - f1) / dx : std::tanh (0.5 * (x + x1)); x1 = x; f1 = f; return (float) y; }
};

// ------------------------------------------------------------------ una nota
class Hit
{
public:
    bool active = false;

    void start (int voice, const VoiceParams& p, float velocity, float semis, float lenMul, float sampleRate, std::uint32_t seed)
    {
        kind = voice; sr = sampleRate; t = 0; fade = 1; fadeStep = 0; active = true; semi = semis; lenScale = lenMul;
        velGain = 1.0f - p.vel * (1.0f - velocity); velGain *= velGain; velClick = 0.35f + 0.65f * velGain;
        ph = ph2 = fmPh = 0; rng.s = seed | 1u; rngR.s = (seed * 2654435761u) | 1u;
        for (int c = 0; c < 2; ++c) { f1[c].reset(); f2[c].reset(); lp[c].reset(); hp[c].reset(); drv[c].reset(); }
        for (int i = 0; i < 6; ++i) { mph[0][i] = 0.5f + 0.5f * rng.next() * 0.999f; mph[1][i] = 0.5f + 0.5f * rng.next() * 0.999f; }
        clickA = clickB = 0; grain = 0; ctl = 0;
        dir = 1; seg = 0; segGain = 1; bounce = 0; gap = 0; bounces = 0; resA = resB = lastA = lastB = 0; arpT = lfo = rm = spin = 0; shN = 0; shA = shB = 0; jump = false;
        for (int c = 0; c < 2; ++c) for (auto& f : vow[c]) f.reset();
        const float sp = std::max (10.0f, p.metxa * lenScale);
        if (const float r = p.inv[iRedoble]; r > 0.01f) { gap = std::max (22.0f, 78.0f - 50.0f * r); bounces = 2 + (int) (12 * r); }
        if (const float r = p.inv[iRebot]; r > 0.01f) { gap = std::min (sp, 300.0f) * (0.55f + 0.45f * r); bounces = 2 + (int) (9 * r); }
        // atzar: cada cop surt una mica (o molt) diferent
        jit = p.inv[iAtzar] > 0.01f; jCos = jBrill = 0; jBomb = 1;
        if (jit) { const float z = p.inv[iAtzar]; semi += rngR.next() * z * 8.0f; lenScale *= std::pow (2.0f, rngR.next() * z * 1.1f); jCos = rngR.next() * z * 0.5f; jBrill = -std::abs (rngR.next()) * z * 0.35f; jBomb = 1.0f + rngR.next() * z * 0.8f; } burstOff = 0.75f + 0.5f * (0.5f + 0.5f * rng.next());
    }
    void choke (float ms) { if (active) fadeStep = 1.0f / (ms * 0.001f * sr); }

    void next (const VoiceParams& in, const CurveTable* cv, float& L, float& R)
    {
        VoiceParams tmp; if (jit) { tmp = in; tmp.cos = std::min (1.0f, std::max (0.0f, in.cos + jCos)); tmp.brill = std::min (1.0f, std::max (0.3f, in.brill + jBrill)); tmp.bombeta = std::min (1.0f, in.bombeta * jBomb); }
        const VoiceParams& p = jit ? tmp : in;
        const float span = std::max (10.0f, p.metxa * lenScale), msPer = 1000.0f / sr;
        if (fade <= 0) { active = false; return; }
        seg += msPer;
        if (bounce < bounces && seg >= gap)                                    // rebot i redoble: el so torna a començar
        {
            ++bounce; seg = 0; t = 0; dir = 1; ph = 0; ph2 = 0; jump = true;
            if (p.inv[iRebot] > 0.01f) { gap *= 0.74f; segGain *= 0.80f; if (gap < 14.0f) bounces = bounce; }
            else segGain = 0.30f + 0.45f * std::abs ((float) (bounces - bounce) / (float) bounces);
        }
        float ms = t * msPer;
        if (bounce >= bounces && dir > 0 && p.inv[iBoomerang] > 0.01f && ms >= span * 0.6f) { dir = -1; }   // boomerang: a mig camí, torna enrere
        if (dir < 0 && t <= 0) { active = false; return; }
        if (ms >= span) { if (bounce < bounces) { fade -= fadeStep; lastA = lastB = 0; return; } active = false; return; }
        const float ay = cv[cMetxa].at (std::sqrt (ms / span));
        const float env = ay * ay;
        const float xa = std::sqrt (ms / kAbsMs);
        const float cy = cv[cBombeta].at (xa), cenv = cy * cy * p.bombeta * velClick;
        const float hz = std::min (hzOfY (cv[cFoc].at (xa) + (p.foc + semi + wobble (p, msPer)) * (1.0f / 119.58941f)), sr * 0.45f);   // 119,59 semitons = 20 Hz..20 kHz
        const float dp = hz / sr;
        const bool upd = (ctl++ & 7) == 0;
        const float nL = rng.next(), nR = nL + (rngR.next() - nL) * p.ample;
        float a = 0, b = 0;                                                    // esquerra i dreta

        switch (kind)
        {
            case bombo: case toms:
            {
                float s = tone (p.model, dp, p.cos);
                if (kind == toms && p.model == 2) { if (upd) { f1[0].set (hz * 6.0f, 0.8f, sr); f1[1].set (hz * 6.0f, 0.8f, sr); } f1[0].tick (nL); f1[1].tick (nR); a = f1[0].bp * 0.5f * env; b = f1[1].bp * 0.5f * env; }
                a += s * env; b += s * env;
                const float c = click (p.clickType, nL) * cenv * 0.8f; a += c; b += c;
                break;
            }
            case caixa:
            {
                advance (dp);
                float s;
                if (p.model == 3)      s = 0.6f * std::sin (2 * kPi * ph) + 0.5f * std::sin (2 * kPi * wrap (ph2 * 2.71f));
                else if (p.model == 2) s = std::sin (2 * kPi * ph + 2.2f * std::sin (2 * kPi * wrap (ph2 * 1.417f)));
                else if (p.model == 1) s = 0.55f * std::sin (2 * kPi * ph) + 0.35f * std::sin (2 * kPi * wrap (ph2 * 1.593f)) + 0.25f * std::sin (2 * kPi * wrap (ph2 * 2.295f));
                else                   s = 0.65f * std::sin (2 * kPi * ph) + 0.4f * std::sin (2 * kPi * wrap (ph2 * 1.78f));
                s *= env * (0.25f + 0.9f * p.cos);
                if (upd) for (int c = 0; c < 2; ++c) { f1[c].set (p.model == 1 ? 1100.0f : 1500.0f, 0.6f, sr); f2[c].set (p.model == 1 ? 3300.0f : 5200.0f, 0.7f, sr); }
                f1[0].tick (nL); f1[1].tick (nR); f2[0].tick (nL); f2[1].tick (nR);
                a = s + (f1[0].hp * 0.55f + f2[0].bp * 0.5f) * cenv; b = s + (f1[1].hp * 0.55f + f2[1].bp * 0.5f) * cenv;
                const float c = ms < 12.0f ? click (p.clickType, nL) * p.bombeta * std::exp (-ms * 0.6f) * 0.6f : 0.0f; a += c; b += c;
                break;
            }
            case clap:
            {
                static constexpr int nb[] = { 4, 2, 6, 1 }; static constexpr float gap[] = { 10.5f, 14.0f, 12.0f, 1.0f };
                const int n = nb[p.model & 3]; const float g = gap[p.model & 3] * burstOff;
                float e = 0; const float last = (n - 1) * g;
                if (ms < last) e = std::exp (-std::fmod (ms, g) * (4.0f / g)) * 0.9f;
                else { e = cv[cMetxa].at (std::sqrt ((ms - last) / span)); e *= e; }
                if (upd) for (int c = 0; c < 2; ++c) { f1[c].set (hz, 1.0f + 2.5f * p.cos, sr); f2[c].set (hz * 2.3f, 0.8f, sr); hp[c].set (std::min (hz * 0.5f, 900.0f), 0.7f, sr); }
                f1[0].tick (nL); f1[1].tick (nR); f2[0].tick (nL); f2[1].tick (nR);
                hp[0].tick (f1[0].bp + 0.45f * f2[0].bp); hp[1].tick (f1[1].bp + 0.45f * f2[1].bp);
                a = hp[0].hp * e * 1.6f; b = hp[1].hp * e * 1.6f;
                const float c = click (p.clickType, nL) * cenv * 0.6f; a += c; b += c;
                break;
            }
            case xarles: case plats:
            {
                float mL, mR; metal (p.model, kind, dp, mL, mR);
                const float noise = p.cos;
                const float cut = kind == xarles ? std::min (hz * 14.0f, 11000.0f) : std::min (hz * 7.0f, 7000.0f);
                if (upd) for (int c = 0; c < 2; ++c) { f1[c].set (cut, 0.8f, sr); f2[c].set (cut * 1.3f, 1.1f, sr); }
                const float xL = mL * (1 - noise) + nL * noise * 0.8f, xR = mR * (1 - noise) + nR * noise * 0.8f;
                f1[0].tick (xL); f1[1].tick (xL + (xR - xL) * p.ample);
                f2[0].tick (xL); f2[1].tick (xL + (xR - xL) * p.ample);
                a = (f1[0].hp + 0.5f * f2[0].bp) * env; b = (f1[1].hp + 0.5f * f2[1].bp) * env;
                const float c = click (p.clickType, nL) * cenv * 0.5f; a += c; b += c;
                break;
            }
            default: mixVoice (p, ms, span, hz, dp, env, nL, nR, upd, a, b);
                     { const float c = click (p.clickType, nL) * cenv * 0.5f; a += c; b += c; } break;
        }

        // fum: saturació amb el volum compensat · brillantor: pas baix final
        if (p.fum > 0.001f)
        {
            const float k = 1.0f + 9.0f * p.fum * p.fum + 0.8f * p.fum, mk = 1.0f / std::tanh (0.55f * k) * 0.55f;
            const float w = std::min (1.0f, p.fum * 4.0f);
            a += (drv[0].tick (a * k) * mk * 1.35f - a) * w; b += (drv[1].tick (b * k) * mk * 1.35f - b) * w;
        }
        if (p.brill < 0.995f)
        {
            if (upd) { const float fc = 250.0f * std::pow (80.0f, p.brill); lp[0].set (fc, 0.7f, sr); lp[1].set (fc, 0.7f, sr); }
            lp[0].tick (a); lp[1].tick (b); a = lp[0].lp; b = lp[1].lp;
        }
        invents (p, hz, ms / span, nL, upd, a, b);
        float tail = std::min (1.0f, (span - ms) * 0.5f);                      // els darrers 2 ms baixen sols: cap clic al final
        if (dir < 0) tail = std::min (1.0f, ms * 0.7f) * p.inv[iBoomerang];
        else if (ms >= span * 0.6f - 25.0f && bounce >= bounces && p.inv[iBoomerang] > 0.01f) tail *= 1.0f + (p.inv[iBoomerang] - 1.0f) * std::min (1.0f, (ms - span * 0.6f + 25.0f) / 25.0f);
        const float g = velGain * tail * segGain;
        a *= g; b *= g;
        if (jump) { resA = lastA - a; resB = lastB - b; jump = false; }        // en tornar a començar, l'esglaó es fon en 1 ms
        a += resA; b += resB; const float rk = std::exp (-1500.0f / sr); resA *= rk; resB *= rk; lastA = a; lastB = b;
        L += a * fade; R += b * fade;
        fade -= fadeStep; t += (float) dir;
    }

private:
    int kind = 0, ctl = 0;
    float sr = 48000, t = 0, fade = 1, fadeStep = 0, semi = 0, lenScale = 1, velGain = 1, velClick = 1;
    float ph = 0, ph2 = 0, fmPh = 0, mph[2][6] {}, clickA = 0, clickB = 0, grain = 0, burstOff = 1;
    int dir = 1, bounce = 0, bounces = 0, shN = 0; bool jit = false, jump = false;
    float seg = 0, segGain = 1, gap = 0, resA = 0, resB = 0, lastA = 0, lastB = 0, arpT = 0, lfo = 0, rm = 0, spin = 0, shA = 0, shB = 0, jCos = 0, jBrill = 0, jBomb = 1;
    Svf vow[2][3];

    // invents que mouen el to: mareig i arcade
    float wobble (const VoiceParams& p, float msPer)
    {
        float s = 0; arpT += msPer;
        if (const float m = p.inv[iMareig]; m > 0.01f) { lfo += (3.0f + 5.0f * m) * msPer * 0.001f; if (lfo >= 1) lfo -= 1; s += 6.0f * m * std::sin (2 * kPi * lfo); }
        if (const float m = p.inv[iArcade]; m > 0.01f) { static constexpr float n[] = { 0, 7, 12, 19, 24, 12, 7, 3 }; s += std::round (n[(int) (arpT / 42.0f) & 7] * m); }
        return s;
    }
    // invents que transformen el so: anell, gola, trenca i gir
    void invents (const VoiceParams& p, float hz, float pos, float n, bool upd, float& a, float& b)
    {
        if (const float m = p.inv[iAnell]; m > 0.01f)
        {
            rm += std::min (hz * 2.76f + 90.0f, sr * 0.4f) / sr; if (rm >= 1) rm -= 1;
            const float s = std::sin (2 * kPi * rm) * 1.5f; a += (a * s - a) * m; b += (b * s - b) * m;
        }
        if (const float m = p.inv[iGola]; m > 0.01f)
        {
            // u -> a -> i: la veu s'obre mentre el so cau
            if (upd)
            {
                static constexpr float F[3][3] = { { 330, 800, 2300 }, { 760, 1250, 2700 }, { 320, 2300, 3100 } };
                const float x = std::min (1.999f, std::sqrt (std::max (0.0f, pos)) * 2.2f); const int i = (int) x; const float f = x - (float) i;
                for (int c = 0; c < 2; ++c) for (int k = 0; k < 3; ++k) vow[c][k].set (F[i][k] + (F[i + 1 > 2 ? 2 : i + 1][k] - F[i][k]) * f, 9.0f, sr);
            }
            static constexpr float G[3] { 1.0f, 0.75f, 0.4f }; float w[2] { 0, 0 }; const float x[2] { a, b };
            for (int c = 0; c < 2; ++c) { const float e = std::tanh (x[c] * 5.0f) * 0.55f + n * std::abs (x[c]) * 0.35f; for (int k = 0; k < 3; ++k) { vow[c][k].tick (e); w[c] += vow[c][k].bp * G[k]; } }
            a += (w[0] * 0.8f - a * 0.7f) * m; b += (w[1] * 0.8f - b * 0.7f) * m;
        }
        if (const float m = p.inv[iTrenca]; m > 0.01f)
        {
            if (--shN <= 0) { shN = std::max (1, (int) (sr / (22000.0f * std::pow (0.055f, m)))); const float q = std::pow (2.0f, 9.0f - 6.5f * m); shA = std::round (a * q) / q; shB = std::round (b * q) / q; }
            const float w = std::min (1.0f, m * 5.0f); a += (shA - a) * w; b += (shB - b) * w;
        }
        if (const float m = p.inv[iGir]; m > 0.01f)
        {
            spin += (2.0f + 9.0f * m * (1.0f - 0.6f * pos)) / sr; if (spin >= 1) spin -= 1;
            const float s = std::sin (2 * kPi * spin) * m, mid = 0.5f * (a + b); a += (mid * (1 - s) - a) * m; b += (mid * (1 + s) - b) * m;
        }
    }
    Rng rng, rngR; Svf f1[2], f2[2], lp[2], hp[2]; Drive drv[2];

    static float wrap (float x) { return x - std::floor (x); }
    void advance (float dp) { ph += dp; if (ph >= 1) ph -= 1; ph2 += dp; if (ph2 >= 1000.0f) ph2 -= 1000.0f; }

    // sinus, triangle, dur (quadrada tova) o FM; «cos» hi posa harmònics
    float tone (int model, float dp, float body)
    {
        advance (dp);
        const float s = std::sin (2 * kPi * ph);
        switch (model)
        {
            case 1: { const float tr = 2.0f * std::asin (s) / kPi; return s + (tr - s) * 0.6f + body * 0.25f * std::sin (6 * kPi * ph); }
            case 3: return std::sin (2 * kPi * ph + (0.4f + 2.6f * body) * std::sin (2 * kPi * wrap (ph2 * 1.5f)));
            case 2: if (kind == bombo) { const float k = 1.5f + 6.0f * body; return std::tanh (s * k) / std::tanh (k); }
                    [[fallthrough]];
            default: { const float k = 0.01f + 2.2f * body; return std::tanh (s * k) / std::tanh (k); }
        }
    }
    float click (int type, float n)
    {
        const float ms = t * 1000.0f / sr;
        switch (type)
        {
            case 0: return ms < 6.0f ? std::sin (2 * kPi * 0.001f * (900.0f * ms + 3200.0f * (1.0f - std::exp (-ms * 1.6f)) / 1.6f)) : 0.0f;       // impuls
            case 1: return n * 0.9f;                                                                                                            // soroll
            case 2: return 0.7f * std::sin (2 * kPi * 0.001f * ms * 1850.0f) + 0.45f * std::sin (2 * kPi * 0.001f * ms * 2790.0f);               // fusta
            case 3: return 0.4f * (std::sin (2 * kPi * 0.001f * ms * 4170.0f) + std::sin (2 * kPi * 0.001f * ms * 5530.0f) + std::sin (2 * kPi * 0.001f * ms * 7310.0f)); // metall
            default:                                                                                                                            // petard: soroll que espeterrega
                clickA += 0.35f * (n - clickA);
                if (std::abs (n) > 0.985f) grain = 1.0f;
                grain *= 0.985f;
                return clickA * 1.3f + n * grain;
        }
    }
    void metal (int model, int k, float dp, float& L, float& R)
    {
        static constexpr float ra[4][6] = { { 1.0f, 1.342f, 1.231f, 1.657f, 1.940f, 2.633f }, { 1.0f, 1.483f, 1.932f, 2.546f, 2.630f, 3.897f },
                                            { 1.0f, 1.18f, 1.414f, 1.73f, 2.02f, 2.39f },     { 1.0f, 1.271f, 1.837f, 2.219f, 3.113f, 4.271f } };
        L = R = 0;
        if (model == 1 && k == xarles) { L = rng.next(); R = rngR.next(); return; }
        if (model == 3 && k == xarles)
        {
            advance (dp); fmPh += dp * 1.414f; if (fmPh >= 1) fmPh -= 1;
            const float m = std::sin (2 * kPi * fmPh);
            L = std::sin (2 * kPi * wrap (ph2 * 3.0f) + 6.0f * m); R = std::sin (2 * kPi * wrap (ph2 * 3.0f) - 6.0f * m); return;
        }
        for (int i = 0; i < 6; ++i)
            for (int c = 0; c < 2; ++c)
            {
                const float d = dp * ra[model & 3][i] * (c == 0 ? 1.0f : 1.0031f); float& q = mph[c][i];
                q += d; if (q >= 1) q -= 1;
                float s = (q < 0.5f ? 1.0f : -1.0f) + polyBlep (q, d) - polyBlep (wrap (q + 0.5f), d);
                (c == 0 ? L : R) += s * 0.3f;
            }
    }
    // barregeta: sweep, maraques, pandereta, espurnes, coet i caixeta
    void mixVoice (const VoiceParams& p, float ms, float span, float hz, float dp, float env, float nL, float nR, bool upd, float& a, float& b)
    {
        switch (p.model)
        {
            case 0:
                if (upd) { const float q = 0.8f + 9.0f * p.cos; f1[0].set (hz, q, sr); f1[1].set (hz * (1 + 0.04f * p.ample), q, sr); }
                f1[0].tick (nL); f1[1].tick (nR); a = f1[0].bp * env * 0.9f; b = f1[1].bp * env * 0.9f; break;
            case 1: case 2:
            {
                // llavors que xoquen: impulsos a l'atzar dins d'una ressonància
                const float dens = (p.model == 1 ? 0.045f : 0.012f) * 48000.0f / sr;
                if (0.5f + 0.5f * rng.next() < dens) grain = 1.0f;
                grain *= std::exp (-(p.model == 1 ? 1400.0f : 420.0f) / sr);
                if (upd) for (int c = 0; c < 2; ++c) { const float o = c == 0 ? 1.0f : 1.0f + 0.06f * p.ample; f1[c].set (hz * o, 2.0f + 5.0f * p.cos, sr); f2[c].set (std::min (hz * 1.62f * o, 16000.0f), p.model == 2 ? 14.0f : 2.0f, sr); }
                f1[0].tick (nL * grain); f1[1].tick (nR * grain); f2[0].tick (nL * grain); f2[1].tick (nR * grain);
                a = (f1[0].bp + f2[0].bp) * env * 1.6f; b = (f1[1].bp + f2[1].bp) * env * 1.6f; break;
            }
            case 3:
            {
                const float dens = (0.0008f + 0.012f * p.cos) * 48000.0f / sr * (0.3f + 0.7f * env);
                if (0.5f + 0.5f * rng.next() < dens) { grain = 0.5f + 0.5f * std::abs (nR); clickB = nR; }
                grain *= std::exp (-900.0f / sr);
                if (upd) { f1[0].set (hz, 1.5f, sr); f1[1].set (hz, 1.5f, sr); }
                f1[0].tick (nL * grain); f1[1].tick (nL * grain);
                const float o = clickB * p.ample * 0.8f; a = f1[0].bp * env * 3.0f * (1 - o); b = f1[1].bp * env * 3.0f * (1 + o); break;
            }
            case 4:
            {
                // coet: xiulet que tremola, i soroll d'aire
                fmPh += 23.0f / sr; if (fmPh >= 1) fmPh -= 1;
                advance (dp * (1.0f + 0.012f * std::sin (2 * kPi * fmPh)));
                if (upd) { f1[0].set (hz * 1.5f, 1.2f, sr); f1[1].set (hz * 1.5f, 1.2f, sr); }
                f1[0].tick (nL); f1[1].tick (nR);
                const float s = std::sin (2 * kPi * ph) * (1.0f - 0.7f * p.cos) * 0.6f;
                a = (s + f1[0].bp * p.cos * 0.7f) * env; b = (s + f1[1].bp * p.cos * 0.7f) * env; break;
            }
            default:
                advance (dp); a = b = (0.7f * std::sin (2 * kPi * ph) + 0.4f * p.cos * std::sin (2 * kPi * wrap (ph2 * 2.76f))) * env; break;
        }
        (void) ms; (void) span;
    }
};

// ------------------------------------------------------------------ mapa de tecles
struct KeyMap { int voice = -1; float semis = 0, len = 1; bool closes = false; };
inline KeyMap mapNote (int n, int chromaticVoice)
{
    if (n >= 60) return { chromaticVoice, (float) (n - 60), 1.0f, false };        // de Do3 (Logic) amunt: la veu triada, afinada
    switch (n)
    {
        case 35: case 36: return { bombo };
        case 37: case 38: case 40: return { caixa };
        case 39: return { clap };
        case 41: return { toms, -5 }; case 43: return { toms, -3 }; case 45: return { toms, 0 };
        case 47: return { toms, 2 };  case 48: return { toms, 5 };  case 50: return { toms, 8 };
        case 42: case 44: return { xarles, 0, 1.0f, true };
        case 46: return { xarles, 0, 5.0f, false };
        case 49: case 57: return { plats }; case 51: case 53: case 59: return { plats, 4, 0.4f };
        case 52: case 55: return { plats, 7, 0.25f };
        case 54: case 56: case 58: return { barregeta };
        default: return {};
    }
}
inline constexpr std::array<int, numVoices> kHomeNote { 36, 38, 45, 39, 42, 49, 54 };

// ------------------------------------------------------------------ corda: el cop fa vibrar una corda afinada al seu to
struct String2
{
    static constexpr int N = 4096; float buf[2][N] {}; int w = 0, left = 0; float len = 400, cur = 400, lp[2] {};
    void reset() { for (auto& c : buf) std::fill_n (c, N, 0.0f); left = 0; lp[0] = lp[1] = 0; }
    void tune (float hz, float sr) { while (hz < 95) hz *= 2; while (hz > 760) hz *= 0.5f; len = std::min ((float) N - 4, sr / hz); if (left <= 0) { reset(); cur = len; } }
    void tick (float amt, float& a, float& b)
    {
        --left; cur += 0.002f * (len - cur);
        const float fb = amt > 0.01f ? 0.90f + 0.093f * std::min (1.0f, amt) : 0.0f; float* x[2] { &a, &b };
        for (int c = 0; c < 2; ++c)
        {
            const float rp = (float) w - cur * (c == 0 ? 1.0f : 1.0015f) + (float) N; const int i = (int) rp; const float f = rp - (float) i;
            const float d = buf[c][i & (N - 1)] * (1 - f) + buf[c][(i + 1) & (N - 1)] * f; lp[c] += 0.55f * (d - lp[c]);
            buf[c][w] = *x[c] * 0.35f + lp[c] * fb; *x[c] += (d * 1.1f - *x[c] * 0.35f) * std::min (1.0f, amt * 1.5f);
        }
        w = (w + 1) & (N - 1); if (left == 0) reset();
    }
};

// ------------------------------------------------------------------ sala: vuit retards que es barregen entre ells (FDN), amb difusió i cua que respira
struct Room
{
    static constexpr int K = 8; float sr = 48000; std::array<std::vector<float>, K> d; std::array<int, K> len {}, w {}; std::array<float, K> lp {};
    std::array<std::vector<float>, 6> ap; std::array<int, 6> apw {}; std::vector<float> pre; int pw = 0; float hpL = 0, hpR = 0, ph = 0;
    void prepare (float s)
    {
        sr = s; static constexpr float ms[K] { 19.13f, 23.51f, 29.27f, 33.71f, 38.93f, 43.37f, 49.21f, 56.03f }, am[6] { 3.1f, 5.3f, 8.9f, 3.7f, 6.1f, 9.7f };
        for (size_t i = 0; i < K; ++i) { len[i] = (int) (ms[i] * 0.001f * s); d[i].assign ((size_t) len[i] + 64, 0.0f); w[i] = 0; lp[i] = 0; }
        for (size_t i = 0; i < 6; ++i) { ap[i].assign ((size_t) (am[i] * 0.001f * s) + 1, 0.0f); apw[i] = 0; }
        pre.assign ((size_t) (0.009f * s) * 2 + 2, 0.0f); pw = 0; hpL = hpR = ph = 0;
    }
    float diffuse (size_t i, float x) { auto& b = ap[i]; auto& p = apw[i]; const float z = b[(size_t) p], y = z - 0.62f * x; b[(size_t) p] = x + 0.62f * y; if (++p >= (int) b.size()) p = 0; return y; }
    void process (float* L, float* R, int n, float size)
    {
        const float t60 = 0.22f * std::pow (18.0f, size), damp = 0.62f - 0.30f * size, hk = 1.0f - std::exp (-2 * kPi * 170.0f / sr); float g[K];
        for (int i = 0; i < K; ++i) g[i] = std::pow (10.0f, -3.0f * (float) len[(size_t) i] / (sr * t60));
        for (int s = 0; s < n; ++s)
        {
            float l = pre[(size_t) pw], r = pre[(size_t) pw + 1]; pre[(size_t) pw] = L[s]; pre[(size_t) pw + 1] = R[s]; pw += 2; if (pw >= (int) pre.size()) pw = 0;
            hpL += hk * (l - hpL); hpR += hk * (r - hpR); l -= hpL; r -= hpR;                 // els greus no entren a la sala
            for (size_t i = 0; i < 3; ++i) { l = diffuse (i, l); r = diffuse (i + 3, r); }
            float x[K]; ph += 0.7f / sr; if (ph >= 1) ph -= 1;
            for (size_t i = 0; i < K; ++i)
            {
                const float mod = 10.0f + 8.0f * std::sin (2 * kPi * (ph + 0.125f * (float) i)); const int N = (int) d[i].size();
                float rp = (float) (w[i] - len[i]) + mod; if (rp < 0) rp += (float) N; const int a = (int) rp; const float f = rp - (float) a;
                const float v = d[i][(size_t) (a % N)] * (1 - f) + d[i][(size_t) ((a + 1) % N)] * f; lp[i] += (1 - damp) * (v - lp[i]); x[i] = lp[i] * g[i];
            }
            L[s] = (x[0] - x[2] + x[4] - x[6]) * 0.55f; R[s] = (x[1] - x[3] + x[5] - x[7]) * 0.55f;
            for (int h = 1; h < K; h *= 2) for (int i = 0; i < K; i += 2 * h) for (int j = i; j < i + h; ++j) { const float a = x[j], b = x[j + h]; x[j] = a + b; x[j + h] = a - b; }
            for (size_t i = 0; i < K; ++i) { d[i][(size_t) w[i]] = x[i] * 0.35355339f + (i % 2 == 0 ? l : r) * 0.5f; if (++w[i] >= (int) d[i].size()) w[i] = 0; }
        }
    }
};

// ------------------------------------------------------------------ bus: cola (compressor que enganxa) i flama (saturació)
struct Bus
{
    float sr = 48000, env = 0, side = 0, dl = 0, dr = 0, gr = 0; Drive a, b;
    void prepare (float s) { sr = s; env = side = dl = dr = gr = 0; a.reset(); b.reset(); }
    void process (float* L, float* R, int n, float glue, float flame)
    {
        const float sk = 1 - std::exp (-2 * kPi * 130.0f / sr), dk = 1 - std::exp (-2 * kPi * 95.0f / sr), at = 1 - std::exp (-1 / (0.010f * sr)), rl = 1 - std::exp (-1 / (0.110f * sr));
        const float thr = -10.0f - 16.0f * glue, make = std::pow (10.0f, glue * 6.0f / 20), k = 1 + 5 * flame * flame + flame, inv = 1.0f / (0.35f * k + 0.65f); float mx = 0;
        for (int i = 0; i < n; ++i)
        {
            float m = 0.5f * (L[i] + R[i]), s = 0.5f * (L[i] - R[i]); side += sk * (s - side); s -= side; float l = m + s, r = m - s;
            if (glue > 0.001f)
            {
                dl += dk * (l - dl); dr += dk * (r - dr);                                      // el detector sent mitja part dels greus: el bombo no ho aixafa tot
                const float x = std::max (std::abs (l - 0.6f * dl), std::abs (r - 0.6f * dr)), over = std::max (0.0f, 20 * std::log10 (x + 1.0e-6f) - thr);
                env += (over > env ? at : rl) * (over - env); const float g = std::pow (10.0f, -env * 0.62f / 20); mx = std::max (mx, env * 0.62f);
                const float w = std::min (1.0f, glue * 4); l *= 1 + (g * make - 1) * w; r *= 1 + (g * make - 1) * w;
            }
            if (flame > 0.001f) { const float w = std::min (1.0f, flame * 5); l += (a.tick (l * k) * inv * 1.05f - l) * w; r += (b.tick (r * k) * inv * 1.05f - r) * w; }
            L[i] = l; R[i] = r;
        }
        gr = mx;
    }
};

// ------------------------------------------------------------------ el conjunt
class Engine
{
public:
    std::array<std::array<CurveTable, numCurves>, numVoices> curves;
    std::array<VoiceParams, numVoices> params;
    std::array<std::atomic<float>, numVoices> uiHit {};       // 1 quan sona, la interfície el va apagant
    std::atomic<int> uiCount { 0 };
    std::atomic<float> uiGr { 0 }, uiOutL { 0 }, uiOutR { 0 };
    float human = 0, duck = 0, glue = 0, flame = 0, roomTime = 0.4f;
    int chromatic = bombo;
    float master = 1.0f;

    void prepare (double s) { sr = (float) s; for (auto& v : hits) for (auto& h : v) h.active = false; for (auto& s : strings) s.reset(); for (int v = 0; v < numVoices; ++v) { gL[v] = gR[v] = -1; } mg = -1; duckEnv = 0; bus.prepare (sr); room.prepare (sr); }

    void noteOn (int note, float vel)
    {
        const auto k = mapNote (note, chromatic);
        if (k.voice >= 0) trigger (k.voice, vel, k.semis, k.len);
    }
    void trigger (int v, float vel, float semis = 0, float len = 1)
    {
        auto& pool = hits[(size_t) v];
        const bool mono = v == bombo || v == caixa || v == xarles || v == clap;    // un cop tapa l'anterior (i el tancat, l'obert)
        if (mono) for (auto& h : pool) h.choke (v == bombo ? 2.5f : 5.0f);
        auto& h = pool[(size_t) (rr[(size_t) v]++ % kPoly)];
        seed = seed * 1664525u + 1013904223u;
        const auto& p = params[(size_t) v];
        if (v == bombo) duckEnv = 1;
        if (human > 0.001f) { semis += human * 0.45f * luck.next(); vel = std::max (0.05f, vel * (1.0f - human * 0.35f * std::abs (luck.next()))); }
        if (const float z = p.inv[iEscala]; z > 0.01f)                         // escala: cada cop, la nota següent (pentatònica, amunt i avall)
        {
            static constexpr float pent[] = { 0, 3, 5, 7, 10, 12, 15, 17 }; const int top = 1 + (int) std::round (z * 6), k = (int) (stepN[(size_t) v]++ % (unsigned) (2 * top));
            semis += pent[k <= top ? k : 2 * top - k];
        }
        if (p.inv[iCorda] > 0.01f) strings[(size_t) v].tune (hzOfY (curves[(size_t) v][cFoc].at (std::sqrt (std::min (120.0f, p.metxa * 0.5f) / kAbsMs))) * std::pow (2.0f, (p.foc + semis) / 12.0f), sr);
        h.start (v, p, vel, semis, len, sr, seed);
        uiHit[(size_t) v].store (0.4f + 0.6f * vel); uiCount.fetch_add (1);
    }
    // una veu sola, amb el seu volum i panorama (suma a L/R). Torna fals si està callada
    bool renderVoice (int v, float* L, float* R, int n)
    {
        const float sm = 1.0f - std::exp (-1.0f / (0.005f * sr));
        const auto& p = params[(size_t) v];
        const float tl = p.gain * std::min (1.0f, 1.0f - p.pan), tr = p.gain * std::min (1.0f, 1.0f + p.pan);
        if (gL[v] < 0) { gL[v] = tl; gR[v] = tr; }
        bool any = false; for (auto& h : hits[(size_t) v]) any |= h.active;
        auto& st = strings[(size_t) v]; const float corda = p.inv[iCorda];
        if (any && corda > 0.01f) st.left = (int) (sr * 5.0f);
        if (! any && st.left <= 0) { gL[v] = tl; gR[v] = tr; return false; }
        for (int i = 0; i < n; ++i)
        {
            float a = 0, b = 0;
            for (auto& h : hits[(size_t) v]) if (h.active) h.next (p, curves[(size_t) v].data(), a, b);
            if (st.left > 0) st.tick (corda, a, b);
            gL[v] += sm * (tl - gL[v]); gR[v] += sm * (tr - gR[v]);
            L[i] += a * gL[v]; R[i] += b * gR[v];
        }
        return true;
    }
    // bombeig: quan pica el bombo, la resta s'ajup una mica. S'ha de cridar un cop per bloc, abans de barrejar
    void duckCurve (float* g, int n)
    {
        const float k = std::exp (-1.0f / (0.085f * sr));
        for (int i = 0; i < n; ++i) { duckG += 0.02f * ((1.0f - duck * 0.85f * duckEnv) - duckG); g[i] = duckG; duckEnv *= k; }
    }
    // per a les proves i les mesures: tot sumat, sense bus
    void render (float* L, float* R, float* sL, float* sR, int n)
    {
        float a[256], b[256];
        for (int o = 0; o < n; o += 256)
        {
            const int m = std::min (256, n - o);
            for (int v = 0; v < numVoices; ++v)
            {
                std::fill_n (a, m, 0.0f); std::fill_n (b, m, 0.0f);
                if (renderVoice (v, a, b, m)) for (int i = 0; i < m; ++i) { L[o + i] += a[i]; R[o + i] += b[i]; sL[o + i] += a[i] * params[(size_t) v].sala; sR[o + i] += b[i] * params[(size_t) v].sala; }
            }
        }
    }
    Room room; Bus bus;
    // traca final: greus al centre, cola, flama, volum i sostre
    void output (float* L, float* R, int n)
    {
        if (mg < 0) mg = master;
        const float sm = 1.0f - std::exp (-1.0f / (0.005f * sr)); float pl = 0, pr = 0;
        bus.process (L, R, n, glue, flame);
        for (int i = 0; i < n; ++i) { mg += sm * (master - mg); L[i] = ceiling (L[i] * mg); R[i] = ceiling (R[i] * mg); pl = std::max (pl, std::abs (L[i])); pr = std::max (pr, std::abs (R[i])); }
        if (pl > uiOutL.load()) uiOutL = pl;
        if (pr > uiOutR.load()) uiOutR = pr;
        uiGr = bus.gr;
    }
    bool silent() const { for (auto& v : hits) for (auto& h : v) if (h.active) return false; for (auto& s : strings) if (s.left > 0) return false; return true; }

private:
    static constexpr int kPoly = 4;
    static float ceiling (float x) { const float a = std::abs (x); return a < 0.8f ? x : std::copysign (0.8f + 0.19f * std::tanh ((a - 0.8f) / 0.19f), x); }   // net fins a -2 dB
    float sr = 48000, gL[numVoices] {}, gR[numVoices] {}, mg = -1;
    std::array<std::array<Hit, kPoly>, numVoices> hits; std::array<unsigned, numVoices> rr {}, stepN {}; std::array<String2, numVoices> strings; std::uint32_t seed = 77u; Rng luck; float duckEnv = 0, duckG = 1;
};
} // namespace masclet
