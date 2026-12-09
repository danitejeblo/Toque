// ChampinAudio Traca - voz de síntesis (analógico virtual, cuerda pulsada, FM)
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include "Params.h"

namespace traca
{
struct TracaSound : juce::SynthesiserSound
{
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

inline float polyBlep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

struct Osc
{
    float phase = 0.0f;
    float tri = 0.0f;
    float next (int wave, float dt, float pw)
    {
        float v = 0.0f;
        switch (wave)
        {
            case 0: v = 2.0f * phase - 1.0f; v -= polyBlep (phase, dt); break;
            case 1: pw = 0.5f; [[fallthrough]];
            case 2:
            {
                v = phase < pw ? 1.0f : -1.0f;
                v += polyBlep (phase, dt);
                float t2 = phase - pw; if (t2 < 0.0f) t2 += 1.0f;
                v -= polyBlep (t2, dt);
                break;
            }
            case 3: v = 1.0f - 4.0f * std::abs (phase - 0.5f); break;
            default: v = std::sin (phase * juce::MathConstants<float>::twoPi); break;
        }
        phase += dt; if (phase >= 1.0f) phase -= 1.0f;
        return v;
    }
};

// Filtro TPT de 2 polos (Zavalishin)
struct Svf
{
    float ic1 = 0, ic2 = 0, g = 0.1f, k = 1.4f, a1 = 0, a2 = 0, a3 = 0;
    void set (float fc, float q, double sr)
    {
        g = (float) std::tan (juce::MathConstants<double>::pi * fc / sr);
        k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    float lp (float v0)
    {
        float v3 = v0 - ic2;
        float v1 = a1 * ic1 + a2 * v3;
        float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        return v2;
    }
    void reset() { ic1 = ic2 = 0; }
};

class TracaVoice : public juce::SynthesiserVoice
{
public:
    explicit TracaVoice (const SoundParams* p) : sp (p) { ks.resize (4096, 0.0f); }

    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<TracaSound*> (s) != nullptr; }

    void startNote (int note, float velocity, juce::SynthesiserSound*, int) override
    {
        const double sr = getSampleRate();
        noteNum = note; vel = velocity;
        freq = (float) juce::MidiMessage::getMidiNoteInHertz (note);
        const auto& p = *sp;

        juce::ADSR::Parameters ap { p.aA, p.aD, p.aS, p.aR };
        juce::ADSR::Parameters fp { p.fA, p.fD, p.fS, p.fR };
        amp.setSampleRate (sr); fenvAdsr.setSampleRate (sr);
        amp.setParameters (ap); fenvAdsr.setParameters (fp);
        amp.noteOn(); fenvAdsr.noteOn();

        engine = p.engine;
        timeSec = 0.0f;
        f1.reset(); f2.reset();
        rng.setSeed ((juce::int64) (note * 7919 + juce::Random::getSystemRandom().nextInt()));
        oscA1.phase = rng.nextFloat(); oscA2.phase = rng.nextFloat(); oscB.phase = rng.nextFloat(); subOsc.phase = 0.0f;
        fmCar = fmMod = 0.0f;

        if (engine == 1) // excitar la cuerda
        {
            ksDamp = 0.15f + 0.8f * p.cordaBright;
            ksLen = juce::jlimit (2.0f, 4000.0f, (float) (sr / freq) - (1.0f - ksDamp) / ksDamp);
            const int n = (int) ksLen + 2;
            float lp = 0.0f;
            const float bright = juce::jlimit (0.05f, 1.0f, p.cordaBright * (0.5f + 0.5f * velocity));
            for (int i = 0; i < (int) ks.size(); ++i) ks[(size_t) i] = 0.0f;
            for (int i = 0; i < n; ++i)
            {
                float w = rng.nextFloat() * 2.0f - 1.0f;
                lp += bright * (w - lp);
                ks[(size_t) i] = lp * (0.6f + 0.4f * velocity);
            }
            ksPos = n % (int) ks.size(); ksLast = 0.0f;
            ksGain = (float) std::pow (0.001, 1.0 / (juce::jmax (0.05f, p.cordaDecay) * freq));
        }
        filterCounter = 0; dcX = dcY = 0;
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff) { amp.noteOff(); fenvAdsr.noteOff(); }
        else { clearCurrentNote(); amp.reset(); fenvAdsr.reset(); }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void setLfo (float v) { lfoVal = v; }

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (! isVoiceActive()) return;
        const auto& p = *sp;
        const double sr = getSampleRate();
        const float dtSec = (float) (1.0 / sr);

        // ADSR actualizado por bloque (sigue los macros)
        amp.setParameters ({ p.aA, p.aD, p.aS, p.aR });
        fenvAdsr.setParameters ({ p.fA, p.fD, p.fS, p.fR });

        const float pitchMod = std::pow (2.0f, lfoVal * p.lfoPitch * 0.5f / 12.0f);
        const float f = freq * pitchMod;
        const float detRatio = std::pow (2.0f, p.detune / 1200.0f);
        const float dtA1 = (float) (f / detRatio / sr), dtA2 = (float) (f * detRatio / sr);
        const float dtB = (float) (f * std::pow (2.0f, p.semiB / 12.0f) / sr);
        const float dtSub = (float) (f * 0.5 / sr);
        const float keyTrack = std::pow (2.0f, (noteNum - 60) / 12.0f * p.keytrack);
        const float q = 0.6f + p.reso * p.reso * 14.0f;
        const float driveGain = 1.0f + p.drive * 6.0f;
        const float driveNorm = 1.0f / std::tanh (driveGain * 0.7f + 1e-3f) * 0.7f;
        const float velAmp = 0.25f + 0.75f * vel;

        auto* L = out.getWritePointer (0);
        auto* R = out.getNumChannels() > 1 ? out.getWritePointer (1) : nullptr;

        for (int i = 0; i < num; ++i)
        {
            float s = 0.0f;
            if (engine == 0)
            {
                float a = 0.5f * (oscA1.next (p.waveA, dtA1, p.pw) + oscA2.next (p.waveA, dtA2, p.pw));
                float b = oscB.next (p.waveB, dtB, p.pw);
                s = a * (1.0f - p.mixB * 0.5f) + b * p.mixB;
            }
            else if (engine == 1)
            {
                // Karplus-Strong con lectura fraccional
                float readPos = (float) ksPos - ksLen;
                while (readPos < 0) readPos += (float) ks.size();
                int i0 = (int) readPos; float fr = readPos - (float) i0;
                int i1 = (i0 + 1) % (int) ks.size();
                float y = ks[(size_t) i0] + fr * (ks[(size_t) i1] - ks[(size_t) i0]);
                ksLast += ksDamp * (y - ksLast);
                float w = ksLast * ksGain;
                ks[(size_t) ksPos] = w;
                ksPos = (ksPos + 1) % (int) ks.size();
                s = y * 3.0f;
            }
            else
            {
                const float idx = p.fmIndex * (0.15f + 0.85f * std::exp (-timeSec / juce::jmax (0.01f, p.fmDecay))) * (0.5f + 0.5f * vel);
                const float mod = std::sin (fmMod * juce::MathConstants<float>::twoPi);
                s = std::sin ((fmCar + idx * mod * 0.159f) * juce::MathConstants<float>::twoPi);
                fmCar += (float) (f / sr); if (fmCar >= 1.0f) fmCar -= 1.0f;
                fmMod += (float) (f * p.fmRatio / sr); if (fmMod >= 1.0f) fmMod -= 1.0f;
            }

            s += p.sub * subOsc.next (1, dtSub, 0.5f) * 0.7f;
            if (p.noise > 0.0f) s += p.noise * (rng.nextFloat() * 2.0f - 1.0f) * 0.5f;

            { const float y = s - dcX + 0.9975f * dcY; dcX = s; dcY = y; s = y; } // quita continua
            s = std::tanh (s * driveGain * 0.7f) * driveNorm;

            const float fe = fenvAdsr.getNextSample();
            if ((filterCounter++ & 7) == 0)
            {
                float fc = p.cutoff * keyTrack * std::pow (2.0f, p.fenv * fe * 6.0f + p.lfoFilter * lfoVal * 2.0f);
                fc = juce::jlimit (20.0f, (float) (sr * 0.45), fc);
                f1.set (fc, q, sr); f2.set (fc, 0.707f, sr);
            }
            s = f2.lp (f1.lp (s));

            const float env = amp.getNextSample();
            s *= env * velAmp * 0.25f;
            L[start + i] += s;
            if (R) R[start + i] += s;
            timeSec += dtSec;

            if (! amp.isActive()) { clearCurrentNote(); break; }
        }
    }

private:
    const SoundParams* sp;
    int noteNum = 60, engine = 0;
    float vel = 1.0f, freq = 440.0f, timeSec = 0.0f, lfoVal = 0.0f;
    juce::ADSR amp, fenvAdsr;
    Osc oscA1, oscA2, oscB, subOsc;
    Svf f1, f2;
    juce::Random rng;
    float fmCar = 0, fmMod = 0;
    std::vector<float> ks; float ksLen = 100, ksGain = 0.99f, ksDamp = 0.5f, ksLast = 0; int ksPos = 0;
    int filterCounter = 0;
    float dcX = 0, dcY = 0;
};
} // namespace traca
