// ChampinAudio Traca - reconocimiento de acordes
#pragma once
#include <array>
#include <vector>
#include <string>
#include <cstdint>
#include <algorithm>

namespace traca
{
struct Chord
{
    int root = 0;            // pitch class 0..11
    int bass = 0;            // pitch class del bajo (inversiones)
    int quality = 0;         // índice en kTemplates
    std::vector<int> tones { 0, 4, 7 }; // intervalos desde la raíz, ordenados
    bool valid = false;
};

struct ChordTemplate { const char* suffix; std::vector<int> iv; };

inline const std::vector<ChordTemplate>& chordTemplates()
{
    static const std::vector<ChordTemplate> t = {
        { "",      { 0, 4, 7 } },
        { "m",     { 0, 3, 7 } },
        { "7",     { 0, 4, 7, 10 } },
        { "maj7",  { 0, 4, 7, 11 } },
        { "m7",    { 0, 3, 7, 10 } },
        { "sus4",  { 0, 5, 7 } },
        { "sus2",  { 0, 2, 7 } },
        { "dim",   { 0, 3, 6 } },
        { "aug",   { 0, 4, 8 } },
        { "m7b5",  { 0, 3, 6, 10 } },
        { "dim7",  { 0, 3, 6, 9 } },
        { "6",     { 0, 4, 7, 9 } },
        { "m6",    { 0, 3, 7, 9 } },
        { "mMaj7", { 0, 3, 7, 11 } },
        { "7sus4", { 0, 5, 7, 10 } },
        { "5",     { 0, 7 } },
        { "m(no5)",{ 0, 3 } },
        { "(no5)", { 0, 4 } },
    };
    return t;
}

inline const char* noteName (int pc)
{
    static const char* n[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    return n[((pc % 12) + 12) % 12];
}

inline std::string chordName (const Chord& c)
{
    if (! c.valid) return "-";
    std::string s = noteName (c.root);
    s += chordTemplates()[(size_t) c.quality].suffix;
    if (c.bass != c.root) { s += "/"; s += noteName (c.bass); }
    return s;
}

// notes: notas MIDI pulsadas (cualquier orden). Devuelve acorde reconocido.
inline Chord recognise (const std::vector<int>& notes)
{
    Chord out;
    if (notes.empty()) return out;

    int lowest = 128;
    uint16_t mask = 0;
    for (int n : notes) { lowest = std::min (lowest, n); mask |= (uint16_t) (1u << (n % 12)); }
    const int bassPc = lowest % 12;

    int pcCount = 0;
    for (int i = 0; i < 12; ++i) if (mask & (1u << i)) ++pcCount;

    if (pcCount == 1)
    {
        out.root = out.bass = bassPc; out.quality = 15; // power chord
        out.tones = { 0, 7 }; out.valid = true; return out;
    }

    const auto& T = chordTemplates();
    int bestScore = -1000;
    for (int root = 0; root < 12; ++root)
    {
        if (! (mask & (1u << root))) continue;
        for (size_t q = 0; q < T.size(); ++q)
        {
            uint16_t tm = 0;
            for (int iv : T[q].iv) tm |= (uint16_t) (1u << ((root + iv) % 12));
            if ((tm & mask) != tm) continue; // la plantilla debe estar contenida
            int extra = 0;
            for (int i = 0; i < 12; ++i) if ((mask & (1u << i)) && ! (tm & (1u << i))) ++extra;
            int score = (int) T[q].iv.size() * 10 - extra * 12 + (root == bassPc ? 4 : 0) - (int) q / 6;
            if (score > bestScore) { bestScore = score; out.root = root; out.quality = (int) q; }
        }
    }
    if (bestScore < -999) { out.root = bassPc; out.quality = 15; }

    out.bass = bassPc;
    out.tones = T[(size_t) out.quality].iv;
    // notas añadidas (tensiones) que no están en la plantilla
    for (int i = 0; i < 12; ++i)
    {
        if (! (mask & (1u << i))) continue;
        int iv = (i - out.root + 12) % 12;
        bool found = false;
        for (int t : out.tones) if (t == iv) found = true;
        if (! found) out.tones.push_back (iv);
    }
    std::sort (out.tones.begin(), out.tones.end());
    out.valid = true;
    return out;
}
} // namespace traca
