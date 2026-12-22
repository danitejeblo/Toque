#include "../Source/TracaEngine.h"
#include <cstdio>
#include <string>
using namespace traca;
int main()
{
    int fails = 0; const float sr = 48000;
    auto chk = [&] (bool ok, const char* w) { std::printf ("  %s %s\n", ok ? "OK " : "FALLA", w); if (! ok) ++fails; };
    // acords
    struct T { std::vector<int> n; const char* want; } tests[] = { { { 48, 52, 55 }, "C" }, { { 45, 48, 52 }, "Am" }, { { 43, 47, 50, 53 }, "G7" }, { { 50, 53, 57, 60 }, "Dm7" },
        { { 41, 45, 48, 52 }, "Fmaj7" }, { { 40, 44, 47 }, "E" }, { { 47, 50, 53 }, "Bdim" }, { { 38, 43, 45 }, "Dsus4" }, { { 45, 52 }, "A5" }, { { 52, 55, 59, 50 }, "Em7" } };
    for (auto& t : tests) { Small<32> h; for (int n : t.n) h.add (n); auto c = detectChord (h); char nm[16]; chordName (c, nm, sizeof nm); bool ok = std::string (nm) == t.want; std::printf ("  %s acord %s → %s\n", ok ? "OK " : "FALLA", t.want, nm); if (! ok) ++fails; }
    // totes les frases de tots els estils, amb els tres motors
    int combos = 0, silent = 0, loud = 0;
    for (int st = 0; st < (int) styles().size(); ++st) for (int ph = 0; ph < (int) styles()[(size_t) st].phrases.size(); ++ph) for (int en = 0; en < 3; ++en)
    {
        Engine e; e.prepare (sr); e.style = st; e.phrase = ph; e.p.engine = en;
        for (int n : { 45, 48, 52 }) e.noteOn (n, 0.9f);
        std::vector<float> L (512), R (512); double ppq = 0; float pk = 0; double rms = 0; bool bad = false;
        for (int b = 0; b < (int) (sr * 4 / 512); ++b) { e.process (L.data(), R.data(), 512, ppq, 120, true); ppq += 512 / (0.5 * sr);
            for (int i = 0; i < 512; ++i) { if (! std::isfinite (L[i])) bad = true; pk = std::max (pk, std::abs (L[i])); rms += L[i] * L[i]; } }
        ++combos; if (bad) { ++fails; std::printf ("NaN a %s/%s/%d\n", styles()[(size_t) st].id, styles()[(size_t) st].phrases[(size_t) ph].name, en); }
        if (rms < 1e-3) { ++silent; std::printf ("  silenci: %s / %s / motor %d\n", styles()[(size_t) st].id, styles()[(size_t) st].phrases[(size_t) ph].name, en); }
        if (pk > 0.99f) ++loud;
    }
    std::printf ("  combinacions %d, silencioses %d, a tocar del sostre %d\n", combos, silent, loud);
    chk (silent == 0, "cap frase muda");
    // MIDI de la frase
    { Engine e; e.prepare (sr); e.style = 0; e.phrase = 2; for (int n : { 48, 52, 55 }) e.noteOn (n, 0.9f); auto ns = e.renderPhrase (2); std::printf ("  frase Arp 16: %zu notes en 2 compassos\n", ns.size()); chk (ns.size() == 32, "frase com a MIDI"); }
    // tecles de caràcter i latch
    { Engine e; e.prepare (sr); e.noteOn (29, 1); chk (e.phrase == 5, "C1-B1 trien la frase"); e.latch = true; e.noteOn (48, 1); e.noteOn (52, 1); e.noteOff (48); e.noteOff (52); chk (std::string (e.chordText) == "C5" || std::string (e.chordText) == "C", "latch manté l'acord"); }
    std::printf (fails ? "\nHI HA ERRORS (%d)\n" : "\nTOT CORRECTE\n", fails);
    return fails;
}
