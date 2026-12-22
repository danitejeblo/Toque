// ChampinAudio Blau — proves del DSP sense DAW
// Compilació:  g++ -std=c++17 -O2 -DBLAU_NO_JUCE -I../Source DspTest.cpp -o DspTest && ./DspTest
#include "BlauPresets.h"
#include "FakeGuitar.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <random>

using namespace blau;
static int failures = 0;
static void check (bool ok, const char* what, double v)
{
    std::printf ("%s  %-62s %.3f\n", ok ? "OK  " : "FALLA", what, v);
    if (! ok) ++failures;
}

// Guitarra sintètica (Karplus-Strong): una frase de jazz i uns acords, pics al voltant de −10 dBFS
static std::vector<float> fakeGuitar (double fs, double seconds, unsigned seed = 1)
{
    std::mt19937 rng (seed); std::uniform_real_distribution<float> u (-1, 1);
    const int n = (int) (fs * seconds); std::vector<float> out ((size_t) n, 0.0f);
    const int line[] = { 55, 59, 62, 66, 64, 62, 59, 57, 55, 54, 52, 50, 52, 55, 59, 62 };
    const double eighth = 60.0 / 150.0 / 2.0;
    double t = 0.05; int k = 0;
    auto pluck = [&] (int note, double at, float vel, double dur)
    {
        const double f = 440.0 * std::pow (2.0, (note - 69) / 12.0);
        const int P = (int) (fs / f); std::vector<float> buf ((size_t) P);
        for (auto& v : buf) v = u (rng) * vel;
        const int start = (int) (at * fs), len = (int) (dur * fs); int idx = 0; float last = 0;
        for (int i = 0; i < len && start + i < n; ++i)
        {
            const float cur = buf[(size_t) idx]; const float nv = 0.996f * 0.5f * (cur + last); last = cur; buf[(size_t) idx] = nv;
            const float env = i > len - 400 ? (float) (len - i) / 400.0f : 1.0f;
            out[(size_t) (start + i)] += cur * env; idx = (idx + 1) % P;
        }
    };
    while (t < seconds * 0.6) { const bool swing = (k % 2) == 0; pluck (line[k % 16], t, 0.35f, eighth * 1.6); t += eighth * (swing ? 1.3 : 0.7); ++k; }
    const int ch[][4] = { { 43, 53, 57, 62 }, { 48, 52, 58, 62 }, { 41, 52, 57, 60 } };
    for (int c = 0; t < seconds - 0.5; ++c, t += 1.2)
        for (int j = 0; j < 4; ++j) pluck (ch[c % 3][j], t + j * 0.012, 0.22f, 1.1);
    return out;
}

static double rmsDb (const std::vector<float>& x, size_t from = 0)
{
    double a = 0; for (size_t i = from; i < x.size(); ++i) a += (double) x[i] * x[i];
    return 10 * std::log10 (a / (double) (x.size() - from) + 1e-30);
}

struct Result { std::vector<float> l, r; bool finite = true; double peak = 0; };
static Result run (Settings s, const std::vector<float>& in, double fs, int block = 256)
{
    Engine e; e.prepare (fs);
    Result res; res.l = in; res.r = in;
    for (size_t i = 0; i < in.size(); i += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, in.size() - i);
        e.process (&res.l[i], &res.r[i], n, s, 120);
    }
    for (size_t i = 0; i < in.size(); ++i)
    {
        if (! std::isfinite (res.l[i]) || ! std::isfinite (res.r[i])) res.finite = false;
        res.peak = std::max (res.peak, (double) std::max (std::abs (res.l[i]), std::abs (res.r[i])));
    }
    return res;
}

static double zeroCrossFreq (const std::vector<float>& x, double fs, size_t from)
{
    int zc = 0; for (size_t i = from + 1; i < x.size(); ++i) if ((x[i - 1] < 0) != (x[i] < 0)) ++zc;
    return zc / 2.0 / ((double) (x.size() - from) / fs);
}

int main (int argc, char** argv)
{
    const bool printTrims = argc > 1 && std::strcmp (argv[1], "--trims") == 0;
    const double fs = 48000;
    const auto gtr = fakegtr::phrase (fs);
    const double inDb = rmsDb (gtr);
    std::printf ("Guitarra de prova: RMS %.1f dBFS\n\n", inDb);

    // 1. Tots els presets: res de NaN, res de pics per sobre de 0 dB i volums semblants
    const auto& ps = presets();
    double lo = 99, hi = -99; bool allFinite = true; double maxPeak = 0;
    std::vector<double> lev;
    for (size_t i = 0; i < ps.size(); ++i)
    {
        Settings s; ps[i].make (s);
        auto r = run (s, gtr, fs);
        // sonoritat aproximada (ponderació K), com la que fa servir Test/Render per calcular els trims
        Biquad h1, h2, s1, s2; h1.hp (60, 0.5, fs); h2.hp (60, 0.5, fs); s1.highShelf (1500, 4, fs); s2.highShelf (1500, 4, fs);
        for (auto& v : r.l) v = s1.process (h1.process (v)); for (auto& v : r.r) v = s2.process (h2.process (v));
        const double db = 0.5 * (rmsDb (r.l, 4800) + rmsDb (r.r, 4800));
        lev.push_back (db);
        allFinite = allFinite && r.finite; maxPeak = std::max (maxPeak, r.peak);
        if (r.peak > 0.89) std::printf ("  (pic al limitador: %zu %s, %.2f)\n", i, ps[i].name.ca, r.peak);
        lo = std::min (lo, db - (double) s.outGain); hi = std::max (hi, db - (double) s.outGain);
        if (printTrims) std::printf ("  %2zu %-18s %-24s %+6.1f dB  (trim %+5.1f)\n", i, guitarists()[(size_t) ps[i].who].name, ps[i].name.ca, db - inDb, (double) s.outGain);
    }
    check (allFinite, "Presets: cap NaN ni infinit (tots)", (double) ps.size());
    check (maxPeak <= 1.0, "Presets: cap pic per sobre de 0 dBFS", maxPeak);
    { double mn = 99, mx = -99; for (double v : lev) { mn = std::min (mn, v); mx = std::max (mx, v); }
      check (mx - mn < 3.0, "Presets: diferencia de sonoritat entre presets < 3 dB", mx - mn); }

    // 2. Silenci a l'entrada = silenci a la sortida (sense soroll de fons a cap preset)
    {
        std::vector<float> z ((size_t) fs * 3, 0.0f); double worst = -200;
        for (auto& p : ps) { Settings s; p.make (s); auto r = run (s, z, fs); worst = std::max (worst, 20 * std::log10 (r.peak + 1e-12)); }
        check (worst < -120, "Silenci: cap preset fa soroll sense senyal (dBFS)", worst);
    }

    // 3. Cua: després de tocar, el so s'apaga (eco i espai al màxim no es desboquen)
    {
        Settings s; s.dlyOn = true; s.dlyFb = 0.95f; s.dlyMix = 1; s.revOn = true; s.revDecay = 1; s.revMix = 1; s.revType = rvHall; s.ambience = 1;
        std::vector<float> x = gtr; x.resize ((size_t) (fs * 40), 0.0f);
        auto r = run (s, x, fs);
        std::vector<float> tail (r.l.end() - (long) fs, r.l.end());
        check (r.finite && rmsDb (tail) < rmsDb (r.l, 0) - 20, "Eco + espai al maxim: la cua decau (dB per sota)", rmsDb (r.l, 0) - rmsDb (tail));
    }

    // 4. Octava: una sinusoide de 440 Hz → 220 Hz avall, 880 Hz amunt
    {
        std::vector<float> sine ((size_t) fs * 2); for (size_t i = 0; i < sine.size(); ++i) sine[i] = 0.3f * (float) std::sin (2 * kPi * 440 * i / fs);
        Octaver o; o.prepare (fs);
        std::vector<float> dn (sine.size()), up (sine.size());
        for (size_t i = 0; i < sine.size(); ++i) dn[i] = o.process (sine[i], ocDown, 1.0f) - sine[i];
        o.reset(); for (size_t i = 0; i < sine.size(); ++i) up[i] = o.process (sine[i], ocUp, 1.0f) - sine[i];
        const double fd = zeroCrossFreq (dn, fs, 9600), fu = zeroCrossFreq (up, fs, 9600);
        check (std::abs (fd - 220) < 12, "Octava avall: 440 Hz -> 220 Hz", fd);
        check (std::abs (fu - 880) < 30, "Octava amunt: 440 Hz -> 880 Hz", fu);
    }

    // 5. Violí: el començament de la nota queda molt més fluix que el final
    {
        Swell w; w.prepare (fs);
        std::vector<float> x ((size_t) fs); for (size_t i = 4800; i < x.size(); ++i) x[i] = 0.3f * (float) std::sin (2 * kPi * 220 * i / fs);
        std::vector<float> y (x.size()); for (size_t i = 0; i < x.size(); ++i) y[i] = w.process (x[i], 400);
        double a = 0, b = 0; for (size_t i = 4800; i < 4800 + 2400; ++i) a += y[i] * y[i]; for (size_t i = 30000; i < 32400; ++i) b += y[i] * y[i];
        const double diff = 10 * std::log10 (b / (a + 1e-20));
        check (diff > 12, "Violi: atac atenuat respecte de la nota sostinguda (dB)", diff);
    }

    // 6. Polze: menys brillantor a l'atac (energia > 3 kHz)
    {
        auto hfDb = [&] (float thumb)
        {
            Settings s; s.thumb = thumb; s.ampOn = false; s.cabOn = false; s.revOn = false; s.pickup = puTele; s.tone = 1;
            auto r = run (s, gtr, fs); Biquad h; h.hp (3000, 0.7, fs); for (auto& v : r.l) v = h.process (v); return rmsDb (r.l, 4800);
        };
        const double d = hfDb (0) - hfDb (1);
        check (d > 4, "Polze: menys aguts amb el polze al maxim (dB)", d);
    }

    // 7. Revers: l'eco al revés sona (i no és un eco normal)
    {
        Settings s; s.ampOn = false; s.cabOn = false; s.revOn = false; s.dlyOn = true; s.dlyType = dlReverse; s.dlyMs = 400; s.dlyFb = 0; s.dlyMix = 1;
        std::vector<float> x ((size_t) fs * 3, 0.0f); for (int i = 0; i < 4800; ++i) x[(size_t) (2400 + i)] = 0.3f * (float) std::sin (2 * kPi * 330 * i / fs) * (1.0f - i / 4800.0f);
        auto r = run (s, x, fs);
        double after = 0; for (size_t i = 7200 + 4800; i < r.l.size(); ++i) after = std::max (after, (double) std::abs (r.l[i]));
        check (after > 0.05, "Revers: hi ha eco al revés despres de la nota", after);
    }

    // 8. Rendiment: el preset més carregat en temps real
    {
        Settings s; ps[0].make (s); s.driveOn = true; s.octOn = true; s.octMode = ocBoth; s.modOn = true; s.dlyOn = true; s.revOn = true; s.swellOn = true; s.compOn = true;
        auto t0 = std::chrono::steady_clock::now(); auto r = run (s, gtr, fs); auto t1 = std::chrono::steady_clock::now();
        const double sec = std::chrono::duration<double> (t1 - t0).count();
        const double dur = (double) gtr.size() / fs;
        check (sec < dur * 0.15, "CPU: tot encès, temps de proces / temps real (%)", 100.0 * sec / dur);
    }

    std::printf ("\n%s\n", failures == 0 ? "Totes les proves del DSP han passat." : "HI HA PROVES QUE FALLEN.");
    return failures == 0 ? 0 : 1;
}
