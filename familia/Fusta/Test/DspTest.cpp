// Prova objectiva de Fusta 2: guitarres sintètiques ben gravades, espatllades de 3 maneres,
// i quant les acosta Fusta a l'original. g++ -O2 -std=c++17 Test/DspTest.cpp -o fustatest
#include "../Source/FustaDsp.h"
#include <cstdio>
#include <random>
using namespace fusta;

static const double FS = 48000;

// Guitarra Karplus-Strong amb rasgueigs i punteig (20 s)
std::vector<float> guitar (unsigned seed)
{
    std::mt19937 rng (seed);
    std::uniform_real_distribution<float> U (-1, 1);
    const int N = (int) (FS * 24);
    std::vector<float> out ((size_t) N, 0.f);
    const double chords[8][6] = { { 82.41, 123.47, 164.81, 207.65, 246.94, 329.63 }, // E
                                  { 110.0, 164.81, 220.0, 277.18, 329.63, 0 },        // A
                                  { 98.0, 123.47, 146.83, 196.0, 246.94, 392.0 },     // G
                                  { 146.83, 220.0, 293.66, 369.99, 0, 0 },            // D
                                  { 130.81, 164.81, 196.0, 261.63, 329.63, 0 },       // C
                                  { 110.0, 164.81, 220.0, 261.63, 329.63, 0 },        // Am
                                  { 87.31, 130.81, 174.61, 220.0, 261.63, 349.23 },   // F
                                  { 123.47, 185.0, 246.94, 293.66, 369.99, 0 } };     // Bm
    struct Str { std::vector<float> d; size_t p = 0; float last = 0, damp = 0.996f; };
    std::vector<Str> strs;
    auto pluck = [&] (double f, float amp, float bright)
    {
        Str s; s.d.resize ((size_t) std::max (2.0, FS / f));
        float lp = 0;
        for (auto& v : s.d) { const float n = U (rng); lp = lp + bright * (n - lp); v = amp * lp; }
        s.damp = (float) (0.9985 - 0.00002 * f / 100);
        strs.push_back (std::move (s));
    };
    int beat = 0;
    for (int t = 0; t < N; ++t)
    {
        if (t % (int) (FS * 0.25) == 0)
        {
            const auto& c = chords[(beat / 8) % 8];
            const bool strum = beat % 2 == 0 || beat % 8 > 4;
            if (strum)
                for (int i = 0; i < 6; ++i) if (c[i] > 0) pluck (c[i], (beat % 4 == 0 ? 0.35f : 0.22f), 0.5f + 0.3f * U (rng));
            if (! strum) pluck (c[beat % 6 < 4 ? beat % 6 : 0] * 2, 0.3f, 0.7f);
            ++beat;
            if (strs.size() > 24) strs.erase (strs.begin(), strs.begin() + 6);
        }
        float acc = 0;
        for (auto& s : strs)
        {
            const size_t q = (s.p + 1) % s.d.size();
            const float v = s.damp * 0.5f * (s.d[s.p] + s.d[q]);
            acc += s.d[s.p];
            s.d[s.p] = v; s.p = q;
        }
        out[(size_t) t] = acc * 0.3f;
    }
    return out;
}

// Espectre per terços d'octava (dB), normalitzat a 250-4k
std::vector<float> thirds (const std::vector<float>& x, std::vector<float>& freqs)
{
    Analyzer a; a.prepare (FS);
    for (auto v : x) a.push (v);
    const auto& s = a.longSpectrum();
    const double bh = a.binHz();
    freqs.clear(); std::vector<float> o;
    for (double f = 80; f <= 12500; f *= std::pow (2.0, 1.0 / 3))
    {
        const int lo = (int) (f * std::pow (2.0, -1.0 / 6) / bh), hi = (int) (f * std::pow (2.0, 1.0 / 6) / bh);
        double sum = 0; for (int k = lo; k <= hi; ++k) sum += s[(size_t) k];
        o.push_back (powToDb (sum / (hi - lo + 1))); freqs.push_back ((float) f);
    }
    float m = 0; int n = 0;
    for (size_t i = 0; i < o.size(); ++i) if (freqs[i] >= 250 && freqs[i] <= 4000) { m += o[i]; ++n; }
    for (auto& v : o) v -= m / n;
    return o;
}

// filtra amb una cadena de biquads
std::vector<float> filt (std::vector<float> x, std::vector<Biquad> bs)
{
    for (auto& b : bs) { b.reset(); for (auto& v : x) v = b.process (v); }
    return x;
}

// Fa que la guitarra sintètica tingui l'espectre d'una presa ben gravada (objectiu de Fusta)
std::vector<float> matchTarget (const std::vector<float>& g0)
{
    // cos de guitarra (modes amples) + sala curta difusa, com una presa real
    std::vector<Biquad> bodyEq (3);
    bodyEq[0].peak (FS, 105, 2.5, 4); bodyEq[1].peak (FS, 210, 2.0, 3); bodyEq[2].peak (FS, 2500, 1.0, 2);
    auto g = filt (g0, bodyEq);
    {
        std::mt19937 rng (11); std::normal_distribution<float> Nd (0, 1);
        const int L = (int) (FS * 0.35);
        std::vector<float> ir ((size_t) L);
        for (int i = 0; i < L; ++i) ir[(size_t) i] = Nd (rng) * std::exp (-6.9f * i / (float) L) * 0.012f;
        std::vector<float> wet (g.size(), 0.f);
        // convolució per blocs simple (dispersa: cada 4 mostres de l'IR per anar ràpid)
        for (int k = 240; k < L; k += 4)
        {
            const float h = ir[(size_t) k] * 4;
            for (size_t i = (size_t) k; i < g.size(); ++i) wet[i] += h * g[i - (size_t) k];
        }
        for (size_t i = 0; i < g.size(); ++i) g[i] += wet[i];
    }
    std::vector<float> fr; auto cur = thirds (g, fr);
    std::vector<Biquad> eq;
    for (int it = 0; it < 4; ++it)
    {
        auto now = thirds (filt (g, eq), fr);
        for (size_t i = 0; i < fr.size(); i += 1)
        {
            // objectiu en el mateix normalitzat
            float tm = 0; int n = 0; for (size_t j = 0; j < fr.size(); ++j) if (fr[j] >= 250 && fr[j] <= 4000) { tm += curveAt (kTarget, fr[j]); ++n; }
            const float want = curveAt (kTarget, fr[i]) - tm / n;
            Biquad b; b.peak (FS, fr[i], 4.3, std::max (-15.f, std::min (15.f, 0.9f * (want - now[i]))));
            eq.push_back (b);
        }
    }
    auto out = filt (g, eq);
    float pk = 0; for (auto v : out) pk = std::max (pk, std::abs (v));
    for (auto& v : out) v *= 0.4f / pk;
    return out;
}

// error mitjà (dB) entre espectres; fmin: per sota d'aquí no es compta (el que el mòbil ja no capta)
float distance (const std::vector<float>& a, const std::vector<float>& b, float fmin = 0)
{
    std::vector<float> fr; auto A = thirds (a, fr), B = thirds (b, fr);
    double s = 0; int n = 0;
    for (size_t i = 0; i < A.size(); ++i) if (fr[i] >= fmin) { s += (A[i] - B[i]) * (A[i] - B[i]); ++n; }
    return (float) std::sqrt (s / n);
}

std::vector<float> runFusta (const std::vector<float>& x, Params base, bool autoListen, Params* used = nullptr, Diagnosis* dg = nullptr)
{
    Channel ch; ch.prepare (FS, 1);
    Params p = base;
    if (autoListen)
    {
        // ESCOLTA: primers 12 s, després aplica el suggeriment
        Channel probe; probe.prepare (FS, 1); probe.setParams (base);
        std::vector<float> tmp (x.begin(), x.begin() + (long) (FS * 12));
        std::vector<float> r2 (tmp.size());
        probe.process (tmp.data(), r2.data(), (int) tmp.size(), false);
        p = suggest (probe.diagnosis(), base);
        if (dg) *dg = probe.diagnosis();
    }
    if (used) *used = p;
    if (autoListen) { Channel probe; probe.prepare (FS, 1); probe.setParams (base);
        std::vector<float> tmp (x.begin(), x.begin() + (long) (FS * 12)), r2 (tmp.size());
        probe.process (tmp.data(), r2.data(), (int) tmp.size(), false);
        ch.setLearned (probe.diagnosis()); ch.setFrozen (true); }   // com fa el plugin després d'ESCOLTA
    ch.setParams (p);
    std::vector<float> l = x, r (x.size());
    for (size_t i = 0; i < x.size(); i += 512) ch.process (l.data() + i, r.data() + i, (int) std::min<size_t> (512, x.size() - i), false);
    return l;
}

int main()
{
    auto clean = matchTarget (guitar (3));
    // 1) habitació petita: ressonàncies marcades i greu que retumba
    auto room = filt (clean, [] { std::vector<Biquad> v(4); v[0].peak (FS, 185, 5, 9); v[1].peak (FS, 420, 6, 7); v[2].peak (FS, 760, 6, 5); v[3].lowShelf (FS, 130, 0.7, 4); return v; }());
    // 2) mòbil: sense greu, nasal, sense aire
    auto phone = filt (clean, [] { std::vector<Biquad> v(5); v[0].highPass (FS, 220, 0.7); v[1].highPass (FS, 220, 0.7); v[2].peak (FS, 1700, 1.2, 4); v[3].lowPass (FS, 8500, 0.7); v[4].lowPass (FS, 8500, 0.7); return v; }());
    // 3) micro tapat / massa lluny: apagat i amb capsa
    // 4) guitarra ja mesclada per algú: sense greu, brillant, una mica de mig tret i comprimida
    auto mixed = filt (clean, [] { std::vector<Biquad> v(4); v[0].highPass (FS, 110, 0.7); v[1].highPass (FS, 110, 0.7); v[2].highShelf (FS, 7000, 0.7, 3.5); v[3].peak (FS, 300, 1.0, -2.5); return v; }());
    for (auto& v : mixed) v = 0.5f * std::tanh (2.2f * v);
    auto dull = filt (clean, [] { std::vector<Biquad> v(3); v[0].highShelf (FS, 3000, 0.6, -7); v[1].peak (FS, 350, 1.5, 4); v[2].peak (FS, 520, 5, 4); return v; }());

    struct Case { const char* name; std::vector<float>* x; };
    Case cases[] = { { "Habitacio petita", &room }, { "Mobil", &phone }, { "Apagat + capsa", &dull }, { "Ja ben gravada", &clean }, { "Mescla acabada", &mixed } };
    const char* srcN[] = { "Micro", "Mobil", "Piezo" };
    int fails = 0;
    for (auto& c : cases)
    {
        Params used; Diagnosis dg;
        Params base;
        auto out = runFusta (*c.x, base, true, &used, &dg);
        const float fmin = c.x == &phone ? 200.f : 0.f;
        const bool good = c.x == &clean || c.x == &mixed;
        const float before = good ? 0.f : distance (*c.x, clean, fmin), after = distance (out, good ? *c.x : clean, fmin);
        float pk = 0; bool nan = false; for (auto v : out) { pk = std::max (pk, std::abs (v)); if (! std::isfinite (v)) nan = true; }
        std::printf ("%-18s error %.2f dB -> %.2f dB  [font %s, corr %.0f greus %.0f calid %.0f brill %.0f ctl %.0f] boom %.0fHz(+%.1f)",
                     c.name, before, after, srcN[used.source], used.correccio * 100, used.greus * 100, used.calidesa * 100, used.brillantor * 100, used.control * 100, dg.boomFreq, dg.boomExcess);
        std::printf (" capsa %.0fHz(+%.1f) lowcut %.0f top %.0f quack %.1f thin %.1f pres %.1f air %.1f", dg.boxFreq, dg.boxExcess, dg.lowCutHz, dg.topCutHz, dg.quack, dg.thinness, dg.presenceDeficit, dg.airDeficit);
        std::printf ("  sev %.1f cresta %.1f tilt %.2f  pic %.2f\n", dg.severity, dg.crestDb, dg.tilt, pk);
        if (nan) { ++fails; std::printf ("  NaN!\n"); }
        if (! good && after > before * (c.x == &room ? 0.9f : 0.6f)) { ++fails; std::printf ("  no millora prou\n"); }
        if (good && after > 0.8f) { ++fails; std::printf ("  espatlla una presa bona\n"); }
    }
    std::printf (fails ? "%d FALLADES\n" : "Tot correcte\n", fails);
    return fails;
}
