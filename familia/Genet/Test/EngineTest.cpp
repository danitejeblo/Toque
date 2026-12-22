// Prova del motor de Genet amb una "veu" sintètica etiquetada
#include "../Source/GenetEngine.h"
#include <cstdio>
#include <random>
#include <map>

using namespace genet;
enum Lab { lSil = 0, lVoice, lSib, lBreath };

struct Sig { std::vector<float> x; std::vector<uint8_t> lab; std::vector<int> phrase; };

static Sig make (double sr, double secs, unsigned seed)
{
    std::mt19937 rng (seed); std::normal_distribution<float> nd (0, 1);
    const int N = (int) (sr * secs);
    Sig s; s.x.assign (N, 0); s.lab.assign (N, lSil); s.phrase.assign (N, -1);
    Biquad bpA = Biquad::make (sr, 600, 0.7, true), bpB = Biquad::make (sr, 2500, 0.7, false);
    Biquad hsA = Biquad::make (sr, 5000, 0.7, true), hsB = hsA;
    double ph = 0;
    int t = (int) (0.5 * sr), phraseId = 0;
    const float levels[] = { -12, -27, -16, -30, -14, -24 };
    while (t < N - sr)
    {
        const float lv = levels[phraseId % 6];
        const float amp = dbToLin (lv) * 1.41f * 0.55f;
        // frase: 4-6 síl·labes
        const int syl = 4 + (int) (rng() % 3);
        for (int k = 0; k < syl && t < N - sr; ++k)
        {
            if (k % 2 == 1) // "s" abans de la síl·laba
            {
                const int L = (int) (0.07 * sr);
                for (int i = 0; i < L; ++i) { s.x[t + i] = hsB.process (hsA.process (nd (rng))) * dbToLin (lv - 4); s.lab[t + i] = lSib; s.phrase[t + i] = phraseId; }
                t += L;
            }
            const int L = (int) ((0.18 + 0.08 * (rng() % 3)) * sr);
            const double f0 = 130 + 20 * (rng() % 4);
            const float sylAmp = amp * dbToLin ((float) ((int) (rng() % 7) - 3));
            for (int i = 0; i < L; ++i)
            {
                const double e = std::min (1.0, std::min (i / (0.02 * sr), (L - i) / (0.03 * sr)));
                ph += 2 * M_PI * f0 * (1 + 0.01 * std::sin (2 * M_PI * 5 * i / sr)) / sr;
                double v = 0; for (int hh = 1; hh * f0 < 4000; ++hh) v += std::sin (hh * ph) / hh;
                s.x[t + i] = (float) (v * e * sylAmp);
                s.lab[t + i] = lVoice; s.phrase[t + i] = phraseId;
            }
            t += L;
            t += (int) (0.03 * sr); // petit buit dins la frase
        }
        // silenci + alè + silenci
        t += (int) (0.25 * sr);
        const int B = (int) (0.35 * sr);
        for (int i = 0; i < B && t + i < N; ++i)
        {
            const double e = std::sin (M_PI * i / B);
            s.x[t + i] = bpB.process (bpA.process (nd (rng))) * dbToLin (lv - 20) * (float) e * 2.f;
            s.lab[t + i] = lBreath;
        }
        t += B + (int) (0.2 * sr);
        ++phraseId;
    }
    for (int i = 0; i < N; ++i) s.x[i] += nd (rng) * dbToLin (-68);
    return s;
}

static void run (Engine& e, std::vector<float>& buf, int block, int mode, int64_t start = 0)
{
    for (int off = 0; off < (int) buf.size(); off += block)
    {
        const int n = std::min (block, (int) buf.size() - off);
        float* ch[1] = { buf.data() + off };
        e.process (ch, 1, n, start + off, true, mode, 0.f);
    }
}

static void report (const char* name, const Sig& s, const std::vector<float>& y)
{
    std::map<int, std::pair<double, int>> ph;
    double br = 0, bri = 0; int bc = 0;
    double sil = 0; int sc = 0;
    for (size_t i = 0; i < y.size(); ++i)
    {
        if (s.lab[i] == lVoice) { auto& p = ph[s.phrase[i]]; p.first += (double) y[i] * y[i]; p.second++; }
        if (s.lab[i] == lBreath) { br += (double) y[i] * y[i]; bri += (double) s.x[i] * s.x[i]; ++bc; }
        if (s.lab[i] == lSil) { sil += (double) y[i] * y[i]; ++sc; }
    }
    float mn = 1e9, mx = -1e9;
    std::printf ("%-12s frases(dB):", name);
    for (auto& [k, p] : ph) { const float d = 10 * std::log10 (p.first / p.second + 1e-20); mn = std::min (mn, d); mx = std::max (mx, d); std::printf (" %6.1f", d); }
    std::printf ("  | dispersió %.1f dB | alè %.1f dB vs entrada | silenci %.1f dBFS\n",
                 mx - mn, 10 * std::log10 (br / (bri + 1e-20)), 10 * std::log10 (sil / sc + 1e-20));
}

int main()
{
    const double sr = 48000;
    Sig s = make (sr, 40, 7);
    report ("entrada", s, s.x);

    Engine e; e.prepare (sr, 512);
    std::vector<float> y1 = s.x; run (e, y1, 512, mAuto);
    report ("passada 1", s, y1);

    e.rebuildNow();
    std::printf ("   terra %.1f dB, veu %.1f dB, frames %d\n", e.store.floorDb.load(), e.store.voiceDb.load(), e.store.knownFrames.load());

    // precisió de classificació
    int conf[4][6] = {};
    const int hop = 480;
    for (int f = 0; f * hop + hop < (int) s.x.size(); ++f)
    {
        int cnt[4] = {}; for (int i = 0; i < hop; ++i) cnt[s.lab[f * hop + i]]++;
        int lab = 0; for (int k = 1; k < 4; ++k) if (cnt[k] > cnt[lab]) lab = k;
        if (cnt[lab] < hop * 0.9) continue;
        conf[lab][e.store.cls[f].load()]++;
    }
    const char* ln[] = { "silenci", "veu", "sibilant", "alè" };
    std::printf ("   classificació (files=real; col: ? sil alè sib veu cons)\n");
    for (int k = 0; k < 4; ++k) std::printf ("   %-9s %5d %5d %5d %5d %5d %5d\n", ln[k], conf[k][0], conf[k][1], conf[k][2], conf[k][3], conf[k][4], conf[k][5]);

    std::vector<float> y2 = s.x; Engine* pe = &e; e.prepare (sr, 512); run (*pe, y2, 512, mFreeze);
    report ("passada 2", s, y2);

    // blocs de mida variable i salts (cicle) — que no peti i que siga coherent
    std::vector<float> y3 = s.x;
    for (int off = 0, k = 0; off < (int) y3.size(); ++k)
    {
        const int n = std::min (37 + (k * 131) % 2000, (int) y3.size() - off);
        float* ch[1] = { y3.data() + off };
        e.process (ch, 1, n, off, true, mFreeze, 0.f);
        off += n;
    }
    double diff = 0; for (size_t i = 0; i < y3.size(); ++i) diff = std::max (diff, (double) std::fabs (y3[i] - y2[i]));
    std::printf ("blocs variables: diferència màxima vs passada 2 = %.5f\n", diff);

    // presa moguda: el timeline ara té l'àudio desplaçat 3 s -> ha de detectar-ho
    std::vector<float> y4 = s.x; run (e, y4, 512, mAuto, (int64_t) (3.0 * sr));
    report ("moguda (1a)", s, y4);
    e.rebuildNow();
    std::vector<float> y5 = s.x; run (e, y5, 512, mFreeze, (int64_t) (3.0 * sr));
    report ("moguda (2a)", s, y5);

    // serialització
    auto blob = e.store.serialize();
    Engine e2; e2.prepare (sr, 512); e2.store.deserialize (blob.data(), blob.size()); e2.rebuildNow();
    std::vector<float> y6 = s.x; run (e2, y6, 512, mFreeze, (int64_t) (3.0 * sr));
    double d2 = 0; for (size_t i = 0; i < y6.size(); ++i) d2 = std::max (d2, (double) std::fabs (y6[i] - y5[i]));
    std::printf ("estat desat/recuperat: %zu bytes, diferència %.5f\n", blob.size(), d2);

    // de-esser
    DeEsser de; de.prepare (sr, 1); de.setFreq (6000);
    std::vector<float> y7 = y2; float* ch[1] = { y7.data() };
    de.process (ch, 1, (int) y7.size(), 0.5f);
    double si = 0, so = 0, vi = 0, vo = 0;
    for (size_t i = 0; i < y7.size(); ++i)
    {
        if (s.lab[i] == lSib) { si += (double) y2[i] * y2[i]; so += (double) y7[i] * y7[i]; }
        if (s.lab[i] == lVoice) { vi += (double) y2[i] * y2[i]; vo += (double) y7[i] * y7[i]; }
    }
    std::printf ("de-esser 50%%: sibilants %.1f dB, veu %.2f dB\n", 10 * std::log10 (so / si), 10 * std::log10 (vo / vi));
    return 0;
}
// (afegit) prova de retocs
struct EditCheck { EditCheck() {
    using namespace genet;
    Engine e; e.prepare (48000, 512);
    std::vector<float> x (48000 * 4, 0.1f);
    for (int i = 100; i < 200; ++i) e.store.setEdit (i, 6.f);
    float* ch[1] = { x.data() };
    e.process (ch, 1, (int) x.size(), 0, true, mFreeze, 0);
    // frame 150 (1.5 s) ha de pujar ~6 dB respecte al frame 300
    const float a = x[150 * 480], b = x[300 * 480];
    std::printf ("retoc +6 dB: %.2f dB\n", 20 * std::log10 (a / b));
    auto blob = e.store.serialize();
    Engine e2; e2.store.deserialize (blob.data(), blob.size());
    std::printf ("retocs desats: %.2f dB al frame 150, %.2f al 250\n", e2.store.getEdit (150), e2.store.getEdit (250));
} } editCheck;
