// ChampinAudio Masclet — el ritme: vuit files, setze passos, cada fila amb la llargada que vulguis
#pragma once
#include "../../ChampinShared/ChampinCard.h"
#include "PluginProcessor.h"

class MascletGroove : public juce::Component
{
public:
    champin::Lang lang = champin::Lang::ca; std::function<void (int)> onPick; int current = 0;
    MascletGroove (MascletProcessor& pr, champin::Palette p) : proc (pr), pal (p), font (champin::ui (14.5f, true)), tiny (champin::ui (13.0f)) {}
    void tick() { const int s = proc.uiStep.load(), v = proc.grooveVersion.load(); if (s != seenStep || v != seenV) { seenStep = s; seenV = v; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        for (int l = 0; l < masclet::numLanes; ++l)
        {
            const int v = masclet::kLaneVoice[l], len = proc.laneLength (l); const auto band = pal.accent.interpolatedWith (pal.accent2, (float) v / 6.0f); const auto& n = masclet::kVoiceNames[(size_t) v];
            g.setFont (font); g.setColour (v == current ? pal.accent : pal.ink.withAlpha (0.75f));
            g.drawText (l == masclet::lObert ? champin::tr ({ "Xarles obert", "Charles abierto", "Open hat" }, lang) : champin::tr ({ n.ca, n.es, n.en }, lang), juce::Rectangle<float> (0, y (l), kName - 10.0f, rowH()), juce::Justification::centredRight, false);
            const int now = seenStep >= 0 ? seenStep % len : -1;
            for (int s = 0; s < 16; ++s)
            {
                const auto r = cell (l, s); const int vel = proc.step (l, s); const bool in = s < len;
                g.setColour (pal.chip.withAlpha (in ? ((s / 4) % 2 == 0 ? 1.0f : 0.62f) : 0.22f)); g.fillRoundedRectangle (r, 5);
                if (vel > 0) { const float h = r.getHeight() * (0.28f + 0.72f * (float) vel / 127.0f); g.setColour (band.withAlpha (in ? 1.0f : 0.25f)); g.fillRoundedRectangle (r.withTop (r.getBottom() - h), 5); }
                if (s == now) { g.setColour (juce::Colours::white.withAlpha (vel > 0 ? 0.55f : 0.16f)); g.fillRoundedRectangle (r, 5); }
            }
            const auto r = cell (l, len - 1); g.setColour (pal.ink.withAlpha (0.8f)); g.fillRoundedRectangle (r.getRight() + 0.5f, r.getY() + 3, 3, r.getHeight() - 6, 1.5f);   // nansa de llargada
            g.setFont (tiny); g.setColour (pal.ink.withAlpha (len == 16 ? 0.6f : 0.95f)); g.drawText (juce::String (len), juce::Rectangle<float> ((float) getWidth() - 24, y (l), 24, rowH()), juce::Justification::centredRight, false);
        }
    }
    void mouseMove (const juce::MouseEvent& e) override { const int l = lane (e.position.y); setMouseCursor (onHandle (e.position, l) ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        dl = lane (e.position.y); if (onPick) onPick (masclet::kLaneVoice[dl]);
        if (e.position.x < kName) { mode = Off; proc.audition (masclet::kLaneVoice[dl]); return; }
        if (onHandle (e.position, dl)) { mode = Len; return; }
        ds = column (e.position.x); v0 = proc.step (dl, ds); mode = Tap; erase = v0 > 0;
        if (! erase) { proc.setStep (dl, ds, v0 = e.mods.isShiftDown() ? 122 : 92); if (seenStep < 0) proc.audition (masclet::kLaneVoice[dl]); }
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (mode == Off) return;
        if (mode == Len) { proc.setLaneLength (dl, (int) std::round ((e.position.x - kName) / colW())); repaint(); return; }
        const float dx = std::abs (e.position.x - e.mouseDownPosition.x), dy = e.mouseDownPosition.y - e.position.y;
        if (mode == Tap) { if (std::abs (dy) > 6 && std::abs (dy) > dx) mode = Vel; else if (dx > colW() * 0.6f) mode = Paint; else return; }
        if (mode == Vel) proc.setStep (dl, ds, juce::jlimit (12, 127, v0 + (int) (dy * 1.2f)));       // amunt i avall: força
        else { const int s = column (e.position.x); proc.setStep (dl, s, erase ? 0 : 92); if (erase) proc.setStep (dl, ds, 0); }   // de costat: pinta o esborra
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { if (mode == Tap && erase) proc.setStep (dl, ds, 0); mode = Off; repaint(); }
private:
    enum Mode { Off, Tap, Vel, Paint, Len }; static constexpr float kName = 118;
    MascletProcessor& proc; champin::Palette pal; juce::Font font, tiny; int seenStep = -1, seenV = -1, dl = 0, ds = 0, v0 = 0; Mode mode = Off; bool erase = false;
    float rowH() const { return (float) getHeight() / masclet::numLanes; } float y (int l) const { return l * rowH(); } float colW() const { return ((float) getWidth() - kName - 28) / 16; }
    juce::Rectangle<float> cell (int l, int s) const { return juce::Rectangle<float> (kName + s * colW(), y (l), colW(), rowH()).reduced (2.0f, 2.0f); }
    int lane (float py) const { return juce::jlimit (0, masclet::numLanes - 1, (int) (py / rowH())); } int column (float px) const { return juce::jlimit (0, 15, (int) ((px - kName) / colW())); }
    bool onHandle (juce::Point<float> p, int l) const { return std::abs (p.x - (kName + proc.laneLength (l) * colW())) < 5; }
};
