// ChampinAudio Paella — DSP (C++17 pur, sense JUCE, perquè es pugui provar fora del DAW)
//
// Cadena: Sofregit -> Brou -> [sobremostreig: Socarrat -> Safrà] -> Paella -> Al punt -> Sortida
// Tot l'estat intern és en double. Cap reserva de memòria a l'àudio: tot són std::array.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace paella
{
constexpr double kPi = 3.14159265358979323846;
inline double dbToGain (double db) { return std::pow (10.0, db / 20.0); }
inline double gainToDb (double g)  { return 20.0 * std::log10 (std::max (g, 1.0e-12)); }
inline double clampd (double v, double lo, double hi) { return std::min (hi, std::max (lo, v)); }

// ============================================================================ Biquad (TDF-II), 2 canals
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1[2] { 0, 0 }, z2[2] { 0, 0 };

    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    inline double process (double x, int ch)
    {
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return y;
    }
    void set (double B0, double B1, double B2, double A0, double A1, double A2)
    {
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    static double safeF (double fs, double f) { return clampd (f, 1.0, fs * 0.45); }
    void lowpass (double fs, double f, double q)
    {
        const double w = 2 * kPi * safeF (fs, f) / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highpass (double fs, double f, double q)
    {
        const double w = 2 * kPi * safeF (fs, f) / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void allpass (double fs, double f, double q)
    {
        const double w = 2 * kPi * safeF (fs, f) / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 - al, -2 * c, 1 + al, 1 + al, -2 * c, 1 - al);
    }
    void lowShelf (double fs, double f, double db, double q)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * safeF (fs, f) / fs;
        const double c = std::cos (w), al = std::sin (w) / (2 * q), sa = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * c + sa), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sa),
             (A + 1) + (A - 1) * c + sa, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sa);
    }
    void highShelf (double fs, double f, double db, double q)
    {
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * safeF (fs, f) / fs;
        const double c = std::cos (w), al = std::sin (w) / (2 * q), sa = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + sa), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sa),
             (A + 1) - (A - 1) * c + sa, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sa);
    }
};

// ============================================================================ Crossover Linkwitz-Riley de 4t ordre
// Greu i agut queden en fase; la suma és un passa-tot de 2n ordre (Q = 0,7071) a la mateixa freqüència.
struct LR4
{
    Biquad lp1, lp2, hp1, hp2;
    void set (double fs, double f)
    {
        const double q = 0.70710678118654752;
        lp1.lowpass (fs, f, q); lp2 = lp1; lp2.reset();
        hp1.highpass (fs, f, q); hp2 = hp1; hp2.reset();
    }
    void reset() { lp1.reset(); lp2.reset(); hp1.reset(); hp2.reset(); }
    inline void split (double x, int ch, double& lo, double& hi)
    {
        lo = lp2.process (lp1.process (x, ch), ch);
        hi = hp2.process (hp1.process (x, ch), ch);
    }
};

// ============================================================================ Paràmetres que arriben a cada bloc
struct Settings
{
    double coccio   = 0.45;   // 0..1
    double hpfHz    = 20;
    double tiltDb   = 0;
    double brou     = 0.40;   // 0..1
    double ratio    = 2;
    double attackMs = 10;
    double scHpfHz  = 90;
    double mix      = 1.0;    // 0..1
    double soc      = 0.25;   // 0..1
    double socHz    = 160;
    bool   tube     = false;
    double safra    = 0.15;   // 0..1
    double safraHz  = 8000;
    double width    = 1.0;    // amplada base
    double mojo     = 0.4;    // 0..1: el knob de la paella (amplada + harmònics al Side)
    double monoHz   = 120;    // < 40 = Off
    double empentaDb = 0;
    double ceilingDb = -1.0;
    double releaseMs = 300;
    bool   autoRelease = true;
    double outDb    = 0;
    double llenya   = 0.45;   // la màgia: cop, detall i obertura (0 = transparent)
    bool   llimona  = false;
    bool   diumenge = false;
};

// ============================================================================ La macro Cocció
// 45 % = "al punt": tot sona tal com està ajustat. Per sota s'aprima, per sobre s'escalfa.
struct Heat
{
    double h = 1;          // multiplicador de Socarrat i Safrà (0..2)
    double brouOffsetDb = 0;
    double brouMix = 1;    // el Brou s'esvaeix a la zona Cru
    double attackMul = 1;

    static Heat from (double m)
    {
        Heat r;
        m = clampd (m, 0, 1);
        if (m <= 0.45) r.h = m / 0.45;
        else           r.h = 1.0 + (m - 0.45) / 0.55;
        r.brouOffsetDb = r.h <= 1 ? 6.0 * (1.0 - r.h) : -6.0 * (r.h - 1.0);
        r.brouMix = std::min (1.0, r.h);
        const double s = clampd ((m - 0.55) / 0.25, 0, 1);
        r.attackMul = 1.0 + 0.5 * s;
        return r;
    }
};

// ============================================================================ 1 · Sofregit
struct Sofregit
{
    Biquad hp, lowSh, highSh;
    double fs = 48000, lastHp = -1, lastTilt = 1e9;
    void prepare (double sr) { fs = sr; lastHp = -1; lastTilt = 1e9; reset(); }
    void reset() { hp.reset(); lowSh.reset(); highSh.reset(); }
    void update (double hpHz, double tiltDb)
    {
        if (hpHz != lastHp) { hp.highpass (fs, hpHz, 0.70710678); lastHp = hpHz; }
        if (tiltDb != lastTilt)
        {
            lowSh.lowShelf (fs, 800, -tiltDb * 0.5, 0.5);
            highSh.highShelf (fs, 800, tiltDb * 0.5, 0.5);
            lastTilt = tiltDb;
        }
    }
    inline double process (double x, int ch) { return highSh.process (lowSh.process (hp.process (x, ch), ch), ch); }
};

// ============================================================================ 2 · Brou (compressor de bus)
struct Brou
{
    double fs = 48000;
    Biquad scHp; double lastSc = -1;
    double power = 0, fast = 0, slow = 0, env = 0;
    double rmsCoef = 0;
    double grNow = 0;   // dB de reducció (positiu)

    void prepare (double sr) { fs = sr; lastSc = -1; rmsCoef = 1.0 - std::exp (-1.0 / (0.010 * fs)); reset(); }
    void reset() { scHp.reset(); power = fast = slow = env = grNow = 0; }

    static double reduction (double xdb, double thr, double ratio, double knee)
    {
        const double over = xdb - thr, slope = 1.0 - 1.0 / ratio;
        if (2 * over < -knee) return 0;
        if (2 * std::abs (over) <= knee) { const double t = over + knee * 0.5; return slope * t * t / (2 * knee); }
        return slope * over;
    }
    static double coef (double seconds, double sr) { return std::exp (-1.0 / (std::max (seconds, 1.0e-5) * sr)); }

    // Processa en lloc; retorna la reducció màxima del bloc (dB)
    double process (float* l, float* r, int n, const Settings& s, const Heat& h)
    {
        if (s.scHpfHz != lastSc) { scHp.highpass (fs, s.scHpfHz, 0.70710678); lastSc = s.scHpfHz; }
        const double thr = -4.0 - 26.0 * s.brou + h.brouOffsetDb;
        const double makeup = 0.5 * std::max (0.0, -thr) * (1.0 - 1.0 / s.ratio);
        const double mix = clampd (s.mix * h.brouMix, 0, 1);
        const double aC  = coef (s.attackMs * h.attackMul * 1.0e-3, fs);
        const double rC  = coef (s.releaseMs * 1.0e-3, fs);
        const double fR  = coef (0.600, fs), sA = coef (0.400, fs), sR = coef (1.200, fs);
        double maxGr = 0;
        for (int i = 0; i < n; ++i)
        {
            const double xl = l[i], xr = r ? r[i] : xl;
            const double sl = scHp.process (xl, 0), sr = scHp.process (xr, 1);
            power += rmsCoef * (0.5 * (sl * sl + sr * sr) - power);
            const double xdb = 10.0 * std::log10 (power + 1.0e-20) + 3.0; // +3: RMS d'un sinus = pic
            const double t = reduction (xdb, thr, s.ratio, 6.0);
            double gr;
            if (s.autoRelease)
            {
                fast = t > fast ? aC * fast + (1 - aC) * t : fR * fast + (1 - fR) * t;
                slow = t > slow ? sA * slow + (1 - sA) * t : sR * slow + (1 - sR) * t;
                gr = std::max (fast, slow);
                env = gr;
            }
            else
            {
                env = t > env ? aC * env + (1 - aC) * t : rC * env + (1 - rC) * t;
                gr = env;
            }
            maxGr = std::max (maxGr, gr);
            const double g = dbToGain (makeup - gr);
            const double wl = xl * g, wr = xr * g;
            l[i] = (float) (xl + mix * (wl - xl));
            if (r) r[i] = (float) (xr + mix * (wr - xr));
        }
        grNow = maxGr * mix;
        return grNow;
    }
};

// ============================================================================ 3 i 4 · Socarrat i Safrà (a la freqüència sobremostrejada)
struct Color
{
    double fs = 96000;
    Biquad socLp, harmLp, dc, safHp1, safHp2, safLp;
    double airLp[2] { 0, 0 }, airCoef = 0, hiPw[2] { 0, 0 }, allPw[2] { 0, 0 };
    double socEnv[2] { 0, 0 }, env[2] { 0, 0 }, envCoef = 0;
    double lastSocHz = -1, lastSafHz = -1;
    double activity = 0; // quant de color afegeix (0..1), per a la interfície

    void prepare (double sr)
    {
        fs = sr; lastSocHz = lastSafHz = -1;
        dc.highpass (fs, 20.0, 0.70710678);
        envCoef = 1.0 - std::exp (-1.0 / (0.020 * fs));
        reset();
    }
    void reset() { socLp.reset(); harmLp.reset(); dc.reset(); safHp1.reset(); safHp2.reset(); safLp.reset(); airLp[0] = airLp[1] = hiPw[0] = hiPw[1] = allPw[0] = allPw[1] = 0;
                   socEnv[0] = socEnv[1] = env[0] = env[1] = 0; activity = 0; }

    // Harmònics purs (polinomis de Txebixov) d'un senyal normalitzat a pic ~1: no porten la nota original,
    // així el socarrat dona cos sense apujar el volum. Cinta = 3r harmònic; Vàlvula = 2n (i una mica de 3r).
    static inline double t2 (double n) { return 2.0 * n * n - 1.0; }
    static inline double t3 (double n) { return (4.0 * n * n - 3.0) * n; }

    // Socarrat en paral·lel: el senyal sec no passa per cap filtre (no es perd el cop del bombo).
    // Es genera el greu saturat a part, només els harmònics, i se suma.
    void process (float* l, float* r, int n, const Settings& s, const Heat& h)
    {
        if (s.socHz != lastSocHz)
        {
            socLp.lowpass (fs, s.socHz, 0.70710678);
            harmLp.lowpass (fs, std::min (s.socHz * 5.0, 1500.0), 0.70710678);
            lastSocHz = s.socHz;
        }
        if (s.safraHz != lastSafHz)
        {
            // amb 8 kHz: els harmònics naixen de 3-6 kHz (i cauen a 6-12, que se senten) i l'aire obri des de 8
            safHp1.highpass (fs, s.safraHz * 0.375, 0.70710678);
            safLp.lowpass   (fs, s.safraHz * 0.75, 0.70710678);
            safHp2.highpass (fs, s.safraHz * 0.75, 0.70710678);
            airCoef = 1.0 - std::exp (-2.0 * kPi * s.safraHz / fs);
            lastSafHz = s.safraHz;
        }
        const double soc = clampd (s.soc * h.h, 0, 1);
        const double saf = clampd (s.safra * h.h, 0, 1);
        const double wSoc = std::pow (soc, 1.6);   // de fàbrica ~4 % d'harmònic, amb més recorregut a dalt
        const double wSaf = saf;
        double act = 0;
        float* ch[2] { l, r };
        for (int c = 0; c < (r ? 2 : 1); ++c)
        {
            float* x = ch[c];
            for (int i = 0; i < n; ++i)
            {
                double y = x[i];
                if (wSoc > 0)
                {
                    const double lo = socLp.process (y, c);
                    socEnv[c] += envCoef * (std::abs (lo) - socEnv[c]);
                    const double e = socEnv[c] * 1.5707963 + 1.0e-9;   // ~pic del greu
                    const double nl = clampd (lo / e, -1.0, 1.0);
                    const double harm = s.tube ? t2 (nl) + 0.3 * t3 (nl) : t3 (nl);
                    const double add = dc.process (harmLp.process (harm, c), c) * e * wSoc;
                    y += add;
                    act = std::max (act, std::abs (add));
                }
                if (wSaf > 0)
                {
                    const double g = safLp.process (safHp1.process (y, c), c);
                    env[c] += envCoef * (std::abs (g) - env[c]);
                    const double e = env[c] * 1.5707963 + 1.0e-9;
                    const double nrm = clampd (g / e, -1, 1);
                    const double harm = safHp2.process (t2 (nrm), c) * e;
                    airLp[c] += airCoef * (y - airLp[c]);
                    const double air = y - airLp[c];
                    // si els aguts ja manen (sibilants, plats oberts), el safrà afluixa perquè no xiule
                    hiPw[c] += envCoef * (air * air - hiPw[c]); allPw[c] += envCoef * (y * y - allPw[c]);
                    const double ratio = std::sqrt (hiPw[c] / (allPw[c] + 1.0e-12));
                    const double ease = clampd (0.45 / (ratio + 1.0e-9), 0.35, 1.0);
                    y += wSaf * ease * (1.2 * harm + 0.9 * air);
                }
                x[i] = (float) y;
            }
        }
        activity = clampd (0.5 * (soc + saf) + act, 0, 1);
    }
};

// ============================================================================ La llenya (la màgia)
// Un sol control amb quatre coses alhora: cop (realça els atacs de cada banda), detall (puja el que
// queda amagat en mitjos i aguts), obertura (aguts més amples) i un punt de cos i brillantor.
// Només suma diferències sobre el senyal: amb la llenya a 0 el so passa exactament igual.
struct Llenya
{
    struct Env   // seguidor d'envolupant amb atac i release
    {
        double v = 0, a = 0, r = 0;
        void set (double sr, double atk, double rel) { a = 1.0 - std::exp (-1.0 / (atk * sr)); r = 1.0 - std::exp (-1.0 / (rel * sr)); }
        double operator() (double x) { v += (x > v ? a : r) * (x - v); return v; }
    };
    struct Band
    {
        Env now, ref;
        double g = 1, smooth = 0;
        double maxLift = 0, shelfDb = 0;
        void reset() { now.v = ref.v = 0; g = 1; }
    };
    double fs = 48000, a1 = 0, a2 = 0;
    double lpA[2][2] {}, lpB[2][2] {};
    std::array<Band, 3> band;
    double punchNow = 0, liftNow = 0;   // dB, per a la interfície
    double onF = 0, onS = 0; int since = 1 << 28;   // detector de cops (un per a tot el senyal)
    double eIn = 0, eOut = 0, eCoef = 0, trim = 1;   // compensació de volum: la llenya no "sona millor" només per sonar més fort

    void prepare (double sr)
    {
        fs = sr;
        a1 = 1.0 - std::exp (-2.0 * kPi * 150.0 / fs);
        a2 = 1.0 - std::exp (-2.0 * kPi * 3800.0 / fs);
        eCoef = 1.0 - std::exp (-1.0 / (3.0 * fs));
        auto setup = [this] (Band& b, double ml, double sh)
        {
            b.now.set (fs, 0.005, 0.080); b.ref.set (fs, 0.40, 1.50);
            b.maxLift = ml; b.shelfDb = sh;
            b.smooth = 1.0 - std::exp (-1.0 / (0.0012 * fs));
        };
        setup (band[0], 0.0, 1.2);   // greu: el bombo
        setup (band[1], 2.5, 0.0);   // mitjos: la caixa, la veu
        setup (band[2], 4.5, 1.6);   // aguts: plats, aire
        reset();
    }
    void reset()
    {
        for (auto& c : lpA) c[0] = c[1] = 0;
        for (auto& c : lpB) c[0] = c[1] = 0;
        for (auto& b : band) b.reset();
        punchNow = liftNow = 0; onF = onS = 0; since = 1 << 28; eIn = eOut = 0; trim = 1;
    }
    void process (float* l, float* r, int n, const Settings& s)
    {
        const double amt = clampd (s.llenya, 0, 1);
        double maxPunch = 0, maxLift = 0;
        for (int i = 0; i < n; ++i)
        {
            double x[2] { l[i], r ? r[i] : l[i] };
            double sp[3][2];
            for (int c = 0; c < 2; ++c)
            {
                lpA[c][0] += a1 * (x[c] - lpA[c][0]);      lpA[c][1] += a1 * (lpA[c][0] - lpA[c][1]);
                lpB[c][0] += a2 * (x[c] - lpB[c][0]);      lpB[c][1] += a2 * (lpB[c][0] - lpB[c][1]);
                sp[0][c] = lpA[c][1];
                sp[1][c] = lpB[c][1] - lpA[c][1];
                sp[2][c] = x[c] - lpB[c][1];
            }
            double add[2] { 0, 0 };
            // cop: quan el nivell salta de sobte, els primers 18-40 ms pugen i després el cos (greus i mitjos) baixa un poc
            const double m0 = std::max (std::abs (x[0]), std::abs (x[1]));
            onF += (m0 > onF ? 1.0 - std::exp (-1.0 / (0.0005 * fs)) : 1.0 - std::exp (-1.0 / (0.020 * fs))) * (m0 - onF);
            onS += (1.0 - std::exp (-1.0 / (0.040 * fs))) * (onF - onS);
            if (since < (1 << 28)) ++since;
            if (onF > 2.0 * onS && onF > 0.02 && since > (int) (0.12 * fs)) since = 0;
            const double ms = since * 1000.0 / fs;
            const double hit  = ms < 18.0 ? std::min (1.0, ms / 0.7) : clampd ((40.0 - ms) / 22.0, 0.0, 1.0);
            const double body = ms < 25.0 ? 0.0 : ms < 50.0 ? (ms - 25.0) / 25.0 : clampd ((260.0 - ms) / 120.0, 0.0, 1.0);
            for (int k = 0; k < 3; ++k)
            {
                auto& b = band[(size_t) k];
                const double mag = std::max (std::abs (sp[k][0]), std::abs (sp[k][1]));
                // detall: el que queda per davall del nivell habitual de la banda puja una mica (mai el soroll de fons)
                double lift = 0;
                if (b.maxLift > 0)
                {
                    const double now = gainToDb (b.now (mag) + 1e-9), ref = gainToDb (b.ref (mag) + 1e-9);
                    lift = clampd (0.45 * (ref - 3.0 - now), 0.0, b.maxLift) * clampd ((now + 62.0) / 12.0, 0.0, 1.0);
                }
                const double target = dbToGain (amt * (3.5 * hit + lift + b.shelfDb - (k == 0 ? 5.0 : k == 1 ? 2.5 : 0.0) * body));
                b.g += b.smooth * (target - b.g);
                for (int c = 0; c < 2; ++c) add[c] += (b.g - 1.0) * sp[k][c];
                maxPunch = std::max (maxPunch, amt * 3.5 * hit);
                maxLift = std::max (maxLift, amt * lift);
            }
            // obertura: els aguts del costat creixen; el centre (bombo, veu) no es toca
            if (r)
            {
                const double side = 0.5 * (sp[2][0] - sp[2][1]) * 0.55 * amt;
                add[0] += side; add[1] -= side;
            }
            const double yl = x[0] + add[0], yr = x[1] + add[1];
            const double in2 = x[0] * x[0] + x[1] * x[1];
            if (in2 > 1.0e-6) { eIn += eCoef * (in2 - eIn); eOut += eCoef * (yl * yl + yr * yr - eOut); }
            if (eOut > 1.0e-9) trim = clampd (std::sqrt (eIn / eOut), 0.6, 1.0);
            l[i] = (float) (yl * trim);
            if (r) r[i] = (float) (yr * trim);
        }
        punchNow = maxPunch; liftNow = maxLift;
    }
};

// ============================================================================ Retall suau abans del limitador
// Retalla només la punta dels cops perquè el limitador no els aixafi. Antialiàsing per primitiva (ADAA)
// aplicat només a la diferència: per davall del llindar el senyal no canvia gens.
struct SoftClip
{
    double x1[2] {}, f1[2] {};
    void reset() { x1[0] = x1[1] = f1[0] = f1[1] = 0; }
    static double delta (double x, double k, double d)
    {
        const double u = std::abs (x) - k;
        if (u <= 0) return 0;
        const double v = d * std::tanh (u / d) - u;
        return x < 0 ? -v : v;
    }
    static double prim (double x, double k, double d)
    {
        const double u = std::abs (x) - k;
        if (u <= 0) return 0;
        const double z = u / d;
        return d * d * (z + std::log1p (std::exp (-2.0 * z)) - 0.69314718055994531) - 0.5 * u * u;
    }
    inline double process (double x, int c, double k, double d)
    {
        const double f = prim (x, k, d), dx = x - x1[c];
        const double y = x + (std::abs (dx) > 1.0e-5 ? (f - f1[c]) / dx : delta (0.5 * (x + x1[c]), k, d));
        x1[c] = x; f1[c] = f;
        return y;
    }
};

// ============================================================================ 5 · Paella (amplada M/S i greu en mono)
struct Width
{
    double fs = 48000, lastMono = -1;
    LR4 sideXo;   // només el Side es filtra: el Mid (bombo, baix, veu) queda intacte
    void prepare (double sr) { fs = sr; lastMono = -1; reset(); }
    void reset() { sideXo.reset(); }
    void process (float* l, float* r, int n, const Settings& s)
    {
        if (! r) return;
        const bool mono = s.monoHz >= 40;
        if (mono && s.monoHz != lastMono)
        {
            sideXo.set (fs, s.monoHz);
            lastMono = s.monoHz;
        }
        for (int i = 0; i < n; ++i)
        {
            double m = 0.5 * (l[i] + r[i]), sd = 0.5 * ((double) l[i] - r[i]);
            sd *= s.width * (1.0 + 0.5 * s.mojo);
            sd += 0.05 * s.mojo * (std::tanh (4.0 * sd) - 4.0 * sd);   // harmònics al Side
            if (mono)
            {
                double lo, hi;
                sideXo.split (sd, 0, lo, hi);
                sd = hi;
            }
            l[i] = (float) (m + sd);
            r[i] = (float) (m - sd);
        }
    }
};

// ============================================================================ Detector de true peak (interpolació 4x, polifàsica)
struct TruePeak
{
    static constexpr int kTaps = 16;            // per fase
    std::array<std::array<double, kTaps>, 4> h {};
    std::array<std::array<double, kTaps>, 2> hist {};
    int pos = 0;

    TruePeak()
    {
        // Sinus enfinestrat (Blackman) de 48 coeficients, normalitzat per fase
        const int N = kTaps * 4; const double c = (N - 1) * 0.5;
        for (int p = 0; p < 4; ++p)
        {
            double sum = 0;
            for (int j = 0; j < kTaps; ++j)
            {
                const int k = j * 4 + p;
                const double t = (k - c) / 4.0;
                const double sinc = std::abs (t) < 1e-9 ? 1.0 : std::sin (kPi * t) / (kPi * t);
                const double w = 0.42 - 0.5 * std::cos (2 * kPi * k / (N - 1)) + 0.08 * std::cos (4 * kPi * k / (N - 1));
                h[(size_t) p][(size_t) j] = sinc * w; sum += sinc * w;
            }
            for (auto& v : h[(size_t) p]) v /= sum;
        }
    }
    void reset() { for (auto& a : hist) a.fill (0); pos = 0; }
    static constexpr int delay() { return kTaps / 2; }

    // Empeny una mostra estèreo i retorna el pic (lineal) de l'interval de fa delay() mostres
    inline double push (double l, double r)
    {
        hist[0][(size_t) pos] = l; hist[1][(size_t) pos] = r;
        double peak = 0;
        for (int c = 0; c < 2; ++c)
        {
            const auto& hs = hist[(size_t) c];
            for (int p = 0; p < 4; ++p)
            {
                double acc = 0; int idx = pos;
                const auto& hp = h[(size_t) p];
                for (int j = 0; j < kTaps; ++j) { acc += hs[(size_t) idx] * hp[(size_t) j]; idx = idx == 0 ? kTaps - 1 : idx - 1; }
                peak = std::max (peak, std::abs (acc));
            }
        }
        pos = (pos + 1) % kTaps;
        return peak;
    }
};

// ============================================================================ 6 · Al punt (limitador true peak amb lookahead)
// Mínim lliscant + release + mitjana mòbil de la mateixa longitud: el guany sempre ha baixat
// prou abans que arribi el pic. Al final, un retall de seguretat al sostre.
struct Limiter
{
    static constexpr int kMax = 1024;
    double fs = 48000;
    int L = 72;                         // mostres de lookahead
    TruePeak tp;
    std::array<double, kMax> gq {};    // cua del mínim lliscant: valors
    std::array<long long, kMax> gqi {}; // i índexs
    int qHead = 0, qTail = 0;
    std::array<double, kMax> box {}; double boxSum = 0; int boxPos = 0;
    std::array<float, kMax> dl {}, dr {}; int dPos = 0, dLen = 0;
    long long idx = 0;
    double grel = 1, gslow = 1, prevPeak = 0;
    int hold = 0;
    double grAvg = 0, avgCoef = 0;
    double grNow = 0, clipNow = 0;
    SoftClip clip;

    void prepare (double sr)
    {
        fs = sr;
        L = std::clamp ((int) std::lround (0.0015 * fs), 8, kMax / 2);
        dLen = TruePeak::delay() + L - 1;
        avgCoef = 1.0 - std::exp (-1.0 / (1.0 * fs));
        reset();
    }
    void reset()
    {
        clip.reset(); clipNow = 0; tp.reset(); qHead = qTail = 0; box.fill (1.0); boxSum = L; boxPos = 0;
        dl.fill (0); dr.fill (0); dPos = 0; idx = 0; grel = 1; gslow = 1; hold = 0; prevPeak = 0; grAvg = 0; grNow = 0;
    }
    int latency() const { return dLen; }

    double process (float* l, float* r, int n, const Settings& s)
    {
        const double ceil = dbToGain (s.ceilingDb - 0.30 - 0.55 * clampd (s.llenya, 0, 1));   // amb llenya hi ha més marge entre mostres
        const double ceilHard = dbToGain (s.ceilingDb);
        const double pre = dbToGain (s.empentaDb);
        double relSec = s.releaseMs * 1.0e-3;
        if (s.autoRelease) relSec = 0.03;                      // ràpida: pics curts
        const double relC = std::exp (-1.0 / (relSec * fs));
        const double slowA = std::exp (-1.0 / (0.1 * fs));
        const double slowR = std::exp (-1.0 / ((0.3 + 0.5 * clampd (grAvg / 6.0, 0, 1)) * fs));   // lenta: reducció sostinguda
        const int holdLen = (int) (0.010 * fs);
        double maxGr = 0, maxClip = 0;
        const double amt = clampd (s.llenya, 0, 1);
        const double ck = ceil * (1.0 - 0.24 * amt), cd = std::max (1.0e-6, ceil * 1.05 - ck);
        for (int i = 0; i < n; ++i)
        {
            double xl = l[i] * pre, xr = (r ? r[i] : l[i]) * pre;
            if (amt > 0.001)
            {
                const double pl = std::max (std::abs (xl), std::abs (xr));
                xl = clip.process (xl, 0, ck, cd); xr = clip.process (xr, 1, ck, cd);
                const double pc = std::max (std::abs (xl), std::abs (xr));
                if (pl > ck && pc > 0) maxClip = std::max (maxClip, gainToDb (pl / pc));
            }
            const double pk = tp.push (xl, xr);
            const double peak = std::max (pk, prevPeak); prevPeak = pk;
            const double req = peak > ceil ? ceil / peak : 1.0;

            // mínim lliscant de finestra L
            while (qTail != qHead && gq[(size_t) ((qTail - 1 + kMax) % kMax)] >= req) qTail = (qTail - 1 + kMax) % kMax;
            gq[(size_t) qTail] = req; gqi[(size_t) qTail] = idx; qTail = (qTail + 1) % kMax;
            while (idx - gqi[(size_t) qHead] >= L) qHead = (qHead + 1) % kMax;
            const double smin = gq[(size_t) qHead];

            // release (l'atac és instantani: ja el fa la mitjana)
            if (smin <= grel) { grel = smin; hold = s.autoRelease ? holdLen : 0; }
            else if (hold > 0) --hold;                  // aguanta mig cicle de greu: menys distorsió
            else grel = smin + (grel - smin) * relC;
            gslow = smin + (gslow - smin) * (smin < gslow ? slowA : slowR);
            const double gr2 = s.autoRelease ? std::min (grel, gslow) : grel;

            // mitjana mòbil de longitud L
            boxSum += gr2 - box[(size_t) boxPos]; box[(size_t) boxPos] = gr2; boxPos = (boxPos + 1) % L;
            const double g = std::min (1.0, boxSum / L);

            // retard de l'àudio
            const int rd = (dPos - dLen + kMax) % kMax;
            const double ol = dl[(size_t) rd] * g, orr = dr[(size_t) rd] * g;
            dl[(size_t) dPos] = (float) xl; dr[(size_t) dPos] = (float) xr; dPos = (dPos + 1) % kMax;

            l[i] = (float) clampd (ol, -ceilHard, ceilHard);
            if (r) r[i] = (float) clampd (orr, -ceilHard, ceilHard);
            const double grDb = -gainToDb (g);
            maxGr = std::max (maxGr, grDb);
            grAvg += avgCoef * (grDb - grAvg);
            ++idx;
        }
        grNow = maxGr; clipNow = maxClip;
        return maxGr;
    }
};

// ============================================================================ Sonoritat (ITU-R BS.1770-4 / EBU R128)
struct Loudness
{
    double fs = 48000;
    Biquad shelf, hp;
    int hopLen = 4800, hopCount = 0; double hopAcc = 0;
    std::array<double, 30> hops {}; int hopPos = 0, hopsFilled = 0;
    static constexpr int kBins = 750;              // −70 … +5 LUFS, en passos de 0,1
    std::array<double, kBins> binEnergy {}; std::array<int, kBins> binCount {};
    double momentary = -100, shortTerm = -100, integrated = -100;
    // finestra per a Tastar
    double tasteEnergy = 0; int tasteBlocks = 0;

    void prepare (double sr)
    {
        fs = sr;
        { const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
          const double K = std::tan (kPi * f0 / fs), Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
          const double a0 = 1.0 + K / Q + K * K;
          shelf.b0 = (Vh + Vb * K / Q + K * K) / a0; shelf.b1 = 2.0 * (K * K - Vh) / a0; shelf.b2 = (Vh - Vb * K / Q + K * K) / a0;
          shelf.a1 = 2.0 * (K * K - 1.0) / a0; shelf.a2 = (1.0 - K / Q + K * K) / a0; }
        { const double f0 = 38.13547087602444, Q = 0.5003270373238773, K = std::tan (kPi * f0 / fs);
          const double a0 = 1.0 + K / Q + K * K;
          hp.b0 = 1.0; hp.b1 = -2.0; hp.b2 = 1.0; hp.a1 = 2.0 * (K * K - 1.0) / a0; hp.a2 = (1.0 - K / Q + K * K) / a0; }
        hopLen = std::max (1, (int) std::lround (0.1 * fs));
        reset();
    }
    void reset()
    {
        shelf.reset(); hp.reset(); hopCount = 0; hopAcc = 0; hops.fill (0); hopPos = 0; hopsFilled = 0;
        resetIntegrated(); momentary = shortTerm = -100;
    }
    void resetIntegrated() { binEnergy.fill (0); binCount.fill (0); integrated = -100; }
    void resetTaste() { tasteEnergy = 0; tasteBlocks = 0; }
    double tasteLoudness() const { return tasteBlocks > 0 ? -0.691 + 10.0 * std::log10 (tasteEnergy / tasteBlocks + 1e-20) : -100; }

    static double lufs (double e) { return -0.691 + 10.0 * std::log10 (e + 1.0e-20); }

    void process (const float* l, const float* r, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const double a = hp.process (shelf.process (l[i], 0), 0);
            const double b = r ? hp.process (shelf.process (r[i], 1), 1) : a;
            hopAcc += a * a + (r ? b * b : 0.0);
            if (++hopCount >= hopLen) endHop();
        }
    }

    void endHop()
    {
        hops[(size_t) hopPos] = hopAcc / hopCount;
        hopPos = (hopPos + 1) % 30; hopsFilled = std::min (30, hopsFilled + 1);
        hopAcc = 0; hopCount = 0;
        if (hopsFilled >= 4)
        {
            double e4 = 0; for (int k = 1; k <= 4; ++k) e4 += hops[(size_t) ((hopPos - k + 30) % 30)];
            e4 /= 4; momentary = lufs (e4);
            if (momentary > -70.0)
            {
                const int bin = std::clamp ((int) ((momentary + 70.0) * 10.0), 0, kBins - 1);
                binEnergy[(size_t) bin] += e4; binCount[(size_t) bin] += 1;
                tasteEnergy += e4; ++tasteBlocks;
            }
            computeIntegrated();
        }
        if (hopsFilled >= 30) { double e = 0; for (auto v : hops) e += v; shortTerm = lufs (e / 30); }
        else if (hopsFilled >= 4) { double e = 0; for (int k = 0; k < hopsFilled; ++k) e += hops[(size_t) k]; shortTerm = lufs (e / hopsFilled); }
    }

    void computeIntegrated()
    {
        double e = 0; long cnt = 0;
        for (int b = 0; b < kBins; ++b) { e += binEnergy[(size_t) b]; cnt += binCount[(size_t) b]; }
        if (cnt == 0) { integrated = -100; return; }
        const double rel = lufs (e / cnt) - 10.0;
        const int b0 = std::clamp ((int) std::ceil ((rel + 70.0) * 10.0), 0, kBins);
        double e2 = 0; long c2 = 0;
        for (int b = b0; b < kBins; ++b) { e2 += binEnergy[(size_t) b]; c2 += binCount[(size_t) b]; }
        integrated = c2 > 0 ? lufs (e2 / c2) : -100;
    }
};

// ============================================================================ Motor complet
struct Engine
{
    double fs = 48000;
    Sofregit sofregit; Brou brou; Color color; Llenya llenya; Width width; Limiter limiter;
    Loudness inMeter, outMeter;
    TruePeak outTp;
    Biquad llimona;
    double diumengeDb = 0;
    double outGainState = 1;
    Heat heat;
    bool tasting = false;

    // mesures per a la interfície
    std::atomic<float> mBrouGr { 0 }, mLimGr { 0 }, mColor { 0 }, mLufsI { -100 }, mLufsS { -100 }, mTp { -100 }, mDiumenge { 0 };
    std::atomic<float> mPunch { 0 }, mLift { 0 }, mClip { 0 }, mLevel { -100 };
    double tpHold = 0;

    void prepare (double sr, double colorRate)
    {
        fs = sr;
        sofregit.prepare (sr); brou.prepare (sr); color.prepare (colorRate); llenya.prepare (sr); width.prepare (sr); limiter.prepare (sr);
        inMeter.prepare (sr); outMeter.prepare (sr);
        llimona.highShelf (sr, 10000, 0.1, 0.7071);
        reset();
    }
    void setColorRate (double colorRate) { color.prepare (colorRate); }
    void reset()
    {
        sofregit.reset(); brou.reset(); color.reset(); llenya.reset(); width.reset(); limiter.reset();
        inMeter.reset(); outMeter.reset(); outTp.reset(); llimona.reset();
        diumengeDb = 0; outGainState = 1; tpHold = 0;
    }
    int latency() const { return limiter.latency(); }
    void resetMeters() { outMeter.resetIntegrated(); tpHold = 0; mTp = -100; }

    // Abans del sobremostreig: mesura d'entrada, Sofregit i Brou
    void processPre (float* l, float* r, int n, const Settings& s)
    {
        heat = Heat::from (s.coccio);
        inMeter.process (l, r, n);
        sofregit.update (s.hpfHz, s.tiltDb);
        for (int i = 0; i < n; ++i)
        {
            l[i] = (float) sofregit.process (l[i], 0);
            if (r) r[i] = (float) sofregit.process (r[i], 1);
        }
        mBrouGr = (float) brou.process (l, r, n, s, heat);
    }

    // A la freqüència sobremostrejada
    void processColor (float* l, float* r, int n, const Settings& s)
    {
        color.process (l, r, n, s, heat);
        mColor = (float) color.activity;
    }

    // Després del sobremostreig: Paella, Al punt, Sortida
    void processPost (float* l, float* r, int n, const Settings& s, bool offline)
    {
        llenya.process (l, r, n, s);
        mPunch = (float) llenya.punchNow; mLift = (float) llenya.liftNow;
        width.process (l, r, n, s);
        mLimGr = (float) limiter.process (l, r, n, s);

        mClip = (float) limiter.clipNow;

        const double target = dbToGain (s.outDb);
        const double step = (target - outGainState) / std::max (1, n);
        for (int i = 0; i < n; ++i)
        {
            outGainState += step;
            double a = l[i] * outGainState, b = r ? r[i] * outGainState : 0.0;
            if (s.llimona) { a = llimona.process (a, 0); if (r) b = llimona.process (b, 1); }
            l[i] = (float) a; if (r) r[i] = (float) b;
        }

        // mesures del màster (abans del Mode Diumenge)
        outMeter.process (l, r, n);
        double pk = 0;
        for (int i = 0; i < n; ++i) pk = std::max (pk, outTp.push (l[i], r ? r[i] : l[i]));
        tpHold = std::max (tpHold, pk);
        mLevel = (float) gainToDb (pk);
        mLufsI = (float) outMeter.integrated; mLufsS = (float) outMeter.shortTerm; mTp = (float) gainToDb (tpHold);

        // Mode Diumenge: iguala la sonoritat de la sortida a la de l'entrada (mai no s'aplica en exportar)
        double want = 0;
        if (s.diumenge && ! offline && inMeter.shortTerm > -60 && outMeter.shortTerm > -60)
            want = clampd (inMeter.shortTerm - outMeter.shortTerm, -24, 0);
        else if (s.diumenge && ! offline)
            want = diumengeDb; // sense senyal: congela
        const double tc = 1.0 - std::exp (-(double) n / (1.0 * fs));
        diumengeDb = offline ? 0.0 : diumengeDb + (want - diumengeDb) * tc;
        if (std::abs (diumengeDb) > 0.01)
        {
            const double g = dbToGain (diumengeDb);
            for (int i = 0; i < n; ++i) { l[i] = (float) (l[i] * g); if (r) r[i] = (float) (r[i] * g); }
        }
        mDiumenge = (float) diumengeDb;
    }
};
} // namespace paella
