// ChampinAudio Blau — guitarra elèctrica sintètica per a proves (senyal DI, sense pastilla ni cos)
// Karplus-Strong amb afinació fraccional, posició de pulsació, pèrdues que depenen de la freqüència
// i excitació de púa o de polze. Frase de jazz: walking d'acords, línia bebop i acords sostinguts.
#pragma once
#include <cmath>
#include <random>
#include <vector>

namespace fakegtr
{
struct Note { int midi; double at, dur; float vel; bool thumb; };

inline void pluck (std::vector<float>& out, double fs, const Note& n, std::mt19937& rng)
{
    std::uniform_real_distribution<float> u (-1, 1);
    const double f = 440.0 * std::pow (2.0, (n.midi - 69) / 12.0);
    const double P = fs / f - 0.5;                       // retard total (el filtre de pèrdues afegeix ~0,5)
    const int N = (int) P; const double frac = P - N;
    const float apC = (float) ((1 - frac) / (1 + frac));  // all-pass per a la part fraccional
    std::vector<float> line ((size_t) N + 2, 0.0f);
    // excitació: soroll filtrat (púa = brillant, polze = fosc) amb comb de posició de pulsació (~1/7 del pont)
    std::vector<float> ex ((size_t) N, 0.0f);
    float lp = 0; const float k = n.thumb ? 0.18f : 0.75f;
    for (auto& v : ex) { lp += k * (u (rng) - lp); v = lp; }
    const int pp = std::max (1, N / 7);
    for (int i = N - 1; i >= pp; --i) ex[(size_t) i] -= 0.9f * ex[(size_t) (i - pp)];
    float m = 0; for (float v : ex) m = std::max (m, std::abs (v));
    for (int i = 0; i < N; ++i) line[(size_t) i] = ex[(size_t) i] / (m + 1e-6f) * n.vel;
    // pèrdues: decaiment de ~6 s als greus i ~1,5 s als aguts; filtre d'un zero amb brillantor
    const double t60 = 7.0 * std::pow (110.0 / f, 0.55);
    const float g = (float) std::pow (10.0, -3.0 / (t60 * f));
    const float b = n.thumb ? 0.42f : 0.30f;             // més pes a la mostra anterior = més fosc
    const int start = (int) (n.at * fs), len = (int) (n.dur * fs);
    int idx = 0; float prev = 0, apX = 0, apY = 0;
    for (int i = 0; i < len && start + i < (int) out.size(); ++i)
    {
        const float cur = line[(size_t) idx];
        float y = g * ((1 - b) * cur + b * prev); prev = cur;
        const float a = apC * (y - apY) + apX; apX = y; apY = a;   // all-pass fraccional
        line[(size_t) idx] = a;
        const float rel = i > len - 600 ? (float) (len - i) / 600.0f : 1.0f;   // apagat amb la mà
        out[(size_t) (start + i)] += cur * rel;
        if (++idx >= N) idx = 0;
    }
}

// Frase d'uns 19 s a 140 bpm. Pics al voltant de −8 dBFS, com un DI de humbucker.
inline std::vector<float> phrase (double fs, double seconds = 19.5, unsigned seed = 7)
{
    std::mt19937 rng (seed);
    std::vector<float> out ((size_t) (fs * seconds), 0.0f);
    const double q = 60.0 / 140.0, e = q / 2;
    std::vector<Note> ns;
    // 1) quatre a la barra: ii-V-I (Dm9 G13 Cmaj9 A7b13), acords curts, de polze
    const int ch[4][4] = { { 50, 53, 57, 60 }, { 43, 53, 59, 64 }, { 48, 52, 55, 59 }, { 45, 55, 61, 65 } };
    double t = 0.05;
    for (int bar = 0; bar < 4; ++bar)
        for (int beat = 0; beat < 4; ++beat, t += q)
            for (int j = 0; j < 4; ++j) ns.push_back ({ ch[bar][j], t + j * 0.006, q * 0.55, beat % 2 ? 0.5f : 0.6f, true });
    // 2) línia bebop en corxeres amb swing, amb púa
    const int line[] = { 62, 65, 69, 72, 71, 69, 67, 65, 64, 67, 71, 74, 72, 71, 69, 67, 66, 69, 72, 76, 74, 72, 70, 69, 67, 65, 64, 62, 60, 64, 67, 71 };
    for (int i = 0; i < 32; ++i) { const bool on = i % 2 == 0; ns.push_back ({ line[i], t, e * 1.25, on ? 0.75f : 0.55f, false }); t += e * (on ? 1.3 : 0.7); }
    t += q;
    // 3) acords sostinguts (chord-melody) i una nota llarga per a les cues
    const int ch2[3][4] = { { 41, 52, 57, 64 }, { 43, 53, 59, 65 }, { 48, 55, 64, 71 } };
    for (int c = 0; c < 3; ++c, t += 2 * q * 1.5)
        for (int j = 0; j < 4; ++j) ns.push_back ({ ch2[c][j], t + j * 0.03, 2.6, 0.55f, false });
    ns.push_back ({ 76, t, 2.4, 0.8f, false });
    for (auto& n : ns) pluck (out, fs, n, rng);
    // nivell: pic −8 dBFS
    float pk = 0; for (float v : out) pk = std::max (pk, std::abs (v));
    const float gg = 0.4f / (pk + 1e-9f); for (auto& v : out) v *= gg;
    return out;
}
} // namespace fakegtr
