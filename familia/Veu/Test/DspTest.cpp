// Prova del motor de Veu: veu sintètica amb problemes (caixa, duresa, esses, rumor, nivell irregular)
#include "../Source/VeuDsp.h"
#include <cstdio>
#include <random>
using namespace veu;

static const float SR = 48000;

// veu sintètica: tren de pulsos glotals filtrat per formants + esses de soroll + frases amb silencis
std::vector<float> makeVoice (float seconds, float boxDb, float harshDb, float sibAmt, float rumble, float levelSwing, unsigned seed)
{
    std::mt19937 rng (seed); std::normal_distribution<float> nd (0, 1);
    int n = (int) (seconds * SR); std::vector<float> out ((size_t) n);
    // font glotal amb caiguda de -12 dB/oct, tracte vocal amb tres formants, esses de soroll
    Biquad tilt1, tilt2, F1, F2, F3, box, harsh, sib, rum, air;
    tilt1.lp (250, 0.6f, SR); tilt2.lp (900, 0.7f, SR);
    box.peak (380, 1.4f, boxDb, SR); harsh.peak (3300, 2.2f, harshDb, SR); sib.bp (7000, 1.2f, SR); rum.lp (60, 0.7f, SR); air.hp (2000, 0.7f, SR);
    float ph = 0;
    for (int i = 0; i < n; ++i)
    {
        float t = (float) i / SR, phrase = std::fmod (t, 2.5f);
        bool voiced = phrase < 1.9f;
        float f0 = 150 + 25 * std::sin (t * 2.1f);
        int syl = (int) (t * 4);
        float v1 = 600 + 200 * std::sin ((float) syl * 1.3f), v2 = 1400 + 500 * std::cos ((float) syl * 0.7f);
        if (i % 64 == 0) { F1.peak (v1, 5, 14, SR); F2.peak (v2, 6, 12, SR); F3.peak (2700, 7, 9, SR); }
        ph += f0 / SR; float pulse = 0; if (ph >= 1) { ph -= 1; pulse = 1; }
        float src = tilt2.process (tilt1.process (pulse * 40)) + 0.01f * air.process (nd (rng));
        float x = voiced ? F3.process (F2.process (F1.process (src))) : F3.process (F2.process (F1.process (0.0f)));
        bool ess = voiced && std::fmod (t, 0.75f) < 0.08f;
        float ns = sib.process (nd (rng));
        x += ess ? sibAmt * 0.6f * ns : 0.0f;
        float lvl = 0.25f * dbToLin (levelSwing * std::sin (t * 0.9f));
        x = box.process (harsh.process (x)) * lvl;
        x += rumble * rum.process (nd (rng)) + 0.0015f * nd (rng);
        out[(size_t) i] = x;
    }
    float pk = 0; for (float v : out) pk = std::max (pk, std::abs (v));
    float norm = 0.5f / pk; for (float& v : out) v *= norm;       // pic a -6 dBFS
    return out;
}

struct Spec { float box, harsh, sib, rumble, range, p50, peak, essPk; };
// mask: blocs de 100 ms on l'original té veu; així la regularitat no la falsegen els silencis
std::vector<char> voiceMask (const std::vector<float>& x)
{
    std::vector<float> lv; for (size_t i = 0; i + 4800 <= x.size(); i += 4800) { double a = 0; for (size_t k = 0; k < 4800; ++k) a += x[i + k] * x[i + k]; lv.push_back ((float) (10 * std::log10 (a / 4800 + 1e-12))); }
    std::vector<float> s = lv; std::sort (s.begin(), s.end()); float med = s[s.size() * 3 / 4];
    std::vector<char> m; for (float v : lv) m.push_back (v > med - 14); return m;
}
Spec measure (const std::vector<float>& x, const std::vector<char>& mask)
{
    Listener l; l.prepare (SR);
    std::vector<float> c = x; l.push (c.data(), c.data(), (int) c.size());
    auto r = l.analyse (Params());
    std::vector<float> s; for (size_t i = 0; i < l.st.size() && i < mask.size(); ++i) if (mask[i]) s.push_back (l.st[i]); std::sort (s.begin(), s.end());
    float pk = 0; for (float v : x) pk = std::max (pk, std::abs (v));
    // pics d'esses: energia > 5 kHz en finestres de 10 ms (percentil 97) respecte al nivell mitjà de la veu
    Biquad h1, h2; h1.hp (5000, 0.707f, SR); h2.hp (5000, 0.707f, SR);
    std::vector<float> hv; double a = 0; int k = 0;
    for (float v : x) { float y = h2.process (h1.process (v)); a += y * y; if (++k == 480) { hv.push_back ((float) (10 * std::log10 (a / k + 1e-12))); a = 0; k = 0; } }
    std::sort (hv.begin(), hv.end());
    float p50 = s[s.size() / 2];
    return { r.box, r.harsh, r.sib, r.rumble, s[s.size() * 9 / 10] - s[s.size() / 10], p50, linToDb (pk), hv[hv.size() * 97 / 100] - p50 };
}

int main()
{
    int fails = 0;
    auto check = [&] (bool ok, const char* what) { std::printf ("  %s %s\n", ok ? "OK " : "FALLA", what); if (! ok) ++fails; };
    {
        auto c = makeVoice (20, 0, 0, 0.35f, 0.0f, 2, 3); Spec r = measure (c, voiceMask (c));
        std::printf ("Referència neta: caixa %.1f  duresa %.1f  pics d'esses %.1f  rumor %.1f\n", r.box, r.harsh, r.essPk, r.rumble);
    }
    auto x = makeVoice (20, 7, 6, 0.9f, 0.05f, 6, 1);
    auto mask = voiceMask (x);
    Spec a = measure (x, mask);
    std::printf ("Entrada:  caixa %.1f  duresa %.1f  pics d'esses %.1f  rumor %.1f  rang %.1f  nivell %.1f  pic %.1f\n", a.box, a.harsh, a.essPk, a.rumble, a.range, a.p50, a.peak);

    // 1) ESCOLTA
    Engine e; e.prepare (SR, 512);
    e.listening = true;
    std::vector<float> L = x, R = x;
    for (size_t i = 0; i < L.size(); i += 512) { int m = (int) std::min<size_t> (512, L.size() - i); std::vector<float> l (L.begin() + i, L.begin() + i + m), r = l; e.process (l.data(), r.data(), m); }
    e.listening = false;
    auto res = e.listener.analyse (Params());
    std::printf ("ESCOLTA: vàlid %d  nivell %.1f  rang %.1f  cresta %.1f  caixa %.1f a %.0f Hz  duresa %.1f a %.0f Hz  esses %.1f  rumor %.1f\n", res.valid, res.level, res.range, res.crest, res.box, res.boxF, res.harsh, res.harshF, res.sib, res.rumble);
    std::printf ("  proposa: guany %.1f  HPF %.0f  porta %.0f  de-esser %.0f  suau %d (%.2f)  tall1 %.1f  tall2 %.1f  opto %.2f  rider %d\n",
                 res.suggested.inGain, res.suggested.hpf, res.suggested.gateThr, res.suggested.dsThr, res.suggested.suOn, res.suggested.suDepth, res.suggested.cut1G, res.suggested.cut2G, res.suggested.optoAmt, res.suggested.rideOn);
    check (res.valid, "ESCOLTA troba la veu");

    // 2) cadena amb la proposta
    Engine f; f.p = res.suggested; f.prepare (SR, 512);
    std::vector<float> outv (x.size());
    for (size_t i = 0; i < x.size(); i += 512) { int m = (int) std::min<size_t> (512, x.size() - i); std::vector<float> l (x.begin() + i, x.begin() + i + m), r = l; f.process (l.data(), r.data(), m); std::copy (l.begin(), l.end(), outv.begin() + i); }
    Spec b = measure (outv, mask);
    std::printf ("Sortida:  caixa %.1f  duresa %.1f  pics d'esses %.1f  rumor %.1f  rang %.1f  nivell %.1f  pic %.1f\n", b.box, b.harsh, b.essPk, b.rumble, b.range, b.p50, b.peak);
    check (b.box < a.box - 1.5f, "menys caixa");
    check (b.harsh <= a.harsh + 0.3f, "la duresa no empitjora");
    check (b.essPk < a.essPk - 3.0f, "esses més suaus");
    check (b.rumble < a.rumble - 6.0f, "menys rumor de greus");
    check (b.range < a.range - 2.0f, "nivell més regular dins les frases");
    check (b.peak <= -0.9f, "el limitador respecta el sostre");
    check (std::abs (b.p50 - (-18)) < 6, "nivell final raonable");

    // 3) tots els mòduls engegats: res de NaN ni explosions
    Engine g; g.p.satOn = g.p.dblOn = g.p.dlyOn = g.p.rvOn = g.p.suOn = g.p.rideOn = true; g.p.dlyFb = 0.9f; g.p.rvDecay = 8; g.p.satDrive = 18;
    for (int sync = 0; sync < 2; ++sync) for (int mode = 0; mode < 4; ++mode) for (int type = 0; type < 5; ++type)
    {
        g.p.dlyMode = mode; g.p.dlySync = sync ? 3 : 0; g.p.rvType = type; g.p.satMode = mode; g.prepare (SR, 512);
        bool ok = true; float pk = 0;
        for (size_t i = 0; i + 512 <= 96000; i += 512) { std::vector<float> l (x.begin() + i, x.begin() + i + 512), r = l; g.process (l.data(), r.data(), 512, 96);
            for (int k = 0; k < 512; ++k) { if (! std::isfinite (l[k]) || ! std::isfinite (r[k])) ok = false; pk = std::max (pk, std::abs (l[k])); } }
        if (! ok || pk > 0.9f) { std::printf ("  combinació eco %d sync %d espai %d: pic %.2f %s\n", mode, sync, type, pk, ok ? "" : "NaN"); ++fails; }
    }
    check (true, "tots els mòduls junts, totes les combinacions (si no surt cap línia a dalt)");
    std::printf (fails ? "\nHI HA ERRORS (%d)\n" : "\nTOT CORRECTE\n", fails);
    return fails;
}
