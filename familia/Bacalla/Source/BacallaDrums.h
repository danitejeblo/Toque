// ChampinAudio Bacallà — caixa de ritmes (sons sintetitzats tipus 909/808 i patrons de l'època)
#pragma once
#include "BacallaDsp.h"

namespace bacalla
{
enum Drum { dKick = 0, dSnare, dClap, dCH, dOH, dTom, dRim, dCrash, kNumDrums };

struct DrumParams
{
    float level = 0.7f, kick = 0.6f, snareClap = 0.5f, hats = 0.6f;
    bool monday = false;
};

class DrumMachine
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        for (auto& t : tm) t = 10.f;
        for (auto& v : vel) v = 0.f;
        hatHp1.reset(); hatHp2.reset(); snHp.reset(); clBp.reset(); crHp.reset();
        hatHp1.set (7200.f, 0.8f, sr); hatHp2.set (7200.f, 0.8f, sr);
        snHp.set (1500.f, 0.7f, sr); clBp.set (1150.f, 1.8f, sr); crHp.set (5200.f, 0.7f, sr);
    }

    void trigger (int d, float v)
    {
        if (d == dCH) { tm[dOH] = 10.f; vel[dOH] = 0; }  // la xarles tancada talla l'oberta
        tm[d] = 0.f; vel[d] = v;
        if (d == dKick) { kickPh = 0.f; kickTriggered = true; }
    }

    // Suma sobre l, r
    void render (float* l, float* r, int n, const DrumParams& p)
    {
        const float dt = 1.f / sr;
        const auto& sinT = SineTable::get();
        const float snG = std::cos (p.snareClap * kPi * 0.5f) * 1.15f;
        const float clG = std::sin (p.snareClap * kPi * 0.5f) * 1.15f;
        const float hatG = p.hats * 1.2f;
        const float lvl = p.level * 0.7f;
        // Bombo: suau i rodó (808) → dur i amb cop (909)
        const float fStart = 140.f + 230.f * p.kick, fEnd = 44.f + 8.f * p.kick;
        const float pTau = 0.022f + 0.022f * (1.f - p.kick);
        const float kTau = (0.3f - 0.13f * p.kick) * (p.monday ? 1.4f : 1.f);
        const float kDrive = 1.f + 2.2f * p.kick;
        const float kNorm = 1.f / fastTanh (kDrive);
        static const float hf[6] = { 349.f, 517.f, 628.f, 888.f, 918.f, 1360.f };

        for (int i = 0; i < n; ++i)
        {
            float mono = 0, left = 0, right = 0;
            if (tm[dKick] < 2.f)
            {
                const float t = tm[dKick];
                const float f = fEnd + (fStart - fEnd) * std::exp (-t / pTau);
                kickPh += f * dt; kickPh -= std::floor (kickPh);
                const float env = std::exp (-t / kTau);
                float k = fastTanh (sinT (kickPh) * kDrive * (0.4f + 0.6f * env)) * kNorm * env;
                if (t < 0.004f) k += noise.next() * 0.35f * p.kick * (1.f - t / 0.004f);
                mono += k * 0.95f * vel[dKick];
            }
            if (tm[dSnare] < 1.f)
            {
                const float t = tm[dSnare];
                snPh1 += 185.f * dt; snPh2 += 332.f * dt;
                const float tone = (sinT (snPh1) * 0.6f + sinT (snPh2) * 0.4f) * std::exp (-t / 0.055f);
                const float nz = snHp.hp (noise.next()) * std::exp (-t / (p.monday ? 0.24f : 0.15f));
                mono += (tone * 0.55f + nz * 0.75f) * snG * vel[dSnare] * 0.7f;
            }
            if (tm[dClap] < 1.f)
            {
                const float t = tm[dClap];
                float env = 0;
                for (int b = 0; b < 3; ++b) { const float tb = t - b * 0.0105f; if (tb >= 0) env = std::max (env, std::exp (-tb / 0.0045f)); }
                if (t > 0.03f) env = std::max (env, 0.55f * std::exp (-(t - 0.03f) / 0.13f));
                const float c = clBp.bp (noise.next()) * env * 2.2f;
                left += c * 0.6f * clG * vel[dClap]; right += c * 0.4f * clG * vel[dClap];
            }
            const bool hatOn = tm[dCH] < 0.5f || tm[dOH] < 2.f;
            if (hatOn || tm[dCrash] < 3.f)
            {
                float metal = 0;
                for (int k = 0; k < 6; ++k) { hph[k] += hf[k] * 1.7f * dt; hph[k] -= std::floor (hph[k]); metal += hph[k] < 0.5f ? 1.f : -1.f; }
                metal *= 0.17f;
                if (hatOn)
                {
                    float env = 0;
                    if (tm[dCH] < 0.5f) env += std::exp (-tm[dCH] / 0.042f) * vel[dCH];
                    if (tm[dOH] < 2.f)  env += std::exp (-tm[dOH] / 0.32f) * vel[dOH];
                    const float h = hatHp2.hp (hatHp1.hp (metal + noise.next() * 0.25f)) * env * hatG;
                    left += h * 0.4f; right += h * 0.6f;
                }
                if (tm[dCrash] < 3.f)
                {
                    const float c = crHp.hp (noise.next() * 0.7f + metal * 0.6f) * std::exp (-tm[dCrash] / 0.9f) * vel[dCrash] * 0.45f * hatG;
                    left += c * 0.55f; right += c * 0.45f;
                }
            }
            if (tm[dTom] < 1.5f)
            {
                const float t = tm[dTom];
                tomPh += (92.f + 85.f * std::exp (-t / 0.05f)) * dt;
                mono += sinT (tomPh) * std::exp (-t / 0.26f) * vel[dTom] * 0.6f;
            }
            if (tm[dRim] < 0.3f)
            {
                const float t = tm[dRim];
                rimPh += 1720.f * dt; rimPh2 += 470.f * dt;
                const float rm = (sinT (rimPh) * 0.5f + sinT (rimPh2) * 0.5f) * std::exp (-t / 0.014f) + noise.next() * std::exp (-t / 0.003f) * 0.3f;
                left += rm * 0.35f * vel[dRim]; right += rm * 0.5f * vel[dRim];
            }
            for (auto& t : tm) if (t < 10.f) t += dt;
            l[i] += (mono + left) * lvl;
            r[i] += (mono + right) * lvl;
        }
    }

    bool kickTriggered = false;

private:
    float sr = 48000;
    std::array<float, kNumDrums> tm {}, vel {};
    float kickPh = 0, snPh1 = 0, snPh2 = 0, tomPh = 0, rimPh = 0, rimPh2 = 0;
    float hph[6] {};
    Svf hatHp1, hatHp2, snHp, clBp, crHp;
    Noise noise;
};

// ------------------------------------------------------------ Patrons (16 passos)
// X = accent, x = normal, o = fluix
struct DrumPattern
{
    const char* kick; const char* snare; const char* clap; const char* ch; const char* oh;
    const char* tom; const char* rim;
    const char* fillSnare;   // a l'últim compàs de cada 4 (nullptr = sense redoble)
    bool crash;              // plat al començament de cada 8 compassos
};

enum PatternId { pAuto = 0, pNewBeat, pBacalao, pBacalaoFill, pMaquina, pMaquinaFill, pTrencat, pDilluns, kNumPatterns };

inline const DrumPattern& pattern (int id)
{
    static const DrumPattern pats[kNumPatterns] =
    {
        // pAuto (no s'usa directament)
        { "x...x...x...x...", "................", "....x.......x...", "................", "..x...x...x...x.", "................", "................", nullptr, false },
        // New beat: bombo a negres, caixa al 2 i 4, xarles a contratemps, fosc i lent
        { "X...x...X...x...", "....X.......X...", "................", "..x...x...x...x.", "................", "..............o.", "......o.......o.", nullptr, false },
        // Bacalao: 4x4, palmes al 2 i 4, oberta a contratemps, tancada a semicorxeres
        { "X...x...X...x...", "................", "....X.......X...", "o.o.o.o.o.o.o.o.", "..x...x...x...x.", "................", "................", nullptr, true },
        // Bacalao amb redoble
        { "X...x...X...x...", "............o..x", "....X.......X...", "o.o.o.o.o.o.o.o.", "..x...x...x...x.", "................", "................", "....x...x.x.xxXX", true },
        // Màquina: més dur, tancada a totes les semicorxeres, bombo doble al final
        { "X...x...X...x...", "................", "....X.......X...", "xoxoxoxoxoxoxoxo", "..X...X...X...X.", "................", "...o.......o....", nullptr, true },
        // Màquina amb redoble (el redoble de caixa típic que puja)
        { "X...x...X...x...", "................", "....X.......X...", "xoxoxoxoxoxoxoxo", "..X...X...X...X.", "................", "...o.......o....", "xxxxxxxxXXXXXXXX", true },
        // Trencat (breakbeat)
        { "X.....x..x......", "....X.......X..o", "................", "x.x.x.x.x.xox.x.", "..............x.", "................", "................", nullptr, false },
        // Dilluns: mandrós, molt espaiat
        { "X.........x.....", "................", "................", "....o.......o...", "................", "................", "........x.......", nullptr, false },
    };
    return pats[juce::jlimit (0, kNumPatterns - 1, id)];
}

inline float stepVel (const char* row, int step)
{
    if (row == nullptr) return 0.f;
    switch (row[step & 15])
    {
        case 'X': return 1.f;
        case 'x': return 0.78f;
        case 'o': return 0.42f;
        default:  return 0.f;
    }
}
} // namespace bacalla
