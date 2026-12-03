#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <vector>
#include <array>
#include <atomic>
#include <complex>

// Piezas básicas de DSP compartidas por todos los módulos de Veu.
namespace veu
{
constexpr double kPi = 3.14159265358979323846;

inline float dbToGain (float db)  { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g)   { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }
inline float timeCoef (float seconds, double fs)
{
    return seconds <= 0.0f ? 0.0f : (float) std::exp (-1.0 / (seconds * fs));
}

// ---------------------------------------------------------------------------
//  Biquad RBJ (TDF-II, estado en double, dos canales)
// ---------------------------------------------------------------------------
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1[2] {}, z2[2] {};

    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }

    inline float process (float x, int ch) noexcept
    {
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return (float) y;
    }

    void setRaw (double nb0, double nb1, double nb2, double na0, double na1, double na2)
    {
        b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0;
    }

    void setIdentity() { b0 = 1; b1 = b2 = a1 = a2 = 0; }

    void setLowPass (double fs, double f, double q)
    {
        f = juce::jlimit (10.0, fs * 0.49, f);
        const double w = 2 * kPi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
        setRaw ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void setHighPass (double fs, double f, double q)
    {
        f = juce::jlimit (5.0, fs * 0.49, f);
        const double w = 2 * kPi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
        setRaw ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void setBandPass (double fs, double f, double q)
    {
        f = juce::jlimit (10.0, fs * 0.49, f);
        const double w = 2 * kPi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
        setRaw (al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
    void setPeak (double fs, double f, double q, double db)
    {
        f = juce::jlimit (10.0, fs * 0.49, f);
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * f / fs, c = std::cos (w),
                     al = std::sin (w) / (2 * q);
        setRaw (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void setLowShelf (double fs, double f, double s, double db)
    {
        f = juce::jlimit (10.0, fs * 0.49, f);
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * f / fs, c = std::cos (w),
                     al = std::sin (w) / 2 * std::sqrt ((A + 1 / A) * (1 / s - 1) + 2), sq = 2 * std::sqrt (A) * al;
        setRaw (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
                (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
    }
    void setHighShelf (double fs, double f, double s, double db)
    {
        f = juce::jlimit (10.0, fs * 0.49, f);
        const double A = std::pow (10.0, db / 40.0), w = 2 * kPi * f / fs, c = std::cos (w),
                     al = std::sin (w) / 2 * std::sqrt ((A + 1 / A) * (1 / s - 1) + 2), sq = 2 * std::sqrt (A) * al;
        setRaw (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
                (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
    }

    // respuesta en dB (para dibujar curvas)
    double magnitudeDb (double f, double fs) const
    {
        const double w = 2 * kPi * f / fs;
        const std::complex<double> z1c = std::polar (1.0, -w), z2c = std::polar (1.0, -2 * w);
        const auto num = b0 + b1 * z1c + b2 * z2c;
        const auto den = 1.0 + a1 * z1c + a2 * z2c;
        return 20.0 * std::log10 (std::max (1.0e-12, std::abs (num / den)));
    }
};

// ---------------------------------------------------------------------------
//  Línea de retardo fraccional (potencia de dos, interpolación Hermite)
// ---------------------------------------------------------------------------
struct DelayLine
{
    std::vector<float> buf;
    int mask = 0, w = 0;

    void prepare (int maxSamples)
    {
        int n = 1;
        while (n < maxSamples + 4) n <<= 1;
        buf.assign ((size_t) n, 0.0f);
        mask = n - 1; w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }

    inline void push (float x) noexcept { buf[(size_t) w] = x; w = (w + 1) & mask; }

    // d = retardo en muestras desde la última escrita (d >= 1)
    inline float readInt (int d) const noexcept { return buf[(size_t) ((w - d) & mask)]; }

    inline float read (float d) const noexcept
    {
        d = juce::jlimit (1.0f, (float) (mask - 3), d);
        const int i = (int) d;
        const float f = d - (float) i;
        const float y0 = buf[(size_t) ((w - i + 1) & mask)], y1 = buf[(size_t) ((w - i) & mask)],
                    y2 = buf[(size_t) ((w - i - 1) & mask)], y3 = buf[(size_t) ((w - i - 2) & mask)];
        const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3,
                    c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }
};

// Rampa lineal 0..1 para encender/apagar módulos sin clics
struct Ramp
{
    float v = 1.0f, step = 0.001f;
    void prepare (double fs, float ms = 25.0f) { step = (float) (1.0 / (ms * 0.001 * fs)); }
    inline float next (bool on) noexcept
    {
        v = on ? std::min (1.0f, v + step) : std::max (0.0f, v - step);
        return v;
    }
    bool silent (bool on) const noexcept { return ! on && v <= 0.0f; }
    bool full (bool on) const noexcept   { return on && v >= 1.0f; }
};

// Suavizado de un parámetro (un polo)
struct Smooth
{
    float v = 0.0f, a = 0.99f;
    bool init = false;
    void prepare (double fs, float ms = 20.0f) { a = timeCoef (ms * 0.001f, fs); init = false; }
    inline float next (float target) noexcept
    {
        if (! init) { v = target; init = true; }
        v = target + a * (v - target);
        return v;
    }
};

// Bloqueador de continua
struct DcBlock
{
    float x1[2] {}, y1[2] {}, r = 0.9995f;
    void prepare (double fs) { r = (float) std::exp (-2.0 * kPi * 8.0 / fs); x1[0] = x1[1] = y1[0] = y1[1] = 0; }
    inline float process (float x, int ch) noexcept
    {
        const float y = x - x1[ch] + r * y1[ch];
        x1[ch] = x; y1[ch] = y;
        return y;
    }
};

// Medidor atómico simple (pico con caída) para la interfaz
struct AtomicMeter
{
    std::atomic<float> value { 0.0f };
    void setMax (float v) noexcept
    {
        float cur = value.load (std::memory_order_relaxed);
        while (v > cur && ! value.compare_exchange_weak (cur, v)) {}
    }
    float getAndReset() noexcept { return value.exchange (0.0f); }
};

// Curva de compresión con rodilla suave (devuelve ganancia en dB, <= 0)
inline float compCurve (float levelDb, float thrDb, float ratio, float kneeDb) noexcept
{
    const float over = levelDb - thrDb;
    const float slope = 1.0f / ratio - 1.0f;
    if (2.0f * over < -kneeDb) return 0.0f;
    if (2.0f * std::abs (over) <= kneeDb)
    {
        const float t = over + kneeDb * 0.5f;
        return slope * t * t / (2.0f * kneeDb);
    }
    return slope * over;
}
} // namespace veu
