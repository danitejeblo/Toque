#pragma once
#include "Dsp.h"
#include "Reverb.h"
#include "Params.h"

// ============================================================================
//  Módulos de la cadena de voz. Todos trabajan en estéreo (L/R) por bloques.
// ============================================================================
namespace veu
{
constexpr int kSub = 32; // sub-bloque para recalcular coeficientes con suavidad

// Suaviza un valor en un dominio logarítmico/lineal entre sub-bloques
inline float approach (float cur, float target, float k = 0.35f, bool logDomain = false)
{
    if (logDomain && cur > 0.0f && target > 0.0f)
        return std::exp (std::log (cur) + k * (std::log (target) - std::log (cur)));
    return cur + k * (target - cur);
}

// ----------------------------------------------------------------------------
//  NETEJA: paso alto, puerta/expansor y dos cortes quirúrgicos
// ----------------------------------------------------------------------------
class Clean
{
public:
    struct Settings
    {
        bool on = true;
        float hpf = 80; int slope = 1;
        float gthr = -90, grange = 12, grel = 150;
        float c1f = 300, c1g = 0, c1q = 1.4f, c2f = 1000, c2g = 0, c2q = 2;
    };

    // diseño compartido con la interfaz (curva)
    static void design (double fs, const Settings& s, Biquad (&f)[4])
    {
        if (s.slope == 0) { f[0].setHighPass (fs, s.hpf, 0.7071); f[1].setIdentity(); }
        else              { f[0].setHighPass (fs, s.hpf, 0.5412); f[1].setHighPass (fs, s.hpf, 1.3066); }
        if (s.c1g < -0.05f) f[2].setPeak (fs, s.c1f, s.c1q, s.c1g); else f[2].setIdentity();
        if (s.c2g < -0.05f) f[3].setPeak (fs, s.c2f, s.c2q, s.c2g); else f[3].setIdentity();
    }

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        ramp.prepare (fs);
        for (auto& b : f) b.reset();
        cur = target;
        design (fs, cur, f);
        envA = timeCoef (0.0003f, fs); envR = timeCoef (0.04f, fs);
        openC = timeCoef (0.0008f, fs);
        env = 0.0f; grDb = 0.0f; hold = 0;
    }

    void setSettings (const Settings& s) { target = s; }

    void process (float* L, float* R, int n)
    {
        if (ramp.silent (target.on)) { grMeter.setMax (0.0f); return; }
        const float relC = timeCoef (target.grel * 0.001f, fs);
        const int holdLen = (int) (0.04 * fs);
        const bool gateOn = target.gthr > -89.5f;
        float maxGr = 0.0f;

        for (int start = 0; start < n; start += kSub)
        {
            const int len = std::min (kSub, n - start);
            cur.hpf = approach (cur.hpf, target.hpf, 0.35f, true);
            cur.c1f = approach (cur.c1f, target.c1f, 0.35f, true);
            cur.c2f = approach (cur.c2f, target.c2f, 0.35f, true);
            cur.c1g = approach (cur.c1g, target.c1g); cur.c2g = approach (cur.c2g, target.c2g);
            cur.c1q = approach (cur.c1q, target.c1q); cur.c2q = approach (cur.c2q, target.c2q);
            cur.slope = target.slope;
            design (fs, cur, f);

            for (int i = start; i < start + len; ++i)
            {
                const float r = ramp.next (target.on);
                float l = L[i], rr = R[i];
                float yl = l, yr = rr;
                for (auto& b : f) { yl = b.process (yl, 0); yr = b.process (yr, 1); }

                // puerta / expansor 1:3
                if (gateOn)
                {
                    const float det = std::max (std::abs (yl), std::abs (yr));
                    env = det > env ? det + envA * (env - det) : det + envR * (env - det);
                    const float lvl = gainToDb (env);
                    const float tgt = lvl < target.gthr ? std::max (-target.grange, (lvl - target.gthr) * 2.0f) : 0.0f;
                    if (tgt >= grDb) { grDb = tgt + openC * (grDb - tgt); hold = holdLen; }
                    else if (hold > 0) --hold;
                    else grDb = tgt + relC * (grDb - tgt);
                    const float g = dbToGain (grDb);
                    yl *= g; yr *= g;
                    maxGr = std::max (maxGr, -grDb);
                }
                L[i] = l + r * (yl - l);
                R[i] = rr + r * (yr - rr);
            }
        }
        grMeter.setMax (maxGr);
    }

    AtomicMeter grMeter;

private:
    double fs = 48000.0;
    Settings target, cur;
    Biquad f[4];
    Ramp ramp;
    float env = 0, grDb = 0, envA = 0, envR = 0, openC = 0;
    int hold = 0;
};

// ----------------------------------------------------------------------------
//  DE-ESSER: banda partida (Linkwitz-Riley) o banda ancha
// ----------------------------------------------------------------------------
class DeEsser
{
public:
    struct Settings { bool on = true; float freq = 6000, thr = -30, range = 8; int mode = 0; bool listen = false; };

    void prepare (double sampleRate, int maxBlock)
    {
        fs = sampleRate;
        ramp.prepare (fs);
        xover.prepare ({ fs, (juce::uint32) maxBlock, 2 });
        xover.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
        curFreq = target.freq;
        xover.setCutoffFrequency (curFreq);
        sc1.setHighPass (fs, curFreq * 0.85, 0.7071); sc2.setHighPass (fs, curFreq * 0.85, 0.7071);
        sc1.reset(); sc2.reset();
        envA = timeCoef (0.0002f, fs); envR = timeCoef (0.035f, fs);
        gA = timeCoef (0.0004f, fs);   gR = timeCoef (0.06f, fs);
        env = 0; grDb = 0;
    }

    void setSettings (const Settings& s) { target = s; }

    void process (float* L, float* R, int n)
    {
        if (ramp.silent (target.on)) { grMeter.setMax (0.0f); return; }
        float maxGr = 0.0f;
        for (int start = 0; start < n; start += kSub)
        {
            const int len = std::min (kSub, n - start);
            const float nf = approach (curFreq, target.freq, 0.35f, true);
            if (std::abs (nf - curFreq) > 0.5f)
            {
                curFreq = nf;
                xover.setCutoffFrequency (curFreq);
                sc1.setHighPass (fs, curFreq * 0.85, 0.7071); sc2.setHighPass (fs, curFreq * 0.85, 0.7071);
            }
            for (int i = start; i < start + len; ++i)
            {
                const float r = ramp.next (target.on);
                const float l = L[i], rr = R[i];
                float lowL, highL, lowR, highR;
                xover.processSample (0, l, lowL, highL);
                xover.processSample (1, rr, lowR, highR);

                float sc = sc2.process (sc1.process (0.5f * (l + rr), 0), 0);
                const float det = std::abs (sc);
                env = det > env ? det + envA * (env - det) : det + envR * (env - det);
                const float lvl = gainToDb (env);
                const float tgt = -std::min (target.range, -compCurve (lvl, target.thr, 6.0f, 6.0f));
                grDb = tgt < grDb ? tgt + gA * (grDb - tgt) : tgt + gR * (grDb - tgt);
                const float g = dbToGain (grDb);
                maxGr = std::max (maxGr, -grDb);

                float yl, yr;
                if (target.listen)      { yl = highL * g; yr = highR * g; }
                else if (target.mode == 0) { yl = lowL + highL * g; yr = lowR + highR * g; }
                else                    { yl = (lowL + highL) * g; yr = (lowR + highR) * g; }

                L[i] = l + r * (yl - l);
                R[i] = rr + r * (yr - rr);
            }
        }
        grMeter.setMax (maxGr);
    }

    AtomicMeter grMeter;

private:
    double fs = 48000.0;
    Settings target;
    juce::dsp::LinkwitzRileyFilter<float> xover;
    Biquad sc1, sc2;
    Ramp ramp;
    float curFreq = 6000, env = 0, grDb = 0, envA = 0, envR = 0, gA = 0, gR = 0;
};

// ----------------------------------------------------------------------------
//  COMPRESOR FET: rápido, agarra picos, con color armónico
// ----------------------------------------------------------------------------
class FetComp
{
public:
    struct Settings { bool on = true; float thr = -18, ratio = 4, att = 0.8f, rel = 120, makeup = 0; bool autoGain = true; float color = 30, mix = 100; };

    static float autoMakeup (const Settings& s) { return -compCurve (-12.0f, s.thr, s.ratio, 4.0f) * 0.6f; }

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        ramp.prepare (fs);
        dc.prepare (fs);
        grDb = 0; mk.prepare (fs, 50.0f);
    }
    void setSettings (const Settings& s) { target = s; }

    void process (float* L, float* R, int n)
    {
        if (ramp.silent (target.on)) { grMeter.setMax (0.0f); return; }
        const float aA = timeCoef (target.att * 0.001f, fs), aR = timeCoef (target.rel * 0.001f, fs);
        const float mkTarget = target.makeup + (target.autoGain ? autoMakeup (target) : 0.0f);
        const float mix = target.mix / 100.0f, col = target.color / 100.0f;
        float maxGr = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float r = ramp.next (target.on);
            const float l = L[i], rr = R[i];
            const float det = std::max (std::abs (l), std::abs (rr));
            const float gc = compCurve (gainToDb (det), target.thr, target.ratio, 4.0f);
            grDb = gc < grDb ? gc + aA * (grDb - gc) : gc + aR * (grDb - gc);
            maxGr = std::max (maxGr, -grDb);
            const float g = dbToGain (grDb + mk.next (mkTarget));
            float yl = l * g, yr = rr * g;
            // color: armónicos que crecen con la reducción (como un FET de verdad)
            const float c = col * std::min (1.0f, -grDb / 12.0f + 0.15f);
            if (c > 0.001f)
            {
                yl = dc.process (yl + c * (0.10f * yl * yl - 0.08f * yl * yl * yl), 0);
                yr = dc.process (yr + c * (0.10f * yr * yr - 0.08f * yr * yr * yr), 1);
            }
            yl = l + mix * (yl - l);
            yr = rr + mix * (yr - rr);
            L[i] = l + r * (yl - l);
            R[i] = rr + r * (yr - rr);
        }
        grMeter.setMax (maxGr);
    }

    AtomicMeter grMeter;

private:
    double fs = 48000.0;
    Settings target;
    Ramp ramp;
    DcBlock dc;
    Smooth mk;
    float grDb = 0;
};

// ----------------------------------------------------------------------------
//  COMPRESOR ÓPTICO: nivelador lento con relajación dependiente del programa
// ----------------------------------------------------------------------------
class OptoComp
{
public:
    struct Settings { bool on = true; float amount = 35, gain = 0; bool autoGain = true, limit = false; float mix = 100; };

    static float threshold (const Settings& s) { return -4.0f - s.amount * 0.44f; }
    static float autoMakeup (const Settings& s)
    {
        return -compCurve (-14.0f, threshold (s), s.limit ? 10.0f : 3.5f, s.limit ? 6.0f : 12.0f) * 0.65f;
    }

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        ramp.prepare (fs);
        e2 = 0; grDb = 0; charge = 0;
        rmsC = timeCoef (0.008f, fs);
        attC = timeCoef (0.010f, fs);
        mk.prepare (fs, 50.0f);
    }
    void setSettings (const Settings& s) { target = s; }

    void process (float* L, float* R, int n)
    {
        if (ramp.silent (target.on)) { grMeter.setMax (0.0f); return; }
        const float thr = threshold (target);
        const float ratio = target.limit ? 10.0f : 3.5f, knee = target.limit ? 6.0f : 12.0f;
        const float mkTarget = target.gain + (target.autoGain ? autoMakeup (target) : 0.0f);
        const float mix = target.mix / 100.0f;
        const float dt = 1.0f / (float) fs;
        const float chargeDecay = timeCoef (3.0f, fs);
        float maxGr = 0.0f, relC = timeCoef (0.06f + 1.6f * charge, fs);

        for (int i = 0; i < n; ++i)
        {
            if ((i & 15) == 0) relC = timeCoef (0.06f + 1.6f * charge, fs);
            const float r = ramp.next (target.on);
            const float l = L[i], rr = R[i];
            const float x2 = 0.5f * (l * l + rr * rr);
            e2 = x2 + rmsC * (e2 - x2);
            const float lvl = 10.0f * std::log10 (e2 + 1.0e-12f) + 3.0f;
            const float gc = compCurve (lvl, thr, ratio, knee);
            grDb = gc < grDb ? gc + attC * (grDb - gc) : gc + relC * (grDb - gc);
            if (grDb < -1.0f) charge = std::min (1.0f, charge + dt * (-grDb / 10.0f) / 1.5f);
            else charge *= chargeDecay;
            maxGr = std::max (maxGr, -grDb);

            const float g = dbToGain (grDb + mk.next (mkTarget));
            float yl = l * g, yr = rr * g;
            yl = l + mix * (yl - l);
            yr = rr + mix * (yr - rr);
            L[i] = l + r * (yl - l);
            R[i] = rr + r * (yr - rr);
        }
        grMeter.setMax (maxGr);
    }

    AtomicMeter grMeter;

private:
    double fs = 48000.0;
    Settings target;
    Ramp ramp;
    Smooth mk;
    float e2 = 0, grDb = 0, charge = 0, rmsC = 0, attC = 0;
};

// ----------------------------------------------------------------------------
//  SATURACIÓ: cuatro modelos con sobremuestreo x2 y nivel autocompensado
// ----------------------------------------------------------------------------
class Saturator
{
public:
    struct Settings { bool on = true; int mode = 0; float drive = 6, tone = 0, mix = 100; };

    static float shape (int mode, float u) noexcept
    {
        switch (mode)
        {
            case 0: return std::tanh (u);                                   // cinta
            case 1: { constexpr float b = 0.35f; return std::tanh (u + b) - std::tanh (b); } // válvula
            case 2: { const float v = juce::jlimit (-1.5f, 1.5f, u); return v - v * v * v / 6.75f; } // consola
            default:
            {   // crunch: casi recorte duro y asimétrico
                const float v = u * 2.0f;
                return v >= 0.0f ? v / std::pow (1.0f + std::pow (v, 6.0f), 1.0f / 6.0f)
                                 : v / std::pow (1.0f + std::pow (-v * 1.25f, 6.0f), 1.0f / 6.0f);
            }
        }
    }

    void prepare (double sampleRate, int maxBlock)
    {
        fs = sampleRate;
        ramp.prepare (fs);
        os = std::make_unique<juce::dsp::Oversampling<float>> (2, 1,
                 juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
        os->initProcessing ((size_t) maxBlock);
        os->reset();
        latency = (int) std::lround (os->getLatencyInSamples());
        for (auto& d : dry) d.prepare (latency + 8);
        emph.setHighShelf (fs * 2, 3000, 0.7, 4.0); deemph.setHighShelf (fs * 2, 3000, 0.7, -4.0);
        emph.reset(); deemph.reset();
        dc.prepare (fs);
        tilt.prepare (fs);
        drv.prepare (fs * 2, 30.0f);
        preP = postP = 1.0e-4f;
        comp = 1.0f;
        pwrC = timeCoef (0.35f, fs);
        tmpL.assign ((size_t) maxBlock, 0.0f); tmpR.assign ((size_t) maxBlock, 0.0f);
        lastTone = 999.0f;
    }

    int getLatency() const { return latency; }
    void setSettings (const Settings& s) { target = s; }

    void process (float* L, float* R, int n)
    {
        // guarda la señal seca (retrasada igual que la mojada)
        for (int i = 0; i < n; ++i)
        {
            dry[0].push (L[i]); dry[1].push (R[i]);
            tmpL[(size_t) i] = dry[0].readInt (latency + 1);
            tmpR[(size_t) i] = dry[1].readInt (latency + 1);
            const float p = 0.5f * (L[i] * L[i] + R[i] * R[i]);
            preP = p + pwrC * (preP - p);
        }

        float* chans[2] = { L, R };
        juce::dsp::AudioBlock<float> block (chans, 2, (size_t) n);
        auto up = os->processSamplesUp (block);
        const int un = (int) up.getNumSamples();
        float* uL = up.getChannelPointer (0);
        float* uR = up.getChannelPointer (1);
        const float dTarget = dbToGain (target.drive) * 1.2f;
        const int mode = target.mode;
        for (int i = 0; i < un; ++i)
        {
            const float d = drv.next (dTarget);
            float a = uL[i], b = uR[i];
            if (mode == 0) { a = emph.process (a, 0); b = emph.process (b, 1); }
            a = shape (mode, a * d);
            b = shape (mode, b * d);
            if (mode == 0) { a = deemph.process (a, 0); b = deemph.process (b, 1); }
            uL[i] = a; uR[i] = b;
        }
        os->processSamplesDown (block);

        if (std::abs (target.tone - lastTone) > 0.1f)
        {
            lastTone = target.tone;
            tilt.set (target.tone / 100.0f);
        }

        const float mix = target.mix / 100.0f;
        for (int i = 0; i < n; ++i)
        {
            float a = dc.process (L[i], 0), b = dc.process (R[i], 1);
            const float p = 0.5f * (a * a + b * b);
            postP = p + pwrC * (postP - p);
            const float c = juce::jlimit (0.06f, 4.0f, std::sqrt ((preP + 1.0e-9f) / (postP + 1.0e-9f)));
            comp = c + 0.999f * (comp - c);
            a *= comp; b *= comp;
            a = tilt.process (a, 0); b = tilt.process (b, 1);
            const float r = ramp.next (target.on) * mix;
            L[i] = tmpL[(size_t) i] + r * (a - tmpL[(size_t) i]);
            R[i] = tmpR[(size_t) i] + r * (b - tmpR[(size_t) i]);
        }
    }

private:
    struct Tilt
    {
        Biquad lo, hi; double fs = 48000;
        void prepare (double s) { fs = s; lo.reset(); hi.reset(); set (0); }
        void set (float t) { lo.setLowShelf (fs, 350, 0.7, -t * 4.5); hi.setHighShelf (fs, 2500, 0.7, t * 4.5); }
        float process (float x, int ch) { return hi.process (lo.process (x, ch), ch); }
    };

    double fs = 48000.0;
    Settings target;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    int latency = 0;
    DelayLine dry[2];
    std::vector<float> tmpL, tmpR;
    Biquad emph, deemph;
    DcBlock dc;
    Tilt tilt;
    Smooth drv;
    Ramp ramp;
    float preP = 1e-4f, postP = 1e-4f, comp = 1.0f, pwrC = 0.99f, lastTone = 999.0f;
};

// ----------------------------------------------------------------------------
//  EQ DE COLOR: grave, cuerpo, presencia, aire y filtro de techo
// ----------------------------------------------------------------------------
class ToneEq
{
public:
    struct Settings
    {
        bool on = true;
        float lf = 100, lg = 0, bf = 250, bg = 0, bq = 1, pf = 3000, pg = 0, pq = 1, af = 12000, ag = 0, lpf = 22000;
    };

    static void design (double fs, const Settings& s, Biquad (&f)[5])
    {
        if (std::abs (s.lg) > 0.05f) f[0].setLowShelf (fs, s.lf, 0.8, s.lg); else f[0].setIdentity();
        if (std::abs (s.bg) > 0.05f) f[1].setPeak (fs, s.bf, s.bq, s.bg);    else f[1].setIdentity();
        if (std::abs (s.pg) > 0.05f) f[2].setPeak (fs, s.pf, s.pq, s.pg);    else f[2].setIdentity();
        if (std::abs (s.ag) > 0.05f) f[3].setHighShelf (fs, s.af, 0.55, s.ag); else f[3].setIdentity();
        if (s.lpf < 21000.0f && s.lpf < fs * 0.45) f[4].setLowPass (fs, s.lpf, 0.7071); else f[4].setIdentity();
    }

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        ramp.prepare (fs);
        for (auto& b : f) b.reset();
        cur = target;
        design (fs, cur, f);
    }
    void setSettings (const Settings& s) { target = s; }

    void process (float* L, float* R, int n)
    {
        if (ramp.silent (target.on)) return;
        for (int start = 0; start < n; start += kSub)
        {
            const int len = std::min (kSub, n - start);
            cur.lf = approach (cur.lf, target.lf, 0.35f, true);
            cur.bf = approach (cur.bf, target.bf, 0.35f, true);
            cur.pf = approach (cur.pf, target.pf, 0.35f, true);
            cur.af = approach (cur.af, target.af, 0.35f, true);
            cur.lpf = approach (cur.lpf, target.lpf, 0.35f, true);
            cur.lg = approach (cur.lg, target.lg); cur.bg = approach (cur.bg, target.bg);
            cur.pg = approach (cur.pg, target.pg); cur.ag = approach (cur.ag, target.ag);
            cur.bq = approach (cur.bq, target.bq); cur.pq = approach (cur.pq, target.pq);
            design (fs, cur, f);
            for (int i = start; i < start + len; ++i)
            {
                const float r = ramp.next (target.on);
                float yl = L[i], yr = R[i];
                for (auto& b : f) { yl = b.process (yl, 0); yr = b.process (yr, 1); }
                L[i] += r * (yl - L[i]);
                R[i] += r * (yr - R[i]);
            }
        }
    }

private:
    double fs = 48000.0;
    Settings target, cur;
    Biquad f[5];
    Ramp ramp;
};

// ----------------------------------------------------------------------------
//  DOBLADOR: dos voces con micro-afinación y retardo variable
// ----------------------------------------------------------------------------
class Doubler
{
public:
    struct Settings { bool on = false; float amount = 35, detune = 8, delay = 14, width = 80; };

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        ramp.prepare (fs); ramp.v = 0.0f;
        line.prepare ((int) (0.12 * fs));
        hp.setHighPass (fs, 160, 0.7071); hp.reset();
        ph[0] = 0.0; ph[1] = 1.3; ph[2] = 2.1; ph[3] = 4.0;
        dSm.prepare (fs, 80.0f);
    }
    void setSettings (const Settings& s) { target = s; }

    void process (float* L, float* R, int n)
    {
        if (ramp.silent (target.on)) { line.clear(); return; }
        static const double rates[4] = { 0.31, 0.47, 0.23, 0.53 };
        const float cents = target.detune;
        const float amt = target.amount / 100.0f * 0.85f, wdt = target.width / 100.0f;
        for (int i = 0; i < n; ++i)
        {
            const float r = ramp.next (target.on);
            const float in = hp.process (0.5f * (L[i] + R[i]), 0);
            line.push (in);
            const float base = dSm.next (target.delay) * 0.001f * (float) fs;
            float v[2];
            for (int k = 0; k < 2; ++k)
            {
                float mod = 0.0f;
                for (int j = 0; j < 2; ++j)
                {
                    const int idx = k * 2 + j;
                    ph[idx] += 2.0 * kPi * rates[idx] / fs;
                    if (ph[idx] > 2.0 * kPi) ph[idx] -= 2.0 * kPi;
                    // amplitud del retardo para obtener ±cents de desafinación
                    const float amp = (float) (cents * 0.000578 / (2.0 * kPi * rates[idx]) * fs) * 0.5f;
                    mod += amp * (float) std::sin (ph[idx]);
                }
                const float d = (k == 0 ? base : base * 1.43f + 0.003f * (float) fs) + std::abs (mod) + 2.0f;
                v[k] = line.read (d);
            }
            const float a = 0.5f + 0.5f * wdt, b = 0.5f - 0.5f * wdt;
            L[i] += r * amt * (v[0] * a + v[1] * b);
            R[i] += r * amt * (v[0] * b + v[1] * a);
        }
    }

private:
    double fs = 48000.0;
    Settings target;
    DelayLine line;
    Biquad hp;
    Ramp ramp;
    Smooth dSm;
    double ph[4] {};
};

// ----------------------------------------------------------------------------
//  ECO: slap, estéreo o ping-pong; filtrado, saturado suave y con ducking
// ----------------------------------------------------------------------------
class Echo
{
public:
    struct Settings { bool on = false; int mode = 1, sync = 6; float time = 300, fb = 25, hp = 250, lp = 5000, duck = 50, rev = 20, level = -16; };

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        ramp.prepare (fs); ramp.v = 0.0f;
        for (auto& l : line) l.prepare ((int) (3.2 * fs));
        for (auto& h : hpF) h.reset();
        for (auto& l : lpF) l.reset();
        envA = timeCoef (0.005f, fs); envR = timeCoef (0.30f, fs);
        tC = timeCoef (0.08f, fs);
        env = 0; tSm = -1.0f; wow = 0.0;
        lastHp = lastLp = -1.0f;
    }
    void setSettings (const Settings& s) { target = s; }

    static float delayMs (const Settings& s, double bpm)
    {
        if (s.sync == 0) return s.time;
        return (float) (60000.0 / juce::jlimit (30.0, 300.0, bpm) * syncBeats (s.sync));
    }

    // send = buffer mono donde se deja lo que va a la reverb (se suma)
    void process (float* L, float* R, float* send, int n, double bpm)
    {
        if (ramp.silent (target.on)) { if (wasActive) { for (auto& l : line) l.clear(); wasActive = false; } return; }
        wasActive = true;
        if (target.hp != lastHp || target.lp != lastLp)
        {
            lastHp = target.hp; lastLp = target.lp;
            for (auto& h : hpF) h.setHighPass (fs, target.hp, 0.7071);
            for (auto& l : lpF) l.setLowPass (fs, target.lp, 0.7071);
        }
        const float tTarget = juce::jlimit (5.0f, 3000.0f, delayMs (target, bpm)) * 0.001f * (float) fs;
        if (tSm < 0.0f) tSm = tTarget;
        const float fb = target.fb / 100.0f;
        const float lvl = dbToGain (target.level) * (target.level <= -47.9f ? 0.0f : 1.0f);
        const float duck = target.duck / 100.0f, rev = target.rev / 100.0f;

        for (int i = 0; i < n; ++i)
        {
            const float r = ramp.next (target.on);
            const float in = 0.5f * (L[i] + R[i]);
            const float a = std::abs (in);
            env = a > env ? a + envA * (env - a) : a + envR * (env - a);
            const float dg = 1.0f / (1.0f + duck * 8.0f * env);

            tSm = tTarget + tC * (tSm - tTarget);
            wow += 2.0 * kPi * 0.37 / fs;
            if (wow > 2.0 * kPi) wow -= 2.0 * kPi;
            const float t = tSm * (1.0f + 0.0012f * (float) std::sin (wow));

            float yl, yr;
            if (target.mode == 0) // slap
            {
                float y = line[0].read (t);
                y = lpF[0].process (hpF[0].process (y, 0), 0);
                line[0].push (in + std::min (fb, 0.35f) * std::tanh (y));
                yl = yr = y;
            }
            else if (target.mode == 1) // estéreo
            {
                yl = lpF[0].process (hpF[0].process (line[0].read (t), 0), 0);
                yr = lpF[1].process (hpF[1].process (line[1].read (t + 0.011f * (float) fs), 1), 1);
                line[0].push (in + fb * std::tanh (yl));
                line[1].push (in + fb * std::tanh (yr));
            }
            else // ping-pong
            {
                yl = lpF[0].process (hpF[0].process (line[0].read (t), 0), 0);
                yr = lpF[1].process (hpF[1].process (line[1].read (t), 1), 1);
                line[0].push (in + fb * std::tanh (yr));
                line[1].push (fb * std::tanh (yl));
            }
            const float g = r * lvl * dg;
            const float wl = yl * g, wr = yr * g;
            L[i] += wl; R[i] += wr;
            send[i] += 0.5f * (wl + wr) * rev * 2.0f;
        }
    }

private:
    double fs = 48000.0;
    Settings target;
    DelayLine line[2];
    Biquad hpF[2], lpF[2];
    Ramp ramp;
    float env = 0, envA = 0, envR = 0, tSm = -1, tC = 0, lastHp = -1, lastLp = -1;
    double wow = 0;
    bool wasActive = false;
};

// ----------------------------------------------------------------------------
//  ESPAI: envoltorio de la reverb con nivel y ducking
// ----------------------------------------------------------------------------
class Space
{
public:
    struct Settings { bool on = false; Reverb::Settings rv; float duck = 25, level = -14; };

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        ramp.prepare (fs); ramp.v = 0.0f;
        rev.prepare (fs);
        envA = timeCoef (0.01f, fs); envR = timeCoef (0.45f, fs);
        env = 0;
    }
    void setSettings (const Settings& s) { target = s; rev.setSettings (s.rv); }

    void process (float* L, float* R, const float* extraSend, int n)
    {
        if (ramp.silent (target.on)) { if (wasActive) { rev.reset(); wasActive = false; } return; }
        wasActive = true;
        const float lvl = target.level <= -47.9f ? 0.0f : dbToGain (target.level);
        const float duck = target.duck / 100.0f;
        for (int i = 0; i < n; ++i)
        {
            const float r = ramp.next (target.on);
            const float in = 0.5f * (L[i] + R[i]);
            const float a = std::abs (in);
            env = a > env ? a + envA * (env - a) : a + envR * (env - a);
            const float dg = 1.0f / (1.0f + duck * 8.0f * env);
            float ol, orr;
            rev.processSample (in * r + extraSend[i], ol, orr);
            const float g = lvl * dg;
            L[i] += ol * g; R[i] += orr * g;
        }
    }

private:
    double fs = 48000.0;
    Settings target;
    Reverb rev;
    Ramp ramp;
    float env = 0, envA = 0, envR = 0;
    bool wasActive = false;
};

// ----------------------------------------------------------------------------
//  LIMITADOR de salida con anticipación (1,5 ms)
// ----------------------------------------------------------------------------
class Limiter
{
public:
    struct Settings { bool on = true; float ceiling = -1; };

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        la = std::max (8, (int) std::lround (0.0015 * fs));
        for (auto& d : del) d.prepare (la + 8);
        req.assign ((size_t) (la + 1), 1.0f);
        rp = 0; g = 1.0f;
        aA = timeCoef ((float) la / (float) fs * 0.25f, fs);
        aR = timeCoef (0.08f, fs);
        ramp.prepare (fs);
    }
    int getLatency() const { return la; }
    void setSettings (const Settings& s) { target = s; }

    void process (float* L, float* R, int n)
    {
        const float ceil = dbToGain (target.ceiling);
        float maxGr = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float r = ramp.next (target.on);
            del[0].push (L[i]); del[1].push (R[i]);
            const float pk = std::max (std::abs (L[i]), std::abs (R[i]));
            req[(size_t) rp] = pk > ceil ? ceil / pk : 1.0f;
            rp = (rp + 1) % (la + 1);
            float mn = 1.0f;
            for (float v : req) mn = std::min (mn, v);
            g = mn < g ? mn + aA * (g - mn) : mn + aR * (g - mn);
            float a = del[0].readInt (la + 1), b = del[1].readInt (la + 1);
            const float gg = 1.0f + r * (g - 1.0f);
            a *= gg; b *= gg;
            if (r > 0.0f)
            {
                const float c = ceil + (1.0f - r) * 8.0f;
                a = juce::jlimit (-c, c, a); b = juce::jlimit (-c, c, b);
            }
            L[i] = a; R[i] = b;
            maxGr = std::max (maxGr, -gainToDb (gg));
        }
        grMeter.setMax (maxGr);
    }

    AtomicMeter grMeter;

private:
    double fs = 48000.0;
    Settings target;
    int la = 72, rp = 0;
    DelayLine del[2];
    std::vector<float> req;
    float g = 1, aA = 0, aR = 0;
    Ramp ramp;
};
} // namespace veu
