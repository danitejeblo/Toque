// ChampinAudio Mascletà — interfície: portada de la família i, a «Més», tots els mòduls
#pragma once
#include <JuceHeader.h>
#include "../../ChampinShared/ChampinCardEditor.h"
#include "../../ChampinShared/ChampinParamPanel.h"
#include "PluginProcessor.h"

// La tira de petards: un sol gest. L'alçada tria l'efecte (petard, revers, repetició) i, dins de cada franja,
// com més amunt més gros i més fort. Arrossegar de costat dibuixa tota la línia; clicar un petard (o clic dret) l'esborra.
class PatternPad : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit PatternPad (MascletaProcessor& p) : proc (p)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setOpaque (true);
        for (int k = 0; k < 3; ++k)
        {
            const int rays = k == 0 ? 5 : k == 1 ? 7 : 10;
            for (int i = 0; i < rays; ++i)
            {
                const float a = (float) i * juce::MathConstants<float>::twoPi / (float) rays + 0.3f;
                star[k].startNewSubPath (std::cos (a) * 0.32f, std::sin (a) * 0.32f);
                star[k].lineTo (std::cos (a), std::sin (a));
            }
        }
        startTimerHz (30);
    }
    ~PatternPad() override { stopTimer(); }

    void setLang (champin::Lang l) { lang = l; repaint(); }

    void mouseMove (const juce::MouseEvent& e) override { hover = cellAt (e.x); repaint(); }
    void mouseExit (const juce::MouseEvent&) override   { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        proc.startPattern();                 // si anava a l'atzar, el que es veia passa a ser el patró
        last = hover = cellAt (e.x); lastY = e.y; dragging = false;
        erase = e.mods.isPopupMenu() || e.mods.isCtrlDown();
        const int ev = proc.patternStep (last);
        onStar = ! erase && ev != 0 && std::abs ((float) e.y - starY (ev, proc.patternForce (last))) < radius (proc.patternForce (last));
        if (! onStar) put (last, e.y);       // damunt d'un petard, espera: si no es mou, és per esborrar-lo
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging && e.getDistanceFromDragStart() < 4) return;
        dragging = true;
        const int c = cellAt (e.x);
        const int from = last, n = std::abs (c - from);
        for (int k = 1; k < n; ++k)          // un gest ràpid no es deixa cap pas: segueix la línia
            put (from + (c > from ? k : -k), lastY + (e.y - lastY) * k / n);
        put (c, e.y); last = hover = c; lastY = e.y;
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (onStar && ! dragging) proc.setPatternStep (last, 0);
        onStar = dragging = false; repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto pal = champin::palettes::mascleta();
        g.fillAll (pal.bg); g.fillAll (champin::card::liveColour (pal));
        const float cw = cellW(), fl = floorY(), lh = laneH(), x1 = kLeft + cw * 16.0f;
        const bool on = proc.patternOn();

        static const champin::Tr names[3] = { { "Petard", "Petardo", "Cracker" }, { "Revers", "Reverso", "Reverse" }, { "Repetició", "Repetición", "Repeat" } };
        g.setFont (smallFont);
        for (int k = 0; k < 3; ++k)
        {
            const float top = laneBottom (k) - lh;
            if (k != 1) { g.setColour (pal.ink.withAlpha (0.035f)); g.fillRect (kLeft, top, cw * 16.0f, lh); }
            g.setColour (pal.ink.withAlpha (0.65f));
            g.drawText (champin::tr (names[k], lang), 8, (int) (top + lh * 0.5f) - 9, (int) kLeft - 16, 18, juce::Justification::centredLeft, false);
        }
        if (hover >= 0) { g.setColour (pal.ink.withAlpha (0.07f)); g.fillRoundedRectangle (kLeft + cw * (float) hover + 2.0f, 4.0f, cw - 4.0f, (float) getHeight() - 8.0f, 6.0f); }

        g.setColour (pal.ink.withAlpha (0.3f)); g.fillRect (kLeft, fl, x1 - kLeft, 1.5f);
        for (int s = 0; s < 16; ++s)
        {
            const float cx = kLeft + cw * ((float) s + 0.5f);
            g.setColour (pal.ink.withAlpha (s % 4 == 0 ? 0.55f : 0.25f));      // els temps, més marcats
            g.fillRect (cx - 0.75f, fl, 1.5f, s % 4 == 0 ? 9.0f : 5.0f);
            const int ev = proc.shownStep (s);
            if (ev < 1 || ev > 3) continue;
            const float f = proc.patternForce (s), y = starY (ev, f), r = radius (f);
            g.setColour (pal.ink.withAlpha (0.22f)); g.fillRect (cx - 0.75f, y + r * 0.35f, 1.5f, fl - y - r * 0.35f);
            g.setColour ((s == step ? pal.accent2 : pal.accent).withAlpha (on || s == step ? 1.0f : 0.5f));
            g.strokePath (star[ev - 1], juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                          juce::AffineTransform::scale (r * (s == step ? 1.15f : 1.0f)).translated (cx, y));
        }
        // què hi ha al pas que toques
        if (hover >= 0)
            if (const int ev = proc.shownStep (hover); ev >= 1 && ev <= 3)
            {
                const float f = proc.patternForce (hover), y = starY (ev, f), cx = kLeft + cw * ((float) hover + 0.5f);
                const auto t = juce::String (juce::roundToInt (f * 100.0f)) + " %";
                auto b = juce::Rectangle<float> (46.0f, 18.0f).withCentre ({ cx + (hover < 15 ? 1.0f : -1.0f) * (radius (f) + 27.0f), y });
                g.setColour (pal.ink); g.fillRoundedRectangle (b, 9.0f);
                g.setColour (juce::Colours::white); g.setFont (smallFont); g.drawText (t, b, juce::Justification::centred, false);
            }
    }

private:
    MascletaProcessor& proc;
    champin::Lang lang = champin::Lang::ca;
    juce::Font smallFont { champin::ui (13.0f, true) };
    juce::Path star[3];
    int hover = -1, last = 0, lastY = 0, step = -1, sig = 0;
    bool erase = false, onStar = false, dragging = false;

    static constexpr float kLeft = 92.0f, kTop = 14.0f;
    float cellW() const  { return ((float) getWidth() - kLeft - 8.0f) / 16.0f; }
    float floorY() const { return (float) getHeight() - 14.0f; }
    float laneH() const  { return (floorY() - kTop) * 0.9f / 3.0f; }
    float laneBottom (int k) const { return floorY() - (floorY() - kTop) * 0.1f - laneH() * (float) k; }
    float radius (float f) const { return juce::jmin (cellW() * 0.48f, laneH() * 0.5f) * (0.4f + 0.6f * f); }
    float starY (int ev, float f) const { return laneBottom (ev - 1) - laneH() * (0.25f + 0.5f * f); }
    int cellAt (int x) const { return juce::jlimit (0, 15, (int) std::floor (((float) x - kLeft) / juce::jmax (1.0f, cellW()))); }

    void put (int cell, int y)
    {
        const float up = laneBottom (0) - (float) y;
        if (erase || up < 0) { proc.setPatternStep (cell, 0); return; }
        const int lane = juce::jmin (2, (int) (up / laneH()));
        const float in = juce::jlimit (0.0f, 1.0f, (up / laneH() - (float) lane - 0.25f) * 2.0f);     // el petard queda sota el ratolí
        proc.setPatternStep (cell, lane + 1, juce::jmax (0.1f, in));
    }
    void timerCallback() override
    {
        // només repinta si ha canviat alguna cosa
        int h = proc.patternOn() ? 7 : 3; const int st = proc.engine.uiStep.load();
        for (int i = 0; i < 16; ++i) h = h * 31 + proc.shownStep (i) * 1000 + juce::roundToInt (proc.patternForce (i) * 100.0f);
        if (h != sig || st != step) { sig = h; step = st; repaint(); }
    }
};

class MascletaEditor : public champin::CardEditor
{
public:
    explicit MascletaEditor (MascletaProcessor& p) : champin::CardEditor (p, &p.apvts, make (p, this)), pad (p)
    {
        addAndMakeVisible (pad);
        pad.setTooltip (champin::tr (padTip(), (champin::Lang) juce::jlimit (0, 2, p.getLanguage())));
        pad.setLang ((champin::Lang) juce::jlimit (0, 2, p.getLanguage()));
        resized();
    }

    void resized() override
    {
        champin::CardEditor::resized();
        pad.setBounds (32, 198, getWidth() - 64, 184);       // damunt de l'element viu
    }

private:
    PatternPad pad;
    static champin::Tr padTip()
    {
        return { "Com més amunt, més fort; cada franja és un efecte. Arrossega de costat per dibuixar. Clica un petard per esborrar-lo",
                 "Cuanto más arriba, más fuerte; cada franja es un efecto. Arrastra de lado para dibujar. Haz clic en un petardo para borrarlo",
                 "Higher is stronger; each lane is an effect. Drag sideways to draw. Click a firecracker to erase it" };
    }

    static champin::CardConfig make (MascletaProcessor& p, MascletaEditor* self)
    {
        champin::CardConfig c;
        c.name = juce::String::fromUTF8 ("mascletà"); c.hex = "#E8401C"; c.pal = champin::palettes::mascleta(); c.live = champin::LiveStyle::mascleta;
        c.subtitle = { "Efectes al tempo", "Efectos al tempo", "Tempo FX" };
        c.description = { "Petards, repeticions, revers i coets al tempo: més pólvora, més traca.",
                          "Petardos, repeticiones, reverso y cohetes al tempo: más pólvora, más traca.",
                          "Firecrackers, repeats, reverse and rockets in time: more gunpowder, more bang." };
        c.knobs[0] = { "polvora", { "Pólvora", "Pólvora", "Gunpowder" } };
        c.knobs[1] = { "ritme",   { "Ritme", "Ritmo", "Rhythm" } };
        c.knobs[2] = { "fum",     { "Fum", "Humo", "Smoke" } };
        c.knobs[3] = { "mescla",  { "Mescla", "Mezcla", "Mix" } };
        c.presetNames = [&p] (champin::Lang) { juce::StringArray s; for (int i = 0; i < p.getNumPrograms(); ++i) s.add (p.getProgramName (i)); return s; };
        c.getPreset = [&p] { return p.getCurrentProgram(); };
        c.setPreset = [&p] (int i) { p.setCurrentProgram (i); p.updateHostDisplay(); };
        c.getLang = [&p] { return (champin::Lang) juce::jlimit (0, 2, p.getLanguage()); };
        c.setLang = [&p] (champin::Lang l) { p.setLanguage ((int) l); };
        c.level = [&p] { return juce::jlimit (0.0f, 1.0f, p.engine.uiLevel.load() * 1.5f); };
        c.step = [&p] { return p.engine.uiStep.load(); };
        c.actionLabel = { "PATRÓ", "PATRÓN", "PATTERN" };
        c.actionLamp = true;
        c.actionOn = [&p] { return p.patternOn(); };
        c.onAction = [&p] { p.togglePattern(); };
        c.status = [&p] (champin::Lang l)
        {
            return champin::tr (p.patternOn()
                ? champin::Tr { "Patró teu: l'alçada tria l'efecte i la força. Clica un petard per esborrar-lo",
                                "Patrón tuyo: la altura elige el efecto y la fuerza. Haz clic en un petardo para borrarlo",
                                "Your pattern: height picks the effect and its strength. Click a firecracker to erase it" }
                : champin::Tr { "A l'atzar, segons la Llavor. Clica un pas per fer teu el patró",
                                "Al azar, según la Semilla. Haz clic en un paso para hacer tuyo el patrón",
                                "Random, from the Seed. Click a step to make the pattern yours" }, l);
        };
        c.onTexts = [self] (champin::Lang l, bool more) { self->pad.setVisible (! more); self->pad.setLang (l); self->pad.setTooltip (champin::tr (padTip(), l)); };
        c.makeMore = [&p]
        {
            using champin::PanelParam;
            std::vector<champin::PanelGroup> g = {
                { { "Petards", "Petardos", "Firecrackers" }, { { "petOn", { "Petards", "Petardos", "Firecrackers" }, 1 },
                    { "petDepth", { "Profunditat", "Profundidad", "Depth" }, 0 }, { "petDensity", { "Densitat", "Densidad", "Density" }, 0 } } },
                { { "Repetidor", "Repetidor", "Repeater" }, { { "repOn", { "Repetidor", "Repetidor", "Repeater" }, 1 },
                    { "repProb", { "Probabilitat", "Probabilidad", "Chance" }, 0 }, { "repLen", { "Tros", "Trozo", "Slice" }, 2 }, { "repDecay", { "Apagada", "Apagado", "Fade" }, 0 } } },
                { { "Revers i coet", "Reverso y cohete", "Reverse and rocket" }, { { "revOn", { "Revers", "Reverso", "Reverse" }, 1 },
                    { "revProb", { "Probabilitat", "Probabilidad", "Chance" }, 0 }, { "coet", { "Coet", "Cohete", "Rocket" }, 0 }, { "llavor", { "Llavor", "Semilla", "Seed" }, 0 } } },
                { { "Eco", "Eco", "Echo" }, { { "ecoOn", { "Eco", "Eco", "Echo" }, 1 },
                    { "ecoTime", { "Temps", "Tiempo", "Time" }, 2 }, { "ecoTone", { "To", "Tono", "Tone" }, 0 }, { "pingpong", { "Ping-pong", "Ping-pong", "Ping-pong" }, 1 } } },
                { { "Filtre", "Filtro", "Filter" }, { { "filtre", { "Baix · Alt", "Bajo · Alto", "Low · High" }, 0 } } },
                { { "Sortida", "Salida", "Output" }, { { "sortida", { "Volum", "Volumen", "Volume" }, 0 } } },
            };
            return std::make_unique<champin::ParamPanel> (p.apvts, champin::palettes::mascleta(), std::move (g),
                                                          [&p] { return (champin::Lang) juce::jlimit (0, 2, p.getLanguage()); });
        };
        return c;
    }
};
