// ChampinAudio Bacallà — motor de síntesi (veus, motors, filtre, efectes)
#pragma once
#include <JuceHeader.h>
#include <array>
#include <cmath>

namespace bacalla
{
constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float fastTanh (float x)
{
    x = juce::jlimit (-3.f, 3.f, x);
    const float x2 = x * x;
    return x * (27.f + x2) / (27.f + 9.f * x2);
}

inline float mtof (float note) { return 440.f * std::exp2 ((note - 69.f) / 12.f); }

// Taula de sinus (4096 punts, interpolació lineal); fase en [0,1)
struct SineTable
{
    static constexpr int N = 4096;
    std::array<float, N + 1> t {};
    SineTable() { for (int i = 0; i <= N; ++i) t[(size_t) i] = std::sin (kTwoPi * (float) i / N); }
    static const SineTable& get() { static SineTable s; return s; }
    inline float operator() (float ph) const
    {
        ph -= std::floor (ph);
        const float x = ph * N;
        const int i = (int) x;
        const float f = x - (float) i;
        return t[(size_t) i] + f * (t[(size_t) i + 1] - t[(size_t) i]);
    }
};
inline float sine01 (float ph) { return SineTable::get() (ph); }

inline float polyBlep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}

struct Phase
{
    float ph = 0.f;
    inline void step (float inc) { ph += inc; if (ph >= 1.f) ph -= std::floor (ph); }
};

inline float sawAt (float ph, float inc) { return 2.f * ph - 1.f - polyBlep (ph, inc); }
inline float pulseAt (float ph, float inc, float pw)
{
    float s = sawAt (ph, inc);
    float p2 = ph + (1.f - pw); p2 -= std::floor (p2);
    s -= sawAt (p2, inc);
    return s;
}

struct Noise
{
    uint32_t s = 22222u;
    inline float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.f / 2147483648.f); }
};

// Filtre d'estat variable (TPT) per a formants, sirena, etc.
struct Svf
{
    float ic1 = 0, ic2 = 0, g = 0.1f, k = 1.f, a1 = 0, a2 = 0, a3 = 0;
    void set (float fc, float q, float sr)
    {
        fc = juce::jlimit (20.f, sr * 0.45f, fc);
        g = std::tan (kPi * fc / sr); k = 1.f / q;
        a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    inline void tick (float x, float& lp, float& bp, float& hp)
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1; ic2 = 2.f * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
    inline float bp (float x) { float l, b, h; tick (x, l, b, h); return b; }
    inline float lp (float x) { float l, b, h; tick (x, l, b, h); return l; }
    inline float hp (float x) { float l, b, h; tick (x, l, b, h); return h; }
    void reset() { ic1 = ic2 = 0; }
};

// Filtre d'escala de 4 pols amb saturació (l'àcid ve d'aquí)
struct Ladder
{
    float y[4] {}, g = 0.1f, k = 0.f;
    void set (float fc, float reso, float sr)
    {
        fc = juce::jlimit (20.f, sr * 0.42f, fc);
        g = 1.f - std::exp (-kTwoPi * fc / sr);
        k = juce::jlimit (0.f, 3.96f, reso * 3.96f);
    }
    inline float process (float x)
    {
        const float in = fastTanh ((x * (1.f + k * 0.35f)) - k * y[3]);
        y[0] += g * (in - fastTanh (y[0]));
        y[1] += g * (fastTanh (y[0]) - fastTanh (y[1]));
        y[2] += g * (fastTanh (y[1]) - fastTanh (y[2]));
        y[3] += g * (fastTanh (y[2]) - y[3]);
        return y[3];
    }
    void reset() { for (auto& v : y) v = 0; }
};

struct Adsr
{
    enum Stage { idle, attack, decay, sustain, release } stage = idle;
    float level = 0, a = 0.01f, d = 0.3f, s = 0.7f, r = 0.2f, sr = 48000;
    float attInc = 0, decCoef = 0, relCoef = 0;
    void setParams (float att, float dec, float sus, float rel, float sampleRate)
    {
        sr = sampleRate; a = att; d = dec; s = sus; r = rel;
        attInc = 1.f / std::max (1.f, a * sr);
        decCoef = std::exp (-1.f / std::max (1.f, d * sr * 0.3f));
        relCoef = std::exp (-1.f / std::max (1.f, r * sr * 0.3f));
    }
    void noteOn() { stage = attack; }
    void noteOff() { if (stage != idle) stage = release; }
    void kill() { stage = idle; level = 0; }
    inline float next()
    {
        switch (stage)
        {
            case attack:  level += attInc; if (level >= 1.f) { level = 1.f; stage = decay; } break;
            case decay:   level = s + (level - s) * decCoef; if (level - s < 1e-4f) stage = sustain; break;
            case sustain: level = s; break;
            case release: level *= relCoef; if (level < 1e-4f) { level = 0; stage = idle; } break;
            case idle: break;
        }
        return level;
    }
    bool active() const { return stage != idle; }
};

// Motors de so
enum Engine { eAsp = 0, eAcid, eEstoc, eOrq, eCrit, eSir, kNumEngines };

// Paràmetres compartits per totes les veus (es calculen un cop per bloc)
struct VoiceParams
{
    std::array<float, kNumEngines> lv {}, ch {};
    int estocType = 0;                 // 0 orgue, 1 piano, 2 serres
    std::array<int, 4> chord { 0, 0, 0, 0 };
    int chordN = 1;
    float cutoff = 2000, reso = 0.2f, envAmt = 0.3f, fDecay = 0.3f;
    float attack = 0.003f, decay = 0.6f, sustain = 0.8f, release = 0.2f;
    float glide = 0.f, accentAmt = 0.5f;
    float diveMul = 1.f;
    float drift = 0.f;                 // Dilluns: desafinació lenta en semitons
    float transpose = 0.f;
};

class Voice
{
public:
    void prepare (float sampleRate) { sr = sampleRate; ladder.reset(); for (auto& f : formant) f.reset(); sirBp.reset(); }

    void start (int n, float vel, bool acc, float fromPitch, bool glideOn, const VoiceParams& p)
    {
        note = n; velocity = vel; accent = acc ? 1.f : 0.f;
        targetPitch = (float) n;
        curPitch = (glideOn && fromPitch > 0) ? fromPitch : (float) n;
        t = 0; tOff = 0; released = false; gate = true;
        if (! wasActive()) { ladder.reset(); for (auto& f : formant) f.reset(); sirBp.reset(); }
        amp.setParams (p.attack, p.decay, p.sustain, p.release, sr);
        amp.noteOn();
        driftPh = (float) (noise.next() * 0.5f + 0.5f);
        ctrl = 0;
    }
    // Lligat (slide): canvia la nota sense tornar a disparar l'envolupant
    void legato (int n, float vel, bool acc)
    {
        note = n; targetPitch = (float) n; velocity = vel; accent = acc ? 1.f : 0.f;
        gate = true; released = false;
        if (amp.stage == Adsr::release) amp.stage = Adsr::decay;
    }
    void release() { if (! released) { released = true; gate = false; tOff = 0; amp.noteOff(); } }
    void kill() { amp.kill(); gate = false; released = true; }
    bool wasActive() const { return amp.active(); }
    bool isActive() const { return amp.active(); }
    bool isGate() const { return gate; }
    int getNote() const { return note; }
    float getPitch() const { return curPitch; }
    uint64_t age = 0;

    void render (float* out, int n, const VoiceParams& p, float glideTime)
    {
        if (! amp.active()) return;
        amp.setParams (p.attack, p.decay, p.sustain, p.release, sr);
        const float dt = 1.f / sr;
        const auto& sinT = SineTable::get();
        for (int i = 0; i < n; ++i)
        {
            if (ctrl == 0) updateControl (p, glideTime);
            ctrl = (ctrl + 1) & 7;

            float s = 0.f;
            // ---- Aspiradora: serres + pols amb PWM, sub una octava avall
            if (p.lv[eAsp] > 0.001f)
            {
                const float pw = 0.5f + 0.38f * (0.5f + 0.5f * sinT (pwmPh.ph));
                pwmPh.step (0.8f * dt);
                const float a = sawAt (asp[0].ph, aspInc[0]) + 0.8f * pulseAt (asp[1].ph, aspInc[1], pw)
                              + 0.55f * sawAt (asp[2].ph, aspInc[2]) + 0.45f * sawAt (asp[3].ph, aspInc[3]);
                for (int k = 0; k < 4; ++k) asp[k].step (aspInc[k]);
                s += a * 0.24f * p.lv[eAsp];
            }
            // ---- Àcid: serra que es converteix en quadrada
            if (p.lv[eAcid] > 0.001f)
            {
                const float c = p.ch[eAcid];
                const float a = (1.f - c) * sawAt (acid.ph, baseInc) + c * 0.8f * pulseAt (acid.ph, baseInc, 0.5f);
                acid.step (baseInc);
                s += a * 0.5f * p.lv[eAcid];
            }
            // ---- Estoc: orgue M1, piano rave o serres, amb memòria d'acords
            if (p.lv[eEstoc] > 0.001f)
            {
                float a = 0.f;
                for (int c = 0; c < p.chordN; ++c)
                {
                    const float inc = estocInc[(size_t) c];
                    const float ph = estoc[(size_t) c].ph;
                    if (p.estocType == 0)
                    {
                        static const float h[5] = { 1, 2, 3, 4, 6 }, w[5] = { 1.f, 0.65f, 0.38f, 0.45f, 0.2f };
                        for (int k = 0; k < 5; ++k)
                            if (inc * h[k] < 0.45f) a += w[k] * sinT (ph * h[k]);
                        a *= 0.55f;
                    }
                    else if (p.estocType == 1)
                    {
                        const float idx = 0.5f + 3.2f * std::exp (-t / 0.16f);
                        a += 0.75f * sinT (ph + idx * 0.16f * sinT (ph))
                           + 0.28f * sinT (2.f * ph + 0.08f * idx * sinT (ph))
                           + 0.1f * sinT (4.f * ph);
                    }
                    else
                    {
                        a += 0.5f * (sawAt (ph, inc) + sawAt (estoc2[(size_t) c].ph, inc * 1.006f));
                        estoc2[(size_t) c].step (inc * 1.006f);
                    }
                    estoc[(size_t) c].step (inc);
                }
                float env;
                const float len = p.ch[eEstoc];
                if (p.estocType == 1) env = std::exp (-t / (0.35f + 2.4f * len));
                else env = (p.estocType == 0 ? 0.2f : 0.25f) + (p.estocType == 0 ? 0.8f : 0.75f) * std::exp (-t / (0.06f + 0.9f * len));
                float click = (p.estocType == 0 && t < 0.004f) ? noise.next() * 0.25f * (1.f - t / 0.004f) : 0.f;
                s += (a * env * chordNorm * (p.estocType == 1 ? 1.f : 1.5f) + click) * 0.6f * p.lv[eEstoc];
            }
            // ---- Orquestra: cop d'orquestra sintetitzat
            if (p.lv[eOrq] > 0.001f)
            {
                static const float w[6] = { 0.7f, 1.f, 0.55f, 0.8f, 0.35f, 0.25f };
                float a = 0;
                for (int k = 0; k < 6; ++k) { a += w[k] * sawAt (orq[k].ph, orqInc[k]); orq[k].step (orqInc[k]); }
                const float tau = 0.12f + 0.9f * p.ch[eOrq];
                const float env = std::min (1.f, t / 0.0015f) * std::exp (-t / tau);
                const float burst = noise.next() * std::exp (-t / 0.018f) * 0.7f;
                const float timp = sinT (timpPh.ph) * std::exp (-t / 0.25f) * 0.6f;
                timpPh.step (baseInc * 0.25f);
                s += ((a * 0.2f + timp) * env + burst) * 1.f * p.lv[eOrq];
            }
            // ---- Crit: font glotal + formants (oh, hey, eeeh)
            if (p.lv[eCrit] > 0.001f)
            {
                const float src = sawAt (crit.ph, critInc) + noise.next() * (t < 0.05f ? 0.35f : 0.05f);
                crit.step (critInc);
                const float y = formant[0].bp (src) * 1.f + formant[1].bp (src) * 0.6f + formant[2].bp (src) * 0.35f;
                s += y * 0.3f * p.lv[eCrit];
            }
            // ---- Sirena: oscil·lador amb LFO de to + pujada de soroll
            if (p.lv[eSir] > 0.001f)
            {
                const float a = 0.6f * sinT (sir.ph) + 0.4f * sawAt (sir.ph, sirInc);
                sir.step (sirInc);
                const float riser = sirBp.bp (noise.next()) * 0.9f * std::min (1.f, t / 1.5f);
                s += (a * 0.5f + riser) * p.lv[eSir];
            }

            const float y = ladder.process (s * 0.9f);
            const float e = amp.next();
            out[i] += y * e * ampGain;
            t += dt; if (released) tOff += dt;
            if (! amp.active()) break;
        }
    }

private:
    void updateControl (const VoiceParams& p, float glideTime)
    {
        const float cdt = 8.f / sr;
        if (glideTime > 0.0005f) curPitch += (targetPitch - curPitch) * (1.f - std::exp (-cdt / glideTime));
        else curPitch = targetPitch;

        float drift = 0;
        if (p.drift > 0.f)
        {
            driftPh += cdt * 0.13f;
            drift = p.drift * (0.7f * std::sin (kTwoPi * driftPh) + 0.3f * std::sin (kTwoPi * driftPh * 2.71f));
        }
        const float pitch = curPitch + p.transpose + drift;
        const float f = mtof (pitch);
        baseInc = std::min (0.45f, f / sr);

        // Aspiradora: "caiguda" de to en entrar i en deixar la tecla
        const float dive = p.ch[eAsp] * p.diveMul;
        float aspOff = -7.f * dive * std::exp (-t / 0.07f);
        if (released) aspOff -= 12.f * dive * (1.f - std::exp (-tOff / 0.3f));
        const float fa = mtof (pitch + aspOff);
        aspInc[0] = std::min (0.45f, fa * 0.994f / sr);
        aspInc[1] = std::min (0.45f, fa * 1.006f / sr);
        aspInc[2] = std::min (0.45f, fa * 0.5f / sr);
        aspInc[3] = std::min (0.45f, fa * 1.4983f / sr * 0.5f); // cinquena per sota

        chordNorm = 1.f / std::sqrt ((float) p.chordN);
        for (int c = 0; c < p.chordN; ++c)
            estocInc[(size_t) c] = std::min (0.45f, mtof (pitch + (float) p.chord[(size_t) c]) / sr);

        static const float off[6] = { -12, 0, 7, 12, 19, 24 };
        const float drop = -0.4f * (1.f - std::exp (-t / 0.25f));
        for (int k = 0; k < 6; ++k)
            orqInc[k] = std::min (0.45f, mtof (pitch + off[k] + drop + (k & 1 ? 0.06f : -0.05f)) / sr);

        // Crit: entrada des de sota i vibrato
        const float scoop = -3.f * std::exp (-t / 0.06f);
        const float vib = 0.28f * std::min (1.f, t / 0.3f) * std::sin (kTwoPi * 5.6f * t);
        critInc = std::min (0.45f, mtof (pitch + scoop + vib) / sr);
        {
            static const float vt[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } };
            const float v = juce::jlimit (0.f, 3.999f, p.ch[eCrit] * 4.f);
            const int i0 = (int) v; const float fr = v - (float) i0;
            static const float q[3] = { 7.f, 10.f, 12.f };
            for (int k = 0; k < 3; ++k)
                formant[k].set (vt[i0][k] + fr * (vt[i0 + 1][k] - vt[i0][k]), q[k], sr);
        }

        // Sirena
        const float rate = 0.35f + 6.5f * p.ch[eSir] * p.ch[eSir];
        sirLfo += cdt * rate; sirLfo -= std::floor (sirLfo);
        sirInc = std::min (0.45f, mtof (pitch + 5.f * std::sin (kTwoPi * sirLfo)) / sr);
        sirBp.set (300.f * std::exp2 (std::min (t, 4.f) * 1.25f), 3.f, sr);

        // Filtre
        const float fd = p.fDecay * (accent > 0 ? 0.6f : 1.f);
        const float fenv = std::exp (-t / std::max (0.01f, fd));
        const float envMod = p.envAmt * (1.f + accent * p.accentAmt * 1.2f);
        const float key = std::exp2 ((pitch - 60.f) / 24.f);
        const float fc = p.cutoff * std::exp2 (envMod * fenv * 6.f) * key;
        ladder.set (fc, juce::jlimit (0.f, 1.f, p.reso + accent * p.accentAmt * 0.15f), sr);

        ampGain = (0.3f + 0.7f * velocity) * (1.f + accent * p.accentAmt * 0.6f);
    }

    float sr = 48000;
    int note = 60, ctrl = 0;
    float velocity = 1, accent = 0, curPitch = 60, targetPitch = 60;
    float t = 0, tOff = 0, ampGain = 1;
    bool released = true, gate = false;
    Adsr amp;
    Ladder ladder;
    Noise noise;
    Phase asp[4], pwmPh, acid, estoc[4], estoc2[4], orq[6], timpPh, crit, sir;
    float aspInc[4] {}, baseInc = 0.01f, estocInc[4] {}, orqInc[6] {}, critInc = 0.01f, sirInc = 0.01f;
    float chordNorm = 1, sirLfo = 0, driftPh = 0;
    Svf formant[3], sirBp;
};

class Synth
{
public:
    static constexpr int kVoices = 10;
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        for (auto& v : voices) v.prepare (sr);
    }
    void setMono (bool m) { if (m != mono) { allOff(); mono = m; } }

    void noteOn (int n, float vel, bool accent, bool slide, const VoiceParams& p)
    {
        if (mono)
        {
            heldMono.removeFirstMatchingValue (n);
            heldMono.add (n);
            auto& v = voices[0];
            const bool legato = v.isActive() && v.isGate();
            if ((slide || (legato && p.glide > 0)) && v.isActive())
            {
                v.legato (n, vel, accent);
                slideNow = slide;
            }
            else
            {
                slideNow = false;
                v.start (n, vel, accent, lastPitch, p.glide > 0, p);
            }
            v.age = ++counter;
            lastPitch = (float) n;
            return;
        }
        Voice* target = nullptr;
        for (auto& v : voices) if (v.isActive() && v.getNote() == n) { target = &v; break; }
        if (target == nullptr) for (auto& v : voices) if (! v.isActive()) { target = &v; break; }
        if (target == nullptr)
        {
            // roba la veu alliberada més vella, i si no n'hi ha, la més vella
            uint64_t best = UINT64_MAX;
            for (auto& v : voices) if (! v.isGate() && v.age < best) { best = v.age; target = &v; }
            if (target == nullptr) for (auto& v : voices) if (v.age < best) { best = v.age; target = &v; }
        }
        if (slide && lastVoice != nullptr && lastVoice->isActive())
        {
            lastVoice->legato (n, vel, accent);
            lastVoice->age = ++counter;
            slideNow = true;
        }
        else
        {
            slideNow = false;
            target->start (n, vel, accent, lastPitch, p.glide > 0, p);
            target->age = ++counter;
            lastVoice = target;
        }
        lastPitch = (float) n;
    }

    void noteOff (int n)
    {
        if (mono)
        {
            heldMono.removeFirstMatchingValue (n);
            auto& v = voices[0];
            if (v.getNote() != n) return;
            if (! heldMono.isEmpty())
            {
                const int back = heldMono.getLast();
                v.legato (back, 0.8f, false);
                lastPitch = (float) back;
            }
            else v.release();
            return;
        }
        for (auto& v : voices) if (v.isGate() && v.getNote() == n) v.release();
    }

    void allOff() { for (auto& v : voices) v.release(); heldMono.clear(); }
    void kill() { for (auto& v : voices) v.kill(); heldMono.clear(); }

    void render (float* out, int n, const VoiceParams& p)
    {
        const float glideTime = slideNow ? std::max (p.glide, 0.055f) : p.glide;
        for (auto& v : voices) if (v.isActive()) v.render (out, n, p, glideTime);
    }

    int activeVoices() const { int c = 0; for (auto& v : voices) c += v.isActive() ? 1 : 0; return c; }

private:
    float sr = 48000;
    std::array<Voice, kVoices> voices;
    juce::Array<int> heldMono;
    bool mono = false, slideNow = false;
    float lastPitch = -1;
    uint64_t counter = 0;
    Voice* lastVoice = nullptr;
};

// =========================================================== Efectes

// Chorus estil Juno: dues línies modulades en contrafase
class Chorus
{
public:
    void prepare (float sampleRate) { sr = sampleRate; buf.assign ((size_t) (sr * 0.05f), 0.f); w = 0; }
    void process (const float* in, float* l, float* r, int n, float amount)
    {
        if (amount < 0.001f) { for (int i = 0; i < n; ++i) l[i] = r[i] = in[i]; return; }
        const int size = (int) buf.size();
        for (int i = 0; i < n; ++i)
        {
            buf[(size_t) w] = in[i];
            lfo += 0.52f / sr; if (lfo >= 1.f) lfo -= 1.f;
            const float m = sine01 (lfo);
            const float d1 = (3.5f + 1.9f * m) * 0.001f * sr, d2 = (3.5f - 1.9f * m) * 0.001f * sr;
            const float a = read (d1, size), b = read (d2, size);
            l[i] = in[i] * (1.f - 0.35f * amount) + a * 0.75f * amount;
            r[i] = in[i] * (1.f - 0.35f * amount) + b * 0.75f * amount;
            w = (w + 1) % size;
        }
    }
private:
    float read (float d, int size) const
    {
        float rp = (float) w - d; while (rp < 0) rp += (float) size;
        const int i0 = (int) rp; const float f = rp - (float) i0;
        return buf[(size_t) i0] + f * (buf[(size_t) ((i0 + 1) % size)] - buf[(size_t) i0]);
    }
    float sr = 48000, lfo = 0;
    std::vector<float> buf; int w = 0;
};

// Delay amb puntet (corxera amb punt), ping-pong i fosc
class PingDelay
{
public:
    void prepare (float sampleRate) { sr = sampleRate; bl.assign ((size_t) (sr * 2.5f), 0.f); br = bl; w = 0; lpL = lpR = 0; }
    void process (float* l, float* r, int n, float amount, float beatSec)
    {
        if (amount < 0.001f) { decayTail (); return; }
        const int size = (int) bl.size();
        const int d = juce::jlimit (1, size - 1, (int) (beatSec * 0.75f * sr));
        const float fb = 0.3f + 0.35f * amount, mix = 0.45f * amount;
        const float lpc = 1.f - std::exp (-kTwoPi * 3200.f / sr);
        for (int i = 0; i < n; ++i)
        {
            const int rp = (w - d + size) % size;
            const float dl = bl[(size_t) rp], dr = br[(size_t) rp];
            lpL += lpc * (dr - lpL); lpR += lpc * (dl - lpR);
            const float mono = 0.5f * (l[i] + r[i]);
            bl[(size_t) w] = mono + lpL * fb;   // ping-pong
            br[(size_t) w] = lpR * fb;
            l[i] += dl * mix; r[i] += dr * mix;
            w = (w + 1) % size;
        }
    }
private:
    void decayTail() {}
    float sr = 48000, lpL = 0, lpR = 0;
    std::vector<float> bl, br; int w = 0;
};

// Sales: reverb + predelay
class Rooms
{
public:
    void prepare (float sampleRate, int maxBlock)
    {
        sr = sampleRate; rev.setSampleRate (sr); rev.reset();
        pre.assign ((size_t) (sr * 0.2f), 0.f); pre2 = pre; w = 0;
        tl.assign ((size_t) maxBlock, 0.f); tr = tl;
    }
    void setRoom (int room, float extraWash)
    {
        juce::Reverb::Parameters p;
        p.wetLevel = 1.f; p.dryLevel = 0.f; p.freezeMode = 0.f;
        switch (room)
        {
            case 0: p.roomSize = 0.9f;  p.damping = 0.22f; p.width = 1.0f; preMs = 28; break; // nau industrial
            case 1: p.roomSize = 0.55f; p.damping = 0.72f; p.width = 0.8f; preMs = 12; break; // pineda de platja
            case 2: p.roomSize = 0.78f; p.damping = 0.45f; p.width = 1.0f; preMs = 85; break; // pàrquing a l'alba
            default: p.roomSize = 0.38f; p.damping = 0.5f; p.width = 0.7f; preMs = 6; break; // sala petita
        }
        p.roomSize = std::min (0.97f, p.roomSize + extraWash * 0.08f);
        p.damping = std::min (1.f, p.damping + extraWash * 0.25f);
        rev.setParameters (p);
    }
    // Afegeix la reverb (només el "wet") sobre l, r a partir de l'entrada inL, inR
    void process (const float* inL, const float* inR, float* l, float* r, int n, float mix)
    {
        if ((int) tl.size() < n) { tl.resize ((size_t) n); tr.resize ((size_t) n); }
        const int size = (int) pre.size();
        const int d = juce::jlimit (0, size - 1, (int) (preMs * 0.001f * sr));
        for (int i = 0; i < n; ++i)
        {
            pre[(size_t) w] = inL[i]; pre2[(size_t) w] = inR[i];
            const int rp = (w - d + size) % size;
            tl[(size_t) i] = pre[(size_t) rp]; tr[(size_t) i] = pre2[(size_t) rp];
            w = (w + 1) % size;
        }
        rev.processStereo (tl.data(), tr.data(), n);
        for (int i = 0; i < n; ++i) { l[i] += tl[(size_t) i] * mix; r[i] += tr[(size_t) i] * mix; }
    }
private:
    float sr = 48000, preMs = 20;
    juce::Reverb rev;
    std::vector<float> pre, pre2, tl, tr; int w = 0;
};

// "Sampler 12 bits": redueix freqüència de mostreig i resolució
class Crusher
{
public:
    void prepare (float sampleRate) { sr = sampleRate; acc = 0; hl = hr = 0; }
    void process (float* l, float* r, int n, float amount)
    {
        if (amount < 0.001f) return;
        const float target = juce::jmap (amount, sr, 15000.f);
        const float step = target / sr;
        const float bits = juce::jmap (amount, 16.f, 9.5f);
        const float q = std::exp2 (bits - 1.f);
        const float wet = std::min (1.f, amount * 1.6f);
        for (int i = 0; i < n; ++i)
        {
            acc += step;
            if (acc >= 1.f) { acc -= 1.f; hl = std::round (l[i] * q) / q; hr = std::round (r[i] * q) / q; }
            l[i] += (hl - l[i]) * wet; r[i] += (hr - r[i]) * wet;
        }
    }
private:
    float sr = 48000, acc = 0, hl = 0, hr = 0;
};

// "Equip": saturació d'equip de discoteca + realç de greus
class SoundSystem
{
public:
    void prepare (float sampleRate) { sr = sampleRate; zl = zr = 0; }
    void process (float* l, float* r, int n, float drive)
    {
        if (drive < 0.001f) return;
        const float g = 1.f + drive * 5.f;
        const float norm = 1.f / fastTanh (g * 0.6f) * 0.6f;
        const float c = 1.f - std::exp (-kTwoPi * 90.f / sr);
        const float boost = drive * 0.6f;
        for (int i = 0; i < n; ++i)
        {
            zl += c * (l[i] - zl); zr += c * (r[i] - zr);
            const float a = l[i] + zl * boost, b = r[i] + zr * boost;
            l[i] = fastTanh (a * g) * norm / (1.f + boost * 0.5f);
            r[i] = fastTanh (b * g) * norm / (1.f + boost * 0.5f);
        }
    }
private:
    float sr = 48000, zl = 0, zr = 0;
};

// Dilluns al matí: cinta que balla (wow & flutter), boira (filtre) i soroll de vinil
class Monday
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate; bl.assign ((size_t) (sr * 0.06f), 0.f); br = bl; w = 0;
        l1 = l2 = r1 = r2 = 0; lfo1 = lfo2 = 0; walk = 0; mix = 0;
    }
    void process (float* l, float* r, int n, bool on, float hangover, float haze)
    {
        const float targetMix = on ? 1.f : 0.f;
        const int size = (int) bl.size();
        const float fc = 20000.f * std::exp2 (-haze * 3.1f) * std::exp2 (-hangover * 0.6f);
        const float c = 1.f - std::exp (-kTwoPi * std::min (fc, sr * 0.45f) / sr);
        for (int i = 0; i < n; ++i)
        {
            mix += (targetMix - mix) * 0.0005f;
            bl[(size_t) w] = l[i]; br[(size_t) w] = r[i];
            if (mix < 0.0005f) { w = (w + 1) % size; continue; }
            lfo1 += 0.33f / sr; lfo2 += 5.3f / sr;
            if (lfo1 >= 1) lfo1 -= 1; if (lfo2 >= 1) lfo2 -= 1;
            walk += (noise.next() * 0.02f - walk * 0.0002f) * 0.01f;
            const float dms = 9.f + hangover * (3.2f * sine01 (lfo1) + 0.25f * sine01 (lfo2) + walk * 40.f);
            float rp = (float) w - dms * 0.001f * sr; while (rp < 0) rp += (float) size;
            const int i0 = (int) rp; const float f = rp - (float) i0; const int i1 = (i0 + 1) % size;
            float a = bl[(size_t) i0] + f * (bl[(size_t) i1] - bl[(size_t) i0]);
            float b = br[(size_t) i0] + f * (br[(size_t) i1] - br[(size_t) i0]);
            l1 += c * (a - l1); l2 += c * (l1 - l2); r1 += c * (b - r1); r2 += c * (r1 - r2);
            a = l2; b = r2;
            // vinil: xiulet i espetecs
            const float hiss = noise.next() * 0.0025f * haze;
            float crackle = 0;
            if (noise.next() > 1.f - 0.0006f * (0.3f + hangover)) crackle = noise.next() * 0.09f * (0.4f + haze);
            a += hiss + crackle; b += hiss + crackle * 0.8f;
            l[i] += (a - l[i]) * mix; r[i] += (b - r[i]) * mix;
            w = (w + 1) % size;
        }
    }
private:
    float sr = 48000, l1 = 0, l2 = 0, r1 = 0, r2 = 0, lfo1 = 0, lfo2 = 0, walk = 0, mix = 0;
    std::vector<float> bl, br; int w = 0;
    Noise noise;
};

// Bombeig (com si hi hagués sidechain del bombo)
class Pump
{
public:
    void trigger() { t = 0; }
    void prepare (float sampleRate) { sr = sampleRate; t = 10; }
    inline float next (float depth, float beatSec)
    {
        const float rel = std::max (0.05f, beatSec * 0.5f);
        const float x = std::min (1.f, t / rel);
        t += 1.f / sr;
        const float shape = x * x * (3.f - 2.f * x);
        return 1.f - depth * 0.85f * (1.f - shape);
    }
private:
    float sr = 48000, t = 10;
};
} // namespace bacalla
