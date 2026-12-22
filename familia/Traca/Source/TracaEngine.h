// Traca 2.0 — sinte de frases (C++17 pur): acords a l'esquerra, la frase la posa Traca
#pragma once
#include <cmath>
#include <vector>
#include <array>
#include <string>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cstdio>

namespace traca {

constexpr float kPi = 3.14159265358979f;
inline float clampf (float v, float a, float b) { return std::min (b, std::max (a, v)); }
inline float mtof (float n) { return 440.0f * std::pow (2.0f, (n - 69.0f) / 12.0f); }
inline float dbToLin (float d) { return std::pow (10.0f, d * 0.05f); }

// ---------------------------------------------------------------- frases
// ritme: X accent · x nota · o fantasma · - lliga · . silenci     notes: 1-9 graus de l'acord (8-9 = octava amunt) · 0 = baix
struct Phrase { const char* name; const char* rhythm; const char* notes; int mode; };   // mode: 0 baix, 1 acord, 2 notes (melòdic)
struct Style { const char* id; const char* ca; const char* es; const char* en; float swing; std::vector<Phrase> phrases; };

inline const std::vector<Style>& styles()
{
    static const std::vector<Style> s = {
        { "electro", "Electro", "Electro", "Electro", 0.0f, {
            { "Pols",      "x.x.x.x.x.x.x.x.", "1111111111111111", 0 },
            { "Acid",      "X.xx.x.X.xx.x.xo", "1.15.3.18.13.1.5", 2 },
            { "Arp 16",    "XxxxXxxxXxxxXxxx", "1234321212343212", 2 },
            { "Stabs",     "X..x..X..x..X...", "1111111111111111", 1 },
            { "Octaves",   ".x.x.x.x.x.x.x.x", "1818181818181818", 0 },
            { "Pad lent",  "X---------------", "1111111111111111", 1 },
            { "Rebot",     "X..x..x.x..x..x.", "3.......2.......", 2 },
            { "Corxeres",  "x.x.x.x.x.x.x.x.", "1.1.1.1.1.1.1.1.", 0 },
            { "Arpegi",    "X.x.x.x.X.x.x.x.", "1.2.3.4.3.2.1.2.", 2 },
            { "Sincopat",  "X..X..X...X..X..", "1111111111111111", 1 },
            { "Galop",     "x.xxx.xxx.xxx.xx", "1.111.111.111.11", 0 },
            { "Talls",     "X.......X.X.X...", "1111111111111111", 1 } } },
        { "synthpop", "Synth-pop 80", "Synth-pop 80", "Synth-pop 80", 0.0f, {
            { "Balada 86", "X..x..x.X..x..x.", "1..2..3.1..2..3.", 2 },
            { "Corxeres",  "X.x.X.x.X.x.X.x.", "1.1.1.1.1.1.1.1.", 0 },
            { "Arpegi 16", "XxxxXxxxXxxxXxxx", "1231231231234321", 2 },
            { "Tornada",   "X------.X---x.x.", "1111111111111111", 1 },
            { "Estadi",    "X.X.X.X.X.X.X.X.", "1...2...3...4...", 2 },
            { "Galop",     "x.xxx.xxx.xxx.xx", "1.111.111.888.88", 0 },
            { "Stabs",     "X..x..X.x.......", "1111111111111111", 1 },
            { "Ventilador","X.ox.xX.X.ox.xX.", "1.31.31.1.31.31.", 2 },
            { "Octaves",   "x.x.x.x.x.x.x.x.", "1.8.1.8.1.8.1.8.", 0 },
            { "Pad lent",  "X---------------", "1111111111111111", 1 },
            { "Sincopat",  "X..x..x...x.x...", "1..3..2...1.3...", 2 },
            { "Redoble",   "x...x.x.xxxxXXXX", "1...1.1.11111111", 0 } } },
        { "rumba", "Rumba", "Rumba", "Rumba", 0.12f, {
            { "Rumba lenta","X..x..X.X..x..X.", "1..3..1.1..3..1.", 0 },
            { "Tumbao",    "...x..X....x..X.", "...1..5....1..5.", 0 },
            { "Ventilador","X.ox.xX.X.ox.xX.", "1111111111111111", 1 },
            { "Catalana",  "Xox.Xox.Xox.Xox.", "1.3.1.3.1.3.1.3.", 1 },
            { "Skank",     "..X...X...X...X.", "1111111111111111", 1 },
            { "Doble",     "X.ox.xX.X.oxXoXo", "1111111111111111", 1 },
            { "Festa",     "XoxXoxXoXoxXoxXo", "1111111111111111", 1 },
            { "Arpegi",    "X.x.x.x.X.x.x.x.", "1.32.1.32.1.32.1", 2 },
            { "Baix bot",  "X...x...X..x..x.", "1...5...1..5..8.", 0 },
            { "Palmes",    "..x...x...x..xx.", "1111111111111111", 1 },
            { "Pausa",     "X.......X.......", "1111111111111111", 1 },
            { "Creixent",  "X...x...X.x.XxXx", "1...3...1.3.1313", 2 } } },
        { "americana", "Americana", "Americana", "Americana", 0.18f, {
            { "Picking",   "X.x.X.x.X.x.X.x.", "1.3.2.3.1.3.2.3.", 2 },
            { "Train",     "x.oxx.oxx.oxx.ox", "1111111111111111", 1 },
            { "Shuffle",   "X.xX.xX.xX.xX.x.", "1.51.51.51.51.5.", 0 },
            { "Porch",     "X.x.X...x.X.....", "1.2.3...2.1.....", 2 },
            { "Rasgueig",  "X.xx.xx.X.xx.xx.", "1111111111111111", 1 },
            { "Banjo roll","XxxxXxxxXxxxXxxx", "1231231212312312", 2 },
            { "Highway",   "X..xX..xX..xX.xx", "1..51..51..51.58", 0 },
            { "Hoedown",   "X.x.X.x.X.x.X.x.", "1.5.1.5.1.5.8.5.", 0 },
            { "Pols greu", "X.......X..x....", "1.......1..5....", 0 },
            { "Drone",     "X---X---X---X---", "1111111111111111", 1 },
            { "Arpegi tens","XxxxXxxxXxxxXxxx", "1213121412131214", 2 },
            { "Balada",    "X.......x.......", "1111111111111111", 1 } } },
        { "copla", "Copla electrònica", "Copla electrónica", "Electronic copla", 0.0f, {
            { "Saeta",     "X-------X-------", "1-------2-3-----", 2 },
            { "Pulsació",  "...x...x...x...x", "...1...2...1...3", 2 },
            { "Compàs",    "X..X..X.X..X..X.", "1111111111111111", 1 },
            { "Ostinat",   "XxxxXxxxXxxxXxxx", "1321132113211324", 2 },
            { "Drone",     "X-------X-------", "1111111111111111", 1 },
            { "Pols",      "x.x.x.x.x.x.x.x.", "1111111111111111", 0 },
            { "Bulería",   "X..x..X..x.X.x..", "1..3..1..3.1.3..", 2 },
            { "Arpegi obert","X.x.x.x.X.x.x.x.", "1.5.8.5.1.5.8.5.", 2 },
            { "Stabs",     "X.....X...X.....", "1111111111111111", 1 },
            { "Galop",     "x.xxx.xxx.xxx.xx", "1.111.111.111.11", 0 },
            { "Pujada",    "XxxxXxxxX-------", "123456789-------", 2 },
            { "Talls",     "X.......X.X.X...", "1111111111111111", 1 } } },
        { "cantautor", "Cantautor", "Cantautor", "Singer-songwriter", 0.08f, {
            { "Acompanyar","X...x...X...x...", "1111111111111111", 1 },
            { "Folk",      "X.x.x.x.X.x.x.x.", "1.3.2.3.1.3.2.3.", 2 },
            { "Piano",     "..x...x...x...x.", "1111111111111111", 1 },
            { "Balada",    "X.......x.......", "1111111111111111", 1 },
            { "Arpegi",    "X.x.x.x.X.x.x.x.", "1.2.3.2.1.2.3.2.", 2 },
            { "Pausa",     "X---------------", "1111111111111111", 1 },
            { "Creixent",  "X...x...X.x.XxXx", "1...2...3.2.1232", 2 },
            { "Baix suau", "X.......X...x...", "1.......1...5...", 0 },
            { "Vals",      "X...x...x...", "1...3...3...", 1 },
            { "Corxeres",  "x.x.x.x.x.x.x.x.", "1.3.2.3.1.3.2.3.", 2 },
            { "Redoble",   "x...x.x.xxxxXXXX", "1...1.1.11111111", 1 },
            { "Talls",     "X.......X.X.X...", "1111111111111111", 1 } } },
    };
    return s;
}

// llista petita de mida fixa: res de memòria nova al fil d'àudio
template <int N> struct Small
{
    int v[N] {}; int n = 0;
    void add (int x) { if (n < N) v[n++] = x; }
    bool has (int x) const { for (int i = 0; i < n; ++i) if (v[i] == x) return true; return false; }
    void remove (int x) { int k = 0; for (int i = 0; i < n; ++i) if (v[i] != x) v[k++] = v[i]; n = k; }
    void clear() { n = 0; }
    bool empty() const { return n == 0; }
    int size() const { return n; }
    const int* begin() const { return v; } const int* end() const { return v + n; }
    int operator[] (int i) const { return v[i]; }
};

// ---------------------------------------------------------------- acords: de les notes que es toquen a l'esquerra
struct Chord { int root = -1; Small<12> tones; };   // tons en semitons des de l'arrel (ordenats)
inline Chord detectChord (const Small<32>& held)
{
    Chord c; if (held.empty()) return c;
    Small<12> pcs; int lowest = 999;
    for (int n : held) { const int pc = ((n % 12) + 12) % 12; if (! pcs.has (pc)) pcs.add (pc); lowest = std::min (lowest, n); }
    const int bass = lowest % 12;
    // provar cada nota com a arrel i puntuar: terça + quinta valen més; la nota més greu té avantatge
    int best = -1; float bestScore = -1;
    for (int r : pcs)
    {
        float sc = 0;
        auto has = [&] (int iv) { return pcs.has ((r + iv) % 12); };
        if (has (4) || has (3)) sc += 2; if (has (7)) sc += 1.5f; if (has (10) || has (11)) sc += 0.5f; if (has (6) && ! has (7)) sc += 0.5f;
        if (r == bass) sc += 1.2f;
        if (sc > bestScore) { bestScore = sc; best = r; }
    }
    c.root = best;
    int t[12]; int k = 0; for (int pc : pcs) t[k++] = (pc - best + 12) % 12;
    std::sort (t, t + k); for (int i = 0; i < k; ++i) c.tones.add (t[i]);
    if (c.tones.size() == 1) { c.tones.clear(); c.tones.add (0); c.tones.add (7); }   // una nota: quinta (power)
    return c;
}
// escriu el nom de l'acord en un buffer fix (sense memòria nova)
inline void chordName (const Chord& c, char* out, size_t cap)
{
    static const char* nm[12] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    if (c.root < 0) { out[0] = 0; return; }
    auto has = [&] (int iv) { return c.tones.has (iv); };
    const char* q;
    if (has (3) && has (6) && has (9)) q = "dim7"; else if (has (3) && has (6) && has (10)) q = "m7b5"; else if (has (3) && has (6)) q = "dim";
    else if (has (3)) q = has (11) ? "mMaj7" : has (10) ? "m7" : "m";
    else if (has (4)) q = has (11) ? "maj7" : has (10) ? "7" : "";
    else if (has (5)) q = has (10) ? "7sus4" : "sus4"; else if (has (2)) q = "sus2"; else q = "5";
    std::snprintf (out, cap, "%s%s", nm[c.root], q);
}

// ---------------------------------------------------------------- veu de sinte
struct Params
{
    int engine = 0;                 // 0 analògic, 1 corda, 2 FM
    int waveA = 0, waveB = 1;       // 0 serra, 1 quadrada, 2 pols, 3 triangle, 4 sinus
    float mixB = 0.4f, detune = 0.12f, semiB = 0, noise = 0, pw = 0.35f;
    float fmRatio = 2, fmIndex = 2.5f, fmDecay = 0.3f, strDecay = 0.6f, strBright = 0.6f;
    float cutoff = 0.55f, reso = 0.25f, envAmt = 0.45f, drive = 0.15f;
    float a = 0.003f, d = 0.25f, s = 0.6f, r = 0.25f, fa = 0.002f, fd = 0.22f, fs = 0.2f, fr = 0.2f;
    float lfoRate = 4, lfoPitch = 0, lfoFilter = 0.1f;
    int octave = 0;
    float chorus = 0.25f, delayMix = 0.18f, delayFb = 0.35f; int delaySync = 3; float reverbMix = 0.15f, reverbSize = 0.5f;
    float level = 0.7f;
    float pumpAmt = 0, pumpRel = 0.6f; int pumpRate = 0;   // pump (sidechain simulat al tempo)
    // macros (0..1)
    float cos = 0.5f, brillo = 0.5f, moviment = 0.3f, espai = 0.3f;
};

inline float polyBlep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1; }
    if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
    return 0;
}

struct Env
{
    enum St { idle, att, dec, sus, rel } st = idle; float v = 0;
    void on() { st = att; } void off() { if (st != idle) st = rel; }
    inline float next (float a, float d, float s, float r, float sr)
    {
        switch (st)
        {
            case att: v += 1.0f / std::max (1.0f, a * sr); if (v >= 1) { v = 1; st = dec; } break;
            case dec: v -= (v - s) * (1 - std::exp (-1.0f / std::max (1.0f, d * sr * 0.3f))); if (v - s < 1e-4f) st = sus; break;
            case sus: v = s; break;
            case rel: v -= v * (1 - std::exp (-1.0f / std::max (1.0f, r * sr * 0.3f))); if (v < 1e-5f) { v = 0; st = idle; } break;
            default: break;
        }
        return v;
    }
};

struct Voice
{
    int note = -1; float vel = 0, phA = 0, phB = 0, phM = 0, sr = 48000, glideNote = 0; bool tied = false;
    Env amp, flt; float s1 = 0, s2 = 0;   // filtre SVF
    std::vector<float> ks; int ksLen = 0, ksPos = 0; float ksLast = 0;   // ks es reserva a prepare()
    uint32_t rng = 12345;
    void start (int n, float v, const Params& p, float rate)
    {
        note = n; vel = v; sr = rate; amp.on(); flt.on();
        if (p.engine == 1)
        {   // corda: Karplus-Strong excitat amb soroll filtrat segons la brillantor
            float f = mtof ((float) n + 12.0f * p.octave); ksLen = std::min ((int) ks.size(), std::max (2, (int) (sr / f)));
            float lp = 0, br = 0.2f + 0.75f * p.strBright;
            for (int i = 0; i < ksLen; ++i) { rng = rng * 1664525u + 1013904223u; float w = ((rng >> 9) * (1.0f / 8388608.0f)) - 1.0f; lp += br * (w - lp); ks[(size_t) i] = lp * v; }
            ksPos = 0; ksLast = 0;
        }
    }
    void stop() { amp.off(); flt.off(); }
    bool active() const { return amp.st != Env::idle; }
    inline float osc (int w, float ph, float dt, float pw)
    {
        switch (w)
        {
            case 0: return 2 * ph - 1 - polyBlep (ph, dt);
            case 1: { float y = ph < 0.5f ? 1.0f : -1.0f; y += polyBlep (ph, dt); float t2 = std::fmod (ph + 0.5f, 1.0f); y -= polyBlep (t2, dt); return y; }
            case 2: { float y = ph < pw ? 1.0f : -1.0f; y += polyBlep (ph, dt); float t2 = std::fmod (ph + 1 - pw, 1.0f); y -= polyBlep (t2, dt); return y; }
            case 3: return 1 - 4 * std::abs (ph - 0.5f);
            default: return std::sin (2 * kPi * ph);
        }
    }
    inline float render (const Params& p, float lfo)
    {
        if (! active()) return 0;
        const float e = amp.next (p.a, p.d, p.s, p.r, sr), fe = flt.next (p.fa, p.fd, p.fs, p.fr, sr);
        const float n = (float) note + 12.0f * p.octave + p.lfoPitch * lfo;
        float x;
        if (p.engine == 1 && ksLen < 2) { amp.st = Env::idle; return 0; }   // la veu va néixer amb un altre motor
        if (p.engine == 1)
        {
            int len = ksLen; float cur = ks[(size_t) ksPos];
            float decay = 0.985f + 0.0149f * p.strDecay;
            float y = decay * 0.5f * (cur + ksLast); ksLast = cur; ks[(size_t) ksPos] = y; ksPos = (ksPos + 1) % len;
            x = cur * 0.55f;
        }
        else if (p.engine == 2)
        {
            const float f = mtof (n), dt = f / sr;
            phM += dt * p.fmRatio; if (phM >= 1) phM -= 1;
            const float idx = p.fmIndex * (0.2f + 0.8f * std::exp (-(1 - fe) * 0.0f)) * (p.fmDecay > 0 ? fe : 1.0f);
            phA += dt; if (phA >= 1) phA -= 1;
            x = std::sin (2 * kPi * phA + idx * std::sin (2 * kPi * phM));
        }
        else
        {
            const float fA = mtof (n - p.detune * 0.1f), fB = mtof (n + p.semiB + p.detune * 0.1f);
            const float dA = fA / sr, dB = fB / sr;
            phA += dA; if (phA >= 1) phA -= 1; phB += dB; if (phB >= 1) phB -= 1;
            rng = rng * 1664525u + 1013904223u; float nz = ((rng >> 9) * (1.0f / 8388608.0f)) - 1.0f;
            x = (1 - p.mixB) * osc (p.waveA, phA, dA, p.pw) + p.mixB * osc (p.waveB, phB, dB, p.pw) + p.noise * nz;
        }
        // filtre (SVF Chamberlin estabilitzat) amb envolupant i LFO
        float cut = clampf (p.cutoff + p.envAmt * fe + p.lfoFilter * lfo * 0.3f, 0.0f, 1.0f);
        float fc = 30.0f * std::pow (600.0f, cut); fc = std::min (fc, 0.42f * sr);
        float g = std::tan (kPi * fc / sr), k = 2.0f - 1.9f * p.reso;
        float hp = (x - (k + g) * s1 - s2) / (1 + g * (g + k)), bp = g * hp + s1, lp = g * bp + s2;
        s1 = g * hp + bp; s2 = g * bp + lp;
        float y = lp;
        if (p.drive > 0) y = std::tanh (y * (1 + 6 * p.drive)) / (1 + 2 * p.drive);
        static const float engineGain[3] = { 1.0f, 1.0f, 0.7f };
        return y * e * vel * engineGain[std::max (0, std::min (2, p.engine))];
    }
};

// ---------------------------------------------------------------- efectes
struct FxDelay { std::vector<float> b[2]; int w = 0; void prepare (float sr) { for (auto& x : b) x.assign ((size_t) (2.5f * sr), 0); w = 0; } };
struct SimpleReverb
{   // 4 combs + 2 allpass per canal (Schroeder modernitzat), prou bo per a un sinte
    std::vector<float> c[2][4], ap[2][2]; int ci[2][4] {}, ai[2][2] {}; float lp[2][4] {};
    void prepare (float sr)
    { const int cl[4] = { 1557, 1617, 1491, 1422 }, al[2] = { 556, 441 }; float k = sr / 44100.0f;
      for (int ch = 0; ch < 2; ++ch) { for (int i = 0; i < 4; ++i) { c[ch][i].assign ((size_t) ((cl[i] + ch * 23) * k), 0); ci[ch][i] = 0; lp[ch][i] = 0; } for (int i = 0; i < 2; ++i) { ap[ch][i].assign ((size_t) ((al[i] + ch * 23) * k), 0); ai[ch][i] = 0; } } }
    inline float proc (int ch, float x, float fb, float damp)
    {
        float out = 0;
        for (int i = 0; i < 4; ++i) { auto& d = c[ch][i]; int& p = ci[ch][i]; float y = d[(size_t) p]; lp[ch][i] = y + damp * (lp[ch][i] - y); d[(size_t) p] = x * 0.08f + lp[ch][i] * fb; p = (p + 1) % (int) d.size(); out += y; }
        for (int i = 0; i < 2; ++i) { auto& d = ap[ch][i]; int& p = ai[ch][i]; float y = d[(size_t) p]; d[(size_t) p] = out + y * 0.5f; out = y - out * 0.5f; p = (p + 1) % (int) d.size(); }
        return out * 0.25f;
    }
};

// ---------------------------------------------------------------- motor
struct NoteEvent { int sample; int note; float vel; bool on; };

class Engine
{
public:
    Params p; int style = 0, phrase = 0; bool latch = false; float swingAmt = -1; bool directMode = false;
    float energy = 0.5f;                                 // 0 suau · 0,5 base · 1 plena
    char chordText[16] {}; int currentStep = -1;
    // MIDI que surt de la frase (per arrossegar-la a Logic)
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (auto& v : voices) { v = Voice(); v.ks.assign ((size_t) (sr / 20.0f) + 2, 0.0f); }   // fins a 20 Hz
        dly.prepare (sr); rev.prepare (sr); chorusBuf[0].assign ((size_t) (0.05f * sr), 0); chorusBuf[1].assign ((size_t) (0.05f * sr), 0); cw = 0;
    }
    // notes de l'usuari: C1-B1 (24-35) trien frase; C2-B3 (36-59) acords; C4 en amunt toquen directe
    void noteOn (int n, float v)
    {
        if (n >= 24 && n <= 35) { phrase = std::min (n - 24, (int) styles()[(size_t) style].phrases.size() - 1); return; }
        if (n >= 36 && n <= 59)
        {
            if (latch && heldCount == 0) held.clear();
            if (! held.has (n)) held.add (n);
            ++heldCount; updateChord(); velocity = v; return;
        }
        playDirect (n, v);
    }
    void noteOff (int n)
    {
        if (n >= 24 && n <= 35) return;
        if (n >= 36 && n <= 59) { heldCount = std::max (0, heldCount - 1); if (! latch) { held.remove (n); updateChord(); } return; }
        for (auto& vc : voices) if (vc.note == n && ! vc.tied) vc.stop();
    }
    void padHit (int idx) { phrase = juce_clamp (idx, 0, (int) styles()[(size_t) style].phrases.size() - 1); }
    void allNotesOff() { held.clear(); heldCount = 0; updateChord(); for (auto& v : voices) v.stop(); }
    void releaseAll() { for (auto& v : voices) { v.tied = false; v.stop(); } }

    // ppq: posició en negres; bpm; playing: si el transport va
    void process (float* L, float* R, int n, double ppq, double bpm, bool playing)
    {
        const Params q = effective();
        const double spb = 60.0 / std::max (30.0, bpm) * sr;      // mostres per negra
        const auto& st = styles()[(size_t) style];
        const auto& ph = st.phrases[(size_t) std::min (phrase, (int) st.phrases.size() - 1)];
        const int steps = (int) std::strlen (ph.rhythm);
        const float sw = swingAmt >= 0 ? swingAmt : st.swing;
        if (! playing) { ppq = freePpq; }
        for (int i = 0; i < n; ++i)
        {
            const double pos = ppq + (double) i / spb;               // en negres
            double stepPos = pos * 4.0;                              // setzenes
            // swing: les setzenes senars arriben més tard
            long si = (long) std::floor (stepPos);
            double frac = stepPos - (double) si;
            if (si & 1) { /* posició ja desplaçada al disparar */ }
            if (chord.root >= 0 && si != lastStep)
            {
                double delay = (si & 1) ? sw * 0.5 : 0.0;
                if (frac >= delay) { triggerStep ((int) (((si % steps) + steps) % steps), ph, q); lastStep = si; currentStep = (int) (((si % steps) + steps) % steps); }
            }
            float lfo = std::sin (lfoPh); lfoPh += 2 * kPi * q.lfoRate / sr; if (lfoPh > 2 * kPi) lfoPh -= 2 * kPi;
            float x = 0; for (auto& v : voices) x += v.render (q, lfo);
            x *= q.level * 0.9f;
            float l = x, r = x;
            fx (l, r, q, spb);
            if (q.pumpAmt > 0.001f)
            {
                static constexpr double pumpBeats[4] = { 1.0, 0.5, 2.0, 4.0 };       // 1/4, 1/8, 1/2, compàs
                const double per = pumpBeats[std::max (0, std::min (3, q.pumpRate))];
                double ph = std::fmod (pos, per); if (ph < 0) ph += per;
                const float x01 = std::min (1.0f, (float) (ph / per) / std::max (0.05f, q.pumpRel));
                const float sh = x01 * x01 * (3.0f - 2.0f * x01);
                const float g = 1.0f - q.pumpAmt * 0.9f * (1.0f - sh);
                l *= g; r *= g;
            }
            L[i] = l; R[i] = r;
        }
        if (! playing) freePpq += n / spb;
        if (chord.root < 0) { lastStep = -1; for (auto& v : voices) if (v.tied) { v.tied = false; v.stop(); } }
    }
    const Small<32>& heldNotes() const { return held; }
    Chord chord;

    // frase actual com a llista de notes (per escriure un .mid): passos de setzena
    struct OutNote { int step, len, note, vel; };
    std::vector<OutNote> renderPhrase (int bars = 2) const
    {
        std::vector<OutNote> out; if (chord.root < 0) return out;
        const auto& st = styles()[(size_t) style]; const auto& ph = st.phrases[(size_t) std::min (phrase, (int) st.phrases.size() - 1)];
        const int steps = (int) std::strlen (ph.rhythm), total = bars * 16;
        for (int s = 0; s < total; ++s)
        {
            char c = ph.rhythm[s % steps]; if (c != 'X' && c != 'x' && c != 'o') continue;
            int len = 1; while (len < 16 && ph.rhythm[(s + len) % steps] == '-' && s + len < total) ++len;
            int vel = c == 'X' ? 110 : c == 'x' ? 88 : 52;
            for (int nn : stepNotes (s % steps, ph)) out.push_back ({ s, len, nn, vel });
        }
        return out;
    }

private:
    static int juce_clamp (int v, int a, int b) { return std::min (b, std::max (a, v)); }
    Params effective() const
    {
        Params q = p;
        // Cos: més greus i cos (filtre més obert a baix, més mescla d'oscil·lador B / drive)
        q.mixB = clampf (q.mixB + (p.cos - 0.5f) * 0.4f, 0, 1); q.drive = clampf (q.drive + (p.cos - 0.5f) * 0.4f, 0, 1);
        // Brillo: obertura del filtre i brillantor de corda / índex FM
        q.cutoff = clampf (q.cutoff + (p.brillo - 0.5f) * 0.6f, 0, 1); q.strBright = clampf (q.strBright + (p.brillo - 0.5f), 0, 1); q.fmIndex = std::max (0.0f, q.fmIndex * (0.5f + p.brillo));
        // Moviment: LFO al filtre i chorus
        q.lfoFilter = clampf (q.lfoFilter + p.moviment * 0.8f, 0, 1); q.chorus = clampf (q.chorus + (p.moviment - 0.3f) * 0.6f, 0, 1);
        // Espai: delay i reverb
        q.delayMix = clampf (q.delayMix * (p.espai / 0.3f), 0, 0.8f); q.reverbMix = clampf (q.reverbMix * (p.espai / 0.3f), 0, 0.8f);
        return q;
    }
    Small<8> stepNotes (int s, const Phrase& ph) const
    {
        Small<8> out; const int base = 36 + 12 + chord.root;   // arrel a C3..B3
        auto tone = [&] (int deg) { // grau 1..9 sobre els tons de l'acord
            int nT = chord.tones.size(); int k = deg - 1; int oct = k / nT; return base + chord.tones[k % nT] + 12 * oct; };
        char nc = ph.notes[s % (int) std::strlen (ph.notes)];
        if (ph.mode == 0) { int d = (nc >= '1' && nc <= '9') ? nc - '0' : 1; int nn = d == 8 ? base + 12 : d == 5 ? base + 7 : (d == 1 ? base : tone (d)); out.add (nn - 12); }
        else if (ph.mode == 1)
        {   // acord: veus properes; l'energia afegeix el baix i l'octava
            for (int t : chord.tones) out.add (base + t);
            if (energy > 0.4f) out.add (base - 12);
            if (energy > 0.75f) out.add (base + 12 + chord.tones[std::min (1, chord.tones.size() - 1)]);
        }
        else { int d = (nc >= '1' && nc <= '9') ? nc - '0' : 1; out.add (tone (d) + 12); if (energy > 0.8f) out.add (tone (d)); }
        return out;
    }
    void triggerStep (int s, const Phrase& ph, const Params& q)
    {
        char c = ph.rhythm[s];
        if (c == '-') return;                                                  // lligadura: deixa sonar
        for (auto& v : voices) if (v.tied) { v.tied = false; v.stop(); }
        if (c == '.') return;
        float vel = (c == 'X' ? 1.0f : c == 'x' ? 0.78f : 0.42f) * (0.5f + 0.5f * velocity) * (0.75f + 0.5f * energy);
        if (energy < 0.25f && c == 'o') return;
        bool tie = ph.rhythm[(s + 1) % (int) std::strlen (ph.rhythm)] == '-';
        auto ns = stepNotes (s, ph);
        const float norm = 1.0f / std::sqrt ((float) std::max (1, ns.size()));   // un acord no ha de sonar més fort que una nota
        for (int nn : ns)
        {
            Voice* v = freeVoice();
            v->start (nn, clampf (vel * norm, 0, 1), q, sr); v->tied = true;   // cada nota dura fins al pas següent
            (void) tie;
        }
    }
    void playDirect (int n, float v) { Voice* vc = freeVoice(); vc->start (n, v, p, sr); vc->tied = false; }
    Voice* freeVoice()
    {
        for (auto& v : voices) if (! v.active()) return &v;
        Voice* best = &voices[0]; for (auto& v : voices) if (v.amp.v < best->amp.v) best = &v; return best;
    }
    void updateChord() { chord = detectChord (held); chordName (chord, chordText, sizeof (chordText)); }
    void fx (float& l, float& r, const Params& q, double spb)
    {
        // chorus
        if (q.chorus > 0.01f)
        {
            int len = (int) chorusBuf[0].size(); chorusBuf[0][(size_t) cw] = l; chorusBuf[1][(size_t) cw] = r;
            chPh += 2 * kPi * 0.6f / sr; if (chPh > 2 * kPi) chPh -= 2 * kPi;
            auto rd = [&] (int ch, float dMs) { float d = dMs * 0.001f * sr; float rp = (float) cw - d; while (rp < 0) rp += len; int i0 = (int) rp; float f = rp - i0; return chorusBuf[ch][(size_t) i0] * (1 - f) + chorusBuf[ch][(size_t) ((i0 + 1) % len)] * f; };
            float a = rd (0, 7 + 3 * std::sin (chPh)), b = rd (1, 7 + 3 * std::cos (chPh));
            cw = (cw + 1) % len; l += q.chorus * 0.7f * b; r += q.chorus * 0.7f * a;
        }
        // delay (a tempo)
        static const float beats[] = { 0.25f, 0.375f, 0.5f, 0.75f, 1.0f, 1.5f };
        float dS = (float) (spb * beats[std::max (0, std::min (5, q.delaySync))]);
        int dl = (int) std::min ((float) dly.b[0].size() - 1, dS);
        int rp = (dly.w - dl + (int) dly.b[0].size()) % (int) dly.b[0].size();
        float dL = dly.b[0][(size_t) rp], dR = dly.b[1][(size_t) rp];
        dly.b[0][(size_t) dly.w] = l + dR * q.delayFb; dly.b[1][(size_t) dly.w] = r + dL * q.delayFb;   // ping-pong
        dly.w = (dly.w + 1) % (int) dly.b[0].size();
        l += q.delayMix * dL; r += q.delayMix * dR;
        float fb = 0.7f + 0.27f * q.reverbSize;
        float rl = rev.proc (0, l, fb, 0.3f), rr = rev.proc (1, r, fb, 0.3f);
        l += q.reverbMix * rl * 2; r += q.reverbMix * rr * 2;
        l = std::tanh (l); r = std::tanh (r);
    }
    float sr = 48000; std::array<Voice, 16> voices; Small<32> held; int heldCount = 0; float velocity = 0.8f;
    long lastStep = -1; double freePpq = 0; float lfoPh = 0;
    FxDelay dly; SimpleReverb rev; std::vector<float> chorusBuf[2]; int cw = 0; float chPh = 0;
};

} // namespace traca
