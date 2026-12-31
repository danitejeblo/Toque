// ChampinAudio Paella — proves del DSP sense DAW
// Compilació:  g++ -std=c++17 -O2 -I../Source DspTest.cpp -o DspTest && ./DspTest
#include "PaellaDsp.h"
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

using namespace paella;

static int failures = 0;
static void check (bool ok, const char* what, double v)
{
    std::printf ("%s  %-58s %.3f\n", ok ? "OK  " : "FALLA", what, v);
    if (! ok) ++failures;
}

// Pic real de referència: interpolació sinc 16x amb molts coeficients
static double refTruePeak (const std::vector<float>& x)
{
    double pk = 0;
    const int R = 16, H = 64;
    for (size_t n = H; n + H < x.size(); ++n)
        for (int f = 0; f < R; ++f)
        {
            const double t = (double) f / R; double acc = 0;
            for (int k = -H + 1; k <= H; ++k)
            {
                const double d = t - k; const double s = std::abs (d) < 1e-12 ? 1 : std::sin (kPi * d) / (kPi * d);
                const double w = 0.5 + 0.5 * std::cos (kPi * d / H);
                acc += x[n + (size_t) k] * s * w;
            }
            pk = std::max (pk, std::abs (acc));
        }
    return pk;
}

struct Run
{
    Engine e; double fs; int block = 512;
    explicit Run (double sr) : fs (sr) { e.prepare (sr, sr); }
    void process (std::vector<float>& l, std::vector<float>& r, const Settings& s)
    {
        for (size_t i = 0; i < l.size(); i += (size_t) block)
        {
            const int n = (int) std::min ((size_t) block, l.size() - i);
            e.processPre (&l[i], &r[i], n, s);
            e.processColor (&l[i], &r[i], n, s);
            e.processPost (&l[i], &r[i], n, s, false);
        }
    }
};

static double rmsDb (const std::vector<float>& x, size_t from)
{
    double a = 0; for (size_t i = from; i < x.size(); ++i) a += (double) x[i] * x[i];
    return 10 * std::log10 (a / (double) (x.size() - from) + 1e-30);
}

int main()
{
    const double fs = 48000;
    std::mt19937 rng (7); std::normal_distribution<double> nd (0, 1);

    // 1. El limitador no passa mai del sostre (true peak), amb música forta simulada i +12 dB d'empenta
    {
        Run run (fs); Settings s; s.empentaDb = 12; s.ceilingDb = -1.0;
        const size_t N = (size_t) (fs * 6);
        std::vector<float> l (N), r (N);
        double lp = 0;
        for (size_t i = 0; i < N; ++i)
        {
            const double t = i / fs;
            lp += 0.05 * (nd (rng) - lp);
            const double kick = (std::fmod (t, 0.5) < 0.08) ? std::sin (2 * kPi * 55 * t) * 0.8 : 0;
            l[i] = (float) (0.35 * lp * 3 + kick + 0.2 * std::sin (2 * kPi * 11025.3 * t));
            r[i] = (float) (0.35 * lp * 3 + kick + 0.2 * std::sin (2 * kPi * 11999.7 * t + 1));
        }
        run.process (l, r, s);
        double sp = 0; for (size_t i = 0; i < N; ++i) sp = std::max ({ sp, (double) std::abs (l[i]), (double) std::abs (r[i]) });
        std::vector<float> lt (l.begin() + 48000, l.begin() + 48000 * 3), rt (r.begin() + 48000, r.begin() + 48000 * 3);
        const double tp = std::max (refTruePeak (lt), refTruePeak (rt));
        check (gainToDb (sp) <= -1.0 + 1e-6, "Pic de mostra <= sostre (-1 dBTP)", gainToDb (sp));
        check (gainToDb (tp) <= -1.0, "True peak (ref. 16x) <= sostre", gainToDb (tp));
        check (run.e.mLimGr.load() > 1.0, "El limitador treballa (GR dB)", run.e.mLimGr.load());
    }

    // 2. Socarrat: a nivell baix no canvia el volum
    {
        for (int tube = 0; tube < 2; ++tube)
        {
            double res[2];
            for (int k = 0; k < 2; ++k)
            {
                Run run (fs); Settings s; s.brou = 0; s.safra = 0; s.soc = k ? 1.0 : 0.0; s.tube = tube; s.coccio = 0.45;
                s.monoHz = 0; s.mix = 0;
                const size_t N = (size_t) fs * 2; std::vector<float> l (N), r (N);
                for (size_t i = 0; i < N; ++i) l[i] = r[i] = (float) (dbToGain (-36) * std::sin (2 * kPi * 70 * i / fs));
                run.process (l, r, s); res[k] = rmsDb (l, N / 2);
            }
            check (std::abs (res[1] - res[0]) < 4.0, tube ? "Socarrat Valvula al 100 %: canvi de volum (dB, < 4)" : "Socarrat Cinta al 100 %: canvi de volum (dB, < 4)", res[1] - res[0]);
        }
    }

    // 3. Mesurador de sonoritat: sinus de 1 kHz a -20 dBFS en estereo = -20 LUFS
    {
        Loudness m; m.prepare (fs);
        const size_t N = (size_t) fs * 5; std::vector<float> l (N);
        for (size_t i = 0; i < N; ++i) l[i] = (float) (0.1 * std::sin (2 * kPi * 997 * i / fs));
        m.process (l.data(), l.data(), (int) N);
        check (std::abs (m.integrated + 20) < 0.1, "LUFS integrats d'un sinus 1 kHz a -20 dBFS (estereo)", m.integrated);
        check (std::abs (m.shortTerm + 20) < 0.1, "LUFS a curt termini del mateix sinus", m.shortTerm);
    }

    // 4. Mode Diumenge: la sortida queda al volum de l'entrada
    {
        Run run (fs); Settings s; s.empentaDb = 8; s.diumenge = true;
        const size_t N = (size_t) fs * 12; std::vector<float> l (N), r (N), li, ri;
        double lp = 0;
        for (size_t i = 0; i < N; ++i) { lp += 0.1 * (nd (rng) - lp); l[i] = (float) (0.15 * lp); r[i] = (float) (0.15 * lp * 0.9); }
        li = l; ri = r;
        run.process (l, r, s);
        Loudness a, b; a.prepare (fs); b.prepare (fs);
        const size_t from = (size_t) fs * 8;
        a.process (&li[from], &ri[from], (int) (N - from)); b.process (&l[from], &r[from], (int) (N - from));
        check (std::abs (a.integrated - b.integrated) < 1.0, "Mode Diumenge: diferencia entrada/sortida (LU)", b.integrated - a.integrated);
    }

    // 5. Latencia: un impuls surt exactament on es declara
    {
        Run run (fs); Settings s; s.coccio = 0; s.monoHz = 0; s.hpfHz = 10;
        const size_t N = 4096; std::vector<float> l (N, 0), r (N, 0); l[100] = r[100] = 0.5f;
        run.process (l, r, s);
        size_t at = 0; for (size_t i = 0; i < N; ++i) if (std::abs (l[i]) > std::abs (l[at])) at = i;
        check ((int) at - 100 == run.e.latency(), "Latencia declarada = retard real (mostres)", (double) run.e.latency());
    }

    // 6. Silenci: res de soroll, cap NaN
    {
        Run run (fs); Settings s; s.coccio = 1.0; s.soc = 1; s.safra = 1; s.empentaDb = 12; s.tube = true;
        const size_t N = (size_t) fs * 2; std::vector<float> l (N, 0), r (N, 0);
        run.process (l, r, s);
        double pk = 0; bool nan = false;
        for (size_t i = 0; i < N; ++i) { pk = std::max (pk, (double) std::abs (l[i])); nan |= std::isnan (l[i]); }
        check (! nan && pk < 1e-6, "Silenci a l'entrada: pic de sortida (lineal)", pk);
    }

    // 7. Brou: comprimeix i Cocció 0 l'apaga
    {
        double gr[2];
        for (int k = 0; k < 2; ++k)
        {
            Run run (fs); Settings s; s.coccio = k ? 0.45 : 0.0; s.brou = 0.6;
            const size_t N = (size_t) fs * 2; std::vector<float> l (N), r (N);
            for (size_t i = 0; i < N; ++i) l[i] = r[i] = (float) (0.5 * std::sin (2 * kPi * 220 * i / fs));
            run.process (l, r, s); gr[k] = run.e.mBrouGr.load();
        }
        check (gr[1] > 3 && gr[0] < 0.01, "Brou: reduccio al punt (dB), i zero a Cru", gr[1]);
    }

    // 8. Rendiment: 60 s d'audio estereo
    {
        Run run (fs); Settings s; s.soc = 0.5; s.safra = 0.3; s.empentaDb = 4;
        const size_t N = (size_t) fs * 60; std::vector<float> l (N), r (N);
        for (size_t i = 0; i < N; ++i) { l[i] = (float) (0.3 * nd (rng)); r[i] = (float) (0.3 * nd (rng)); }
        const auto t0 = std::chrono::steady_clock::now();
        run.process (l, r, s);
        const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        check (sec < 6.0, "Temps per processar 60 s (s, 1x; al Mac es molt menys)", sec);
    }

    // 9. La llenya: més cop en un bombo sobre fons, i no embruta un greu sostingut
    {
        double ratio[2], h3[2];
        for (int k = 0; k < 2; ++k)
        {
            Llenya ll; ll.prepare (fs); Settings s; s.llenya = k ? 1.0 : 0.0;
            const size_t N = (size_t) fs * 4; std::vector<float> l (N), r (N);
            for (size_t i = 0; i < N; ++i)
            {
                const double t = i / fs, tk = std::fmod (t, 0.5);
                l[i] = r[i] = (float) (0.4 * std::sin (2 * kPi * 55 * tk) * std::exp (-tk / 0.08) * std::min (1.0, tk / 0.002)
                                       + 0.05 * std::sin (2 * kPi * 220 * t));
            }
            ll.process (l.data(), r.data(), (int) N, s);
            double att = 0, body = 0;
            for (int b = 2; b < 8; ++b)
            {
                const size_t at = (size_t) (fs * 0.5 * b);
                for (size_t i = 0; i < 960; ++i) att += (double) l[at + i] * l[at + i];
                for (size_t i = 0; i < 960; ++i) body += (double) l[at + 14400 + i] * l[at + 14400 + i];
            }
            ratio[k] = 10 * std::log10 (att / body);

            Llenya l2; l2.prepare (fs);
            for (size_t i = 0; i < N; ++i) l[i] = r[i] = (float) (0.3 * std::sin (2 * kPi * 50 * i / fs));
            l2.process (l.data(), r.data(), (int) N, s);
            double re1 = 0, im1 = 0, re3 = 0, im3 = 0;
            for (size_t i = N - 48000; i < N; ++i)
            {
                re1 += l[i] * std::cos (2 * kPi * 50 * i / fs);  im1 += l[i] * std::sin (2 * kPi * 50 * i / fs);
                re3 += l[i] * std::cos (2 * kPi * 150 * i / fs); im3 += l[i] * std::sin (2 * kPi * 150 * i / fs);
            }
            h3[k] = 100 * std::hypot (re3, im3) / std::hypot (re1, im1);
        }
        check (ratio[1] - ratio[0] > 2.0, "Llenya al 100 %: el cop guanya (dB sobre el cos)", ratio[1] - ratio[0]);
        check (h3[1] < 1.0, "Llenya al 100 %: distorsio d'un greu de 50 Hz (%)", h3[1]);
    }

    std::printf ("\n%s\n", failures == 0 ? "Totes les proves han passat." : "HI HA PROVES QUE FALLEN.");
    return failures == 0 ? 0 : 1;
}
