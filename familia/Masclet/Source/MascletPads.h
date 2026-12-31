// ChampinAudio Masclet — set masclets que fan de pad, dibuixats amb el mínim: un cos pla i una metxa. A sota, el volum
#pragma once
#include "../../ChampinShared/ChampinCard.h"
#include "PluginProcessor.h"

class MascletPads : public juce::Component, public juce::TooltipClient
{
public:
    std::function<void (int)> onPick; int current = 0; champin::Lang lang = champin::Lang::ca;

    MascletPads (MascletProcessor& pr, champin::Palette p) : proc (pr), pal (p), font (champin::ui (18.0f, true)), tiny (champin::ui (13.0f, true)) {}
    void tick (int ownVoice)
    {
        for (int v = 0; v < masclet::numVoices; ++v)
        {
            const float h = v == ownVoice ? shared : proc.engine.uiHit[(size_t) v].exchange (0.0f);
            led[(size_t) v] = h > 0 ? h : juce::jmax (0.0f, led[(size_t) v] - 0.07f);
        }
        shared = 0; repaint();
    }
    void hitCurrent (float h) { shared = h; }
    juce::String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat(); const int v = at (p.x); if (p.y < 30) return {};
        return champin::tr (p.y < vol[(size_t) v].getY() ? champin::Tr { "Clica per triar l'instrument i escoltar-lo", "Haz clic para elegir el instrumento y escucharlo", "Click to choose the instrument and hear it" }
                                                        : champin::Tr { "Volum de l'instrument. Doble clic: torna a 0 dB", "Volumen del instrumento. Doble clic: vuelve a 0 dB", "Instrument level. Double-click: back to 0 dB" }, lang);
    }
    void mouseMove (const juce::MouseEvent& e) override { over = at (e.position.x); }
    void mouseExit (const juce::MouseEvent&) override { over = -1; }

    void resized() override
    {
        for (int v = 0; v < masclet::numVoices; ++v)
        {
            const size_t i = (size_t) v; const auto c = cell (v); const auto b = juce::Rectangle<float> (c.getWidth() - 26, 46).withCentre ({ c.getCentreX() - 3, c.getY() + 66 }); body[i] = b;
            auto& f = fuse[i]; f.clear(); f.startNewSubPath (b.getRight() - 14, b.getY()); f.quadraticTo (b.getRight() - 12, b.getY() - 13, b.getRight() + 1, b.getY() - 14); tip[i] = { b.getRight() + 1, b.getY() - 14 };
            vol[i] = juce::Rectangle<float> (b.getX() + 6, c.getBottom() - 28, b.getWidth() - 12, 22);
        }
    }
    void paint (juce::Graphics& g) override
    {
        for (int v = 0; v < masclet::numVoices; ++v)
        {
            const size_t i = (size_t) v; const bool on = v == current; const auto b = body[i]; const auto t = tip[i]; const float h = led[i]; const auto& n = masclet::kVoiceNames[i];
            g.setColour (on || h > 0.02f ? pal.accent.withAlpha (on ? 1.0f : 0.4f + 0.6f * h) : pal.ink.withAlpha (0.35f)); g.strokePath (fuse[i], juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (on ? pal.accent : pal.chip.interpolatedWith (pal.accent2, h * 0.75f)); g.fillRoundedRectangle (b.expanded (1.5f * h), 10);
            g.setFont (font); g.setColour (on ? pal.onAccent : pal.ink); g.drawText (champin::tr ({ n.ca, n.es, n.en }, lang), b, juce::Justification::centred, false);
            if (on || h > 0.02f) { const float r = 3.2f + 2.0f * h; g.setColour (pal.accent2); g.fillEllipse (t.x - r, t.y - r, 2 * r, 2 * r); }
            if (h > 0.02f)                                                      // la petada: vuit ratlles que surten de la metxa
            {
                g.setColour (pal.accent2.withAlpha (h)); const float r0 = 8 + 7 * (1 - h), r1 = r0 + 7 * h;
                for (int k = 0; k < 8; ++k) { const float a = juce::MathConstants<float>::twoPi * ((float) k + 0.5f) / 8; g.drawLine (t.x + std::cos (a) * r0, t.y + std::sin (a) * r0, t.x + std::cos (a) * r1, t.y + std::sin (a) * r1, 2.0f); }
            }
            const auto r = vol[i].withSizeKeepingCentre (vol[i].getWidth(), 4); const float x = par (v)->getValue(), px = r.getX() + r.getWidth() * x;
            g.setColour (pal.chip); g.fillRoundedRectangle (r, 2); g.setColour (on ? pal.accent : pal.ink.withAlpha (0.45f)); g.fillRoundedRectangle (r.withRight (px), 2);
            if (on || v == over || v == dragV) { g.setColour (pal.ink); g.fillEllipse (juce::Rectangle<float> (12, 12).withCentre ({ px, r.getCentreY() })); }
            if (dragV == v) { g.setFont (tiny); g.setColour (pal.ink); g.drawText (par (v)->getCurrentValueAsText(), b.withTop (b.getBottom() - 15).translated (0, 1), juce::Justification::centred, false); }
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int v = at (e.position.x);
        if (e.position.y < vol[(size_t) v].getY()) { if (onPick) onPick (v); return; }
        dragV = v; par (v)->beginChangeGesture(); mouseDrag (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (dragV >= 0) { const auto r = vol[(size_t) dragV]; par (dragV)->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (e.position.x - r.getX()) / r.getWidth())); repaint(); } }
    void mouseUp (const juce::MouseEvent&) override { if (dragV >= 0) par (dragV)->endChangeGesture(); dragV = -1; }
    void mouseDoubleClick (const juce::MouseEvent& e) override                  // doble clic al volum: torna a 0 dB
    { const int v = at (e.position.x); if (e.position.y >= vol[(size_t) v].getY()) { auto* p = par (v); p->beginChangeGesture(); p->setValueNotifyingHost (p->getDefaultValue()); p->endChangeGesture(); dragV = -1; repaint(); } }

private:
    MascletProcessor& proc; champin::Palette pal; juce::Font font, tiny; float shared = 0; int dragV = -1, over = -1;
    std::array<float, masclet::numVoices> led {}; std::array<juce::Rectangle<float>, masclet::numVoices> body, vol; std::array<juce::Path, masclet::numVoices> fuse; std::array<juce::Point<float>, masclet::numVoices> tip;
    juce::Rectangle<float> cell (int i) const { const float w = (float) getWidth() / masclet::numVoices; return { i * w, 0, w, (float) getHeight() }; }
    int at (float x) const { return juce::jlimit (0, masclet::numVoices - 1, (int) (x * masclet::numVoices / getWidth())); }
    juce::RangedAudioParameter* par (int v) const { return proc.apvts.getParameter (MascletProcessor::pid (v, "volum")); }
};
