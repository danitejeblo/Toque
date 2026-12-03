#pragma once
#include "Dsp.h"

// ============================================================================
//  Suau — supresor dinámico de resonancias (en la línea de soothe)
//
//  STFT con ventana sqrt-Hann y solapamiento x8. En cada trama:
//   1. espectro de potencia (L+R enlazados) en dB
//   2. envolvente de picos local (para no tratar cada armónico como resonancia)
//   3. curva suavizada en ancho constante en octavas (depende de "Afilat")
//   4. lo que sobresale de la curva por encima de la "Selectivitat" se atenúa
//   5. ataque / relajación por bin, suavizado entre bins y aplicación
//  Latencia fija = tamaño de FFT (también apagado, para no romper la compensación).
// ============================================================================
namespace veu
{
class Suau
{
public:
    static constexpr int kBands = 64;

    struct Settings
    {
        float depth = 30, sharp = 4, sel = 4, low = 800, high = 14000, att = 5, rel = 80, mix = 100;
        bool on = true, delta = false;
    };

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        order = fs > 60000.0 ? 12 : 11;
        N = 1 << order;
        hop = N / 8;
        bins = N / 2 + 1;
        fft = std::make_unique<juce::dsp::FFT> (order);

        window.resize ((size_t) N);
        for (int i = 0; i < N; ++i)
            window[(size_t) i] = (float) std::sqrt (0.5 - 0.5 * std::cos (2.0 * kPi * i / N));

        for (int c = 0; c < 2; ++c)
        {
            inBuf[c].assign ((size_t) N, 0.0f);
            outAcc[c].assign ((size_t) N, 0.0f);
            frame[c].assign ((size_t) (2 * N), 0.0f);
        }
        db.assign ((size_t) bins, 0.0f);
        env.assign ((size_t) bins, 0.0f);
        prefix.assign ((size_t) bins + 1, 0.0);
        redDb.assign ((size_t) bins, 0.0f);
        redSm.assign ((size_t) bins, 0.0f);
        gains.assign ((size_t) bins, 1.0f);

        // calibración de la escala de la FFT inversa (depende del motor: Accelerate, fallback…)
        {
            std::vector<float> t ((size_t) (2 * N), 0.0f);
            t[0] = 1.0f;
            fft->performRealOnlyForwardTransform (t.data());
            fft->performRealOnlyInverseTransform (t.data());
            const float back = std::abs (t[0]) > 1.0e-9f ? t[0] : 1.0f;
            // Σ ventana² (Hann) con solapamiento hop = N/8 -> 4
            olaScale = 1.0f / (back * 4.0f);
        }

        w = 0; cnt = 0;
        onRamp.prepare (fs, 40.0f);
        onRamp.v = 1.0f;
        for (auto& b : bandRed) b.store (0.0f);
    }

    int getLatency() const { return N; }
    void setSettings (const Settings& s) { set = s; }

    void process (float* L, float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            inBuf[0][(size_t) w] = L[i];
            inBuf[1][(size_t) w] = R[i];
            L[i] = outAcc[0][(size_t) w];
            R[i] = outAcc[1][(size_t) w];
            outAcc[0][(size_t) w] = 0.0f;
            outAcc[1][(size_t) w] = 0.0f;
            w = (w + 1) & (N - 1);
            if (++cnt >= hop)
            {
                cnt = 0;
                processFrame();
            }
        }
    }

    // reducción por banda (dB positivos) para la interfaz
    std::array<std::atomic<float>, kBands> bandRed;

    double getSampleRate() const { return fs; }

private:
    void processFrame()
    {
        const float active = onRamp.next (set.on);
        // la rampa avanza por tramas: ajustar el paso para ~40 ms
        onRamp.step = (float) hop / (float) (0.04 * fs);

        // 1. ventana + FFT
        for (int c = 0; c < 2; ++c)
        {
            auto& f = frame[c];
            for (int i = 0; i < N; ++i)
                f[(size_t) i] = inBuf[c][(size_t) ((w + i) & (N - 1))] * window[(size_t) i];
            std::fill (f.begin() + N, f.end(), 0.0f);
            fft->performRealOnlyForwardTransform (f.data(), true);
        }

        const float binHz = (float) (fs / N);
        const bool doWork = active > 0.0f;

        if (doWork)
        {
            // 2. potencia en dB
            for (int k = 0; k < bins; ++k)
            {
                const float re0 = frame[0][(size_t) (2 * k)], im0 = frame[0][(size_t) (2 * k + 1)];
                const float re1 = frame[1][(size_t) (2 * k)], im1 = frame[1][(size_t) (2 * k + 1)];
                const float p = 0.5f * (re0 * re0 + im0 * im0 + re1 * re1 + im1 * im1);
                db[(size_t) k] = 10.0f * std::log10 (p + 1.0e-14f);
            }

            // 3. envolvente de picos local (±m bins, crece con la frecuencia hasta ~1/12 oct.)
            for (int k = 0; k < bins; ++k)
            {
                const int m = juce::jlimit (2, 24, (int) (k * 0.03f));
                float mx = -300.0f;
                for (int j = std::max (0, k - m); j <= std::min (bins - 1, k + m); ++j)
                    mx = std::max (mx, db[(size_t) j]);
                env[(size_t) k] = mx;
            }

            prefix[0] = 0.0;
            for (int k = 0; k < bins; ++k) prefix[(size_t) k + 1] = prefix[(size_t) k] + env[(size_t) k];

            // anchura de la curva de referencia: Afilat 1 -> 2 oct, 10 -> 0,2 oct
            const float widthOct = 2.0f * std::pow (0.1f, (set.sharp - 1.0f) / 9.0f);
            const float halfFactor = std::pow (2.0f, widthOct * 0.5f) - 1.0f;
            const float selDb = set.sel * 1.2f;
            const float depthScale = set.depth / 100.0f;
            const float maxRed = 3.0f + 21.0f * depthScale;

            const float lowHz = std::min (set.low, set.high * 0.9f), highHz = set.high;
            const float aAtt = std::exp (-(float) hop / (set.att * 0.001f * (float) fs));
            const float aRel = std::exp (-(float) hop / (set.rel * 0.001f * (float) fs));

            for (int k = 1; k < bins; ++k)
            {
                const float f = k * binHz;
                float target = 0.0f;
                if (f > lowHz * 0.7f && f < highHz * 1.3f)
                {
                    const int hw = std::max (3, (int) (k * halfFactor));
                    const int a = std::max (0, k - hw), b = std::min (bins - 1, k + hw);
                    const float smooth = (float) ((prefix[(size_t) b + 1] - prefix[(size_t) a]) / (b - a + 1));
                    const float excess = env[(size_t) k] - smooth - selDb;
                    if (excess > 0.0f && db[(size_t) k] > -100.0f)
                    {
                        // bordes del rango con caída suave (media octava)
                        float edge = 1.0f;
                        if (f < lowHz) edge = std::max (0.0f, 1.0f - std::log2 (lowHz / f) * 2.0f);
                        else if (f > highHz) edge = std::max (0.0f, 1.0f - std::log2 (f / highHz) * 2.0f);
                        target = std::min (maxRed, excess * (0.8f + 1.4f * depthScale)) * depthScale * edge;
                    }
                }
                float& r = redSm[(size_t) k];
                r = target > r ? target + aAtt * (r - target) : target + aRel * (r - target);
            }
            redSm[0] = 0.0f;

            // suavizado entre bins (3 puntos, dos pasadas)
            for (int pass = 0; pass < 2; ++pass)
            {
                float prev = redSm[0];
                for (int k = 1; k < bins - 1; ++k)
                {
                    const float cur = redSm[(size_t) k];
                    redDb[(size_t) k] = 0.25f * prev + 0.5f * cur + 0.25f * redSm[(size_t) k + 1];
                    prev = cur;
                }
                redDb[0] = 0.0f; redDb[(size_t) bins - 1] = redSm[(size_t) bins - 1];
                if (pass == 0) std::copy (redDb.begin(), redDb.end(), redSm.begin());
            }

            const float mix = set.mix / 100.0f * active;
            for (int k = 0; k < bins; ++k)
            {
                const float g = dbToGain (-redDb[(size_t) k]);
                const float normal = 1.0f - mix * (1.0f - g);
                gains[(size_t) k] = set.delta ? normal + active * ((1.0f - g) * (set.mix / 100.0f) - normal) : normal;
            }

            // reducción por bandas logarítmicas para la interfaz
            for (int b = 0; b < kBands; ++b)
            {
                const float f0 = 20.0f * std::pow (1000.0f, (float) b / kBands);
                const float f1 = 20.0f * std::pow (1000.0f, (float) (b + 1) / kBands);
                const int k0 = juce::jlimit (0, bins - 1, (int) (f0 / binHz));
                const int k1 = juce::jlimit (k0, bins - 1, (int) (f1 / binHz));
                float mx = 0.0f;
                for (int k = k0; k <= k1; ++k) mx = std::max (mx, redDb[(size_t) k]);
                const float old = bandRed[(size_t) b].load (std::memory_order_relaxed);
                bandRed[(size_t) b].store (std::max (mx * active, old * 0.9f), std::memory_order_relaxed);
            }
        }
        else
        {
            std::fill (gains.begin(), gains.end(), 1.0f);
            std::fill (redSm.begin(), redSm.end(), 0.0f);
            for (auto& b : bandRed) b.store (b.load() * 0.9f);
        }

        // 4. aplicar, IFFT y solapar-sumar
        for (int c = 0; c < 2; ++c)
        {
            auto& f = frame[c];
            for (int k = 0; k < bins; ++k)
            {
                f[(size_t) (2 * k)] *= gains[(size_t) k];
                f[(size_t) (2 * k + 1)] *= gains[(size_t) k];
            }
            fft->performRealOnlyInverseTransform (f.data());
            for (int i = 0; i < N; ++i)
                outAcc[c][(size_t) ((w + i) & (N - 1))] += f[(size_t) i] * window[(size_t) i] * olaScale;
        }
    }

    double fs = 48000.0;
    int order = 11, N = 2048, hop = 256, bins = 1025, w = 0, cnt = 0;
    float olaScale = 1.0f;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> window, inBuf[2], outAcc[2], frame[2], db, env, redDb, redSm, gains;
    std::vector<double> prefix;
    Settings set;
    Ramp onRamp;
};
} // namespace veu
