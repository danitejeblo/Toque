// ChampinAudio Blau — la cadena de guitarra jazz (DSP sense JUCE, per poder-lo provar sol)
//
// Guitarra (pastilla + to + polze) → Compressor → Violí (swell) → Drive → Octava →
// Ampli → Altaveu (+ micro i sala) → Modulació → Eco → Espai → Sortida (època, amplada, calidesa)
//
// Drive i Ampli treballen a 2x (sense latència: filtres IIR). Tot en mono fins a l'altaveu;
// des de la sala, estèreo.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace blau
{
constexpr double kPi = 3.14159265358979323846;
inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
inline float clampf (float v, float lo, float hi) { return std::min (hi, std::max (lo, v)); }

// ------------------------------------------------------------------ peces bàsiques
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    void bypass() { b0 = 1; b1 = b2 = a1 = a2 = 0; }
    inline float process (float xf)
    {
        const double x = xf, y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y;
        return (float) y;
    }
    static double w0 (double f, double fs) { return 2 * kPi * std::min (f, fs * 0.47) / fs; }
    void norm (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    void lp (double f, double q, double fs) { double w = w0 (f, fs), c = std::cos (w), al = std::sin (w) / (2 * q); norm ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
    void hp (double f, double q, double fs) { double w = w0 (f, fs), c = std::cos (w), al = std::sin (w) / (2 * q); norm ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
    void bp (double f, double q, double fs) { double w = w0 (f, fs), c = std::cos (w), al = std::sin (w) / (2 * q); norm (al, 0, -al, 1 + al, -2 * c, 1 - al); }
    void peak (double f, double q, double db, double fs)
    { double A = std::pow (10, db / 40), w = w0 (f, fs), c = std::cos (w), al = std::sin (w) / (2 * q); norm (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); }
    void lowShelf (double f, double db, double fs)
    { double A = std::pow (10, db / 40), w = w0 (f, fs), c = std::cos (w), s = std::sin (w), al = s / 2 * std::sqrt (2.0), sa = 2 * std::sqrt (A) * al;
      norm (A * ((A + 1) - (A - 1) * c + sa), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sa), (A + 1) + (A - 1) * c + sa, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sa); }
    void highShelf (double f, double db, double fs)
    { double A = std::pow (10, db / 40), w = w0 (f, fs), c = std::cos (w), s = std::sin (w), al = s / 2 * std::sqrt (2.0), sa = 2 * std::sqrt (A) * al;
      norm (A * ((A + 1) + (A - 1) * c + sa), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sa), (A + 1) - (A - 1) * c + sa, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sa); }
};

struct DcBlock
{
    float x1 = 0, y1 = 0, R = 0.999f;
    void prepare (double fs) { R = (float) std::exp (-2 * kPi * 12.0 / fs); }
    void reset() { x1 = y1 = 0; }
    inline float process (float x) { float y = x - x1 + R * y1; x1 = x; y1 = y; return y; }
};

struct Smooth   // rampa lineal per bloc
{
    float cur = 0, target = 0, step = 0; int left = 0;
    void set (float v, int n) { if (left == 0 && v == cur) return; target = v; left = std::max (1, n); step = (target - cur) / (float) left; }
    void snap (float v) { cur = target = v; left = 0; }
    inline float next() { if (left > 0) { cur += step; if (--left == 0) cur = target; } return cur; }
};

struct DelayLine
{
    std::vector<float> b; int w = 0, mask = 0;
    void init (int maxSamples) { int n = 1; while (n < maxSamples + 4) n <<= 1; b.assign ((size_t) n, 0.0f); mask = n - 1; w = 0; }
    void reset() { std::fill (b.begin(), b.end(), 0.0f); w = 0; }
    inline void push (float x) { b[(size_t) w] = x; w = (w + 1) & mask; }
    inline float tap (int d) const { return b[(size_t) ((w - 1 - d) & mask)]; }
    // lectura fraccional (Hermite), d en mostres (>= 1)
    inline float read (float d) const
    {
        const int i = (int) d; const float f = d - (float) i;
        const float xm1 = tap (i - 1), x0 = tap (i), x1 = tap (i + 1), x2 = tap (i + 2);
        const float c1 = 0.5f * (x1 - xm1), c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
};

// Cadena de 3 biquads, aplicada a una seqüència 2x (mostra a mostra)
struct Chain6   // Butterworth de 12è ordre: fase mínima, sense latència
{
    Biquad f[6];
    void lpButter12 (double fc, double fs) { const double q[6] = { 0.50431, 0.54120, 0.63024, 0.82134, 1.30656, 3.83065 }; for (int i = 0; i < 6; ++i) f[i].lp (fc, q[i], fs); }
    void reset() { for (auto& b : f) b.reset(); }
    inline float process (float x) { for (auto& b : f) x = b.process (x); return x; }
};
// tanh amb antialiàsing (ADAA de primer ordre): fa la mitjana de la corba entre mostra i mostra
struct TanhAA
{
    double x1 = 0, f1 = 0;
    static double F (double x) { const double a = std::abs (x); return a + std::log1p (std::exp (-2.0 * a)) - 0.69314718055994531; }
    void reset() { x1 = 0; f1 = 0; }
    inline float process (float v)
    {
        const double x = v, f = F (x), dx = x - x1;
        const double y = std::abs (dx) > 1.0e-4 ? (f - f1) / dx : std::tanh (0.5 * (x + x1));
        x1 = x; f1 = f; return (float) y;
    }
};

// Corbes de saturació
inline float hardKnee (float v) { const float a = std::abs (v); return v / std::pow (1.0f + a * a * a * a * a * a, 1.0f / 6.0f); }
inline float ssClip (float v) { const float a = v * v; return v / std::sqrt (std::sqrt (1.0f + a * a)); }

// ================================================================== paràmetres
enum PickupId { puArchtopAcoustic, puArchtopNeck, puCharlieBar, puSemiHollow, puTele, puSingleCoil, puArchtopModern, kNumPickups };
enum DriveId  { drScreamer, drRata, drFuzz, drBoost, kNumDrives };
enum OctId    { ocDown, ocUp, ocBoth };
enum AmpId    { amDirect, amAntic, amJazzBox, amTwin, amDeluxe, amSolid, amCali, amBoutique, amBrit, kNumAmps };
enum CabId    { cbNone, cb1x12, cb1x15, cb2x12, cb4x12, cbRoomMic, kNumCabs };
enum ModId    { mdChorus, mdDouble, mdVibrato, mdTremolo, kNumMods };
enum DlyId    { dlDigital, dlTape, dlAnalog, dlReverse, dlPingPong, kNumDlys };
enum RevId    { rvRoom, rvClub, rvHall, rvPlate, rvSpring, kNumRevs };

struct Settings
{
    // Guitarra
    int   pickup = puArchtopNeck; float tone = 0.6f, thumb = 0.0f, inGain = 0.0f;
    // Compressor
    bool  compOn = false; float comp = 0.4f, compLevel = 0.0f;
    // Violí (swell)
    bool  swellOn = false; float swellMs = 400.0f;
    // Drive
    bool  driveOn = false; int driveType = drScreamer; float drive = 0.4f, driveTone = 0.5f, driveLevel = 0.0f;
    // Octava
    bool  octOn = false; int octMode = ocDown; float octMix = 0.5f;
    // Ampli
    bool  ampOn = true; int amp = amJazzBox; float gain = 0.3f, bass = 5, mid = 5, treble = 5, presence = 0.3f, master = 0.4f;
    // Altaveu
    bool  cabOn = true; int cab = cb1x15; float micPos = 0.3f, room = 0.2f;
    // Modulació
    bool  modOn = false; int modType = mdChorus; float modRate = 0.8f, modDepth = 0.4f, modMix = 0.5f;
    // Eco
    bool  dlyOn = false; int dlyType = dlDigital, dlySync = 0; float dlyMs = 350.0f, dlyFb = 0.3f, dlyMix = 0.2f, dlyTone = 0.6f;
    // Espai
    bool  revOn = true; int revType = rvRoom; float revDecay = 0.4f, revMix = 0.15f, revPre = 15.0f, revTone = 0.5f;
    // Sortida
    float era = 0.0f, width = 1.0f, outGain = 0.0f;
    // Macros (per sobre del preset)
    float warmth = 0.0f;   // Calidesa −1..1
    float grit = 0.5f;     // Greix 0..1 (0,5 = el preset tal qual)
    float ambience = 0.5f; // Ambient 0..1 (0,5 = el preset tal qual)
};

// valors de sincronia de l'eco (en negres)
inline double syncBeats (int s)
{
    switch (s) { case 1: return 1.0; case 2: return 0.75; case 3: return 0.5; case 4: return 2.0 / 3.0; case 5: return 1.5; case 6: return 2.0; default: return 0.0; }
}

// ================================================================== mòduls

// ---------------- Guitarra: pastilla, to i polze
struct PickupModel { double hp, lp, lpQ; struct Pk { double f, q, db; } pk[3]; float trim; };
inline const PickupModel& pickupModel (int i)
{
    static const PickupModel m[kNumPickups] = {
        { 75, 12000, 0.7, { { 115, 2.2, 5.5 }, { 230, 1.6, 2.5 }, { 3500, 0.8, 4.0 } }, -2.0f },   // archtop acústica (fusta, sense pastilla)
        { 60, 3300, 1.35, { { 200, 0.9, 2.0 }, { 900, 1.0, -1.0 }, { 0, 1, 0 } }, 0.0f },          // archtop, humbucker de mànec
        { 70, 4300, 2.0, { { 950, 1.0, 4.0 }, { 180, 0.9, 1.5 }, { 0, 1, 0 } }, -2.0f },          // pastilla de barra «Charlie Christian»
        { 60, 4600, 1.6, { { 150, 1.0, 1.5 }, { 1600, 1.0, 1.0 }, { 0, 1, 0 } }, 0.0f },           // semi-hollow
        { 70, 7500, 1.8, { { 2500, 1.2, 2.0 }, { 400, 1.0, -1.5 }, { 0, 1, 0 } }, -1.0f },         // Tele
        { 70, 6500, 2.2, { { 3000, 1.2, 1.5 }, { 500, 0.9, -2.0 }, { 0, 1, 0 } }, -1.0f },         // single coil (Strat)
        { 60, 4800, 1.2, { { 250, 1.0, 1.5 }, { 2200, 1.4, 1.0 }, { 0, 1, 0 } }, 0.0f },           // archtop moderna
    };
    return m[std::max (0, std::min (kNumPickups - 1, i))];
}

struct Guitar
{
    double fs = 48000; Biquad hp, lp, pk[3], tone; int lastPu = -1; float lastTone = -1;
    // polze
    float envF = 0, envS = 0, lpy = 0, thumbAttF = 0, thumbRelF = 0, thumbAttS = 0, thumbRelS = 0;
    void prepare (double sr) { fs = sr; lastPu = -1; thumbAttF = (float) std::exp (-1 / (0.0008 * fs)); thumbRelF = (float) std::exp (-1 / (0.03 * fs));
                               thumbAttS = (float) std::exp (-1 / (0.03 * fs)); thumbRelS = (float) std::exp (-1 / (0.25 * fs)); reset(); }
    void reset() { hp.reset(); lp.reset(); for (auto& p : pk) p.reset(); tone.reset(); envF = envS = lpy = 0; }
    void update (const Settings& s)
    {
        if (s.pickup != lastPu)
        {
            const auto& m = pickupModel (s.pickup); lastPu = s.pickup;
            hp.hp (m.hp, 0.7, fs); lp.lp (m.lp, m.lpQ, fs);
            for (int i = 0; i < 3; ++i) { if (m.pk[i].f > 0) pk[i].peak (m.pk[i].f, m.pk[i].q, m.pk[i].db, fs); else pk[i].bypass(); }
        }
        if (s.tone != lastTone) { lastTone = s.tone; tone.lp (700.0 * std::pow (24.0, (double) clampf (s.tone, 0, 1)), 0.62, fs); }
    }
    float trim (const Settings& s) const { return dbToGain (pickupModel (s.pickup).trim + s.inGain); }
    inline float process (float x, float thumb)
    {
        x = hp.process (x); for (auto& p : pk) x = p.process (x); x = lp.process (x); x = tone.process (x);
        if (thumb <= 0.001f) return x;
        // polze: atac més rodó i menys «púa»
        const float a = std::abs (x);
        envF = a > envF ? thumbAttF * envF + (1 - thumbAttF) * a : thumbRelF * envF + (1 - thumbRelF) * a;
        envS = a > envS ? thumbAttS * envS + (1 - thumbAttS) * a : thumbRelS * envS + (1 - thumbRelS) * a;
        const float tr = clampf ((envF / (envS + 1e-5f) - 1.0f) * 0.8f, 0, 1);
        double fc = 9000.0 * (1.0 - 0.72 * thumb) * (1.0 - 0.6 * thumb * tr);
        const float w = (float) (2 * kPi * fc / fs), k = w / (1 + w);
        lpy += k * (x - lpy);
        return lpy * (1.0f - 0.35f * thumb * tr) * (1.0f + 0.25f * thumb);
    }
};

// ---------------- Compressor (òptic-ish, feed-forward)
struct Compressor
{
    double fs = 48000; float ms = 0, g = 0, aA = 0, aR = 0, aD = 0; float grNow = 0;
    void prepare (double sr) { fs = sr; aA = (float) std::exp (-1 / (0.006 * fs)); aR = (float) std::exp (-1 / (0.18 * fs)); aD = (float) std::exp (-1 / (0.002 * fs)); reset(); }
    void reset() { ms = 0; g = 0; grNow = 0; }
    inline float process (float x, float amt, float levelDb)
    {
        const float thr = -14.0f - 24.0f * amt, ratio = 2.0f + 6.0f * amt, knee = 8.0f;
        ms = aD * ms + (1 - aD) * x * x;
        const float ldb = 10.0f * std::log10 (ms + 1e-12f), over = ldb - thr;
        float gc = 0;
        if (over >= knee * 0.5f) gc = over * (1.0f / ratio - 1.0f);
        else if (over > -knee * 0.5f) { const float o = over + knee * 0.5f; gc = (1.0f / ratio - 1.0f) * o * o / (2 * knee); }
        g = gc < g ? aA * g + (1 - aA) * gc : aR * g + (1 - aR) * gc;
        grNow = -g;
        const float makeup = -0.45f * thr * (1.0f - 1.0f / ratio) * 0.5f;
        return x * dbToGain (g + makeup + levelDb);
    }
};

// ---------------- Violí: crescendo automàtic a cada nota (tipus «slow gear»)
struct Swell
{
    double fs = 48000; float envF = 0, envS = 0, ramp = 1, aF = 0, rF = 0, aS = 0, rS = 0; int sinceOnset = 0;
    void prepare (double sr) { fs = sr; aF = (float) std::exp (-1 / (0.0005 * fs)); rF = (float) std::exp (-1 / (0.02 * fs));
                               aS = (float) std::exp (-1 / (0.04 * fs)); rS = (float) std::exp (-1 / (0.35 * fs)); reset(); }
    void reset() { envF = envS = 0; ramp = 1; sinceOnset = 1 << 20; }
    inline float process (float x, float ms)
    {
        const float a = std::abs (x);
        envF = a > envF ? aF * envF + (1 - aF) * a : rF * envF + (1 - rF) * a;
        envS = a > envS ? aS * envS + (1 - aS) * a : rS * envS + (1 - rS) * a;
        ++sinceOnset;
        if (envF > 0.002f && envF > 2.0f * envS + 0.0005f && sinceOnset > (int) (0.08 * fs)) { ramp = 0; sinceOnset = 0; }
        ramp = std::min (1.0f, ramp + (float) (1000.0 / (std::max (20.0f, ms) * fs)));
        const float r = ramp * ramp * (3 - 2 * ramp);
        return x * r;
    }
};

// ---------------- Drive (a 2x)
struct Drive
{
    double fs2 = 192000; Biquad preHp, tone, scoop, shelf; DcBlock dc; TanhAA aa;
    int type = -1; float g = 1, makeup = 1, lastDrive = -1, lastTone = -1;
    void prepare (double sr2) { fs2 = sr2; dc.prepare (fs2); type = -1; reset(); }
    void reset() { preHp.reset(); tone.reset(); scoop.reset(); shelf.reset(); dc.reset(); aa.reset(); }
    void update (int t, float drive, float tn, float grit)
    {
        const float d = clampf (drive * (0.4f + 1.2f * grit), 0, 1.2f);
        if (t == type && d == lastDrive && tn == lastTone) return;
        type = t; lastDrive = d; lastTone = tn;
        scoop.bypass(); shelf.bypass();
        switch (t)
        {
            case drScreamer: preHp.hp (260, 0.5, fs2); g = 1 + d * d * 120; tone.lp (900 + tn * 5200, 0.7, fs2); makeup = 0.9f; break;
            case drRata:     preHp.hp (110, 0.6, fs2); g = 2 + d * d * 450; tone.lp (1300 + tn * 8000, 0.7, fs2); makeup = 0.32f; break;
            case drFuzz:     preHp.hp (60, 0.6, fs2);  g = 3 + d * d * 700; tone.lp (1100 + tn * 5000, 0.6, fs2); scoop.peak (850, 0.8, -5, fs2); makeup = 0.28f; break;
            default:         preHp.hp (40, 0.6, fs2);  g = 1 + d * 5; tone.lp (16000, 0.6, fs2); shelf.highShelf (2200, (tn - 0.5) * 12, fs2); makeup = 1.0f; break;
        }
    }
    inline float process (float x)
    {
        float y;
        switch (type)
        {
            case drScreamer: y = x + 0.55f * aa.process (preHp.process (x) * g); break;
            case drRata:     y = hardKnee (preHp.process (x) * g); break;
            case drFuzz:     y = scoop.process ((aa.process (preHp.process (x) * g + 0.35f) - std::tanh (0.35f)) / 1.4f); break;
            default:         y = shelf.process (aa.process (x * g * 0.6f) / 0.6f); break;
        }
        return dc.process (tone.process (y)) * makeup;
    }
};

// ---------------- Octava: desplaçament granular (dues finestres creuades)
struct Shifter
{
    DelayLine d; float phase = 0, W = 1; double fs = 48000;
    void prepare (double sr) { fs = sr; W = (float) (0.045 * fs); d.init ((int) (W * 2.5f)); reset(); }
    void reset() { d.reset(); phase = 0; }
    inline float process (float x, float ratio)
    {
        d.push (x);
        phase += (1.0f - ratio) / W; phase -= std::floor (phase);
        const float p2 = phase + 0.5f - std::floor (phase + 0.5f);
        const float w1 = std::sin ((float) kPi * phase), w2 = std::sin ((float) kPi * p2);
        return d.read (2 + phase * W) * w1 * w1 + d.read (2 + p2 * W) * w2 * w2;
    }
};
struct Octaver
{
    Shifter dn, up; Biquad lpDn, hpUp; double fs = 48000;
    void prepare (double sr) { fs = sr; dn.prepare (sr); up.prepare (sr); lpDn.lp (1800, 0.6, sr); hpUp.hp (200, 0.6, sr); }
    void reset() { dn.reset(); up.reset(); lpDn.reset(); hpUp.reset(); }
    inline float process (float x, int mode, float mix)
    {
        float o = 0;
        if (mode != ocUp) o += lpDn.process (dn.process (x, 0.5f)) * 1.1f;
        if (mode != ocDown) o += hpUp.process (up.process (x, 2.0f)) * 0.7f;
        return x + mix * o;
    }
};

// ---------------- Ampli (a 2x)
struct AmpModel
{
    double hp, midF, midOff, trebF, bright, gainMin, gainRange; int stages; float bias; bool solid; float sag; double lp; double chimeF, chimeDb; float trim;
};
inline const AmpModel& ampModel (int i)
{
    static const AmpModel m[kNumAmps] = {
        { 20,   800,  0,  3000,  0,   0,  0, 1, 0.00f, true,  0.0f, 20000, 0, 0, 0.0f },     // directe (sense ampli)
        { 70,  1000,  3,  3000,  0,   6, 26, 1, 0.25f, false, 0.45f, 4600, 1800, 2, -1.0f },  // Antic 40 (anys 40, de làmpades, petit)
        { 50,   700, -1,  2500, -3,   0, 16, 1, 0.00f, true,  0.0f, 6500, 0, 0, 0.0f },       // Jazz box (estat sòlid, fosc i gran)
        { 70,   500, -4,  3000,  1.5,   0, 22, 1, 0.10f, false, 0.2f, 9500, 0, 0, 0.0f },       // Americà net (blackface gran)
        { 80,   600, -2,  3000,  2,   4, 30, 1, 0.20f, false, 0.6f, 7500, 0, 0, 0.0f },       // Americà petit (blackface petit)
        { 45,   800,  1,  2800, -1,   0, 18, 1, 0.00f, true,  0.0f, 7500, 0, 0, 0.0f },       // Estat sòlid (càlid, anys 70-80)
        { 90,   750,  2,  3200,  0,  12, 34, 2, 0.15f, false, 0.25f, 6500, 0, 0, -2.0f },    // Californià (alt guany)
        { 80,   900,  3,  3000,  0,   8, 32, 2, 0.20f, false, 0.35f, 6200, 0, 0, -1.5f },     // Boutique (overdrive suau i vocal)
        { 90,  1200,  1,  3000,  4,   6, 28, 1, 0.30f, false, 0.5f, 8000, 2500, 2, -1.0f },   // Britànic (top boost)
    };
    return m[std::max (0, std::min (kNumAmps - 1, i))];
}

struct Amp
{
    double fs2 = 192000; TanhAA aa1, aa2, aa3; Biquad inHp, bright, interLp, bassF, midF, trebF, presF, postLp, chime; DcBlock dc1, dc2;
    int model = -1; float trimG = 1, preG = 1, preNorm = 1, st2G = 1, powG = 1, powNorm = 1, sagEnv = 0, sagA = 0, sagR = 0;
    float key[8] { -1, -1, -1, -1, -1, -1, -1, -1 };
    void prepare (double sr2) { fs2 = sr2; dc1.prepare (fs2); dc2.prepare (fs2); sagA = (float) std::exp (-1 / (0.01 * fs2)); sagR = (float) std::exp (-1 / (0.15 * fs2)); model = -1; reset(); }
    void reset() { for (auto* b : { &inHp, &bright, &interLp, &bassF, &midF, &trebF, &presF, &postLp, &chime }) b->reset(); dc1.reset(); dc2.reset(); aa1.reset(); aa2.reset(); aa3.reset(); sagEnv = 0; }
    void update (const Settings& s)
    {
        const float k[8] = { (float) s.amp, s.gain, s.bass, s.mid, s.treble, s.presence, s.master, s.grit };
        if (std::equal (k, k + 8, key)) return;
        std::copy (k, k + 8, key);
        const auto& m = ampModel (s.amp); model = s.amp; trimG = dbToGain (m.trim);
        inHp.hp (m.hp, 0.7, fs2);
        bright.highShelf (2500, m.bright, fs2);
        interLp.lp (7000, 0.7, fs2);
        const float gr = clampf (s.gain + (s.grit - 0.5f) * 0.7f, 0, 1.2f);
        const float gdb = (float) (m.gainMin + m.gainRange * gr);
        preG = dbToGain (gdb);
        const float slope = 1.0f - std::tanh (m.bias) * std::tanh (m.bias);
        preNorm = 0.3f / std::tanh (0.3f * preG * slope);
        st2G = 1.5f + 4.0f * gr;
        bassF.lowShelf (190, (s.bass - 5) * 2.6, fs2);
        midF.peak (m.midF, 0.8, (s.mid - 5) * 2.4 + m.midOff, fs2);
        trebF.highShelf (m.trebF, (s.treble - 5) * 2.6, fs2);
        presF.highShelf (3500, s.presence * 8.0, fs2);
        postLp.lp (m.lp, 0.75, fs2);
        if (m.chimeDb != 0) chime.peak (m.chimeF, 1.6, m.chimeDb, fs2); else chime.bypass();
        powG = dbToGain (-10.0f + s.master * 26.0f);
        powNorm = 0.5f / std::tanh (0.5f * powG);
    }
    inline float process (float x)
    {
        const auto& m = ampModel (model);
        if (model == amDirect) return x;
        x = bright.process (inHp.process (x));
        float v = m.solid ? ssClip (x * preG) : aa1.process (x * preG + m.bias) - std::tanh (m.bias);
        v = dc1.process (v) * preNorm;
        if (m.stages == 2) { v = interLp.process (v); v = dc2.process (aa2.process (v * st2G + m.bias * 0.5f) - std::tanh (m.bias * 0.5f)) * (0.35f / std::tanh (0.35f * st2G)); }
        v = trebF.process (midF.process (bassF.process (v)));
        const float pg = powG * (1.0f - m.sag * 0.35f * sagEnv);
        float p = (m.solid ? ssClip (v * pg) : aa3.process (v * pg + 0.04f) - std::tanh (0.04f)) * powNorm;
        const float a = std::abs (p);
        sagEnv = a > sagEnv ? sagA * sagEnv + (1 - sagA) * a : sagR * sagEnv + (1 - sagR) * a;
        return chime.process (postLp.process (presF.process (p))) * trimG;
    }
};

// ---------------- Altaveu i micro
struct CabModel { double hp, hpQ, lp, lpQ, lp2; struct Pk { double f, q, db; } pk[5]; float trim; };
inline const CabModel& cabModel (int i)
{
    static const CabModel m[kNumCabs] = {
        { 20, 0.7, 20000, 0.7, 20000, { { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 } }, 0.0f },
        { 80, 1.1, 5200, 0.9, 7500,  { { 450, 1.2, -2 }, { 1700, 1.5, 2 }, { 110, 1.3, 3.5 }, { 2900, 3.0, 2.0 }, { 4200, 4.0, -4 } }, 0.0f },       // 1x12 obert
        { 60, 1.2, 3900, 0.8, 6000,  { { 180, 1.0, 2.5 }, { 1000, 1.0, -1.5 }, { 2600, 2.0, 1 }, { 3600, 3.0, -3 }, { 90, 1.6, 1 } }, 1.0f },     // 1x15 jazz
        { 70, 1.0, 5800, 1.0, 8500,  { { 600, 1.0, -2 }, { 2400, 2.0, 2.5 }, { 100, 1.3, 2 }, { 3300, 3.5, 1.5 }, { 5000, 4.0, -3.5 } }, 0.0f },  // 2x12 obert
        { 85, 1.5, 5000, 1.2, 7000,  { { 105, 1.4, 4.5 }, { 420, 1.0, -2.5 }, { 2800, 1.8, 3 }, { 1600, 2.5, 1.5 }, { 4600, 3.5, -4 } }, -1.5f },    // 4x12 tancat
        { 55, 0.7, 14000, 0.7, 18000, { { 200, 1.0, 1 }, { 2600, 1.0, -1 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 } }, 0.0f },                     // micro de sala (sense altaveu)
    };
    return m[std::max (0, std::min (kNumCabs - 1, i))];
}

struct Cab
{
    double fs = 48000; Biquad hp, lp1, lp2, pk[5], mic; int key = -1; float lastMic = -1, trimG = 1;
    void prepare (double sr) { fs = sr; key = -1; lastMic = -1; reset(); }
    void reset() { hp.reset(); lp1.reset(); lp2.reset(); for (auto& p : pk) p.reset(); mic.reset(); }
    void update (int c, float micPos)
    {
        if (c != key)
        {
            key = c; const auto& m = cabModel (c); trimG = dbToGain (m.trim);
            hp.hp (m.hp, m.hpQ, fs); lp1.lp (m.lp, m.lpQ, fs); lp2.lp (m.lp2, 0.6, fs);
            for (int i = 0; i < 5; ++i) { if (m.pk[i].f > 0) pk[i].peak (m.pk[i].f, m.pk[i].q, m.pk[i].db, fs); else pk[i].bypass(); }
        }
        if (micPos != lastMic) { lastMic = micPos; mic.highShelf (2500, 3.0 - 9.0 * micPos, fs); }
    }
    inline float process (float x)
    {
        x = hp.process (x); for (auto& p : pk) x = p.process (x);
        x = lp2.process (lp1.process (x));
        return mic.process (x) * trimG;
    }
};

// primeres reflexions: el so de la sala on hi ha l'ampli (mono → estèreo)
struct RoomEarly
{
    DelayLine d; Biquad lp; double fs = 48000; int tl[4] {}, trr[4] {};
    void prepare (double sr)
    {
        fs = sr; d.init ((int) (0.04 * fs)); lp.lp (5200, 0.6, fs);
        const double L[4] = { 5.3, 11.7, 17.1, 23.9 }, R[4] = { 6.9, 13.1, 19.7, 27.3 };
        for (int i = 0; i < 4; ++i) { tl[i] = (int) (L[i] * 0.001 * fs); trr[i] = (int) (R[i] * 0.001 * fs); }
    }
    void reset() { d.reset(); lp.reset(); }
    inline void process (float x, float amt, float& l, float& r)
    {
        d.push (lp.process (x));
        static const float g[4] = { 0.5f, 0.36f, 0.27f, 0.2f };
        float a = 0, b = 0; for (int i = 0; i < 4; ++i) { a += g[i] * d.tap (tl[i]); b += g[i] * d.tap (trr[i]); }
        l = x + amt * a * 0.9f; r = x + amt * b * 0.9f;
    }
};

// ---------------- Modulació (estèreo)
struct Modulation
{
    double fs = 48000; DelayLine dl, dr; double ph = 0, ph2 = 0; float drift = 0, driftT = 0; uint32_t rng = 22222u;
    void prepare (double sr) { fs = sr; dl.init ((int) (0.04 * fs)); dr.init ((int) (0.04 * fs)); reset(); }
    void reset() { dl.reset(); dr.reset(); ph = 0; ph2 = 0.25; drift = driftT = 0; }
    inline void process (float& l, float& r, int type, float rate, float depth, float mix)
    {
        const float inL = l, inR = r;
        dl.push (inL); dr.push (inR);
        ph += rate / fs; if (ph >= 1) ph -= 1;
        const float sA = (float) std::sin (2 * kPi * ph), sB = (float) std::cos (2 * kPi * ph);
        const float ms = (float) (0.001 * fs);
        switch (type)
        {
            case mdChorus:
            {
                const float wl = dl.read (ms * (7.0f + depth * 3.0f * sA)), wr = dr.read (ms * (7.0f + depth * 3.0f * sB));
                l = inL * (1 - 0.35f * mix) + wl * 0.75f * mix; r = inR * (1 - 0.35f * mix) + wr * 0.75f * mix; break;
            }
            case mdDouble:   // dos retards curts lleugerament desafinats, un a cada costat
            {
                if ((rng = rng * 1664525u + 1013904223u) % 4096u == 0) driftT = (float) ((rng >> 8) & 1023) / 1023.0f * 2 - 1;
                drift += (driftT - drift) * 0.00005f;
                const float a = depth * 0.7f;
                const float wl = dr.read (ms * (14.0f + a * (0.6f * sA + 0.4f * drift))), wr = dl.read (ms * (21.0f + a * (0.6f * sB - 0.4f * drift)));
                l = inL + wl * 0.6f * mix; r = inR + wr * 0.6f * mix; break;
            }
            case mdVibrato:
            {
                const float wl = dl.read (ms * (5.0f + depth * 4.0f * sA)), wr = dr.read (ms * (5.0f + depth * 4.0f * sA));
                l = inL + (wl - inL) * mix; r = inR + (wr - inR) * mix; break;
            }
            default:         // trèmolo (estil ampli antic, una mica arrodonit)
            {
                const float t = 0.5f + 0.5f * sA, shaped = t * t * (3 - 2 * t);
                const float gg = 1.0f - depth * shaped;
                l = inL + (inL * gg - inL) * mix; r = inR + (inR * gg - inR) * mix; break;
            }
        }
    }
};

// ---------------- Eco
struct Echo
{
    double fs = 48000; DelayLine dl, dr; Biquad lpL, lpR, hpL, hpR; Smooth tL, tR; double wow = 0, flut = 0;
    // revers
    int revPos = 0; float fbL = 0, fbR = 0;
    void prepare (double sr) { fs = sr; dl.init ((int) (2.6 * fs)); dr.init ((int) (2.6 * fs)); tL.snap ((float) (0.35 * fs)); tR.snap ((float) (0.35 * fs)); reset(); }
    void reset() { dl.reset(); dr.reset(); lpL.reset(); lpR.reset(); hpL.reset(); hpR.reset(); wow = flut = 0; revPos = 0; fbL = fbR = 0; }
    void update (const Settings& s, double bpm, int n)
    {
        double ms = s.dlyMs;
        if (s.dlySync > 0 && bpm > 20) ms = syncBeats (s.dlySync) * 60000.0 / bpm;
        ms = std::max (20.0, std::min (2400.0, ms));
        const float d = (float) (ms * 0.001 * fs);
        tL.set (d, n * 4); tR.set (s.dlyType == dlDigital ? d + (float) (0.012 * fs) : d, n * 4);
        double toneHz = s.dlyType == dlAnalog ? 1200 + 3000 * s.dlyTone : s.dlyType == dlTape ? 1800 + 5500 * s.dlyTone : 2500 + 15000 * s.dlyTone;
        lpL.lp (toneHz, 0.6, fs); lpR.lp (toneHz, 0.6, fs);
        const double hpHz = s.dlyType == dlTape ? 140 : s.dlyType == dlAnalog ? 90 : 60;
        hpL.hp (hpHz, 0.6, fs); hpR.hp (hpHz, 0.6, fs);
    }
    inline void process (float& l, float& r, const Settings& s, float mix)
    {
        const float fb = clampf (s.dlyFb, 0, 0.95f);
        const float dL = tL.next(), dR = tR.next();
        float wl, wr;
        if (s.dlyType == dlReverse)
        {
            // es reprodueix al revés el tros anterior; finestres suaus als extrems
            const int T = std::max (64, (int) dL);
            const float p = (float) revPos / (float) T;
            const float win = std::min (1.0f, std::min (p, 1.0f - p) * 12.0f);
            const int back = revPos * 2;   // llegim cap enrere: com més avança, més lluny
            wl = dl.tap (std::min (back, dl.mask - 4)) * win; wr = dr.tap (std::min (back, dr.mask - 4)) * win;
            if (++revPos >= T) revPos = 0;
            dl.push (l + fbL * fb); dr.push (r + fbR * fb);
            fbL = lpL.process (wl); fbR = lpR.process (wr);
            wl = fbL; wr = fbR;
        }
        else
        {
            float mod = 0;
            if (s.dlyType == dlTape) { wow += 0.55 / fs; flut += 5.7 / fs; if (wow > 1) wow -= 1; if (flut > 1) flut -= 1;
                                       mod = (float) (fs * (0.0014 * std::sin (2 * kPi * wow) + 0.00012 * std::sin (2 * kPi * flut))); }
            else if (s.dlyType == dlAnalog) { wow += 0.35 / fs; if (wow > 1) wow -= 1; mod = (float) (fs * 0.0004 * std::sin (2 * kPi * wow)); }
            wl = dl.read (std::max (2.0f, dL + mod)); wr = dr.read (std::max (2.0f, dR + mod));
            float fl = hpL.process (lpL.process (wl)), fr = hpR.process (lpR.process (wr));
            if (s.dlyType == dlTape || s.dlyType == dlAnalog) { fl = std::tanh (fl * 1.3f) / 1.3f; fr = std::tanh (fr * 1.3f) / 1.3f; }
            if (s.dlyType == dlPingPong) { dl.push ((l + r) * 0.5f + fr * fb); dr.push (fl * fb); }
            else { dl.push (l + fl * fb); dr.push (r + fr * fb); }
            wl = fl; wr = fr;
        }
        l += wl * mix; r += wr * mix;
    }
};

// ---------------- Espai: FDN de 8 línies (+ molla)
struct Reverb
{
    static constexpr int N = 8;
    double fs = 48000; DelayLine line[N], pre; float len[N] {}, gfb[N] {}, lpS[N] {}, lpK = 0.5f; double lfo = 0;
    struct AP { DelayLine d; int n = 1; float g = 0.6f; inline float process (float x) { const float v = d.tap (n - 1); const float w = x + g * v; d.push (w); return v - g * w; } };
    AP diff[4]; float sp[16] {}; float spA = 0.62f; Biquad springHp, springBp, outHpL, outHpR;
    int type = -1; float keyDecay = -1, keyTone = -1;
    void prepare (double sr)
    {
        fs = sr; pre.init ((int) (0.25 * fs));
        for (auto& l : line) l.init ((int) (0.2 * fs));
        const double dms[4] = { 4.7, 3.6, 12.7, 9.3 };
        for (int i = 0; i < 4; ++i) { diff[i].d.init ((int) (0.02 * fs)); diff[i].n = (int) (dms[i] * 0.001 * fs); }
        springHp.hp (260, 0.7, fs); springBp.bp (1900, 1.2, fs);
        outHpL.hp (90, 0.7, fs); outHpR.hp (90, 0.7, fs);
        type = -1; reset();
    }
    void reset() { for (auto& l : line) l.reset(); pre.reset(); for (auto& a : diff) a.d.reset(); std::fill (lpS, lpS + N, 0.0f); std::fill (sp, sp + 16, 0.0f);
                   springHp.reset(); springBp.reset(); outHpL.reset(); outHpR.reset(); }
    void update (int t, float decay, float tone)
    {
        if (t == type && decay == keyDecay && tone == keyTone) return;
        type = t; keyDecay = decay; keyTone = tone;
        static const double base[N] = { 29.7, 37.1, 41.1, 43.7, 47.9, 53.3, 59.9, 67.7 };
        double size, rtLo, rtHi, damp, dif;
        switch (t)
        {
            case rvRoom:   size = 0.45; rtLo = 0.3; rtHi = 1.3; damp = 5000; dif = 0.55; break;
            case rvClub:   size = 0.7;  rtLo = 0.6; rtHi = 2.2; damp = 3800; dif = 0.6;  break;
            case rvHall:   size = 1.45; rtLo = 1.4; rtHi = 5.5; damp = 4500; dif = 0.7;  break;
            case rvPlate:  size = 0.85; rtLo = 0.9; rtHi = 4.5; damp = 9000; dif = 0.75; break;
            default:       size = 0.38; rtLo = 0.8; rtHi = 3.2; damp = 4200; dif = 0.5;  break;   // molla
        }
        const double rt = rtLo + (rtHi - rtLo) * decay;
        for (int i = 0; i < N; ++i)
        {
            len[i] = (float) (base[i] * size * 0.001 * fs);
            gfb[i] = (float) std::pow (10.0, -3.0 * len[i] / (rt * fs));
        }
        const double dHz = damp * (0.35 + 1.3 * tone);
        lpK = (float) (1 - std::exp (-2 * kPi * dHz / fs));
        for (auto& a : diff) a.g = (float) dif;
    }
    inline void process (float inL, float inR, float preMs, float& outL, float& outR)
    {
        pre.push ((inL + inR) * 0.5f);
        float x = pre.read (std::max (1.0f, preMs * 0.001f * (float) fs));
        if (type == rvSpring)
        {
            x = springHp.process (x);
            for (int i = 0; i < 16; ++i) { const float y = -spA * x + sp[i]; sp[i] = x + spA * y; x = y; }   // dispersió: el «xiu» de la molla
            x += 0.4f * springBp.process (x);
        }
        for (auto& a : diff) x = a.process (x);
        lfo += 0.7 / fs; if (lfo > 1) lfo -= 1;
        const float mo = (type == rvHall || type == rvPlate) ? (float) (0.0004 * fs) : (float) (0.0001 * fs);
        float o[N]; float sum = 0;
        for (int i = 0; i < N; ++i)
        {
            const float m = mo * (float) std::sin (2 * kPi * (lfo + i * 0.125));
            float v = line[i].read (std::max (2.0f, len[i] + m));
            lpS[i] += lpK * (v - lpS[i]); v = lpS[i];
            o[i] = v; sum += v;
        }
        const float h = sum * (2.0f / N);
        float l = 0, r = 0;
        for (int i = 0; i < N; ++i)
        {
            const float fb = (o[i] - h) * gfb[i];
            line[i].push (fb + ((i & 1) ? -x : x) * 0.5f);
            if (i & 1) r += o[i] * ((i & 2) ? -1.0f : 1.0f); else l += o[i] * ((i & 2) ? -1.0f : 1.0f);
        }
        outL = outHpL.process (l * 0.5f); outR = outHpR.process (r * 0.5f);
    }
};

// ---------------- Sortida: època, amplada, calidesa
struct Output
{
    double fs = 48000; Biquad hpL, hpR, lpL, lpR, lsL, lsR, hsL, hsR; float key[2] { -9, -9 };
    void prepare (double sr) { fs = sr; key[0] = key[1] = -9; reset(); }
    void reset() { for (auto* b : { &hpL, &hpR, &lpL, &lpR, &lsL, &lsR, &hsL, &hsR }) b->reset(); }
    void update (float era, float warmth)
    {
        if (era == key[0] && warmth == key[1]) return;
        key[0] = era; key[1] = warmth;
        const double hpF = 20 * std::pow (17.0, (double) era), lpF = 20000 * std::pow (3200.0 / 20000.0, (double) era);
        hpL.hp (hpF, 0.75, fs); hpR.hp (hpF, 0.75, fs); lpL.lp (lpF, 0.8, fs); lpR.lp (lpF, 0.8, fs);
        lsL.lowShelf (300, warmth * 3.0, fs); lsR.lowShelf (300, warmth * 3.0, fs);
        hsL.highShelf (3000, -warmth * 4.5, fs); hsR.highShelf (3000, -warmth * 4.5, fs);
    }
    inline void process (float& l, float& r, float era, float width)
    {
        if (era > 0.001f) { l = lpL.process (hpL.process (l)); r = lpR.process (hpR.process (r)); }
        l = hsL.process (lsL.process (l)); r = hsR.process (lsR.process (r));
        const float w = width * (1.0f - era * 0.9f);
        const float m = 0.5f * (l + r), s = 0.5f * (l - r) * w;
        l = m + s; r = m - s;
    }
};

// ================================================================== motor
struct Engine
{
    double fs = 48000;
    Guitar guitar; Compressor comp; Swell swell; Drive drive; Octaver oct; Amp amp; Cab cab; RoomEarly room;
    Modulation mod; Echo echo; Reverb rev; Output out;
    static constexpr int kOs = 4;   // sobremostreig de drive i ampli
    Chain6 osUp, osDn; DcBlock dcIn;
    Smooth gIn, gOut, mixMod, mixDly, mixRev, mixOct, mixRoom;
    // mesures
    float inPeak = 0, outPeak = 0, compGr = 0;

    void prepare (double sr)
    {
        fs = sr;
        guitar.prepare (sr); comp.prepare (sr); swell.prepare (sr); drive.prepare (sr * kOs); oct.prepare (sr);
        amp.prepare (sr * kOs); cab.prepare (sr); room.prepare (sr); mod.prepare (sr); echo.prepare (sr); rev.prepare (sr); out.prepare (sr);
        const double fc = std::min (18500.0, sr * 0.41);
        osUp.lpButter12 (fc, sr * kOs); osDn.lpButter12 (fc, sr * kOs); dcIn.prepare (sr);
        reset();
    }
    void reset()
    {
        guitar.reset(); comp.reset(); swell.reset(); drive.reset(); oct.reset(); amp.reset(); cab.reset(); room.reset();
        mod.reset(); echo.reset(); rev.reset(); out.reset(); osUp.reset(); osDn.reset(); dcIn.reset();
        inPeak = outPeak = 0; first = true;
    }

    // L i R: entrada (mono: L == R al contingut) i sortida estèreo
    void process (float* L, float* R, int n, const Settings& s, double bpm = 120)
    {
        const float amb = clampf (s.ambience * 2.0f, 0, 2.0f);
        guitar.update (s);
        drive.update (s.driveType, s.drive, s.driveTone, s.grit);
        amp.update (s);
        cab.update (s.cab, s.micPos);
        echo.update (s, bpm, n);
        rev.update (s.revType, s.revDecay, s.revTone);
        out.update (s.era, s.warmth);

        auto target = [&] (Smooth& sm, float v) { if (first) sm.snap (v); else sm.set (v, n); };
        target (gIn, guitar.trim (s));
        target (gOut, dbToGain (s.outGain));
        target (mixOct, s.octOn ? s.octMix : 0.0f);
        target (mixRoom, s.cabOn ? s.room : 0.0f);
        target (mixMod, s.modOn ? std::min (1.0f, s.modMix * (0.5f + 0.5f * amb)) : 0.0f);
        target (mixDly, s.dlyOn ? std::min (1.0f, s.dlyMix * amb) : 0.0f);
        target (mixRev, s.revOn ? std::min (1.0f, s.revMix * amb) : 0.0f);
        first = false;

        float ip = 0, op = 0;
        const float drvLvl = dbToGain (s.driveLevel);
        const bool needOs = s.driveOn || (s.ampOn && s.amp != amDirect);
        for (int i = 0; i < n; ++i)
        {
            float x = 0.5f * (L[i] + R[i]);
            ip = std::max (ip, std::abs (x));
            x = dcIn.process (x) * gIn.next();
            x = guitar.process (x, s.thumb);
            if (s.compOn) x = comp.process (x, s.comp, s.compLevel); else comp.grNow = 0;
            if (s.swellOn) x = swell.process (x, s.swellMs);
            if (needOs)
            {
                float y = 0;
                for (int k = 0; k < kOs; ++k)
                {
                    float a = osUp.process (k == 0 ? (float) kOs * x : 0.0f);
                    if (s.driveOn) a = drive.process (a) * drvLvl;
                    if (s.ampOn) a = amp.process (a);
                    a = osDn.process (a);
                    if (k == 0) y = a;
                }
                x = y;
            }
            const float mo = mixOct.next();
            if (s.octOn || mo > 0.0001f) x = oct.process (x, s.octMode, mo);
            if (s.cabOn) x = cab.process (x);
            float l, r;
            const float rm = mixRoom.next();
            if (rm > 0.0001f) room.process (x, rm, l, r); else { room.d.push (0); l = r = x; }
            const float mm = mixMod.next();
            if (mm > 0.0001f || s.modOn) mod.process (l, r, s.modType, s.modRate, s.modDepth, mm);
            const float dm = mixDly.next();
            if (s.dlyOn || dm > 0.0001f) echo.process (l, r, s, dm);
            const float rmx = mixRev.next();
            if (s.revOn || rmx > 0.0001f)
            {
                float wl, wr; rev.process (l, r, s.revPre, wl, wr);
                l = l * (1 - 0.25f * rmx) + wl * rmx; r = r * (1 - 0.25f * rmx) + wr * rmx;
            }
            out.process (l, r, s.era, s.width);
            const float g = gOut.next();
            l *= g; r *= g;
            // seguretat: res per sobre de 0 dBFS (genolls suaus a partir de −1 dB)
            if (std::abs (l) > 0.89f) l = (l > 0 ? 1.0f : -1.0f) * (0.89f + 0.11f * std::tanh ((std::abs (l) - 0.89f) / 0.11f));
            if (std::abs (r) > 0.89f) r = (r > 0 ? 1.0f : -1.0f) * (0.89f + 0.11f * std::tanh ((std::abs (r) - 0.89f) / 0.11f));
            L[i] = l; R[i] = r;
            op = std::max (op, std::max (std::abs (l), std::abs (r)));
        }
        inPeak = ip; outPeak = op; compGr = comp.grNow;
    }
private:
    bool first = true;
};

} // namespace blau
