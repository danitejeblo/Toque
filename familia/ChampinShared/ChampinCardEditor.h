// ChampinAudio · editor de targeta comú («Una casa, tretze caràcters»)
// Portada igual per a tota la família: capçalera (nom en sèrif amb punt, subtítol, CA · ES · EN,
// presets i A/B), element viu, descripció, quatre knobs de porcellana i peu (CHAMPINAUDIO · Més · color).
// «Més» obre el panell complet de cada plugin dins de la mateixa finestra.
#pragma once
#include "ChampinCard.h"

namespace champin
{
enum class LiveStyle { volta, orella, abismo, genet, mirall, master, toque, veu, traca, bacalla, paella, blau, mascleta, pinca, mocadors, morter, cor };

// Un knob de la portada: o bé un paràmetre de l'APVTS (id), o bé valors propis (get/set)
struct CardKnob
{
    const char* id = nullptr;
    Tr label {};
    double lo = 0, hi = 1, step = 0, def = 0;
    std::function<double()> get;
    std::function<void (double)> set;
    std::function<juce::String (double)> text;
};

// Preset propi de la portada (per als plugins que no en tenen al processador)
struct CardPreset
{
    Tr name;
    std::vector<std::pair<const char*, float>> values;   // id, valor real
    std::function<void()> extra;                         // ajustos que no són paràmetres
};

struct CardConfig
{
    juce::String name, hex;
    Palette pal;
    LiveStyle live = LiveStyle::volta;
    Tr subtitle {}, description {};
    CardKnob knobs[4];

    // presets del processador (programes del host)
    std::function<juce::StringArray (Lang)> presetNames;
    std::function<std::vector<std::pair<int, juce::String>> (Lang)> presetSections;      // opcional: títols dins del menú (índex on comença cada un)
    std::function<int()> getPreset;
    std::function<void (int)> setPreset;
    // o presets propis
    std::vector<CardPreset> presets;
    int defaultPreset = 0;

    // A/B propi del plugin (si no n'hi ha, la portada compara dos ajustos: A i B)
    std::function<void (bool)> setAB;
    std::function<bool()> getAB;
    Tr abTip { "Compara dos ajustos (A i B)", "Compara dos ajustes (A y B)", "Compare two settings (A and B)" };

    std::function<Lang()> getLang;
    std::function<void (Lang)> setLang;

    // dades per a l'element viu (tot opcional)
    std::function<float()> level;                   // 0..1
    std::function<int()> step;                      // pas actual (Traca)
    std::function<void (std::vector<float>&)> series;  // valors 0..1 (història)
    std::function<float()> marker;                  // línia de referència 0..1 (objectiu)

    // text viu sota la descripció (què passa ara)
    std::function<juce::String (Lang)> status;

    // botó d'acció opcional (ESCOLTA, APRÈN…)
    Tr actionLabel {};
    std::function<void()> onAction;
    std::function<bool()> actionOn;
    std::function<juce::String (Lang)> actionText;   // text viu del botó d'acció (si no n'hi ha, actionLabel)
    bool actionLamp = false;                         // el botó d'acció és un interruptor: contorn apagat, ple encès
    std::function<void (Lang, bool)> onTexts;        // avisa quan canvia l'idioma o s'obre/tanca «Més»

    // panell complet («Més»)
    std::function<std::unique_ptr<juce::Component>()> makeMore;
};

// ------------------------------------------------------------------ element viu
class LiveView : public juce::Component
{
public:
    LiveView (LiveStyle s, Palette p) : style (s), pal (p) { setInterceptsMouseClicks (false, false); }

    float markerPos = 0.8f;
    void update (float lvl, int stepNow, const std::vector<float>* ser)
    {
        level += (juce::jlimit (0.0f, 1.0f, lvl) - level) * 0.25f;
        phase += 0.035f + 0.08f * level;
        step = stepNow;
        if (ser != nullptr) series = *ser;
        if (style == LiveStyle::cor) pushTrail();
        rebuild();
        repaint();
    }

    void resized() override { rebuild(); }

    void paint (juce::Graphics& g) override
    {
        const auto ink = pal.ink, a1 = pal.accent, a2 = pal.accent2;
        const float w = juce::jmax (2.0f, (float) getWidth() * 0.0035f);
        switch (style)
        {
            case LiveStyle::cor:
            {
                // el passat s'esvaeix cap a l'esquerra
                const float xa = 8.0f, xb = (float) getWidth() * 0.55f;
                auto fade = [&] (juce::Colour c, float a) { return juce::ColourGradient (c.withAlpha (0.0f), xa, 0, c.withAlpha (a), xb, 0, false); };
                g.setGradientFill (fade (a1, 0.45f)); g.strokePath (p2, juce::PathStrokeType (1.0f));
                g.setGradientFill (fade (a1, 0.92f)); g.fillPath (p1);
                g.setGradientFill (fade (ink, 1.0f)); g.fillPath (hiStep);
                break;
            }
            case LiveStyle::morter:
            {
                const bool ali = markerPos > 0.5f;      // l'allioli omple el morter i tenyeix l'ona
                g.setColour (ali ? a1 : a2.withAlpha (0.9f)); g.strokePath (p2, juce::PathStrokeType (w * (ali ? 1.7f : 1.0f), juce::PathStrokeType::curved));
                g.setColour (ali ? a1 : a2.withAlpha (0.35f)); g.fillPath (hiStep);
                g.setColour (ink); g.strokePath (p1, juce::PathStrokeType (w * 1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                break;
            }
            case LiveStyle::volta:
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w * 1.15f));
                g.setColour (a2); g.strokePath (p2, juce::PathStrokeType (w * 1.1f));
                break;
            case LiveStyle::orella:
                g.setColour (a2.withAlpha (0.9f)); g.strokePath (p2, juce::PathStrokeType (w * 1.2f, juce::PathStrokeType::curved));
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w * 1.5f, juce::PathStrokeType::curved));
                break;
            case LiveStyle::abismo:
                g.setColour (a2); g.strokePath (p2, juce::PathStrokeType (w));
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w));
                break;
            case LiveStyle::genet:
                g.setColour (a2.withAlpha (0.85f)); g.strokePath (p2, juce::PathStrokeType (w * 0.9f));
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w * 1.5f, juce::PathStrokeType::curved));
                break;
            case LiveStyle::mirall:
                g.setColour (a2); g.strokePath (p2, juce::PathStrokeType (w * 1.3f, juce::PathStrokeType::curved));
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w * 1.3f, juce::PathStrokeType::curved));
                break;
            case LiveStyle::master:
                g.setColour (a2); g.strokePath (p2, juce::PathStrokeType (w * 0.9f));
                g.setColour (ink); g.strokePath (p1, juce::PathStrokeType (w * 1.2f));
                break;
            case LiveStyle::toque:
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w * 1.15f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                break;
            case LiveStyle::veu:
                g.setColour (a2); g.strokePath (p2, juce::PathStrokeType (w * 1.1f, juce::PathStrokeType::curved));
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w * 1.2f));
                break;
            case LiveStyle::traca:
                g.setColour (ink); g.strokePath (p1, juce::PathStrokeType (w * 1.4f));
                g.setColour (a2); g.strokePath (p2, juce::PathStrokeType (w * 0.8f));
                if (! hiStep.isEmpty()) { g.setColour (a2); g.strokePath (hiStep, juce::PathStrokeType (w * 2.4f)); }
                break;
            case LiveStyle::bacalla:
                g.setColour (a2); g.strokePath (p2, juce::PathStrokeType (w * 1.2f, juce::PathStrokeType::curved));
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w * 1.3f));
                break;
            case LiveStyle::paella:
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w * 1.2f));
                g.setColour (a2); g.fillPath (p2);
                break;
            case LiveStyle::blau:
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w * 1.1f));
                g.setColour (a2); g.strokePath (p2, juce::PathStrokeType (w * 1.1f, juce::PathStrokeType::curved));
                break;
            case LiveStyle::mascleta:
                g.setColour (ink.withAlpha (0.25f)); g.strokePath (p2, juce::PathStrokeType (w * 0.8f));
                g.setColour (a2); g.strokePath (hiStep, juce::PathStrokeType (w * 0.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w * 1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                break;
            case LiveStyle::pinca:
                g.setColour (ink.withAlpha (0.22f)); g.strokePath (p2, juce::PathStrokeType (w * 0.8f));
                g.setColour (a2); g.strokePath (hiStep, juce::PathStrokeType (w * 1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w * 1.6f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
                break;
            case LiveStyle::mocadors:
                g.setColour (ink.withAlpha (0.55f)); g.strokePath (p2, juce::PathStrokeType (w * 1.0f, juce::PathStrokeType::curved));
                g.setColour (a1.withAlpha (0.16f)); g.fillPath (p1);
                g.setColour (a1); g.strokePath (p1, juce::PathStrokeType (w * 1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                if (! hiStep.isEmpty()) { g.setColour (a2.withAlpha (0.25f)); g.fillPath (hiStep); g.setColour (a2); g.strokePath (hiStep, juce::PathStrokeType (w * 1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
                break;
        }
    }

private:
    LiveStyle style; Palette pal;
    float level = 0, phase = 0; int step = -1;
    std::vector<float> series;
    juce::Path p1, p2, hiStep;
    std::vector<std::array<float, 10>> trail; int trailCount = 0; float centre = 0, leadY = 0, partY[4] {}, lv0 = 0, lvP[4] {};

    // Cor: afegeix l'instant d'ara a la cua i desplaça la resta (sense reservar memòria un cop plena)
    void pushTrail()
    {
        constexpr int len = 180;
        if (series.size() < 15) return;
        const float note = series[0];
        if (note > 0) { if (centre <= 0) centre = note; centre += 0.03f * (note - centre); leadY += 0.45f * (note - centre - leadY); }
        else leadY += 0.06f * (0.0f - leadY);
        lv0 += 0.35f * (level - lv0);
        std::array<float, 10> t; t[0] = std::sqrt (juce::jlimit (0.0f, 1.0f, lv0)); t[1] = leadY;
        for (int v = 0; v < 4; ++v)
        {
            const size_t b = (size_t) (3 + v * 3); const bool on = series[b] > 0.5f;
            lvP[v] += 0.35f * (series[b + 1] - lvP[v]); partY[v] += 0.3f * (leadY + series[b + 2] - partY[v]);
            t[(size_t) (2 + v * 2)] = std::sqrt (juce::jlimit (0.0f, 1.0f, lvP[v])); t[(size_t) (3 + v * 2)] = on ? partY[v] : -1000.0f;
        }
        if (trail.empty()) { for (int v = 0; v < 4; ++v) if (t[(size_t) (3 + v * 2)] > -900) { partY[v] = series[(size_t) (5 + v * 3)]; t[(size_t) (3 + v * 2)] = partY[v]; } trail.assign ((size_t) len, t); }
        std::move (trail.begin() + 1, trail.end(), trail.begin()); trail.back() = t; ++trailCount;
    }

    static float noiseAt (int i) { const unsigned h = (unsigned) i * 2654435761u; return (float) ((h >> 8) & 0xffff) / 65535.0f; }

    void rebuild()
    {
        p1.clear(); p2.clear(); hiStep.clear();
        auto b = getLocalBounds().toFloat().reduced (8.0f, 10.0f);
        if (b.getWidth() < 20) return;
        const float W = b.getWidth(), H = b.getHeight(), x0 = b.getX(), y0 = b.getY(), cy = b.getCentreY();
        const float pi = juce::MathConstants<float>::pi;
        const float lv = 0.35f + 0.65f * level;
        switch (style)
        {
            case LiveStyle::cor:     // un fil que es torna corda: cada veu dibuixa la seva melodia al costat de la teva
            {
                // trail: una fila per instant { volum i alçada de la veu original, i de les 4 veus (alçada < -900 = apagada) }
                const int n = (int) trail.size(); if (n < 2) break;
                const float midY = y0 + H * 0.49f, px = H * 0.0185f, gent = series.size() > 1 ? series[1] : 0.3f, huma = series.size() > 2 ? series[2] : 0.4f;
                auto yOf = [&] (float semi) { return midY - juce::jlimit (-15.0f, 15.0f, semi) * px; };
                auto ribbon = [&] (juce::Path& out, int v, float minT, float maxT)
                {
                    int i = 0;
                    while (i < n)
                    {
                        if (trail[(size_t) i][(size_t) (v * 2 + 1)] < -900) { ++i; continue; }
                        int e = i; while (e + 1 < n && trail[(size_t) (e + 1)][(size_t) (v * 2 + 1)] > -900) ++e;
                        if (e > i)
                        {
                            auto at = [&] (int k, float sg) { const auto& t = trail[(size_t) k]; return juce::Point<float> (x0 + W * (float) k / (float) (n - 1), yOf (t[(size_t) (v * 2 + 1)]) + sg * 0.5f * (minT + (maxT - minT) * t[(size_t) (v * 2)])); };
                            out.startNewSubPath (at (i, -1));
                            for (int k = i + 1; k <= e; ++k) out.lineTo (at (k, -1));
                            for (int k = e; k >= i; --k) out.lineTo (at (k, 1));
                            out.closeSubPath();
                        }
                        i = e + 1;
                    }
                };
                for (int v = 1; v <= 4; ++v)
                {
                    ribbon (p1, v, 1.0f, H * 0.075f);
                    // les fibres: més gent, més fils al voltant; Humà els separa
                    const int fibres = juce::roundToInt (gent * 5.0f);
                    for (int f = 0; f < fibres; ++f)
                    {
                        bool pen = false; const float sg = (f & 1) ? 1.0f : -1.0f, rk = 1.0f + 0.5f * (float) (f / 2);
                        for (int k = 0; k < n; k += 2)
                        {
                            const auto& t = trail[(size_t) k]; if (t[(size_t) (v * 2 + 1)] < -900) { pen = false; continue; }
                            const float q = (float) (trailCount - n + k) * 0.05f, sway = std::sin (q * (0.9f + 0.17f * f) + v * 1.9f + f) * (0.6f + 2.2f * huma);
                            const float yy = yOf (t[(size_t) (v * 2 + 1)]) + sg * rk * (1.5f + H * 0.030f * t[(size_t) (v * 2)]) + sway, xx = x0 + W * (float) k / (float) (n - 1);
                            if (pen) p2.lineTo (xx, yy); else { p2.startNewSubPath (xx, yy); pen = true; }
                        }
                    }
                }
                ribbon (hiStep, 0, 1.4f, H * 0.10f);
                break;
            }
            case LiveStyle::morter:  // el morter, la mà que volta, l'allioli que puja i el baix
            {
                const float cx = x0 + W * 0.2f, top = y0 + H * 0.24f, rw = H * 0.40f, bh = H * 0.48f;
                p1.startNewSubPath (cx - rw, top); p1.cubicTo (cx - rw, top + bh * 0.8f, cx - rw * 0.5f, top + bh, cx, top + bh);
                p1.cubicTo (cx + rw * 0.5f, top + bh, cx + rw, top + bh * 0.8f, cx + rw, top);
                p1.startNewSubPath (cx - rw - 8, top); p1.lineTo (cx + rw + 8, top);
                const float a = phase * 1.6f, tipX = cx + std::cos (a) * rw * 0.45f, tipY = top + H * 0.08f + std::sin (a) * H * 0.05f;
                p1.startNewSubPath (tipX, tipY); p1.lineTo (cx + rw * 0.9f + std::cos (a) * rw * 0.2f, y0 - H * 0.02f);
                // el que hi ha dins: una mica de suc, o ple d'allioli que respira amb el baix
                const float fillY = markerPos > 0.5f ? top + bh * (0.06f - 0.10f * level) : top + bh * 0.62f;
                const float tf = juce::jlimit (0.0f, 1.0f, (fillY - top) / bh), hw = rw * std::sqrt (juce::jmax (0.0f, 1.0f - tf * tf)) * 0.93f;
                hiStep.startNewSubPath (cx - hw, fillY);
                hiStep.quadraticTo (cx, fillY - bh * 0.10f * (0.4f + level), cx + hw, fillY);
                hiStep.cubicTo (cx + hw * 0.96f, top + bh * 0.78f, cx + rw * 0.45f, top + bh * 0.95f, cx, top + bh * 0.95f);
                hiStep.cubicTo (cx - rw * 0.45f, top + bh * 0.95f, cx - hw * 0.96f, top + bh * 0.78f, cx - hw, fillY);
                hiStep.closeSubPath();
                const float sx = x0 + W * 0.42f, sw = W * 0.56f;
                for (int i = 0; i <= 160; ++i)
                {
                    const float t = i / 160.0f, x = sx + sw * t;
                    const float v = series.empty() ? 0.3f : juce::jlimit (0.0f, 1.0f, series[(size_t) ((i * ((int) series.size() - 1)) / 160)]);
                    const float y = y0 + H * 0.38f + std::sin (t * 2 * pi * 5.0f + phase * 2) * H * 0.36f * (0.05f + v);
                    if (i == 0) p2.startNewSubPath (x, y); else p2.lineTo (x, y);
                }
                break;
            }
            case LiveStyle::volta:   // cambra: arcs concèntrics i el plànol de la sala
            {
                const float cx = x0 + W * 0.17f, by = y0 + H * 0.92f, R = H * 0.82f;
                for (int i = 0; i < 6; ++i)
                {
                    const float r = R * (1.0f - i * 0.14f) * (1.0f + 0.015f * std::sin (phase * 2 - i));
                    p1.addCentredArc (cx, by, r, r, 0, -pi * 0.5f, pi * 0.5f, true);
                }
                p1.startNewSubPath (cx - R - 6, by); p1.lineTo (cx + R + 6, by);
                p2.startNewSubPath (x0 + W * 0.62f, y0 + H * 0.30f); p2.lineTo (x0 + W * 0.96f, y0 + H * 0.30f);
                p2.lineTo (x0 + W * 0.96f, by);
                p2.startNewSubPath (x0 + W * 0.86f, by); p2.lineTo (x0 + W * 0.86f, y0 + H * 0.52f); p2.lineTo (x0 + W * 0.96f, y0 + H * 0.52f);
                break;
            }
            case LiveStyle::orella:  // corba dels auriculars i corba corregida
            {
                for (int i = 0; i <= 160; ++i)
                {
                    const float t = i / 160.0f, x = x0 + W * t;
                    const float raw = std::sin (t * 9.0f + 0.6f) * 0.22f + std::sin (t * 23.0f) * 0.08f - 0.05f;
                    const float fixd = std::sin (t * 5.0f + phase * 0.6f) * 0.10f * lv;
                    if (i == 0) { p2.startNewSubPath (x, cy + raw * H); p1.startNewSubPath (x, cy + fixd * H); }
                    else { p2.lineTo (x, cy + raw * H); p1.lineTo (x, cy + fixd * H); }
                }
                break;
            }
            case LiveStyle::abismo:  // un pou de cercles i l'òrbita
            {
                const float cx = b.getCentreX(), R = H * 0.46f;
                for (int i = 0; i < 6; ++i)
                {
                    float f = std::fmod (i / 6.0f + phase * 0.05f, 1.0f);
                    const float r = R * (0.16f + 0.84f * f);
                    p1.addEllipse (cx - r, cy - r, 2 * r, 2 * r);
                }
                p2.addEllipse (x0 + W * 0.2f, cy - H * 0.08f, W * 0.6f, H * 0.16f);
                break;
            }
            case LiveStyle::genet:   // ona de la veu i la corba del rider
            {
                const int n = 110;
                for (int i = 0; i < n; ++i)
                {
                    const float x = x0 + W * (i + 0.5f) / n;
                    float a;
                    if (! series.empty()) a = series[(size_t) ((i * (int) series.size()) / n)];
                    else a = (0.25f + 0.75f * noiseAt (i + (int) (phase * 12))) * (0.55f + 0.45f * std::sin (i * 0.11f));
                    const float h = juce::jlimit (0.03f, 1.0f, a) * H * 0.38f * lv;
                    p2.startNewSubPath (x, cy + H * 0.08f - h); p2.lineTo (x, cy + H * 0.08f + h);
                }
                for (int i = 0; i <= 120; ++i)
                {
                    const float t = i / 120.0f, x = x0 + W * t, y = y0 + H * 0.16f + std::sin (t * 4.0f + phase * 0.4f) * H * 0.07f;
                    if (i == 0) p1.startNewSubPath (x, y); else p1.lineTo (x, y);
                }
                break;
            }
            case LiveStyle::mirall:  // la mescla i la referència, entrellaçades
            {
                for (int i = 0; i <= 160; ++i)
                {
                    const float t = i / 160.0f, x = x0 + W * t;
                    const float ya = cy + std::sin (t * 2 * pi * 2.0f + phase) * H * 0.3f;
                    const float yb = cy - std::sin (t * 2 * pi * 2.0f + phase) * H * 0.3f * lv;
                    if (i == 0) { p1.startNewSubPath (x, ya); p2.startNewSubPath (x, yb); }
                    else { p1.lineTo (x, ya); p2.lineTo (x, yb); }
                }
                break;
            }
            case LiveStyle::master:  // loudness al llarg del tema i la línia de l'objectiu
            {
                const int n = 64;
                for (int i = 0; i < n; ++i)
                {
                    float a;
                    if (! series.empty()) a = series[(size_t) ((i * (int) series.size()) / n)];
                    else a = 0.45f + 0.4f * noiseAt (i * 7 + (int) (phase * 3)) * lv;
                    const float x = x0 + W * (i + 0.5f) / n, top = y0 + H * (1.0f - juce::jlimit (0.04f, 0.95f, a));
                    p2.startNewSubPath (x, y0 + H); p2.lineTo (x, top);
                }
                p1.startNewSubPath (x0, y0 + H * (1.0f - markerPos)); p1.lineTo (x0 + W, y0 + H * (1.0f - markerPos));
                break;
            }
            case LiveStyle::toque:   // el rasgueo: cops inclinats
            {
                const int n = 34;
                for (int i = 0; i < n; ++i)
                {
                    const float x = x0 + W * (i + 0.5f) / n;
                    const float a = 0.35f + 0.65f * noiseAt (i * 3 + (int) (phase * 6)) * lv;
                    const float h = H * 0.92f * a;
                    p1.startNewSubPath (x - H * 0.05f, cy + h * 0.5f); p1.lineTo (x + H * 0.05f, cy - h * 0.5f);
                }
                break;
            }
            case LiveStyle::veu:     // la veu i els punts on actua la cadena
            {
                for (int i = 0; i <= 200; ++i)
                {
                    const float t = i / 200.0f, x = x0 + W * t;
                    const float env = std::sin (t * pi) * (0.5f + 0.5f * lv);
                    const float y = cy + std::sin (t * 2 * pi * 7.0f + phase * 2) * H * 0.38f * env;
                    if (i == 0) p2.startNewSubPath (x, y); else p2.lineTo (x, y);
                }
                p1.startNewSubPath (x0, cy); p1.lineTo (x0 + W, cy);
                for (int k = 0; k < 6; ++k)
                {
                    const float x = x0 + W * (0.04f + k * 0.184f), r = H * 0.07f;
                    p1.addEllipse (x - r, cy - r, 2 * r, 2 * r);
                }
                break;
            }
            case LiveStyle::traca:   // la frase: guions de notes i la regla de passos
            {
                const int steps = 16;
                const float cw = W / steps;
                for (int s = 0; s < steps; ++s)
                {
                    const float n = noiseAt (s * 5 + 3);
                    if (n < 0.28f) continue;
                    const float y = y0 + H * (0.12f + 0.62f * noiseAt (s * 11 + 1));
                    const float len = cw * (n > 0.8f ? 1.5f : 0.6f);
                    p1.startNewSubPath (x0 + s * cw + 3, y); p1.lineTo (x0 + s * cw + 3 + len, y);
                    if (s == ((step % steps) + steps) % steps && step >= 0)
                    { hiStep.startNewSubPath (x0 + s * cw + 3, y); hiStep.lineTo (x0 + s * cw + 3 + len, y); }
                }
                for (int s = 0; s <= steps * 2; ++s)
                {
                    const float x = x0 + W * s / (steps * 2.0f);
                    p2.startNewSubPath (x, y0 + H * 0.92f); p2.lineTo (x, y0 + H * (s % 4 == 0 ? 0.84f : 0.88f));
                }
                break;
            }
            case LiveStyle::bacalla: // dent de serra i l'LFO de l'àcid
            {
                const int teeth = 7;
                for (int k = 0; k <= teeth; ++k)
                {
                    const float xa = x0 + W * k / (float) teeth;
                    const float top = y0 + H * (0.1f + 0.08f * std::sin (phase + k));
                    if (k == 0) p1.startNewSubPath (xa, y0 + H * 0.9f); else p1.lineTo (xa, top), p1.lineTo (xa, y0 + H * 0.9f);
                    if (k < teeth) p1.lineTo (x0 + W * (k + 1) / (float) teeth, top);
                }
                p1.clear();
                for (int k = 0; k < teeth; ++k)
                {
                    const float xa = x0 + W * k / (float) teeth, xb = x0 + W * (k + 1) / (float) teeth;
                    const float top = y0 + H * (0.12f + 0.06f * std::sin (phase * 1.5f + k)) * (1.5f - lv * 0.5f);
                    if (k == 0) p1.startNewSubPath (xa, y0 + H * 0.9f);
                    p1.lineTo (xb, top); p1.lineTo (xb, y0 + H * 0.9f);
                }
                for (int i = 0; i <= 160; ++i)
                {
                    const float t = i / 160.0f, x = x0 + W * t, y = cy + std::sin (t * 2 * pi * 1.4f + phase * 0.7f) * H * 0.3f;
                    if (i == 0) p2.startNewSubPath (x, y); else p2.lineTo (x, y);
                }
                break;
            }
            case LiveStyle::paella:  // la paella, l'arròs i el mànec
            {
                const float cx = b.getCentreX() - W * 0.04f, R = H * 0.46f;
                p1.addEllipse (cx - R, cy - R, 2 * R, 2 * R);
                const float r2 = R * 0.84f;
                p1.addEllipse (cx - r2, cy - r2, 2 * r2, 2 * r2);
                p1.startNewSubPath (cx + R, cy); p1.lineTo (cx + R + W * 0.2f, cy);
                for (int i = 0; i < 70; ++i)
                {
                    const float ang = noiseAt (i) * 2 * pi + phase * 0.15f;
                    const float rr = std::sqrt (noiseAt (i + 99)) * r2 * 0.88f;
                    const float gx = cx + std::cos (ang) * rr, gy = cy + std::sin (ang) * rr;
                    const float o = noiseAt (i + 7) * pi;
                    juce::Path gr; gr.addEllipse (-2.6f, -1.1f, 5.2f, 2.2f);
                    gr.applyTransform (juce::AffineTransform::rotation (o).translated (gx, gy));
                    p2.addPath (gr);
                }
                break;
            }
            case LiveStyle::mascleta: // la tira de petards: cada pas que explota fa una estrella
            {
                const int steps = 16;
                const float cw = W / steps, baseY = y0 + H * 0.92f;
                p2.startNewSubPath (x0, baseY); p2.lineTo (x0 + W, baseY);
                for (int s = 0; s < steps; ++s)
                {
                    const float cx = x0 + cw * (s + 0.5f);
                    p2.startNewSubPath (cx, baseY); p2.lineTo (cx, baseY - H * 0.06f);
                    int ev = series.empty() ? (noiseAt (s * 13 + (int) (phase * 0.6f)) > 0.6f ? 3 : 0)
                                            : juce::roundToInt (series[(size_t) (s % (int) series.size())] * 3.0f);
                    if (ev == 0) continue;
                    const bool now = (s == step);
                    const float cy2 = y0 + H * (0.25f + 0.35f * noiseAt (s * 7 + 2));
                    const float R = juce::jmin (cw * 0.55f, H * 0.26f) * (ev == 3 ? 1.0f : ev == 2 ? 0.75f : 0.5f) * (now ? 1.0f + 0.35f * level : 0.85f);
                    auto& path = now ? hiStep : p1;
                    const int rays = ev == 3 ? 10 : ev == 2 ? 7 : 5;
                    for (int k = 0; k < rays; ++k)
                    {
                        const float a = k * 2.0f * pi / rays + 0.3f * s;
                        path.startNewSubPath (cx + std::cos (a) * R * 0.3f, cy2 + std::sin (a) * R * 0.3f);
                        path.lineTo (cx + std::cos (a) * R, cy2 + std::sin (a) * R);
                    }
                    // la metxa que puja fins a l'esclat
                    p2.startNewSubPath (cx, baseY - H * 0.06f); p2.lineTo (cx, cy2 + R * 0.35f);
                }
                break;
            }
            case LiveStyle::pinca:   // la pinça que s'estreny amb la reducció, i la història de la reducció
            {
                // level = reducció actual (0..1); series = història (0..1)
                const float gr = juce::jlimit (0.0f, 1.0f, level);
                const float px = x0 + W * 0.22f, py = cy;               // pivot (la molla)
                const float L = juce::jmin (W * 0.2f, H * 0.9f);
                const float jawOpen = H * (0.30f * (1.0f - gr) + 0.015f), tailOpen = H * (0.10f + 0.16f * gr);
                for (int sgn = -1; sgn <= 1; sgn += 2)
                {
                    const float jx = px + L, jy = py + sgn * jawOpen;
                    const float tx = px - L * 0.6f, ty = py - sgn * tailOpen * -1.0f;
                    p1.startNewSubPath (tx, ty); p1.lineTo (px, py + sgn * H * 0.05f); p1.lineTo (jx, jy);
                    p1.startNewSubPath (jx, jy); p1.lineTo (jx - L * 0.14f, jy - sgn * H * 0.035f);
                }
                // la molla
                const float rs = H * 0.07f;
                p1.addEllipse (px - rs, py - rs, 2 * rs, 2 * rs);
                // la corda on penja
                p2.startNewSubPath (x0, y0 + H * 0.08f); p2.lineTo (x0 + W * 0.45f, y0 + H * 0.08f);
                p2.startNewSubPath (px + L * 0.6f, y0 + H * 0.08f); p2.lineTo (px + L * 0.6f, py - H * 0.06f);
                // història de la reducció (cap avall = més pinça)
                const float hx = x0 + W * 0.50f, hw = W * 0.48f, top = y0 + H * 0.12f, bot = y0 + H * 0.92f;
                p2.startNewSubPath (hx, top); p2.lineTo (hx + hw, top);
                for (int k = 1; k <= 3; ++k) { const float yy = top + (bot - top) * k / 4.0f; p2.startNewSubPath (hx, yy); p2.lineTo (hx + hw, yy); }
                const int n = series.empty() ? 64 : (int) series.size();
                for (int i = 0; i < n; ++i)
                {
                    const float v = series.empty() ? 0.25f + 0.2f * std::sin (i * 0.3f + phase) : juce::jlimit (0.0f, 1.0f, series[(size_t) i]);
                    const float xx = hx + hw * i / (float) juce::jmax (1, n - 1), yy = top + (bot - top) * v;
                    if (i == 0) hiStep.startNewSubPath (xx, yy); else hiStep.lineTo (xx, yy);
                }
                break;
            }
            case LiveStyle::mocadors: // la corda i quatre mocadors, cada un una banda
            {
                const float ropeY = y0 + H * 0.12f;
                auto rope = [&] (float x) { const float t = (x - x0) / W; return ropeY + H * 0.10f * 4.0f * t * (1.0f - t); };
                for (int i = 0; i <= 80; ++i) { const float x = x0 + W * i / 80.0f; if (i == 0) p2.startNewSubPath (x, rope (x)); else p2.lineTo (x, rope (x)); }
                const int nb = 4; const float slot = W / nb, mw = slot * 0.66f;
                for (int b2 = 0; b2 < nb; ++b2)
                {
                    const float lvB = series.size() >= (size_t) nb ? juce::jlimit (0.0f, 1.0f, series[(size_t) b2]) : 0.5f + 0.3f * std::sin (phase + b2);
                    const float cx = x0 + slot * (b2 + 0.5f), lx = cx - mw * 0.5f, rx = cx + mw * 0.5f;
                    const float yl = rope (lx), yr = rope (rx);
                    const float len = H * (0.30f + 0.50f * lvB);
                    const float sway = std::sin (phase * 1.3f + b2 * 1.7f) * mw * 0.08f * (0.4f + lvB);
                    juce::Path m;
                    m.startNewSubPath (lx, yl); m.lineTo (rx, yr);
                    m.quadraticTo (rx + sway * 0.5f, yr + len * 0.55f, rx + sway, yr + len * 0.9f);
                    // la vora de baix fa ones
                    const float bx0 = rx + sway, bx1 = lx + sway, by = yr + len * 0.9f;
                    for (int k = 1; k <= 6; ++k)
                    {
                        const float t = k / 6.0f, xx = bx0 + (bx1 - bx0) * t;
                        const float yy = by + std::sin (t * juce::MathConstants<float>::pi * 3 + phase * 2 + b2) * H * 0.025f + (k == 3 ? H * 0.04f : 0);
                        m.lineTo (xx, yy);
                    }
                    m.quadraticTo (lx + sway * 0.5f, yl + len * 0.55f, lx, yl);
                    m.closeSubPath();
                    // pinces petites a la corda
                    p2.startNewSubPath (lx + mw * 0.1f, yl - H * 0.03f); p2.lineTo (lx + mw * 0.1f, yl + H * 0.04f);
                    p2.startNewSubPath (rx - mw * 0.1f, yr - H * 0.03f); p2.lineTo (rx - mw * 0.1f, yr + H * 0.04f);
                    (b2 == step ? hiStep : p1).addPath (m);
                }
                break;
            }
            case LiveStyle::blau:    // la cadena de pedals i la guitarra que hi passa
            {
                const float s = juce::jmin (H * 0.52f, W / 6.2f), gap = s * 0.13f;
                const float total = 5 * s + 4 * gap, sx = x0 + W * 0.05f;
                juce::ignoreUnused (total);
                for (int k = 0; k < 5; ++k)
                    p1.addRectangle (sx + k * (s + gap), y0 + H * 0.06f, s, s);
                for (int i = 0; i <= 160; ++i)
                {
                    const float t = i / 160.0f, x = x0 + W * t;
                    const float y = y0 + H * 0.86f + std::sin (t * 2 * pi * 3.0f + phase) * H * 0.06f * lv;
                    if (i == 0) p2.startNewSubPath (x, y); else p2.lineTo (x, y);
                }
                p1.startNewSubPath (sx + 5 * (s + gap) - gap, y0 + H * 0.06f + s * 0.5f); p1.lineTo (x0 + W, y0 + H * 0.06f + s * 0.5f);
                break;
            }
        }
    }
};

// ------------------------------------------------------------------ editor de targeta
class CardEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int kW = 920, kH = 680;

    CardEditor (juce::AudioProcessor& p, juce::AudioProcessorValueTreeState* state, CardConfig c)
        : AudioProcessorEditor (p), apvts (state), cfg (std::move (c)), look (cfg.pal), live (cfg.live, cfg.pal)
    {
        setLookAndFeel (&look);
        addAndMakeVisible (live);

        presetBox.getProperties().set ("big", true);
        presetBox.onChange = [this] { choosePreset (presetBox.getSelectedId() - 1); };
        addAndMakeVisible (presetBox);

        abBtn.setButtonText ("A/B");
        abBtn.setClickingTogglesState (true);
        abBtn.getProperties().set ("solid", true);
        abBtn.onClick = [this] { toggleAB(); };
        addAndMakeVisible (abBtn);

        for (int i = 0; i < 3; ++i)
        {
            langBtn[i].setButtonText (i == 0 ? "CA" : i == 1 ? "ES" : "EN");
            langBtn[i].getProperties().set ("flat", true);
            langBtn[i].onClick = [this, i] { if (cfg.setLang) cfg.setLang ((Lang) i); refreshTexts(); };
            addAndMakeVisible (langBtn[i]);
        }

        for (int i = 0; i < 4; ++i) setupKnob (i);

        moreBtn.getProperties().set ("flat", true);
        moreBtn.setComponentID ("more");
        moreBtn.onClick = [this] { setMore (! moreOpen); };
        addAndMakeVisible (moreBtn);

        if (cfg.onAction)
        {
            actionBtn.getProperties().set (cfg.actionLamp ? "lamp" : "solid", true);
            actionBtn.onClick = [this] { if (cfg.onAction) cfg.onAction(); };
            addAndMakeVisible (actionBtn);
        }

        if (! cfg.presetNames && ! cfg.presets.empty() && apvts != nullptr)
            if (! apvts->state.hasProperty ("cardPreset")) apvts->state.setProperty ("cardPreset", -1, nullptr);

        refreshTexts();
        setSize (kW, kH);
        startTimerHz (30);
        built = true;      // abans d'això, la classe filla encara no existeix
    }

    ~CardEditor() override
    {
        stopTimer();
        more.reset();
        attachments.clear();
        setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override
    {
        const auto L = lang();
        card::Bands bd { header, liveBand, descBand, footBand };
        if (moreOpen)
        {
            g.fillAll (cfg.pal.bg);
            g.setColour (cfg.pal.line.withAlpha (cfg.pal.dark ? 1.0f : 0.5f));
            g.fillRect (footBand.getX(), footBand.getY(), footBand.getWidth(), 1);
            auto f = footBand.reduced (40, 0);
            g.setColour (cfg.pal.ink.withAlpha (0.8f));
            g.setFont (ui (14.0f, true).withExtraKerningFactor (0.2f));
            g.drawText (upper (cfg.name) + juce::String::fromUTF8 ("  ·  CHAMPINAUDIO"), f, juce::Justification::centredLeft, false);
            g.drawText (cfg.hex.toUpperCase(), f, juce::Justification::centredRight, false);
            return;
        }
        card::paint (g, bd, cfg.pal, cfg.name, tr (cfg.subtitle, L), cfg.hex);
        juce::Button* lb[] = { &langBtn[0], &langBtn[1], &langBtn[2] };
        card::paintLangDots (g, lb, 3, cfg.pal);

        g.setColour (cfg.pal.ink);
        g.setFont (ui (18.5f));
        auto d = descArea;
        if (statusText.isNotEmpty())
        {
            g.drawFittedText (tr (cfg.description, L), d.removeFromTop (d.getHeight() * 2 / 3), juce::Justification::centredLeft, 2);
            g.setColour (cfg.pal.ink.withAlpha (0.62f)); g.setFont (ui (14.5f));
            g.drawFittedText (statusText, d, juce::Justification::centredLeft, 1);
        }
        else
            g.drawFittedText (tr (cfg.description, L), d, juce::Justification::centredLeft, 2);
    }

    void resized() override
    {
        const int px = 40;
        auto b = getLocalBounds();
        header = b.removeFromTop (190);
        footBand = b.removeFromBottom (50);
        liveBand = b.removeFromTop (200);
        descBand = b;

        auto lr = juce::Rectangle<int> (getWidth() - px - 156, 40, 156, 30);
        for (int i = 0; i < 3; ++i) langBtn[i].setBounds (lr.removeFromLeft (52));
        auto pr = juce::Rectangle<int> (px, 134, getWidth() - 2 * px, 46);
        abBtn.setBounds (pr.removeFromRight (78)); pr.removeFromRight (14);
        presetBox.setBounds (pr);
        moreBtn.setBounds (footBand.withSizeKeepingCentre (130, 30));
        live.setBounds (liveBand.reduced (px - 8, 8));

        auto d = descBand.reduced (px, 0);
        d.removeFromTop (14);
        auto row = d.removeFromTop (62);
        if (cfg.onAction) { actionBtn.setBounds (row.removeFromRight (190).withSizeKeepingCentre (190, 44)); row.removeFromRight (18); }
        descArea = row;
        d.removeFromTop (6); d.removeFromBottom (10);
        const int kw = d.getWidth() / 4;
        for (int i = 0; i < 4; ++i)
        {
            auto cell = d.removeFromLeft (kw);
            auto lab = cell.removeFromBottom (30);
            const int s = juce::jmin (cell.getWidth(), cell.getHeight(), 112);
            knob[i].setBounds (cell.withSizeKeepingCentre (s, s));
            label[i].setBounds (lab);
        }
        layoutMore();
    }

private:
    juce::AudioProcessorValueTreeState* apvts;
    CardConfig cfg;
    CardLook look;
    LiveView live;
    juce::ComboBox presetBox;
    juce::TextButton abBtn, moreBtn, actionBtn, langBtn[3];
    juce::Slider knob[4];
    juce::Label label[4];
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    juce::TooltipWindow tips { this, 600 };
    std::unique_ptr<juce::Component> more;
    bool moreOpen = false, built = false;
    juce::Rectangle<int> header, liveBand, descBand, footBand, descArea;
    juce::String statusText;
    Lang shownLang = (Lang) -1;
    int shownPreset = -2;
    std::vector<float> seriesBuf;

    // A/B propi: dos ajustos
    bool abSideB = false;
    std::vector<float> abSlot[2];
    std::vector<double> abCustom[2];

    Lang lang() const { return cfg.getLang ? cfg.getLang() : Lang::ca; }
    static juce::String upper (const juce::String& t)
    {
        auto u = t.toUpperCase();
        const char* lo[] = { "à", "è", "é", "í", "ï", "ò", "ó", "ú", "ü", "ç" }; const char* up[] = { "À", "È", "É", "Í", "Ï", "Ò", "Ó", "Ú", "Ü", "Ç" };
        for (int i = 0; i < 10; ++i) u = u.replace (juce::String::fromUTF8 (lo[i]), juce::String::fromUTF8 (up[i]));
        return u;
    }

    void setupKnob (int i)
    {
        auto& k = knob[i]; auto& kc = cfg.knobs[i];
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k.setPopupDisplayEnabled (true, true, this);
        k.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        addAndMakeVisible (k);
        label[i].setJustificationType (juce::Justification::centred);
        label[i].setFont (ui (19.0f));
        label[i].setColour (juce::Label::textColourId, cfg.pal.ink);
        label[i].setInterceptsMouseClicks (false, false);
        addAndMakeVisible (label[i]);

        if (kc.id != nullptr && apvts != nullptr && apvts->getParameter (kc.id) != nullptr)
        {
            attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (*apvts, kc.id, k));
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (apvts->getParameter (kc.id)))
                k.setDoubleClickReturnValue (true, rp->convertFrom0to1 (rp->getDefaultValue()));
        }
        else if (kc.get)
        {
            k.setRange (kc.lo, kc.hi, kc.step);
            k.setValue (kc.get(), juce::dontSendNotification);
            k.setDoubleClickReturnValue (true, kc.def);
            if (kc.text) k.textFromValueFunction = kc.text;
            k.onValueChange = [this, i] { if (cfg.knobs[i].set) cfg.knobs[i].set (knob[i].getValue()); };
        }
        else
            k.setEnabled (false);
    }

    // ---------------------------------------------------------------- presets
    juce::StringArray presetList (Lang L) const
    {
        if (cfg.presetNames) return cfg.presetNames (L);
        juce::StringArray s;
        for (auto& p : cfg.presets) s.add (tr (p.name, L));
        return s;
    }
    int currentPreset() const
    {
        if (cfg.getPreset) return cfg.getPreset();
        if (apvts == nullptr) return -1;
        const int stored = (int) apvts->state.getProperty ("cardPreset", -1);
        if (stored >= 0) return stored;
        // cap preset triat: si els valors actuals coincideixen amb algun, mostra'l
        for (int i = 0; i < (int) cfg.presets.size(); ++i)
        {
            bool same = ! cfg.presets[(size_t) i].values.empty();
            for (auto& [id, v] : cfg.presets[(size_t) i].values)
                if (auto* raw = apvts->getRawParameterValue (id)) { if (std::abs (raw->load() - v) > 0.01f * (1.0f + std::abs (v))) { same = false; break; } }
            if (same) return i;
        }
        return -1;
    }
    void choosePreset (int i)
    {
        if (i < 0) return;
        if (cfg.setPreset) cfg.setPreset (i);
        else if (i < (int) cfg.presets.size() && apvts != nullptr)
        {
            for (auto& [id, v] : cfg.presets[(size_t) i].values)
                if (auto* prm = apvts->getParameter (id))
                {
                    prm->beginChangeGesture();
                    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
                    prm->endChangeGesture();
                }
            if (cfg.presets[(size_t) i].extra) cfg.presets[(size_t) i].extra();
            apvts->state.setProperty ("cardPreset", i, nullptr);
        }
        shownPreset = currentPreset();
    }

    // ---------------------------------------------------------------- A/B
    void captureSlot (int s)
    {
        abSlot[s].clear(); abCustom[s].clear();
        for (auto* prm : getAudioProcessor()->getParameters()) abSlot[s].push_back (prm->getValue());
        for (auto& kc : cfg.knobs) abCustom[s].push_back (kc.get ? kc.get() : 0.0);
    }
    void restoreSlot (int s)
    {
        auto& ps = getAudioProcessor()->getParameters();
        for (int i = 0; i < ps.size() && i < (int) abSlot[s].size(); ++i)
            if (std::abs (ps[i]->getValue() - abSlot[s][(size_t) i]) > 1.0e-6f)
            {
                ps[i]->beginChangeGesture(); ps[i]->setValueNotifyingHost (abSlot[s][(size_t) i]); ps[i]->endChangeGesture();
            }
        for (int i = 0; i < 4 && i < (int) abCustom[s].size(); ++i)
            if (cfg.knobs[i].set && ! cfg.knobs[i].id) cfg.knobs[i].set (abCustom[s][(size_t) i]);
    }
    void toggleAB()
    {
        if (cfg.setAB) { cfg.setAB (abBtn.getToggleState()); return; }
        const int from = abSideB ? 1 : 0, to = 1 - from;
        captureSlot (from);
        if (abSlot[to].empty()) captureSlot (to);
        else restoreSlot (to);
        abSideB = to == 1;
        abBtn.setButtonText (abSideB ? "B" : "A");
    }

    // ---------------------------------------------------------------- textos
    void refreshTexts()
    {
        const auto L = lang();
        shownLang = L;
        for (int i = 0; i < 3; ++i) langBtn[i].setToggleState (i == (int) L, juce::dontSendNotification);
        for (int i = 0; i < 4; ++i) label[i].setText (tr (cfg.knobs[i].label, L), juce::dontSendNotification);
        presetBox.clear (juce::dontSendNotification);
        auto names = presetList (L);
        const auto heads = cfg.presetSections ? cfg.presetSections (L) : std::vector<std::pair<int, juce::String>>();
        for (int i = 0; i < names.size(); ++i) { for (auto& h : heads) if (h.first == i) presetBox.addSectionHeading (h.second); presetBox.addItem (names[i], i + 1); }
        shownPreset = currentPreset();
        if (shownPreset >= 0) presetBox.setSelectedId (shownPreset + 1, juce::dontSendNotification);
        else presetBox.setText (L == Lang::ca ? juce::String::fromUTF8 ("Tria un preset") : L == Lang::es ? "Elige un preset" : "Choose a preset", juce::dontSendNotification);
        if (cfg.setAB) abBtn.setButtonText ("A/B");
        else abBtn.setButtonText (abSlot[1].empty() && ! abSideB ? "A/B" : (abSideB ? "B" : "A"));
        abBtn.setTooltip (tr (cfg.abTip, L));
        moreBtn.setButtonText (juce::String::fromUTF8 (moreOpen ? (L == Lang::ca ? "Tanca ▴" : L == Lang::es ? "Cerrar ▴" : "Close ▴")
                                                                 : (L == Lang::ca ? "Més ▾" : L == Lang::es ? "Más ▾" : "More ▾")));
        if (cfg.onAction) actionBtn.setButtonText (tr (cfg.actionLabel, L));
        if (built && cfg.onTexts) cfg.onTexts (L, moreOpen);
        repaint();
    }

    // ---------------------------------------------------------------- «Més»
    void setMore (bool open)
    {
        moreOpen = open;
        if (open && more == nullptr && cfg.makeMore)
        {
            more = cfg.makeMore();
            if (more != nullptr) addAndMakeVisible (*more);
        }
        else if (! open && more != nullptr)
        {
            removeChildComponent (more.get());
            more.reset();
        }
        for (juce::Component* c : { (juce::Component*) &live, (juce::Component*) &presetBox, (juce::Component*) &abBtn, (juce::Component*) &actionBtn,
                                    (juce::Component*) &langBtn[0], (juce::Component*) &langBtn[1], (juce::Component*) &langBtn[2] })
            c->setVisible (! open && (c != &actionBtn || cfg.onAction != nullptr));
        for (int i = 0; i < 4; ++i) { knob[i].setVisible (! open); label[i].setVisible (! open); }
        layoutMore();
        refreshTexts();
        if (! open) { shownLang = (Lang) -1; shownPreset = -2; }
    }
    void layoutMore()
    {
        if (more == nullptr) return;
        const int nw = juce::jmax (1, more->getWidth()), nh = juce::jmax (1, more->getHeight());
        auto area = getLocalBounds().withTrimmedBottom (footBand.getHeight() > 0 ? footBand.getHeight() : 50);
        const float s = juce::jmin (1.0f, area.getWidth() / (float) nw, area.getHeight() / (float) nh);
        const float ox = area.getX() + (area.getWidth() - nw * s) * 0.5f, oy = area.getY() + (area.getHeight() - nh * s) * 0.5f;
        more->setTransform (juce::AffineTransform::scale (s).translated (ox, oy));
        more->toBack();
    }

    void timerCallback() override
    {
        const auto L = lang();
        if (L != shownLang) refreshTexts();
        if (! moreOpen && currentPreset() != shownPreset)
        {
            shownPreset = currentPreset();
            if (shownPreset >= 0) presetBox.setSelectedId (shownPreset + 1, juce::dontSendNotification);
        }
        if (cfg.getAB && abBtn.getToggleState() != cfg.getAB()) abBtn.setToggleState (cfg.getAB(), juce::dontSendNotification);
        for (int i = 0; i < 4; ++i)
            if (cfg.knobs[i].get && cfg.knobs[i].id == nullptr && ! knob[i].isMouseButtonDown())
                if (std::abs (knob[i].getValue() - cfg.knobs[i].get()) > 1.0e-6) knob[i].setValue (cfg.knobs[i].get(), juce::dontSendNotification);
        if (moreOpen) return;
        if (cfg.series) { seriesBuf.clear(); cfg.series (seriesBuf); }
        if (cfg.marker) live.markerPos = juce::jlimit (0.05f, 0.95f, cfg.marker());
        live.update (cfg.level ? cfg.level() : 0.0f, cfg.step ? cfg.step() : -1, cfg.series ? &seriesBuf : nullptr);
        if (cfg.actionOn) actionBtn.setToggleState (cfg.actionOn(), juce::dontSendNotification);
        if (cfg.actionText) { const auto t = cfg.actionText (L); if (actionBtn.getButtonText() != t) actionBtn.setButtonText (t); }
        if (cfg.status)
        {
            auto s = cfg.status (L);
            if (s != statusText) { statusText = s; repaint (descBand); }
        }
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CardEditor)
};
} // namespace champin
