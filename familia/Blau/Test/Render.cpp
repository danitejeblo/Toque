// ChampinAudio Blau — anàlisi tonal i demos de cada preset
// g++ -std=c++17 -O3 -march=native -DBLAU_NO_JUCE -I../Source Render.cpp -o Render
//   ./Render                 taula d'anàlisi de tots els presets
//   ./Render wav <dir> [i]   escriu un WAV per preset (o només el preset i), a volum igualat
//   ./Render trims           nivell de cada preset abans del trim (per recalcular kTrim)
#include "BlauPresets.h"
#include "FakeGuitar.h"
#include <complex>
#include <cstdio>
#include <cstring>
#include <string>

using namespace blau;
static const double fs = 48000;

static void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap (a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2 * kPi / (double) len; const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len) { std::complex<double> w (1); for (size_t j = 0; j < len / 2; ++j, w *= wl)
            { auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; } }
    }
}

// espectre de potència mitjà (Hann, 8192)
static std::vector<double> spectrum (const std::vector<float>& x)
{
    const size_t N = 8192; std::vector<double> p (N / 2, 0.0); int cnt = 0;
    for (size_t s = 0; s + N <= x.size(); s += N / 2, ++cnt)
    {
        std::vector<std::complex<double>> a (N);
        for (size_t i = 0; i < N; ++i) a[i] = x[s + i] * (0.5 - 0.5 * std::cos (2 * kPi * i / N));
        fft (a); for (size_t i = 0; i < N / 2; ++i) p[i] += std::norm (a[i]);
    }
    for (auto& v : p) v /= std::max (1, cnt);
    return p;
}

static const double edges[] = { 40, 100, 250, 700, 2000, 5000, 16000 };
static const char* bandNames[] = { "sub", "greu", "mig-g", "mitjos", "pres", "aire" };
static void bands (const std::vector<double>& p, double out[6])
{
    double tot = 0; for (int b = 0; b < 6; ++b) out[b] = 0;
    for (size_t i = 1; i < p.size(); ++i)
    {
        const double f = i * fs / 8192.0;
        for (int b = 0; b < 6; ++b) if (f >= edges[b] && f < edges[b + 1]) { out[b] += p[i]; tot += p[i]; }
    }
    for (int b = 0; b < 6; ++b) out[b] = 10 * std::log10 (out[b] / tot + 1e-20);
}
static double centroid (const std::vector<double>& p)
{
    double a = 0, b = 0; for (size_t i = 1; i < p.size(); ++i) { const double f = i * fs / 8192.0; if (f < 40 || f > 16000) continue; a += f * p[i]; b += p[i]; }
    return a / b;
}
static double rmsDb (const float* x, size_t n) { double a = 0; for (size_t i = 0; i < n; ++i) a += (double) x[i] * x[i]; return 10 * std::log10 (a / (double) n + 1e-30); }

struct Out { std::vector<float> l, r; };
static Out run (const Settings& s, const std::vector<float>& in)
{
    Engine e; e.prepare (fs); Out o; o.l = in; o.r = in;
    for (size_t i = 0; i < in.size(); i += 256) { const int n = (int) std::min ((size_t) 256, in.size() - i); e.process (&o.l[i], &o.r[i], n, s, 140); }
    return o;
}

static void writeWav (const std::string& path, const std::vector<float>& l, const std::vector<float>& r, float gain)
{
    FILE* f = std::fopen (path.c_str(), "wb"); if (! f) return;
    const uint32_t n = (uint32_t) l.size(), data = n * 2 * 3;
    auto w32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); }; auto w16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + data); std::fwrite ("WAVEfmt ", 1, 8, f); w32 (16); w16 (1); w16 (2); w32 ((uint32_t) fs); w32 ((uint32_t) fs * 6); w16 (6); w16 (24);
    std::fwrite ("data", 1, 4, f); w32 (data);
    for (uint32_t i = 0; i < n; ++i) for (float v : { l[i] * gain, r[i] * gain })
    { const int32_t s = (int32_t) std::lround (std::max (-1.0f, std::min (1.0f, v)) * 8388607.0f); const uint8_t b[3] = { (uint8_t) s, (uint8_t) (s >> 8), (uint8_t) (s >> 16) }; std::fwrite (b, 1, 3, f); }
    std::fclose (f);
}

static std::string slug (std::string s)
{
    std::string o; for (unsigned char c : s) { if (std::isalnum (c)) o += (char) c; else if (c == ' ' || c == '-') { if (! o.empty() && o.back() != '-') o += '-'; } else if (c >= 0x80) continue; }
    while (! o.empty() && o.back() == '-') o.pop_back(); return o;
}

int main (int argc, char** argv)
{
    const std::string mode = argc > 1 ? argv[1] : "";
    auto gtr = fakegtr::phrase (fs);
    const size_t playEnd = gtr.size();
    gtr.resize (gtr.size() + (size_t) (fs * 2.5), 0.0f);   // cua
    const auto& ps = presets();

    if (mode == "wav")
    {
        const std::string dir = argc > 2 ? argv[2] : ".";
        const int only = argc > 3 ? std::atoi (argv[3]) : -1;
        writeWav (dir + "/00-DI-sense-processar.wav", gtr, gtr, 1.0f);
        for (size_t i = 0; i < ps.size(); ++i)
        {
            if (only >= 0 && (int) i != only) continue;
            Settings s; ps[i].make (s); auto o = run (s, gtr);
            char name[256]; std::snprintf (name, sizeof name, "%02zu-%s-%s.wav", i + 1, slug (guitarists()[(size_t) ps[i].who].name).c_str(), slug (ps[i].name.en).c_str());
            writeWav (dir + "/" + name, o.l, o.r, 1.0f);
        }
        return 0;
    }

    if (mode == "trims")
    {
        // sonoritat aproximada (ponderació K: passa-alts 60 Hz + prestatge +4 dB a partir de 1,5 kHz), sense el trim
        std::vector<double> lv; double target = argc > 2 ? std::atof (argv[2]) : -23.0;
        for (size_t i = 0; i < ps.size(); ++i)
        {
            Settings s; ps[i].make (s); s.outGain = 0; auto o = run (s, gtr);
            Biquad h1, h2, s1, s2; h1.hp (60, 0.5, fs); h2.hp (60, 0.5, fs); s1.highShelf (1500, 4, fs); s2.highShelf (1500, 4, fs);
            double a = 0; for (size_t k = 4800; k < playEnd; ++k) { const float l = s1.process (h1.process (o.l[k])), r = s2.process (h2.process (o.r[k])); a += 0.5 * ((double) l * l + (double) r * r); }
            lv.push_back (10 * std::log10 (a / (double) (playEnd - 4800)));
        }
        std::printf ("static const float kTrim[] = {");
        for (size_t i = 0; i < lv.size(); ++i) std::printf ("%s %.1ff", i ? "," : "", std::round ((target - lv[i]) * 10) / 10);
        std::printf (" };\n");
        for (size_t i = 0; i < lv.size(); ++i) std::printf ("%zu:%.1f ", i, lv[i]); std::printf ("\n");
        return 0;
    }
    {   auto p = spectrum (std::vector<float> (gtr.begin(), gtr.begin() + (long) playEnd)); double b[6]; bands (p, b);
        std::printf ("DI de prova          centr %5.0f Hz |", centroid (p)); for (double v : b) std::printf (" %6.1f", v); std::printf ("\n"); }
    std::printf ("%-3s %-17s %-22s %6s %6s |", "#", "guitarrista", "variant", "nivell", "centr"); for (auto* n : bandNames) std::printf (" %6s", n); std::printf (" %6s %6s %6s\n", "ampl", "cua", "pic");
    const int who = mode == "g" && argc > 2 ? std::atoi (argv[2]) : -1;
    for (size_t i = 0; i < ps.size(); ++i)
    {
        if (who >= 0 && ps[i].who != who) continue;
        Settings s; ps[i].make (s);
        const float trim = s.outGain;
        if (mode == "trims") s.outGain = 0;
        auto o = run (s, gtr);
        std::vector<float> mid (playEnd), side (playEnd);
        for (size_t k = 0; k < playEnd; ++k) { mid[k] = 0.5f * (o.l[k] + o.r[k]); side[k] = 0.5f * (o.l[k] - o.r[k]); }
        auto p = spectrum (mid); double b[6]; bands (p, b);
        const double lev = rmsDb (mid.data() + 4800, playEnd - 4800);
        const double width = rmsDb (side.data(), playEnd) - lev;
        const double tail = rmsDb (o.l.data() + playEnd + (size_t) (fs * 0.6), (size_t) (fs * 1.2)) - lev;
        float pk = 0; for (size_t k = 0; k < o.l.size(); ++k) pk = std::max (pk, std::max (std::abs (o.l[k]), std::abs (o.r[k])));
        std::printf ("%-3zu %-17.17s %-22.22s %6.1f %6.0f |", i, guitarists()[(size_t) ps[i].who].name, ps[i].name.ca, lev, centroid (p));
        for (double v : b) std::printf (" %6.1f", v);
        std::printf (" %6.1f %6.1f %6.1f%s\n", width, tail, 20 * std::log10 (pk), mode == "trims" ? "" : "");
        (void) trim;
    }
    return 0;
}
