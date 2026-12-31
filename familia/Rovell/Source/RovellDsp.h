// ChampinAudio Rovell — motor de cinta (sense JUCE)
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace rovell
{
constexpr float kPi = 3.14159265f;

struct Params
{
    float machine = 0.12f, drive = 0.4f, age = 0.1f, bias = 0.0f, noise = 0.0f, echo = 0.0f;
    int copies = 1, speed = 1;          // speed: 0 = 7,5 · 1 = 15 · 2 = 30 ips
    bool stop = false, lowLatency = false;
    float depth = 0.7f;                 // intensitat de les taques
    float soft = 0.0f;                  // vellut: aguts afelpats
    int bars = 1;                       // index: 1, 2 o 4 compassos
};

constexpr int kSlots = 64;
enum Stain { none = 0, dirty, dull, shaky, drop, halt, numStains };

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    float tick (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void set (float B0, float B1, float B2, float A0, float A1, float A2)
    { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    void lowPass (float fs, float f, float q = 0.62f)
    {
        const float w = 2 * kPi * std::min (f, fs * 0.45f) / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highPass (float fs, float f, float q = 0.7f)
    {
        const float w = 2 * kPi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void peak (float fs, float f, float db, float q)
    {
        const float A = std::pow (10.0f, db / 40), w = 2 * kPi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void highShelf (float fs, float f, float db)
    {
        const float A = std::pow (10.0f, db / 40), w = 2 * kPi * std::min (f, fs * 0.45f) / fs, c = std::cos (w);
        const float al = std::sin (w) / 2 * std::sqrt (2.0f), s = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + s), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - s),
             (A + 1) - (A - 1) * c + s, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - s);
    }
};

// els quatre caràcters: estudi 2" · mescla 1/2" · magnetòfon de casa · casset de cotxe
struct Machine { float sat, asym, bumpHz, bumpDb, lpHz, hpHz, wow, flut; };
inline Machine morph (float m)
{
    static const Machine t[4] = { { 1.0f, 0.04f, 70, 2.2f, 34000, 22, 0.05f, 0.05f },
                                  { 0.85f, 0.10f, 55, 1.6f, 36000, 18, 0.04f, 0.04f },
                                  { 1.35f, 0.18f, 100, 2.8f, 11500, 45, 0.35f, 0.25f },
                                  { 1.8f, 0.24f, 130, 3.5f, 7500, 75, 0.65f, 0.55f } };
    const float p = std::min (std::max (m, 0.0f), 1.0f) * 3;
    const int i = std::min ((int) p, 2); const float f = p - (float) i;
    auto L = [f] (float a, float b) { return a + (b - a) * f; };
    const auto &a = t[i], &b = t[i + 1];
    return { L (a.sat, b.sat), L (a.asym, b.asym), L (a.bumpHz, b.bumpHz), L (a.bumpDb, b.bumpDb),
             L (a.lpHz, b.lpHz), L (a.hpHz, b.hpHz), L (a.wow, b.wow), L (a.flut, b.flut) };
}

// saturació amb una mica d'asimetria; guany 1 a nivell baix
inline float saturate (float x, float g, float asym)
{
    const float o = std::tanh (asym);
    return (std::tanh (g * x + asym) - o) / (g * (1 - o * o));
}

// capçal de gravació (a freqüència sobremostrejada): pre-èmfasi, histèresi, saturació i de-èmfasi.
// Els aguts saturen abans que els greus, i la sortida depèn d'on venia el senyal.
struct Drive
{
    float gain = 1, asym = 0, comp = 1, hyst = 0.35f;
    struct State { Biquad pre, de; float play = 0, env = 0; } st[2];
    float release = 0.999f;
    void prepare (float fs)
    {
        for (auto& s : st) { s.pre.highShelf (fs, 3500, 4.0f); s.de.highShelf (fs, 3500, -4.0f); s.pre.reset(); s.de.reset(); s.play = s.env = 0; }
        release = std::exp (-1.0f / (0.05f * fs));
    }
    void set (const Params& p)
    {
        const Machine m = morph (p.machine);
        // fins al 40 % és suau; la brutícia queda a la part alta del recorregut
        const float db = p.drive <= 0.4f ? -6.0f + p.drive * 19.0f : 1.6f + (p.drive - 0.4f) * (22.4f / 0.6f);
        gain = m.sat * std::pow (10.0f, db / 20.0f) * (1.0f - 0.25f * p.bias);
        asym = m.asym * (1.0f - 0.6f * p.bias);
        hyst = std::min (std::max (0.35f - 0.25f * p.bias, 0.05f), 0.65f);
        constexpr float ref = 0.126f;                       // compensació exacta a -18 dBFS de pic
        comp = ref / std::max (0.02f, saturate (ref, gain, asym));
    }
    float tick (float x, int ch)
    {
        auto& s = st[ch];
        float u = s.pre.tick (x);
        s.env = std::max (std::abs (u), s.env * release);
        const float r = 0.12f * s.env * std::min (1.0f, s.env / 0.7f);   // fluix = quasi sense histèresi
        s.play = std::min (std::max (s.play, u - r), u + r);
        u += hyst * (s.play - u);
        return s.de.tick (saturate (u, gain, asym)) * comp;
    }
};

// transport, generacions, edat (mono o estèreo, amb el mateix moviment als dos canals)
class Tape
{
public:
    static constexpr int kCopies = 6;
    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        base = (int) (0.012 * sampleRate);
        sinc.assign ((size_t) (kPhases + 1) * kTaps, 0);
        for (int p = 0; p <= kPhases; ++p)
        {
            float sum = 0, *h = &sinc[(size_t) p * kTaps];
            for (int j = 0; j < kTaps; ++j)
            {
                const float d = (float) (j - (kTaps / 2 - 1)) - (float) p / kPhases;
                const float win = 0.42f + 0.5f * std::cos (2 * kPi * d / kTaps) + 0.08f * std::cos (4 * kPi * d / kTaps);
                h[j] = (std::abs (d) < 1.0e-6f ? 1.0f : std::sin (kPi * d) / (kPi * d)) * win;
                sum += h[j];
            }
            for (int j = 0; j < kTaps; ++j) h[j] /= sum;
        }
        for (auto& c : ch)
        {
            c.wf.assign ((size_t) (0.05 * sampleRate) + 8, 0);
            c.stopBuf.assign ((size_t) (2.0 * sampleRate) + 8, 0);
            c.echo.assign ((size_t) (0.5 * sampleRate) + 8, 0);
        }
        reset();
    }
    void reset()
    {
        for (auto& c : ch)
        {
            std::fill (c.wf.begin(), c.wf.end(), 0.0f); std::fill (c.stopBuf.begin(), c.stopBuf.end(), 0.0f);
            std::fill (c.echo.begin(), c.echo.end(), 0.0f);
            for (int i = 0; i < kCopies; ++i) { c.lp[i].reset(); c.hp[i].reset(); c.bump[i].reset(); }
            c.tilt.reset(); c.soft.reset(); c.dc = c.dcIn = c.hissLp = c.dullLp = 0;
        }
        w1 = w2 = f1 = 0; wi = si = ei = 0; lag = 0; rate = 1; env = 0; drop = 1; dropTarget = 1; dropLeft = 0; xfade = 0; snap = true;
        std::fill (std::begin (fx), std::end (fx), 0.0f);
    }
    int latency() const { return base; }

    void setParams (const Params& p)
    {
        tgt = p;
        if (snap) { cur = p; nSm = (float) p.copies; spSm = (float) p.speed; baseSm = p.lowLatency ? 1.0f : (float) base; update(); snap = false; }
    }

    // phase = posició (0..1) a l'anell per a la primera mostra; inc = avanç per mostra; stains = taques pintades
    void process (float* l, float* r, int numSamples, const uint8_t* stains = nullptr, double phase = 0, double inc = 0)
    {
        const int chans = r != nullptr ? 2 : 1;
        float* io[2] = { l, r };
        const float sm = 1.0f - std::exp (-1.0f / (0.03f * fs)), fxSm = 1.0f - std::exp (-1.0f / (0.006f * fs));
        const float envRel = std::exp (-1.0f / (0.25f * fs));
        for (int s = 0; s < numSamples; ++s)
        {
            if ((s & 15) == 0) glide();
            nSm += sm * ((float) tgt.copies - nSm);
            baseSm += sm * 0.2f * ((tgt.lowLatency ? 1.0f : (float) base) - baseSm);
            int kind = 0;
            if (stains != nullptr)
            {
                double ph = phase + inc * s; ph -= std::floor (ph);
                kind = stains[std::min ((int) (ph * kSlots), kSlots - 1)];
            }
            for (int i = 1; i < numStains; ++i) fx[i] += fxSm * ((kind == i ? (i == halt ? 1.0f : cur.depth) : 0.0f) - fx[i]);
            const float hissAmt = cur.noise * cur.noise * 0.012f;
            const float nPos = std::min (std::max (nSm, 1.0f), (float) kCopies) - 1.0f;
            const int nLo = std::min ((int) nPos, kCopies - 2); const float nFrac = nPos - (float) nLo;
            const float n = nPos + 1.0f;
            const bool stop = tgt.stop || kind == halt;
            // wow i flutter: oscil·ladors lleugerament irregulars
            w1 += 2 * kPi * 0.55f / fs; w2 += 2 * kPi * (1.3f + 0.4f * std::sin (w1 * 0.37f)) / fs; f1 += 2 * kPi * 9.3f / fs;
            if (w1 > 2 * kPi * 100) w1 -= 2 * kPi * 100;
            if (w2 > 2 * kPi) w2 -= 2 * kPi;
            if (f1 > 2 * kPi) f1 -= 2 * kPi;
            const float target = (wowMs * (0.7f * std::sin (w1) + 0.3f * std::sin (w2)) + flutMs * std::sin (f1)) * 0.001f * fs;
            const float live = std::min (1.0f, (baseSm - 1.0f) / (float) base);   // baixa latència: sense wow
            const float shake = fx[shaky] * 0.0022f * fs * std::sin (f1 * 3.0f + w2 * 5.0f);
            const float delay = std::min (std::max (baseSm + (target + shake) * live, 1.0f), (float) base * 2.0f);

            // caigudes de senyal per cinta vella
            if (--dropLeft <= 0)
            {
                const bool hit = cur.age > 0.35f && rnd() < (cur.age - 0.35f) * 0.5f;
                dropTarget = hit ? 1.0f - rnd() * 0.75f * cur.age : 1.0f;
                dropLeft = (int) (fs * (hit ? 0.02f + 0.09f * rnd() : 0.15f));
            }
            drop += 0.004f * (dropTarget - drop);

            // parada de cinta: la velocitat de lectura cau fins a zero i torna amb una fosa
            rate += ((stop ? 0.0f : 1.0f) - rate) * (stop ? (kind == halt ? 14.0f : 3.5f) : 12.0f) / fs;
            const float maxLag = (float) ch[0].stopBuf.size() - 4;
            if (stop) xfade = 0;
            if (stop || (lag > 0.01f && rate < 0.97f)) lag = std::min (lag + (1.0f - rate), maxLag);
            else if (lag > 0.01f) { xfade += 1.0f / (0.03f * fs); if (xfade >= 1.0f) { lag = 0; xfade = 0; rate = 1; } }
            const float stopGain = std::min (1.0f, rate * 3.0f);

            float peakIn = 0;
            for (int k = 0; k < chans; ++k) peakIn = std::max (peakIn, std::abs (io[k][s]));
            env = std::max (peakIn, env * envRel);
            const float gate = std::min (1.0f, env * 60.0f);        // sense senyal no hi ha soroll

            for (int k = 0; k < chans; ++k)
            {
                auto& c = ch[k];
                float x = io[k][s];
                float lo = 0, hi = 0;
                for (int i = 0; i < kCopies; ++i)
                {
                    if (i > 0) x = saturate (x, 1.1f + cur.drive, 0.06f);
                    x = c.lp[i].tick (c.bump[i].tick (c.hp[i].tick (x)));
                    if (i == nLo) lo = x;
                    if (i == nLo + 1) hi = x;
                }
                x = (lo + nFrac * (hi - lo)) * trim * (1.0f - 0.07f * (n - 1.0f));
                x = c.tilt.tick (x);
                x += std::min (1.0f, cur.soft * 10.0f) * (c.soft.tick (x) - x);
                const float y = x - c.dcIn + 0.9995f * c.dc; c.dcIn = x; c.dc = y; x = y;
                if (hissAmt > 0)
                {
                    c.hissLp += 0.45f * ((rnd() * 2 - 1) - c.hissLp);
                    x += c.hissLp * hissAmt * gate * (1.0f + 0.35f * (n - 1.0f));
                }
                c.wf[(size_t) wi] = x;
                x = (delay >= kTaps / 2 + 1 ? readSinc (c.wf, wi, delay) : read (c.wf, wi, delay)) * drop * (1.0f - 0.92f * fx[Stain::drop]);
                if (fx[dirty] > 0.001f) x += fx[dirty] * (saturate (x, 9.0f, 0.3f) * 1.8f - x);
                c.dullLp += 0.09f * (x - c.dullLp);
                x += fx[dull] * (c.dullLp - x);
                c.stopBuf[(size_t) si] = x;
                if (lag > 0.01f) x = read (c.stopBuf, si, lag) * stopGain * (1.0f - xfade) + x * xfade;
                // eco fantasma: l'empremta d'una volta de bobina
                const float ghost = read (c.echo, ei, 0.42f * fs);
                c.echo[(size_t) ei] = x;
                io[k][s] = x + ghost * cur.echo * 0.25f;
            }
            if (++wi >= (int) ch[0].wf.size()) wi = 0;
            if (++si >= (int) ch[0].stopBuf.size()) si = 0;
            if (++ei >= (int) ch[0].echo.size()) ei = 0;
        }
    }

private:
    void glide()
    {
        auto g = [] (float& a, float b) { a += 0.02f * (b - a); };
        g (cur.machine, tgt.machine); g (cur.drive, tgt.drive); g (cur.age, tgt.age); g (cur.bias, tgt.bias);
        g (cur.noise, tgt.noise); g (cur.echo, tgt.echo); g (cur.depth, tgt.depth); g (cur.soft, tgt.soft); g (spSm, (float) tgt.speed);
        update();
    }
    void update()
    {
        const Machine m = morph (cur.machine);
        trim = std::pow (10.0f, -std::max (0.0f, m.bumpDb - 2.2f) * 1.5f / 20.0f);   // només els realços grans baixen volum
        auto at = [this] (float a, float b, float c) { return spSm < 1 ? a + (b - a) * spSm : b + (c - b) * (spSm - 1); };
        const float sLp = at (0.62f, 1.0f, 1.3f), sBump = at (0.65f, 1.0f, 1.7f), sWow = at (1.6f, 1.0f, 0.6f);
        const float n = std::min (std::max (nSm, 1.0f), (float) kCopies);
        for (auto& c : ch)
        {
            for (int i = 0; i < kCopies; ++i)
            {
                const float k = (float) (i + 1);
                const float fc = m.lpHz * sLp * (1.0f - 0.45f * cur.age) * (1.0f - 0.08f * (float) i);
                if (fc >= fs * 0.5f) c.lp[i].set (1, 0, 0, 1, 0, 0); else c.lp[i].lowPass (fs, fc);
                c.hp[i].highPass (fs, m.hpHz / std::sqrt (k));
                c.bump[i].peak (fs, m.bumpHz * sBump, m.bumpDb / std::sqrt (k), 0.9f);
            }
            c.tilt.highShelf (fs, 6000, cur.bias * 3.0f - std::max (0.0f, cur.drive - 0.4f) * 2.5f);
            // vellut: de 20 kHz a 1,8 kHz
            c.soft.lowPass (fs, 20000.0f * std::pow (0.09f, cur.soft));
        }
        wowMs = (m.wow * 0.5f + cur.age * 1.6f + 0.12f * (n - 1)) * sWow;
        flutMs = (m.flut * 0.06f + cur.age * 0.12f + 0.012f * (n - 1)) * sWow;
    }

    struct Channel
    {
        std::vector<float> wf, stopBuf, echo;
        Biquad lp[kCopies], hp[kCopies], bump[kCopies], tilt, soft;
        float dc = 0, dcIn = 0, hissLp = 0, dullLp = 0;
    } ch[2];
    static float read (const std::vector<float>& buf, int writeIndex, float delay)
    {
        const int N = (int) buf.size();
        float pos = (float) writeIndex - delay; while (pos < 0) pos += (float) N;
        const int i = (int) pos; const float f = pos - (float) i;
        auto at = [&] (int j) { return buf[(size_t) ((j + N) % N)]; };
        if (delay < 2.0f) return at (i % N) + f * (at ((i + 1) % N) - at (i % N));
        const float a = at (i - 1), b = at (i), c = at (i + 1), d = at (i + 2);
        return b + 0.5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)));
    }
    static constexpr int kTaps = 16, kPhases = 256;
    std::vector<float> sinc;
    float readSinc (const std::vector<float>& buf, int writeIndex, float delay) const
    {
        const int N = (int) buf.size();
        float pos = (float) writeIndex - delay; while (pos < 0) pos += (float) N;
        const int i = (int) pos; const float ph = (pos - (float) i) * kPhases;
        const int p = std::min ((int) ph, kPhases - 1); const float f = ph - (float) p;
        const float *a = &sinc[(size_t) p * kTaps], *b = a + kTaps;
        int k = (i - (kTaps / 2 - 1) + N) % N;
        float y = 0;
        for (int j = 0; j < kTaps; ++j) { y += buf[(size_t) k] * (a[j] + f * (b[j] - a[j])); if (++k >= N) k = 0; }
        return y;
    }
    float rnd() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (float) (seed & 0xffffff) / 16777216.0f; }

    Params tgt, cur;
    float trim = 1, nSm = 1, spSm = 1, baseSm = 576, xfade = 0, fx[numStains] {};
    bool snap = true;
    uint32_t seed = 0x1234abcd;
    float fs = 48000, wowMs = 0, flutMs = 0, w1 = 0, w2 = 0, f1 = 0, lag = 0, rate = 1, env = 0, drop = 1, dropTarget = 1;
    int base = 576, wi = 0, si = 0, ei = 0, dropLeft = 0;
};
} // namespace rovell
