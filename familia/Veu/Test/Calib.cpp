// Calibratge amb preses reals: llegeix WAV, passa ESCOLTA i la cadena proposada, i compara
#include "../Source/VeuDsp.h"
#include <cstdio>
#include <cstdint>
#include <string>
#include <cstdlib>
using namespace veu;

static bool readWav (const char* path, std::vector<float>& L, std::vector<float>& R, float& sr)
{
    FILE* f = std::fopen (path, "rb"); if (! f) return false;
    std::vector<uint8_t> d; uint8_t b[65536]; size_t n; while ((n = std::fread (b, 1, sizeof b, f)) > 0) d.insert (d.end(), b, b + n); std::fclose (f);
    auto u32 = [&] (size_t o) { return (uint32_t) d[o] | (uint32_t) d[o+1] << 8 | (uint32_t) d[o+2] << 16 | (uint32_t) d[o+3] << 24; };
    auto u16 = [&] (size_t o) { return (uint16_t) (d[o] | d[o+1] << 8); };
    size_t p = 12; int fmt = 1, ch = 1, bits = 16; size_t dataOff = 0, dataLen = 0;
    while (p + 8 <= d.size())
    { std::string id ((char*) &d[p], 4); uint32_t len = u32 (p + 4);
      if (id == "fmt ") { fmt = u16 (p + 8); ch = u16 (p + 10); sr = (float) u32 (p + 12); bits = u16 (p + 22); if (fmt == 0xFFFE) fmt = u16 (p + 32); }
      if (id == "data") { dataOff = p + 8; dataLen = std::min<size_t> (len, d.size() - dataOff); break; }
      p += 8 + len + (len & 1); }
    if (! dataOff) return false;
    int bps = bits / 8; size_t frames = dataLen / (size_t) (bps * ch);
    L.resize (frames); R.resize (frames);
    for (size_t i = 0; i < frames; ++i) for (int c = 0; c < std::min (ch, 2); ++c)
    { size_t o = dataOff + (i * (size_t) ch + (size_t) c) * (size_t) bps; float v;
      if (fmt == 3 && bits == 32) { uint32_t x = u32 (o); std::memcpy (&v, &x, 4); }
      else if (bits == 16) v = (int16_t) u16 (o) / 32768.0f;
      else if (bits == 24) { int32_t x = (int32_t) (d[o] << 8 | d[o+1] << 16 | d[o+2] << 24) >> 8; v = (float) x / 8388608.0f; }
      else { v = (int32_t) u32 (o) / 2147483648.0f; }
      (c == 0 ? L : R)[i] = v; if (ch == 1) R[i] = v; }
    return true;
}

int main (int argc, char** argv)
{
    for (int a = 1; a < argc; ++a)
    {
        std::vector<float> L, R; float sr = 48000;
        if (! readWav (argv[a], L, R, sr)) { std::printf ("no llegit: %s\n", argv[a]); continue; }
        std::string name = argv[a]; name = name.substr (name.find ("Audio Files/") + 12);
        Engine e; e.prepare (sr, 512); e.listening = true;
        for (size_t i = 0; i + 512 <= L.size(); i += 512) { std::vector<float> l (L.begin() + i, L.begin() + i + 512), r (R.begin() + i, R.begin() + i + 512); e.process (l.data(), r.data(), 512); }
        auto r0 = e.listener.analyse (Params());
        // repetir l'anàlisi a la sortida amb la proposta
        Engine f; f.p = r0.suggested; if (getenv ("ONLYDS")) { auto g = f.p.inGain; auto t = f.p.dsThr; auto fr = f.p.dsFreq; auto rg = f.p.dsRange; f.p = Params(); f.p.inGain = g; f.p.clOn = false; f.p.fetOn = f.p.optoOn = f.p.eqOn = f.p.outLim = false; f.p.dsThr = t; f.p.dsFreq = fr; f.p.dsRange = rg; f.p.dsOn = ! getenv ("DSNONE"); } if (getenv ("NOSU")) f.p.suOn = false; if (getenv ("NOCOMP")) f.p.fetOn = f.p.optoOn = false; if (getenv ("NODS")) f.p.dsOn = false; if (getenv ("NORIDE")) f.p.rideOn = false; if (getenv ("NOGATE")) f.p.gateThr = -80; if (getenv ("DSOFF")) f.p.dsThr += (float) atof (getenv ("DSOFF")); if (getenv ("DSF")) f.p.dsFreq = (float) atof (getenv ("DSF")); f.prepare (sr, 512);
        Listener out; out.prepare (sr);
        float dsMax = 0, suMax = 0, fetMax = 0, optoMax = 0; double fetSum = 0, optoSum = 0; int grN = 0;
        std::vector<float> inLv, outLv, inEss, outEss; double ai = 0, ao = 0; int bn = 0; Biquad h[4]; for (auto& x : h) x.hp (5000, 0.707f, sr); double ei = 0, eo = 0; int en = 0; float vi2 = 1e-9f, vo2 = 1e-9f; float cv = coefMs (300, sr);
        float ig = dbToLin (r0.suggested.inGain);
        for (size_t i = 0; i + 512 <= L.size(); i += 512)
        { std::vector<float> l (L.begin() + i, L.begin() + i + 512), r (R.begin() + i, R.begin() + i + 512); f.process (l.data(), r.data(), 512);
          for (int k = 0; k < 512; ++k)
          { float xi = 0.5f * (L[i + k] + R[i + k]) * ig, xo = 0.5f * (l[k] + r[k]);
            ai += xi * xi; ao += xo * xo; float hi = h[1].process (h[0].process (xi)), ho = h[3].process (h[2].process (xo)); ei += hi * hi; eo += ho * ho;
            float li = xi - hi, lo = xo - ho; vi2 = li * li + cv * (vi2 - li * li); vo2 = lo * lo + cv * (vo2 - lo * lo);
            if (++en == (int) (0.01f * sr)) { if (vi2 > 1e-6f) { inEss.push_back ((float) (10 * std::log10 (ei / en / vi2 + 1e-12))); outEss.push_back ((float) (10 * std::log10 (eo / en / vo2 + 1e-12))); } ei = eo = 0; en = 0; }
            if (++bn == (int) (0.1f * sr)) { inLv.push_back ((float) (10 * std::log10 (ai / bn + 1e-12))); outLv.push_back ((float) (10 * std::log10 (ao / bn + 1e-12))); ai = ao = 0; bn = 0; } }
          if (f.grOpto > 0.1f || f.grFet > 0.1f) { fetSum += f.grFet; optoSum += f.grOpto; ++grN; }
          out.push (l.data(), r.data(), 512); dsMax = std::max (dsMax, f.grDs); suMax = std::max (suMax, f.grSu); fetMax = std::max (fetMax, f.grFet); optoMax = std::max (optoMax, f.grOpto); }
        auto r1 = out.analyse (Params());
        // regularitat i esses només on hi ha veu (segons l'original)
        std::vector<float> srt = inLv; std::sort (srt.begin(), srt.end()); float thrV = srt[srt.size() * 3 / 4] - 15;
        std::vector<float> vi, vo; for (size_t k = 0; k < inLv.size(); ++k) if (inLv[k] > thrV) { vi.push_back (inLv[k]); vo.push_back (outLv[k]); }
        auto spread = [] (std::vector<float> v) { std::sort (v.begin(), v.end()); return v[v.size() * 9 / 10] - v[v.size() / 10]; };
        auto med = [] (std::vector<float> v) { std::sort (v.begin(), v.end()); return v[v.size() / 2]; };
        auto p97 = [] (std::vector<float> v) { std::sort (v.begin(), v.end()); return v[v.size() * 99 / 100]; };
        float essI = p97 (inEss), essO = p97 (outEss);
        if (getenv ("HIST")) { auto pc = [] (std::vector<float> v, int q) { std::sort (v.begin(), v.end()); return v[v.size() * q / 1000]; }; for (int q : { 500, 900, 950, 980, 990, 995, 999 }) std::printf ("    p%.1f  %.1f -> %.1f\n", q / 10.0, pc (inEss, q), pc (outEss, q)); }
        auto& q = r0.suggested;
        std::printf ("\n%s  (%.0f s, %.0f Hz)\n", name.c_str(), L.size() / sr, sr);
        std::printf ("  abans : nivell %6.1f  rang %5.1f  cresta %5.1f  caixa %+5.1f @%4.0f  duresa %+5.1f @%4.0f  esses %6.1f  rumor %6.1f\n", r0.level, r0.range, r0.crest, r0.box, r0.boxF, r0.harsh, r0.harshF, r0.sib, r0.rumble);
        std::printf ("  després: nivell %6.1f  rang %5.1f  cresta %5.1f  caixa %+5.1f @%4.0f  duresa %+5.1f @%4.0f  esses %6.1f  rumor %6.1f\n", r1.level, r1.range, r1.crest, r1.box, r1.boxF, r1.harsh, r1.harshF, r1.sib, r1.rumble);
        std::printf ("  dins les frases: rang %.1f → %.1f dB   pics d'esses %.1f → %.1f dB   compressió mitjana FET %.1f  opto %.1f\n", spread (vi), spread (vo), essI, essO, grN ? fetSum / grN : 0.0, grN ? optoSum / grN : 0.0);
        std::printf ("  proposta: guany %+.1f HPF %.0f porta %.0f talls %.1f/%.1f de-esser %.0f suau %.2f FET %.0f opto %.2f rider %d | màx red.: esses %.1f suau %.1f FET %.1f opto %.1f\n",
                     q.inGain, q.hpf, q.gateThr, q.cut1G, q.cut2G, q.dsThr, q.suDepth, q.fetThr, q.optoAmt, q.rideOn, dsMax, suMax, fetMax, optoMax);
    }
}
