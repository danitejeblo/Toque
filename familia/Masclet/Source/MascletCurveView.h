// ChampinAudio Masclet — l'element viu: el fum (l'ona del so) i les tres corbes que es dibuixen a sobre
#pragma once
#include "../../ChampinShared/ChampinCard.h"
#include "PluginProcessor.h"

// Cada corba té el color del seu knob: foc, metxa, bombeta i fum
inline const juce::Colour kMascletCol[4] { juce::Colour (0xffff6a1a), juce::Colour (0xffffb020), juce::Colour (0xffffe9a8), juce::Colour (0xffa9aeb8) };

class MascletCurveView : public juce::Component, public juce::TooltipClient
{
public:
    std::function<void (int)> onCurve;                                         // ha canviat la corba activa
    juce::String getTooltip() override
    {
        static const champin::Tr h[] { { "Foc: el to al llarg del temps. Arrossega els punts; doble clic en posa o en treu; amb \xe2\x87\xa7 s'enganxa a la nota", "Fuego: el tono a lo largo del tiempo. Arrastra los puntos; doble clic pone o quita; con \xe2\x87\xa7 se pega a la nota", "Fire: pitch over time. Drag points; double-click adds or removes; \xe2\x87\xa7 snaps to notes" },
            { "Metxa: el volum al llarg del temps. Arrossega els punts o corba la l\xc3\xadnia; doble clic en posa o en treu", "Mecha: el volumen a lo largo del tiempo. Arrastra los puntos o curva la l\xc3\xadnea; doble clic pone o quita", "Fuse: volume over time. Drag points or bend the line; double-click adds or removes" },
            { "Bombeta: la forma del cop inicial. Arrossega els punts o corba la l\xc3\xadnia; doble clic en posa o en treu", "Bombeta: la forma del golpe inicial. Arrastra los puntos o curva la l\xc3\xadnea; doble clic pone o quita", "Bang: the shape of the initial hit. Drag points or bend the line; double-click adds or removes" } };
        return champin::tr (h[curve], lang);
    }
    MascletCurveView (MascletProcessor& pr, champin::Palette pa) : proc (pr), pal (pa)
    { preview.resize (48000 * 4 + 64); previewR.resize (preview.size()); big = champin::serif (58.0f); small = champin::ui (13.5f); mid = champin::ui (15.0f, true); }

    void setVoice (int v) { voice = v; sel = hover = -1; dirty = true; pull(); repaint(); }
    void setCurve (int c) { curve = c; sel = hover = -1; pull(); repaint(); }
    int getCurve() const { return curve; }
    void setLang (champin::Lang l) { lang = l; repaint(); }

    void tick()
    {
        const auto p = proc.readVoice (voice); const int ver = proc.curveVersion.load();
        if (ver != seenVer || std::memcmp (&p, &seen, sizeof (p)) != 0) { seenVer = ver; seen = p; if (drag == None) pull(); dirty = true; }
        if (dirty) { dirty = false; renderPreview(); rebuild(); repaint(); }
        const float h = proc.engine.uiHit[(size_t) voice].exchange (0.0f);
        if (h > 0) { burst (h); flash = h; playMs = 0; lastTime = juce::Time::getMillisecondCounterHiRes(); }
        if (flash > 0) { const double now = juce::Time::getMillisecondCounterHiRes(); playMs += (float) (now - lastTime); lastTime = now; flash = juce::jmax (0.0f, flash - 0.045f); repaint(); }
        for (auto& s : sparks) if (s.life > 0) { s.x += s.vx; s.y += s.vy; s.vy += 0.22f; s.vx *= 0.97f; s.life -= 0.035f; }
    }

    void resized() override { rebuild(); }

    void paint (juce::Graphics& g) override
    {
        const auto r = area();
        g.setFont (small);
        for (float ms : { 1.0f, 3.0f, 10.0f, 30.0f, 100.0f, 300.0f, 1000.0f, 3000.0f })
        {
            if (ms >= span() * 0.93f) break;
            const float x = r.getX() + r.getWidth() * std::sqrt (ms / span());
            if (x < r.getX() + 24) continue;
            g.setColour (pal.ink.withAlpha (0.07f)); g.fillRect (x, r.getY(), 1.0f, r.getHeight());
            g.setColour (pal.ink.withAlpha (0.65f)); g.drawText (ms < 1000 ? juce::String ((int) ms) + " ms" : juce::String ((int) ms / 1000) + " s", juce::Rectangle<float> (x - 30, r.getBottom() + 3, 60, 14), juce::Justification::centred, false);
        }
        // el fum
        g.setColour (pal.ink.withAlpha (0.16f + 0.10f * flash)); g.fillPath (smoke);
        if (flash > 0 && playMs < span())
        {
            const float x = r.getX() + r.getWidth() * std::sqrt (playMs / span());
            juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (juce::Rectangle<float> (r.getX(), 0, x - r.getX(), (float) getHeight()).toNearestInt());
            g.setColour (pal.accent2.withAlpha (0.30f * flash)); g.fillPath (smoke);
        }
        for (int c = 0; c < masclet::numCurves; ++c) if (c != curve) { g.setColour (kMascletCol[c].withAlpha (0.42f)); g.strokePath (line[c], juce::PathStrokeType (1.8f)); for (auto& n : others[c]) { const auto p = pos (n, c); if (p.x <= r.getRight() + 1) { g.setColour (kMascletCol[c].withAlpha (0.55f)); g.fillEllipse (p.x - 3.5f, p.y - 3.5f, 7, 7); } } }
        const auto col = kMascletCol[curve]; g.setColour (col.withAlpha (0.08f)); g.fillPath (fill);
        g.setColour (col); g.strokePath (line[curve], juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        for (int i = 0; i < (int) nodes.size(); ++i)
        {
            const auto p = pos (nodes[(size_t) i]); if (p.x > r.getRight() + 1) continue;
            const bool on = i == sel || i == hover; const float q = on ? 7.5f : 5.5f;
            g.setColour (pal.stage); g.fillEllipse (p.x - q, p.y - q, 2 * q, 2 * q);
            g.setColour (on ? juce::Colours::white : col); g.drawEllipse (p.x - q, p.y - q, 2 * q, 2 * q, 2.4f);
        }
        for (auto& s : sparks) if (s.life > 0) { g.setColour ((s.hot ? pal.accent2 : pal.accent).withAlpha (juce::jmin (1.0f, s.life * 1.5f))); g.drawLine (s.x, s.y, s.x - s.vx * 2.2f, s.y - s.vy * 2.2f, 1.0f + 1.6f * s.life); }
        if (flash > 0)
        {
            // cada model de cada instrument fa la seva onomatopeia
            static const char* on[masclet::numVoices][6] = {
                { "Bum!", "Pum!", "Patapum!", "Boing!" },          { "Tac!", "Crac!", "Clanc!", "Toc!" },               { "Dum!", "Tom-tom!", "Piu!", "Bonc!" },
                { "Plas!", "Plac!", "Plas-plas!", "Clec!" },       { "Txic!", "Tsss!", "Tsac!", "Bzzt!" },              { "Xaaas!", "Tinc!", "Gooong!", "Xaix!" },
                { "Fiuuu!", "Xic-xic!", "Xin-xin!", "Crec-crec!", "Xiiiu!", "Toc-toc!" } };
            const auto* word = on[voice][juce::jlimit (0, voice == masclet::barregeta ? 5 : 3, seen.model)];
            g.setFont (big); g.setColour (pal.accent2.withAlpha (juce::jmin (1.0f, flash * 1.4f)));
            g.drawText (juce::String::fromUTF8 (word), r.reduced (12, 4).toNearestInt(), juce::Justification::topRight, false);
        }
        if (flash > 0.25f) return;
        g.setFont (mid); const int n = drag == Move ? sel : hover;
        if (n < 0 || n >= (int) nodes.size()) return;
        g.setColour (kMascletCol[curve]); g.drawText (readout (nodes[(size_t) n]), r.reduced (12, 6).toNearestInt(), juce::Justification::topRight, false);
    }

    // ---------------------------------------------------------------- ratolí
    void mouseMove (const juce::MouseEvent& e) override
    {
        // la corba més propera es posa al davant tota sola
        if (distanceTo (curve, e.position) > 12) for (int c = 0; c < masclet::numCurves; ++c) if (c != curve && distanceTo (c, e.position) < 10) { setCurve (c); if (onCurve) onCurve (c); break; }
        const int h = nodeAt (e.position); const bool seg = h < 0 && segmentAt (e.position) >= 0;
        setMouseCursor (h >= 0 ? juce::MouseCursor::DraggingHandCursor : seg ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
        if (h != hover) { hover = h; repaint(); }
    }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        sel = nodeAt (e.position); drag = sel >= 0 ? Move : None;
        if (sel < 0) { seg = segmentAt (e.position); if (seg >= 0) { drag = Bend; bend0 = nodes[(size_t) seg].bend; } }
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const auto r = area();
        if (drag == Move)
        {
            auto& n = nodes[(size_t) sel]; const int last = (int) nodes.size() - 1;
            float x = juce::jlimit (0.0f, 1.0f, (e.position.x - r.getX()) / r.getWidth()) / xScale();
            if (sel == 0) x = 0; else if (sel == last && curve == masclet::cMetxa) x = 1;
            else x = juce::jlimit (nodes[(size_t) sel - 1].x + 0.0005f, sel < last ? nodes[(size_t) sel + 1].x - 0.0005f : 1.0f, x);
            n.x = juce::jlimit (0.0f, 1.0f, x); n.y = juce::jlimit (0.0f, 1.0f, (r.getBottom() - e.position.y) / r.getHeight());
            if (curve == masclet::cFoc && e.mods.isShiftDown())                // amb majúscules, el to s'enganxa a les notes
            { const float m = std::round (69 + 12 * std::log2 (masclet::hzOfY (n.y) / 440) + seen.foc) - seen.foc; n.y = juce::jlimit (0.0f, 1.0f, masclet::yOfHz (440 * std::pow (2.0f, (m - 69) / 12))); }
            push();
        }
        else if (drag == Bend)
        {
            const float dir = nodes[(size_t) seg + 1].y > nodes[(size_t) seg].y ? -1.0f : 1.0f;
            nodes[(size_t) seg].bend = juce::jlimit (-1.0f, 1.0f, bend0 + dir * (e.position.y - e.mouseDownPosition.y) / 120.0f); push();
        }
    }
    void mouseUp (const juce::MouseEvent& e) override { const bool did = drag != None && e.mouseWasDraggedSinceMouseDown(); drag = None; if (did) proc.audition (voice); }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const auto r = area(); const int h = nodeAt (e.position); const int last = (int) nodes.size() - 1; drag = None;
        if (h >= 0) { if (h > 0 && (h < last || curve == masclet::cFoc)) { nodes.erase (nodes.begin() + h); sel = hover = -1; push(); } return; }
        if (nodes.size() >= 16) return;
        const float x = juce::jlimit (0.001f, 0.999f, (e.position.x - r.getX()) / r.getWidth() / xScale());
        auto it = std::find_if (nodes.begin(), nodes.end(), [x] (auto& n) { return n.x > x; });
        nodes.insert (it, { x, juce::jlimit (0.0f, 1.0f, (r.getBottom() - e.position.y) / r.getHeight()), 0 }); push();
    }

private:
    enum Drag { None, Move, Bend };
    MascletProcessor& proc; champin::Palette pal; champin::Lang lang = champin::Lang::ca;
    int voice = 0, curve = 0, sel = -1, hover = -1, seg = -1, seenVer = -1; Drag drag = None; float bend0 = 0;
    masclet::Nodes nodes, others[masclet::numCurves]; masclet::VoiceParams seen; bool dirty = true;
    std::vector<float> preview, previewR; int previewN = 0;
    juce::Path smoke, fill, line[masclet::numCurves]; juce::Font big { juce::FontOptions() }, small { juce::FontOptions() }, mid { juce::FontOptions() };
    struct Spark { float x = 0, y = 0, vx = 0, vy = 0, life = 0; bool hot = false; }; std::array<Spark, 48> sparks; size_t nextSpark = 0; juce::Random rnd;
    void burst (float h)
    {
        const auto r = area(); const float x = r.getRight() - 90, y = r.getY() + 44;
        for (int i = 0; i < 14; ++i) { const float a = rnd.nextFloat() * juce::MathConstants<float>::twoPi, v = (2.5f + 6.0f * rnd.nextFloat()) * h; sparks[nextSpark++ % sparks.size()] = { x, y, std::cos (a) * v * 1.4f, std::sin (a) * v - 1.5f, 0.6f + 0.5f * rnd.nextFloat(), rnd.nextBool() }; }
    }
    float flash = 0, playMs = 0; double lastTime = 0;

    juce::Rectangle<float> area() const { return getLocalBounds().toFloat().reduced (10, 10).withTrimmedBottom (12); }
    float span() const { return juce::jmax (10.0f, seen.metxa); }
    float xScale (int c) const { return c == masclet::cMetxa ? 1.0f : std::sqrt (masclet::kAbsMs / span()); }
    float xScale() const { return xScale (curve); }
    juce::Point<float> pos (const masclet::Node& n, int c) const { const auto r = area(); return { r.getX() + r.getWidth() * n.x * xScale (c), r.getBottom() - r.getHeight() * n.y }; }
    juce::Point<float> pos (const masclet::Node& n) const { return pos (n, curve); }
    float distanceTo (int c, juce::Point<float> p) const
    {
        const auto r = area(); const auto& n = c == curve ? nodes : others[c]; float d = 1.0e9f;
        for (auto& q : n) { const auto a = pos (q, c); if (a.x <= r.getRight() + 1) d = juce::jmin (d, a.getDistanceFrom (p)); }
        const float x = (p.x - r.getX()) / r.getWidth() / xScale (c); return juce::jmin (d, std::abs (r.getBottom() - r.getHeight() * masclet::evalNodes (n, x) - p.y));
    }
    int nodeAt (juce::Point<float> p) const
    { int best = -1; float bd = 13; for (int i = 0; i < (int) nodes.size(); ++i) { const float d = pos (nodes[(size_t) i]).getDistanceFrom (p); if (d < bd) { bd = d; best = i; } } return best; }
    int segmentAt (juce::Point<float> p) const
    {
        const auto r = area(); const float x = (p.x - r.getX()) / r.getWidth() / xScale();
        if (std::abs (r.getBottom() - r.getHeight() * masclet::evalNodes (nodes, x) - p.y) > 10) return -1;
        for (int i = 0; i + 1 < (int) nodes.size(); ++i) if (x > nodes[(size_t) i].x && x < nodes[(size_t) i + 1].x) return std::abs (nodes[(size_t) i].y - nodes[(size_t) i + 1].y) > 0.01f ? i : -1;
        return -1;
    }
    void pull() { nodes = proc.getCurve (voice, curve); seen = proc.readVoice (voice); rebuild(); }
    void push() { proc.setCurve (voice, curve, nodes); }

    juce::String readout (const masclet::Node& n) const
    {
        const float ms = masclet::msOfX (n.x, curve == masclet::cMetxa ? span() : masclet::kAbsMs);
        juce::String s = juce::String (ms, ms < 10 ? 1 : 0) + " ms   ";
        if (curve == masclet::cFoc)
        {
            const float hz = masclet::hzOfY (n.y) * std::pow (2.0f, seen.foc / 12); const float m = 69 + 12 * std::log2 (hz / 440); const int k = juce::roundToInt (m);
            static const char* ca[] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" }; static const char* en[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            const int ct = juce::roundToInt ((m - (float) k) * 100);
            return s + juce::String (hz, hz < 100 ? 1 : 0) + " Hz   " + (lang == champin::Lang::en ? en : ca)[((k % 12) + 12) % 12] + juce::String (k / 12 - 2) + (ct >= 0 ? " +" : " ") + juce::String (ct);   // octaves com a Logic (Do3 = 60)
        }
        return s + (n.y < 0.002f ? juce::String ("-inf") : juce::String (40 * std::log10 (n.y), 1)) + " dB";
    }
    void renderPreview()
    {
        // el mateix motor, fora del fil d'àudio
        masclet::Hit h; auto still = seen; still.inv[masclet::iAtzar] = 0; h.start (voice, still, 1.0f, 0, 1, 48000.0f, 4242u); previewN = juce::jmin ((int) preview.size(), (int) (span() * 48.0f));
        for (int i = 0; i < previewN; ++i) { float a = 0, b = 0; if (h.active) h.next (still, proc.engine.curves[(size_t) voice].data(), a, b); preview[(size_t) i] = a; }
    }
    void rebuild()
    {
        const auto r = area(); smoke.clear(); fill.clear(); if (r.getWidth() < 10) return;
        const int W = (int) r.getWidth(); const float cy = r.getCentreY(), H = r.getHeight() * 0.48f;
        if (previewN > 0)
        {
            std::vector<juce::Point<float>> lo; float pk = 0.05f; for (int i = 0; i < previewN; ++i) pk = juce::jmax (pk, std::abs (preview[(size_t) i]));
            for (int x = 0; x <= W; ++x)
            {
                const float a = (float) x / W, b = (float) (x + 1) / W; const int i0 = (int) (a * a * previewN), i1 = juce::jmin (previewN, juce::jmax (i0 + 1, (int) (b * b * previewN)));
                float mn = 1.0e9f, mx = -1.0e9f; for (int i = i0; i < i1; ++i) { mn = juce::jmin (mn, preview[(size_t) i]); mx = juce::jmax (mx, preview[(size_t) i]); }
                mn = juce::jmin (mn, 0.0f); mx = juce::jmax (mx, 0.0f);
                const float px = r.getX() + x, yt = cy - mx / pk * H - 0.6f, yb = cy - mn / pk * H + 0.6f;
                if (x == 0) smoke.startNewSubPath (px, yt); else smoke.lineTo (px, yt); lo.push_back ({ px, yb });
            }
            for (auto i = lo.rbegin(); i != lo.rend(); ++i) smoke.lineTo (*i); smoke.closeSubPath();
        }
        for (int c = 0; c < masclet::numCurves; ++c)
        {
            line[c].clear(); const auto n = c == curve ? nodes : proc.getCurve (voice, c); others[c] = n;
            for (int x = 0; x <= W; ++x)
            { const float y = r.getBottom() - r.getHeight() * masclet::evalNodes (n, (float) x / W / xScale (c)); if (x == 0) line[c].startNewSubPath (r.getX(), y); else line[c].lineTo (r.getX() + x, y); }
        }
        fill = line[curve]; fill.lineTo (r.getRight(), r.getBottom()); fill.lineTo (r.getX(), r.getBottom()); fill.closeSubPath();
    }
};
