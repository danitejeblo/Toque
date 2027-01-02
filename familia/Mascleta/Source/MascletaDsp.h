// ChampinAudio Mascletà — motor d'efectes al tempo
// Cadena: entrada → [Repetidor / Revers] → Petards (porta) → Filtre → Eco → Mescla → Sortida
// Tot va a passos del tempo (Ritme). A cada pas es decideix si hi ha petard, repetició o revers;
// la decisió depèn del número de pas i de la Llavor, així que cada passada sona igual.
#pragma once
#include <JuceHeader.h>
#include <array>
#include <cmath>

namespace mascleta
{
constexpr int kNumDiv = 6;
inline constexpr double kDivBeats[kNumDiv] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };   // 1/4 1/8 1/8T 1/16 1/16T 1/32
constexpr int kNumEcoDiv = 4;
inline constexpr double kEcoBeats[kNumEcoDiv] = { 0.5, 0.75, 1.0, 1.5 };                         // 1/8 1/8· 1/4 1/4·

enum Event : uint8_t { evNone = 0, evGate = 1, evRev = 2, evRep = 3 };

struct Params
{
    float polvora = 0.5f;     // 0..1: quanta pólvora (probabilitats i profunditat)
    int   ritme = 3;          // índex de kDivBeats
    float fum = 0.35f;        // 0..1: eco i cua
    float mescla = 1.0f;      // 0..1
    bool  petOn = true;  float petDepth = 0.8f, petDensity = 0.6f;
    bool  repOn = true;  float repProb = 0.35f, repDecay = 0.25f; int repLen = 1;   // 0 = el pas, 1 = mig pas, 2 = quart de pas
    bool  revOn = true;  float revProb = 0.2f;
    float coet = 0.0f;        // semitons per repetició (−12..+12)
    bool  ecoOn = true;  int ecoTime = 1; float ecoTone = 0.6f; bool pingpong = true;
    float filtre = 0.0f;      // −1 pas baix … 0 obert … +1 pas alt
    int   llavor = 7;
    float sortidaDb = 0.0f;
    bool  patro = false;                  // true: mana el patró dibuixat, no l'atzar
    uint8_t pas[16] {};                   // Event de cada pas
    float forcaPas[16] { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };   // 0..1: amb quina força
};

// filtre d'estat variable (TPT), estable amb modulació
struct Svf
{
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    inline void process (float x, float g, float k, float& lp, float& hp)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
        lp = v2; hp = x - k * v1 - v2;
    }
};

class Engine
{
public:
    // per a la interfície
    std::atomic<int> uiStep { -1 };
    std::array<std::atomic<uint8_t>, 16> uiEvents {};
    std::atomic<float> uiLevel { 0.0f };

    void prepare (double sampleRate, int maxBlock)
    {
        fs = sampleRate;
        histLen = (int) (fs * 8.0) + 1;                       // 8 s: un pas de negra a 30 bpm hi cap de sobres
        hist.setSize (2, histLen); hist.clear();
        dlyLen = (int) (fs * 6.0) + 1;
        dly.setSize (2, dlyLen); dly.clear();
        juce::ignoreUnused (maxBlock);
        reset();
    }

    void reset()
    {
        hist.clear(); dly.clear();
        hw = 0; dw = 0; lastStep = std::numeric_limits<long long>::min();
        cur = {}; old = {}; fade = 0; gateGain = 1; gateTarget = 1; repCount = 0; repStart = 0; repLenS = 0; repRate = 1;
        for (auto& f : svf) f.reset();
        dlyLp[0] = dlyLp[1] = 0;
        for (auto& e : uiEvents) e.store (evNone);
        freePos = 0;
    }

    // ppq: posició en negres (si el transport va); bpm del host
    void process (juce::AudioBuffer<float>& buf, const Params& p, double ppq, double bpm, bool playing)
    {
        const int n = buf.getNumSamples(), nch = juce::jmin (2, buf.getNumChannels());
        if (n == 0 || nch == 0) return;
        float* ch[2] = { buf.getWritePointer (0), buf.getWritePointer (nch > 1 ? 1 : 0) };
        bpm = juce::jlimit (30.0, 300.0, bpm > 0 ? bpm : 120.0);
        const double spb = 60.0 / bpm * fs;                                   // mostres per negra
        const double divB = kDivBeats[juce::jlimit (0, kNumDiv - 1, p.ritme)];
        const double stepS = divB * spb;
        if (! playing) ppq = freePos / spb;

        const float pol = juce::jlimit (0.0f, 1.0f, p.polvora);
        const float amt = pol * 2.0f;                                         // 0,5 = el que diu cada mòdul
        const float wetMix = juce::jlimit (0.0f, 1.0f, p.mescla);
        const float outG = juce::Decibels::decibelsToGain (p.sortidaDb);

        // filtre: tall i ressonància (fixos per bloc, suavitzats)
        const float fTarget = juce::jlimit (-1.0f, 1.0f, p.filtre);
        filtSm += (fTarget - filtSm) * 0.2f;
        const float lpHz = fTarget < 0 ? 20000.0f * std::pow (200.0f / 20000.0f, -filtSm) : 20000.0f;
        const float hpHz = fTarget > 0 ? 20.0f * std::pow (6000.0f / 20.0f, filtSm) : 20.0f;
        const float gLp = (float) std::tan (juce::MathConstants<double>::pi * juce::jmin (lpHz, (float) fs * 0.45f) / fs);
        const float gHp = (float) std::tan (juce::MathConstants<double>::pi * juce::jmin (hpHz, (float) fs * 0.45f) / fs);
        const float kRes = 1.2f;

        // eco
        const double ecoS = juce::jmin ((double) dlyLen - 2, kEcoBeats[juce::jlimit (0, kNumEcoDiv - 1, p.ecoTime)] * spb);
        const float fum = juce::jlimit (0.0f, 1.0f, p.fum);
        const float ecoSend = p.ecoOn ? fum * 0.8f : 0.0f;
        const float fb = p.ecoOn ? 0.15f + 0.7f * fum : 0.0f;
        const float lpC = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * (1500.0f + 14000.0f * p.ecoTone) / (float) fs);

        const float fadeLen = (float) (0.003 * fs);
        float peak = 0;

        for (int i = 0; i < n; ++i)
        {
            const double pos = ppq + i / spb;
            const long long step = (long long) std::floor (pos / divB);
            const float inL = ch[0][i], inR = ch[1][i];

            // historial (abans de decidir, perquè el revers i el repetidor el llegeixen)
            hist.setSample (0, hw, inL); hist.setSample (1, hw, inR);

            if (step != lastStep)
            {
                startStep (step, p, amt, stepS);
                lastStep = step;
            }

            // veu actual i, en el fos, la veu anterior
            float wl, wr; render (cur, inL, inR, wl, wr);
            if (fade > 0)
            {
                float ol, orr; render (old, inL, inR, ol, orr);
                const float t = 1.0f - fade / fadeLen;
                wl = ol + (wl - ol) * t; wr = orr + (wr - orr) * t;
                advance (old); fade -= 1.0f;
            }
            advance (cur);

            // petards: porta amb atac i caiguda curts
            gateGain += (gateTarget - gateGain) * (gateTarget > gateGain ? 0.02f : 0.006f);
            wl *= gateGain; wr *= gateGain;

            // filtre DJ
            if (std::abs (filtSm) > 0.002f)
            {
                float l1, h1, l2, h2;
                if (filtSm < 0) { svf[0].process (wl, gLp, kRes, l1, h1); svf[1].process (wr, gLp, kRes, l2, h2); wl = l1; wr = l2; }
                else            { svf[0].process (wl, gHp, kRes, l1, h1); svf[1].process (wr, gHp, kRes, l2, h2); wl = h1; wr = h2; }
            }

            // eco (amb pingpong i to)
            float el = 0, er = 0;
            if (ecoSend > 0.0001f || fb > 0.0001f)
            {
                double rp = dw - ecoS; while (rp < 0) rp += dlyLen;
                const int r0 = (int) rp; const float fr = (float) (rp - r0); const int r1 = (r0 + 1) % dlyLen;
                el = dly.getSample (0, r0) + fr * (dly.getSample (0, r1) - dly.getSample (0, r0));
                er = dly.getSample (1, r0) + fr * (dly.getSample (1, r1) - dly.getSample (1, r0));
                dlyLp[0] += lpC * (el - dlyLp[0]); dlyLp[1] += lpC * (er - dlyLp[1]);
                const float fl = dlyLp[0] * fb, fr2 = dlyLp[1] * fb;
                const float sendL = wl * ecoSend, sendR = wr * ecoSend;
                if (p.pingpong) { dly.setSample (0, dw, softClip (sendL * 0.5f + sendR * 0.5f + fr2)); dly.setSample (1, dw, softClip (fl)); }
                else            { dly.setSample (0, dw, softClip (sendL + fl)); dly.setSample (1, dw, softClip (sendR + fr2)); }
            }
            else { dly.setSample (0, dw, 0.0f); dly.setSample (1, dw, 0.0f); }
            dw = (dw + 1) % dlyLen;

            const float oL = (inL * (1.0f - wetMix) + (wl + el) * wetMix) * outG;
            const float oR = (inR * (1.0f - wetMix) + (wr + er) * wetMix) * outG;
            ch[0][i] = oL; if (nch > 1) ch[1][i] = oR;
            peak = std::max (peak, std::max (std::abs (oL), std::abs (oR)));

            hw = (hw + 1) % histLen;
        }
        if (! playing) freePos += n;
        uiLevel.store (std::max (peak, uiLevel.load() * 0.85f));
    }

private:
    struct Voice { Event mode = evNone; double rd = 0, start = 0, len = 0, rate = 1; float gain = 1, mix = 1; };      // mix: quant tapa el so original

    double fs = 48000; int histLen = 1, dlyLen = 1, hw = 0, dw = 0;
    juce::AudioBuffer<float> hist, dly;
    long long lastStep = 0; double freePos = 0;
    Voice cur, old; float fade = 0;
    float gateGain = 1, gateTarget = 1, filtSm = 0;
    int repCount = 0; double repStart = 0, repLenS = 0, repRate = 1; float repGain = 1;
    Svf svf[2]; float dlyLp[2] {};

    static float softClip (float x) { return x / (1.0f + std::abs (x) * 0.3f); }

    // nombre pseudoaleatori estable per pas i llavor (mateix resultat a cada passada)
    static float rnd (long long step, int seed, int salt)
    {
        uint64_t h = (uint64_t) step * 0x9E3779B97F4A7C15ull ^ ((uint64_t) (seed + 1) * 0xBF58476D1CE4E5B9ull) ^ ((uint64_t) salt * 0x94D049BB133111EBull);
        h ^= h >> 31; h *= 0x7FB5D329728EA185ull; h ^= h >> 27; h *= 0x81DADEF4BC2DD44Dull; h ^= h >> 33;
        return (float) (h >> 40) / (float) (1ull << 24);
    }

    void startStep (long long step, const Params& p, float amt, double stepS)
    {
        const bool chaos = amt > 0.001f;
        Voice next;
        const int cell = (int) (((step % 16) + 16) % 16), drawn = p.patro ? p.pas[cell] : -1;      // -1: a l'atzar
        const bool rep = p.patro ? (chaos && p.repOn && drawn == evRep) : chaos && p.repOn && rnd (step, p.llavor, 2) < juce::jlimit (0.0f, 0.9f, p.repProb * amt);
        const bool rev = p.patro ? (chaos && p.revOn && drawn == evRev) : ! rep && chaos && p.revOn && rnd (step, p.llavor, 3) < juce::jlimit (0.0f, 0.9f, p.revProb * amt);
        // petards: el pas queda apagat (mai més de tres de cada quatre, i mai quan hi ha repetició o revers)
        const float offProb = juce::jlimit (0.0f, 0.75f, (1.0f - p.petDensity) * amt);
        const bool off = p.patro ? (chaos && p.petOn && drawn == evGate) : chaos && p.petOn && ! rep && ! rev && rnd (step, p.llavor, 1) < offProb;
        const float str = p.patro ? juce::jlimit (0.0f, 1.0f, p.forcaPas[cell]) : 1.0f;
        gateTarget = off ? 1.0f - juce::jlimit (0.0f, 1.0f, p.petDepth * juce::jmin (1.0f, amt)) * str : 1.0f;
        Event ev = off ? evGate : evNone;
        if (rep)
        {
            const double frac = p.repLen == 0 ? 1.0 : p.repLen == 1 ? 0.5 : 0.25;
            if (cur.mode != evRep || repCount == 0 || repCount >= 8)
            {
                // agafa el tros que acaba de sonar
                repLenS = juce::jmax (32.0, stepS * frac);
                repStart = hw - repLenS; while (repStart < 0) repStart += histLen;
                repCount = 0; repRate = 1.0; repGain = 1.0f;
            }
            ++repCount;
            repRate *= std::pow (2.0, p.coet / 12.0);
            repRate = juce::jlimit (0.25, 4.0, repRate);
            repGain *= 1.0f - 0.5f * p.repDecay;
            next.mode = evRep; next.start = repStart; next.len = repLenS; next.rd = 0; next.rate = repRate; next.gain = repGain; next.mix = str;
            ev = evRep;
        }
        else if (rev)
        {
            repCount = 0;
            next.mode = evRev; next.len = juce::jmax (32.0, stepS);
            next.start = hw - next.len; while (next.start < 0) next.start += histLen;
            next.rd = next.len - 1; next.rate = -1.0; next.gain = 1.0f; next.mix = str;
            ev = evRev;
        }
        else repCount = 0;

        if (next.mode != cur.mode || next.mode != evNone) { old = cur; fade = (float) (0.003 * fs); }
        cur = next;
        uiEvents[(size_t) cell].store (ev);
        uiStep.store (cell);
    }

    void render (const Voice& v, float inL, float inR, float& l, float& r) const
    {
        if (v.mode == evNone) { l = inL; r = inR; return; }
        double ph = std::fmod (v.rd, v.len); if (ph < 0) ph += v.len;
        double p = v.start + ph; while (p >= histLen) p -= histLen;
        const int i0 = (int) p; const float f = (float) (p - i0); const int i1 = (i0 + 1) % histLen;
        // petita finestra als extrems del tros per no fer clics quan torna a començar
        const float edge = (float) juce::jmin (1.0, juce::jmin (ph, v.len - ph) / (0.002 * fs));
        const float g = v.gain * edge;
        l = (hist.getSample (0, i0) + f * (hist.getSample (0, i1) - hist.getSample (0, i0))) * g;
        r = (hist.getSample (1, i0) + f * (hist.getSample (1, i1) - hist.getSample (1, i0))) * g;
        l = inL + v.mix * (l - inL); r = inR + v.mix * (r - inR);
    }
    static void advance (Voice& v) { if (v.mode != evNone) v.rd += v.rate; }
};
} // namespace mascleta
