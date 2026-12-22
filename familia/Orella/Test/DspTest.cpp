// Proves del DSP d'Orella (sense JUCE): g++ -O2 -std=c++17 Test/DspTest.cpp -o dsptest
#include "../Source/OrellaDsp.h"
#include <cstdio>
#include <cstdlib>

using namespace orella;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf ("FALLA: " __VA_ARGS__); std::printf ("\n"); } } while (0)

int main()
{
    // 1) El marge calculat coincideix amb el preamp d'AutoEQ (HD 280 −5,8; VSX −6,3; Sony −6,5)
    const double expect[] = { -5.8, -6.3, -6.5 };
    for (int h = 0; h < 3; ++h)
    {
        Settings s; s.headphone = h;
        const double g = outputGainDb (s, false), m = outputGainDb (s, true);
        std::printf ("%-24s marge %.2f dB (AutoEQ %.1f)  iguala %.2f dB\n", headphones()[(size_t) h].name, g, expect[h], m);
        CHECK (std::abs (g - expect[h]) < 0.8, "marge %d", h);
        for (int f : { 30, 60, 100, 200, 500, 1000, 2000, 4000, 8000, 12000 })
            std::printf ("   %5d Hz %+5.1f dB\n", f, responseDb (s, f));
    }
    // 1b) 1.2: estàndards d'estudi — el marge calculat ha de coincidir amb el preamp d'AutoEQ
    {
        const double pre[] = { -5.8, -4.1, -5.1, -6.4, -6.7, -4.6, -3.1, -6.3, -6.1, -6.2, -6.5, -5.6, -6.1, -5.8, -6.2, -6.7, -6.5, -5.8, -10.2 };
        const int n = (int) headphones().size() - kFirstExtra;
        CHECK (n == 19, "nombre d'estàndards %d", n);
        for (int k = 0; k < n && k < 19; ++k)
        {
            Settings s; s.headphone = kFirstExtra + k;
            const double g = outputGainDb (s, false);
            std::printf ("%-28s marge %.2f dB (AutoEQ %.1f)\n", headphones()[(size_t) s.headphone].name, g, pre[k]);
            CHECK (std::abs (g - pre[k]) < 0.8, "marge estàndard %d", k);
        }
        CHECK (headphones()[(size_t) kNoneIndex].numBands == 0, "Cap a l'índex 3");
    }
    // 2) Cap correcció → resposta plana
    { Settings s; s.headphone = 3; CHECK (std::abs (responseDb (s, 1000)) < 1e-6, "cap"); }
    // 3) Quantitat 0 → plana
    { Settings s; s.headphone = 0; s.amount = 0; CHECK (std::abs (responseDb (s, 4000)) < 1e-6, "amount 0"); }

    // 4) Crossfeed: un senyal mono surt intacte; un senyal només a l'esquerra passa a la dreta
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        Crossfeed x; x.prepare (fs);
        double errMono = 0, toRight = 0;
        for (int i = 0; i < (int) fs; ++i)
        {
            float v = (float) std::sin (2 * kPi * 200 * i / fs);
            float l = v, r = v; x.process (l, r, 1.f);
            errMono = std::max (errMono, (double) std::abs (l - v) + std::abs (r - v));
        }
        x.reset();
        for (int i = 0; i < (int) fs; ++i)
        {
            float v = (float) std::sin (2 * kPi * 100 * i / fs);
            float l = v, r = 0; x.process (l, r, 1.f);
            if (i > fs / 2) toRight = std::max (toRight, (double) std::abs (r));
        }
        std::printf ("crossfeed %.0f Hz: error mono %.2e, esquerra→dreta a 100 Hz %.2f\n", fs, errMono, toRight);
        CHECK (errMono < 1e-5, "mono");
        CHECK (toRight > 0.35 && toRight < 0.55, "creuat");
    }

    // 5) Motor: estable, sense NaN, el limitador no deixa passar res per damunt de 0 dBFS
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
    for (int h = 0; h < (int) headphones().size(); ++h)
    {
        Engine e; e.prepare (fs);
        Settings s; s.headphone = h; s.bassDb = 6; s.trebleDb = 6;
        e.setSettings (s, true);
        std::vector<float> L (4096), R (4096);
        double peak = 0; bool bad = false; unsigned seed = 1;
        for (int blk = 0; blk < 200; ++blk)
        {
            for (int i = 0; i < 4096; ++i)
            {
                seed = seed * 1664525u + 1013904223u;
                L[(size_t) i] = 0.99f * ((seed >> 8) / 8388608.f - 1.f);
                R[(size_t) i] = 0.99f * (float) std::sin (0.05 * (blk * 4096 + i));
            }
            e.process (L.data(), R.data(), 4096, 0.5f, blk % 50 == 0);
            for (int i = 0; i < 4096; ++i)
            {
                if (! std::isfinite (L[(size_t) i]) || ! std::isfinite (R[(size_t) i])) bad = true;
                peak = std::max (peak, (double) std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i])));
            }
        }
        CHECK (! bad && peak <= 1.0, "motor fs=%.0f h=%d peak=%.3f", fs, h, peak);
    }

    // 6) Guany unitari en "cap" + iguala volum, sense crossfeed
    {
        Engine e; e.prepare (48000); Settings s; s.headphone = 3; e.setSettings (s, true);
        std::vector<float> L (48000), R (48000);
        for (int i = 0; i < 48000; ++i) L[(size_t) i] = R[(size_t) i] = 0.5f * (float) std::sin (2 * kPi * 1000 * i / 48000.0);
        e.process (L.data(), R.data(), 48000, 0.f, false);
        double pk = 0; for (int i = 24000; i < 48000; ++i) pk = std::max (pk, (double) std::abs (L[(size_t) i]));
        CHECK (std::abs (pk - 0.5) < 1e-3, "unitat %.4f", pk);
    }

    std::printf (fails ? "\n%d proves han fallat\n" : "\nTot correcte\n", fails);
    return fails ? 1 : 0;
}
