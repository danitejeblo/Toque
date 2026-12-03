#pragma once
#include "Dsp.h"

// ============================================================================
//  Espai — reverb de red de retardos realimentada (FDN 8x8, Householder)
//  con difusores de entrada, reflexiones tempranas, modulación y
//  amortiguación por línea. Cinco caracteres: Placa, Sala, Hall, Cambra, Ambient.
// ============================================================================
namespace veu
{
class Reverb
{
public:
    struct Settings
    {
        int type = 0;
        float size = 50, decay = 1.8f, pre = 30, damp = 7000, lowcut = 250, width = 100, mod = 30;
    };

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        const int maxLine = (int) (0.30 * fs) + 64; // hasta 300 ms por línea
        for (auto& l : lines) l.prepare (maxLine);
        for (auto& a : diff) a.prepare ((int) (0.05 * fs) + 8);
        preDelay.prepare ((int) (0.30 * fs) + 8);
        erLine.prepare ((int) (0.12 * fs) + 8);
        for (auto& d : dampState) d = 0.0f;
        lfoPhase = 0.0;
        inHp.reset(); inLp.reset();
        current = -1;
        update (set);
    }

    void reset()
    {
        for (auto& l : lines) l.clear();
        for (auto& a : diff) a.line.clear();
        preDelay.clear(); erLine.clear();
        for (auto& d : dampState) d = 0.0f;
        inHp.reset(); inLp.reset();
    }

    void setSettings (const Settings& s)
    {
        const bool changed = s.type != set.type || std::abs (s.size - set.size) > 0.01f || std::abs (s.decay - set.decay) > 0.001f
                          || std::abs (s.damp - set.damp) > 1.0f || std::abs (s.lowcut - set.lowcut) > 0.5f
                          || std::abs (s.pre - set.pre) > 0.01f || std::abs (s.mod - set.mod) > 0.01f
                          || std::abs (s.width - set.width) > 0.01f;
        set = s;
        if (changed || current < 0) update (set);
    }

    // in = mono; añade el resultado (estéreo) a outL/outR con ganancia "gain"
    inline void processSample (float in, float& outL, float& outR) noexcept
    {
        // filtros de entrada
        float x = inHp.process (in, 0);
        x = inLp.process (x, 0);

        preDelay.push (x);
        float p = preDelaySamples > 1.0f ? preDelay.read (preDelaySamples) : x;

        // reflexiones tempranas
        erLine.push (p);
        float erL = 0.0f, erR = 0.0f;
        if (erGain > 0.0f)
            for (int t = 0; t < 8; ++t)
            {
                const float v = erLine.readInt (erTap[t]) * erAmp[t];
                if (t & 1) erR += v; else erL += v;
            }

        // difusores en serie
        float d = p;
        for (int i = 0; i < 4; ++i) d = diff[i].process (d, diffGain);

        // FDN
        lfoPhase += lfoInc;
        if (lfoPhase > 2.0 * kPi) lfoPhase -= 2.0 * kPi;
        float o[8];
        for (int i = 0; i < 8; ++i)
        {
            float len = lineLen[i];
            if (modDepth > 0.0f && (i == 0 || i == 3 || i == 5 || i == 6))
                len += modDepth * (float) std::sin (lfoPhase * (1.0 + 0.27 * i) + i * 1.7);
            float v = lines[i].read (len);
            // amortiguación (paso bajo de un polo) dentro del lazo
            dampState[i] = v + dampCoef * (dampState[i] - v);
            o[i] = dampState[i] * lineGain[i];
        }
        float sum = 0.0f;
        for (int i = 0; i < 8; ++i) sum += o[i];
        sum *= 0.25f; // 2/N
        for (int i = 0; i < 8; ++i)
            lines[i].push (o[i] - sum + d * inGain[i]);

        float l = o[0] - o[1] + o[2] - o[3] + o[4] - o[5] + o[6] - o[7];
        float r = o[0] + o[1] - o[2] - o[3] + o[4] + o[5] - o[6] - o[7];
        l = l * outScale + erL * erGain;
        r = r * outScale + erR * erGain;

        // anchura (M/S)
        const float m = 0.5f * (l + r), s = 0.5f * (l - r) * widthGain;
        outL = m + s;
        outR = m - s;
    }

private:
    struct Allpass
    {
        DelayLine line;
        int len = 100;
        void prepare (int maxLen) { line.prepare (maxLen); }
        inline float process (float x, float g) noexcept
        {
            const float z = line.readInt (len);
            const float y = -g * x + z;
            line.push (x + g * y);
            return y;
        }
    };

    void update (const Settings& s)
    {
        current = s.type;
        // carácter por tipo: tamaño base (ms), difusión, reflexiones, modulación, brillo
        struct TypeDef { float scale, diffusion, er, mod, brightLp; };
        static const TypeDef defs[5] = {
            { 0.85f, 0.75f, 0.00f, 0.6f, 15000.0f }, // Placa
            { 0.45f, 0.62f, 0.60f, 0.3f, 11000.0f }, // Sala
            { 1.45f, 0.70f, 0.25f, 1.0f, 12000.0f }, // Hall
            { 0.70f, 0.66f, 0.45f, 0.4f, 9000.0f  }, // Cambra
            { 0.28f, 0.55f, 0.80f, 0.2f, 12000.0f }, // Ambient
        };
        const auto& t = defs[juce::jlimit (0, 4, s.type)];
        const float sizeMul = 0.5f + s.size / 100.0f; // 0,5 .. 1,5

        static const float baseMs[8] = { 31.7f, 37.1f, 41.9f, 47.3f, 53.9f, 59.3f, 67.7f, 73.1f };
        for (int i = 0; i < 8; ++i)
        {
            lineLen[i] = std::min ((float) (0.29 * fs), baseMs[i] * 0.001f * (float) fs * t.scale * sizeMul);
            // compensa el acortamiento que produce la amortiguación dentro del lazo
            const float dEff = std::max (0.1f, s.decay) * (1.0f + 0.2f * std::pow (std::max (0.1f, s.decay), 0.6f));
            lineGain[i] = std::pow (10.0f, -3.0f * lineLen[i] / (dEff * (float) fs));
            inGain[i] = (i & 1) ? -0.35f : 0.35f;
        }

        static const float diffMs[4] = { 4.71f, 3.59f, 12.73f, 9.31f };
        for (int i = 0; i < 4; ++i)
            diff[i].len = std::max (2, (int) (diffMs[i] * 0.001f * (float) fs * (0.6f + 0.4f * sizeMul)));
        diffGain = t.diffusion;

        // reflexiones tempranas
        static const float erMs[8] = { 7.3f, 11.9f, 17.1f, 23.3f, 29.9f, 37.7f, 46.1f, 57.3f };
        erGain = t.er;
        for (int i = 0; i < 8; ++i)
        {
            erTap[i] = std::max (1, (int) (erMs[i] * 0.001f * (float) fs * sizeMul * (t.scale + 0.3f)));
            erTap[i] = std::min (erTap[i], (int) (0.11 * fs));
            erAmp[i] = 0.55f * std::pow (0.78f, (float) i);
        }

        dampCoef = (float) std::exp (-2.0 * kPi * std::min ((double) s.damp, (double) t.brightLp) / fs);
        inHp.setHighPass (fs, s.lowcut, 0.707);
        inLp.setLowPass (fs, std::min (18000.0, (double) t.brightLp * 1.2), 0.707);

        preDelaySamples = s.pre * 0.001f * (float) fs;
        modDepth = s.mod / 100.0f * t.mod * (float) (fs / 48000.0) * 12.0f;
        lfoInc = 2.0 * kPi * 0.31 / fs;
        widthGain = s.width / 100.0f;
        outScale = 0.30f;
    }

    double fs = 48000.0;
    Settings set;
    int current = -1;
    std::array<DelayLine, 8> lines;
    std::array<Allpass, 4> diff;
    DelayLine preDelay, erLine;
    Biquad inHp, inLp;
    float lineLen[8] {}, lineGain[8] {}, inGain[8] {}, dampState[8] {};
    int erTap[8] {};
    float erAmp[8] {};
    float diffGain = 0.7f, erGain = 0.0f, dampCoef = 0.3f, preDelaySamples = 0.0f, modDepth = 0.0f,
          widthGain = 1.0f, outScale = 0.3f;
    double lfoPhase = 0.0, lfoInc = 0.0;
};
} // namespace veu
