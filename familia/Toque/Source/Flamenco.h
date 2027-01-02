#pragma once
#include "Dsp.h"

// ============================================================================
//  TOQUE · Canal flamenco
//  Compresión "que respeta la uña", saturación por épocas y espacios flamencos
// ============================================================================
namespace toque
{
// ----------------------------------------------------------------------------
//  ESPACIOS
// ----------------------------------------------------------------------------
enum SpaceId { Tablao = 0, Patio, Cueva, Placa, Teatro, Mezquita, NumSpaces };

struct Tap { float ms, gain, pan; };

struct SpaceDef
{
    float size, t60, tone, predelayMs;
    float erLevel, lateLevel;
    int numTaps;
    Tap taps[8];
};

inline const SpaceDef& spaceDef (int id)
{
    static const SpaceDef defs[NumSpaces] = {
        // Tablao: tarima de madera, sala pequeña, reflexiones cercanas y vivas
        { 0.55f, 0.75f, 0.60f, 3.0f, 0.80f, 0.65f, 6,
          { { 4, .50f, -.6f }, { 7, .45f, .5f }, { 11, .40f, -.3f }, { 14, .35f, .7f }, { 19, .30f, -.8f }, { 23, .25f, .2f } } },
        // Patio andaluz: paredes encaladas y cielo abierto; ecos claros, cola corta y abierta
        { 1.20f, 0.95f, 0.75f, 8.0f, 1.00f, 0.40f, 5,
          { { 28, .55f, -.7f }, { 41, .40f, .6f }, { 57, .35f, -.2f }, { 76, .28f, .8f }, { 98, .20f, -.5f } } },
        // Cueva del Sacromonte: piedra encalada y curva; oscura, densa, envolvente
        { 0.90f, 1.80f, 0.15f, 6.0f, 0.60f, 1.00f, 6,
          { { 6, .50f, .3f }, { 9, .45f, -.5f }, { 13, .45f, .6f }, { 16, .40f, -.2f }, { 21, .35f, .4f }, { 27, .30f, -.6f } } },
        // Placa 70s: la de los discos de los setenta; brillante, sin reflexiones
        { 0.70f, 1.60f, 0.90f, 10.0f, 0.00f, 1.00f, 0, {} },
        // Teatro: sala de concierto, equilibrada
        { 1.50f, 2.00f, 0.45f, 22.0f, 0.60f, 1.00f, 5,
          { { 15, .30f, -.5f }, { 23, .30f, .5f }, { 31, .25f, -.2f }, { 42, .22f, .6f }, { 55, .18f, -.7f } } },
        // Mezquita: enorme, oscura, cola larguísima
        { 2.00f, 3.60f, 0.30f, 35.0f, 0.50f, 1.10f, 3,
          { { 30, .25f, -.6f }, { 48, .22f, .5f }, { 70, .20f, -.3f } } },
    };
    return defs[std::clamp (id, 0, (int) NumSpaces - 1)];
}

class Space
{
public:
    void prepare (double sampleRate, int id)
    {
        def = &spaceDef (id);
        sr = (float) sampleRate;
        fdn.prepare (sampleRate, def->size, def->predelayMs);
        fdn.setParams (def->t60, def->tone);
        erDelay.setMax ((int) (0.12f * sr) + 4);
        for (int i = 0; i < def->numTaps; ++i)
            tapSamples[i] = (int) (def->taps[i].ms * 0.001f * sr);
        erTone.setCutoff (2500.0f + 8000.0f * def->tone, sr);
        reset();
    }

    void reset() { fdn.reset(); erDelay.reset(); erTone.reset(); active = false; }

    // in: envío mono ya filtrado
    void process (float in, float& outL, float& outR)
    {
        erDelay.push (in);
        float eL = 0.0f, eR = 0.0f;
        for (int i = 0; i < def->numTaps; ++i)
        {
            const float v = erDelay.read (tapSamples[i]) * def->taps[i].gain;
            const float p = def->taps[i].pan;
            eL += v * (1.0f - std::max (0.0f, p));
            eR += v * (1.0f + std::min (0.0f, p));
        }
        const float erMono = erTone.lp (0.5f * (eL + eR));
        const float side = 0.5f * (eL - eR);
        eL = erMono + side; eR = erMono - side;

        float lL, lR;
        fdn.process (in + 0.3f * erMono, in - 0.3f * erMono, lL, lR);
        outL = eL * def->erLevel + lL * def->lateLevel;
        outR = eR * def->erLevel + lR * def->lateLevel;
    }

    bool active = false;

private:
    const SpaceDef* def = nullptr;
    float sr = 48000.0f;
    FdnRoom fdn;
    Delay erDelay;
    OnePole erTone;
    int tapSamples[8] {};
};

// ----------------------------------------------------------------------------
//  SATURACIÓN POR ÉPOCAS
// ----------------------------------------------------------------------------
enum EraId { Pizarra = 0, Cinta, Valvula, NumEras };

// Sobremostreig 4x (FIR de fase lineal) per a la saturación y el brillo: sin él, los armónicos se pliegan y ensucian
struct Over4
{
    static constexpr int kN = 129, kDelay = 32;   // retardo total a la frecuencia base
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

class Saturator
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (int c = 0; c < 2; ++c)
        {
            hp1[c].setCutoff (220.0f, sr); hp2[c].setCutoff (220.0f, sr);
            lp1[c].setCutoff (4200.0f, sr); lp2[c].setCutoff (4200.0f, sr);
            tapeLP[c].setCutoff (13000.0f, sr);
            bump[c].setPeak (95.0f, 0.9f, 2.0f, sr);
            dcBlock[c].setCutoff (12.0f, sr);
            hp1[c].reset(); hp2[c].reset(); lp1[c].reset(); lp2[c].reset();
            tapeLP[c].reset(); bump[c].reset(); dcBlock[c].reset();
        }
    }

    // amount 0..1 (0 = limpio)
    float process (int c, float x, int era, float amount)
    {
        if (amount <= 0.0001f) return x;
        const float drive = dbToGain (amount * 18.0f);
        float y = x;

        switch (era)
        {
            case Pizarra:   // disco de pizarra: banda estrecha, caliente, un punto nasal
            {
                float b = lp2[c].lp (lp1[c].lp (hp2[c].hp (hp1[c].hp (x))));
                b = std::tanh (b * drive * 1.4f + 0.12f) - std::tanh (0.12f);
                y = b / std::sqrt (drive) * 1.1f;
                break;
            }
            case Cinta:     // cinta de los 70: graves con cuerpo, agudos redondeados
            {
                float b = bump[c].process (x);
                b = std::tanh (b * drive) / (0.6f + 0.4f * drive);
                y = tapeLP[c].lp (b);
                break;
            }
            case Valvula:   // válvula: armónicos pares, empuje en los medios
            {
                const float v = x * drive;
                const float s = v >= 0.0f ? std::tanh (v) : std::tanh (0.75f * v) / 0.75f;
                y = s / (0.55f + 0.45f * drive);
                break;
            }
            default: break;
        }

        y = dcBlock[c].hp (y);
        return x + amount * (y - x);
    }

private:
    float sr = 48000.0f;
    OnePole hp1[2], hp2[2], lp1[2], lp2[2], tapeLP[2], dcBlock[2];
    Biquad bump[2];
};

// ----------------------------------------------------------------------------
//  COMPRESOR FLAMENCO
//  · El detector ignora los graves (pulgar y golpe no lo hacen bombear)
//  · Ataque lento para dejar pasar la uña; release que se adapta al toque
// ----------------------------------------------------------------------------
class FlamencoComp
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        scHP1.setCutoff (150.0f, sr); scHP2.setCutoff (150.0f, sr);
        detector.set (2.0f, 40.0f, sr);
        attCoef  = std::exp (-1.0f / (0.008f * sr));
        relFast  = std::exp (-1.0f / (0.070f * sr));
        relSlow  = std::exp (-1.0f / (0.450f * sr));
        avgCoef  = std::exp (-1.0f / (0.600f * sr));
        reset();
    }
    void reset() { scHP1.reset(); scHP2.reset(); detector.reset(); grDb = 0.0f; avgGr = 0.0f; }

    // amount 0..1 → devuelve ganancia lineal
    float process (float scIn, float amount)
    {
        const float s = scHP2.hp (scHP1.hp (scIn));
        const float lvl = 10.0f * std::log10 (detector.process (s * s) + 1.0e-12f);

        const float thr   = -12.0f - 22.0f * amount;
        const float ratio = 1.0f + 4.0f * amount;
        const float knee  = 8.0f;
        const float over  = lvl - thr;
        float target = 0.0f;
        if (amount > 0.0001f)
        {
            if (over > knee * 0.5f)       target = over * (1.0f - 1.0f / ratio);
            else if (over > -knee * 0.5f) target = (1.0f - 1.0f / ratio) * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
        }

        // release adaptativo: tras un ataque aislado suelta rápido; en rasgueo sostenido, despacio
        const float sustained = smoothstep (avgGr, 1.0f, 6.0f);
        const float rel = relFast + sustained * (relSlow - relFast);
        const float c = target > grDb ? attCoef : rel;
        grDb = target + c * (grDb - target);
        avgGr = grDb + avgCoef * (avgGr - grDb);

        const float makeup = (-thr - 12.0f) * (1.0f - 1.0f / ratio) * 0.30f;
        return dbToGain (makeup - grDb);
    }

    float getGrDb() const { return grDb; }

private:
    float sr = 48000.0f;
    OnePole scHP1, scHP2;
    EnvFollower detector;
    float attCoef = 0, relFast = 0, relSlow = 0, avgCoef = 0;
    float grDb = 0.0f, avgGr = 0.0f;
};

// ----------------------------------------------------------------------------
//  UÑA: realza (o suaviza) sólo el ataque de la banda aguda
// ----------------------------------------------------------------------------
class Nail
{
public:
    void prepare (double sampleRate)
    {
        const float fs = (float) sampleRate;
        for (int c = 0; c < 2; ++c) { split[c].setCutoff (2400.0f, fs); split[c].reset(); }
        fast.set (0.3f, 30.0f, fs);
        slow.set (12.0f, 30.0f, fs);
        fast.reset(); slow.reset();
    }

    // devuelve la ganancia (dB) a aplicar a la banda aguda en esta muestra
    float computeDb (float monoHigh, float amount)
    {
        const float p = monoHigh * monoHigh;
        const float a = fast.process (p), b = slow.process (p);
        const float tr = std::clamp (10.0f * std::log10 ((a + 1.0e-12f) / (b + 1.0e-12f)), 0.0f, 18.0f);
        return std::clamp (amount * tr * 0.8f, -12.0f, 9.0f);
    }

    float splitHigh (int c, float x) { return x - split[c].lp (x); }

private:
    OnePole split[2];
    EnvFollower fast, slow;
};
// ----------------------------------------------------------------------------
//  EXCITADOR: crea armónicos nuevos sólo por encima de ~3 kHz (aire y uña)
// ----------------------------------------------------------------------------
class Exciter
{
public:
    void prepare (double sampleRate)
    {
        const float fs = (float) sampleRate;
        for (int c = 0; c < 2; ++c)
        {
            in1[c].setCutoff (3000.0f, fs); in2[c].setCutoff (3000.0f, fs);
            out1[c].setCutoff (4500.0f, fs);
            in1[c].reset(); in2[c].reset(); out1[c].reset();
        }
    }
    float process (int c, float x, float amount)
    {
        if (amount <= 0.0001f) return x;
        const float h = in2[c].hp (in1[c].hp (x));
        const float sat = std::tanh (h * 8.0f) * 0.125f + 0.15f * std::abs (h);   // pares + impares
        const float e = out1[c].hp (sat);
        return x + amount * 2.2f * e;
    }
private:
    OnePole in1[2], in2[2], out1[2];
};

// ----------------------------------------------------------------------------
//  ENVOLVENTE: ataque y sostén (modelador de transitorios)
// ----------------------------------------------------------------------------
class Enveloper
{
public:
    void prepare (double sampleRate)
    {
        const float fs = (float) sampleRate;
        fA.set (0.3f, 40.0f, fs); sA.set (12.0f, 40.0f, fs);
        fB.set (1.0f, 25.0f, fs); sB.set (1.0f, 300.0f, fs);
        fA.reset(); sA.reset(); fB.reset(); sB.reset();
    }
    // attack, sustain: -1..1 → ganancia lineal
    float process (float mono, float attack, float sustain)
    {
        const float pw = mono * mono;
        const float a1 = fA.process (pw), a2 = sA.process (pw);
        const float b1 = fB.process (pw), b2 = sB.process (pw);
        const float trDb  = std::clamp (powToDb (a1) - powToDb (a2), 0.0f, 20.0f);
        const float susDb = std::clamp (powToDb (b2) - powToDb (b1), 0.0f, 24.0f);
        const float gate  = smoothstep (powToDb (a1), -66.0f, -46.0f);
        const float g = attack * trDb * 0.9f + sustain * susDb * 0.6f * gate;
        return dbToGain (std::clamp (g, -24.0f, 15.0f));
    }
private:
    EnvFollower fA, sA, fB, sB;
};

// ----------------------------------------------------------------------------
//  CUERDAS SIMPÁTICAS: seis cuerdas que vibran por simpatía, afinadas al toque
// ----------------------------------------------------------------------------
enum ToqueId { PorArriba = 0, PorMedio, Taranta, Granaina, Minera, Rondena, NumToques };

inline const float* toqueFreqs (int id)
{
    static const float f[NumToques][6] = {
        {  82.41f, 123.47f, 164.81f, 207.65f, 246.94f, 329.63f },   // por arriba (Mi)
        { 110.00f, 164.81f, 220.00f, 277.18f, 329.63f, 440.00f },   // por medio (La)
        {  92.50f, 138.59f, 185.00f, 233.08f, 277.18f, 369.99f },   // taranta (Fa#)
        { 123.47f, 185.00f, 246.94f, 311.13f, 369.99f, 493.88f },   // granaína (Si)
        { 103.83f, 155.56f, 207.65f, 261.63f, 311.13f, 415.30f },   // minera (Sol#)
        { 138.59f, 207.65f, 277.18f, 349.23f, 415.30f, 554.37f } }; // rondeña (Do#)
    return f[std::clamp (id, 0, (int) NumToques - 1)];
}

class Sympathetic
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (auto& l : lines) l.setMax ((int) (sr / 50.0f) + 4);
        inHP.setCutoff (180.0f, sr);
        for (auto& d : damp) d.setCutoff (3500.0f, sr);
        tuned = -1;
        reset();
    }
    void reset() { for (auto& l : lines) l.reset(); for (auto& d : damp) d.reset(); inHP.reset(); }

    void process (float in, int toque, float amount, float& outL, float& outR)
    {
        if (toque != tuned) tune (toque);
        const float x = inHP.hp (in) * 0.06f;
        outL = outR = 0.0f;
        if (amount <= 0.0001f) { for (auto& l : lines) l.push (0.0f); return; }
        for (int i = 0; i < 6; ++i)
        {
            const float d = readFrac (i);
            const float v = damp[i].lp (d) * fb[i];
            lines[i].push (x + v);
            if (i & 1) outR += d; else outL += d;
        }
        outL *= amount * 1.4f; outR *= amount * 1.4f;
    }

private:
    void tune (int toque)
    {
        const float* f = toqueFreqs (toque);
        for (int i = 0; i < 6; ++i)
        {
            dlen[i] = sr / f[i] - 1.0f;
            fb[i] = std::pow (10.0f, -3.0f / (1.6f * f[i]));   // ~1,6 s de resonancia
        }
        tuned = toque;
    }
    float readFrac (int i) const
    {
        const int a = (int) dlen[i];
        const float fr = dlen[i] - (float) a;
        return lines[i].read (a) * (1.0f - fr) + lines[i].read (a + 1) * fr;
    }

    float sr = 48000.0f;
    Delay lines[6];
    OnePole damp[6], inHP;
    float dlen[6] {}, fb[6] {};
    int tuned = -1;
};
} // namespace toque
