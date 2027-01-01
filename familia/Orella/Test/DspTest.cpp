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
        const double pre[] = { -5.8, -4.1, -5.1, -6.4, -6.7, -4.6, -3.1, -6.3, -6.1, -6.2, -6.5, -5.6, -6.1, -5.8, -6.2, -6.7, -6.5, -5.8, -10.2,
            -5.4, -6.5, -4.0, -6.6, -1.8, -6.3, -6.4, -6.2, -6.5, -4.5, -4.6, -6.0, -4.8, -6.2, -5.8, -6.0, -6.1, -4.9, -6.8, -6.8, -5.6, -3.6, -6.6, -5.9, -3.3, -3.4, -6.2, -6.6, -6.6, -6.6, -6.0, -5.3, -6.8, -6.1, -6.7, -4.7, -6.2, -6.4, -6.1, -5.8, -6.6, -6.0, -4.8, -6.4, -6.4, -5.6, -7.9, -6.3, -6.1, -6.2, -4.7, -5.3, -6.1, -6.2, -6.7, -2.2, -7.0, -6.4, -4.6, -4.6, -3.2, -3.1, -6.2, -7.5, -2.6, -2.3, -5.7, -6.6, -6.2, -5.6, -5.6, -6.0 };
        const int n = (int) headphones().size() - kFirstExtra;
        CHECK (n == 91, "nombre d'estàndards %d", n);
        for (int k = 0; k < n && k < 91; ++k)
        {
            Settings s; s.headphone = kFirstExtra + k;
            const double g = outputGainDb (s, false);
            std::printf ("%-28s marge %.2f dB (AutoEQ %.1f)\n", headphones()[(size_t) s.headphone].name, g, pre[k]);
            CHECK (std::abs (g - pre[k]) < 0.8, "marge estàndard %d", k);
            Settings half = s; half.amount = 0.5; // a mig recorregut no hi ha d'aparèixer cap pic nou
            CHECK (-outputGainDb (half, false) < 0.5 * -g + 1.0, "mig recorregut %d: %.2f", k, outputGainDb (half, false));
            const auto& h = headphones()[(size_t) s.headphone];
            CHECK (h.numBands == 10 && h.category >= 0 && h.category < kNumCategories && h.brand[0] != 0, "fitxa %d", k);
        }
        CHECK (headphones()[(size_t) kNoneIndex].numBands == 0, "Cap a l'índex 3");
    }
    // 1c) "Iguala volum" no puja mai per damunt del marge, i el bypass no puja mai el so original
    for (int h = 0; h < (int) headphones().size(); ++h) for (int t = 0; t < 2; ++t)
    {
        Settings s; s.headphone = h; s.target = t;
        const auto g = outputGains (s, true);
        CHECK (g.processedDb <= outputGainDb (s, false) + 1e-9, "marge %d", h);
        CHECK (g.bypassDb <= 1e-9 || g.processedDb < outputGainDb (s, false) + 1e-9, "bypass %d", h);
        CHECK (g.bypassDb > -14.0 && g.bypassDb < 0.01, "bypass %d = %.2f", h, g.bypassDb);
    }
    CHECK (std::abs (studioShelfDb (headphones()[2]) + 8.0) < 1e-9, "Estudi de botó");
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
        for (int blk = 0; blk < 25; ++blk)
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

    // 7) Canvis sense clic: amb un to de 100 Hz, el salt ha de ser petit
    {
        auto jump = [] (Settings A, Settings B, bool byp)
        {
            Engine e; e.prepare (48000); e.setSettings (A, true);
            std::vector<float> l (512), r (512); double ph = 0, prev = 0, d1 = 0, mx = 0;
            for (int k = 0; k < 220; ++k)
            {
                e.setSettings (k < 100 ? A : B, true);
                for (int i = 0; i < 512; ++i) { l[(size_t) i] = r[(size_t) i] = 0.5f * (float) std::sin (ph); ph += 2 * kPi * 100 / 48000; }
                e.process (l.data(), r.data(), 512, 0, false, byp && k >= 100);
                for (float v : l) { const double d = v - prev; if (k > 50) mx = std::max (mx, std::abs (d - d1)); d1 = d; prev = v; }
            }
            return mx;
        };
        Settings a, b; b.headphone = 1; Settings c = a; c.listenAs = kFirstFun + 1; Settings d = a; d.bassDb = 6;
        const double j[] = { jump (a, b, false), jump (a, c, false), jump (a, d, false), jump (a, a, true) };
        for (double v : j) { std::printf ("salt en canviar %.5f\n", v); CHECK (v < 0.0015, "clic %.5f", v); }
    }
    // 8) A 96 i 192 kHz, la mateixa corba que a 48
    for (double fs : { 96000.0, 192000.0 })
    {
        double worst = 0; int wh = 0;
        for (int h = 0; h < (int) headphones().size(); ++h) for (double f = 20; f < 10000; f *= 1.03)
        { Settings s; s.headphone = h; const double e = std::abs (responseDb (s, f, fs) - responseDb (s, f, 48000)); if (e > worst) { worst = e; wh = h; } }
        std::printf ("%.0f Hz contra 48k: pitjor %.2f dB (%s)\n", fs, worst, headphones()[(size_t) wh].name);
        CHECK (worst < (fs > 100000 ? 0.6 : 0.5), "96k");
    }
    // 9) «Escolta com…»: l'auricular mateix dona pla; cap salt de volum per damunt del marge
    for (int t = 1; t < (int) listenTargets().size(); ++t)
    {
        const auto& lt = listenTargets()[(size_t) t];
        Settings s; s.listenAs = t;
        if (lt.model != nullptr)
        {
            const int d = indexOfHeadphone (lt.model); CHECK (d >= 0, "model %s", lt.model);
            s.headphone = d; for (double f : { 50., 1000., 5000. }) CHECK (std::abs (responseDb (s, f)) < 1e-6, "identitat %s", lt.model);
        }
        s.headphone = 0; const auto g = outputGains (s, true); Settings n; const auto g0 = outputGains (n, true);
        double pk = 0, p0 = 0; std::printf ("%-26s guany %.1f dB, sonoritat respecte del normal %+.1f dB\n", lt.name[0], g.processedDb, g.processedDb - g0.processedDb + heardLoudness (s, pk) - heardLoudness (n, p0));
        CHECK (g.processedDb + pk < 0.01, "marge %s", lt.name[0]);
    }

    std::printf (fails ? "\n%d proves han fallat\n" : "\nTot correcte\n", fails);
    return fails ? 1 : 0;
}
