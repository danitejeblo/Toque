// ChampinAudio Genet · portada de la família (targeta del PDF); «Més» obre l'editor complet
#pragma once
#include "../../ChampinShared/ChampinCardEditor.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"

class GenetCardEditor : public champin::CardEditor
{
public:
    explicit GenetCardEditor (GenetProcessor& p) : champin::CardEditor (p, &p.apvts, make (p)) {}

private:
    static champin::CardConfig make (GenetProcessor& p)
    {
        champin::CardConfig c;
        c.name = "genet"; c.hex = "#1C7A4A"; c.pal = champin::palettes::genet(); c.live = champin::LiveStyle::genet;
        c.subtitle = { "Rider de veu", "Rider de voz", "Vocal rider" };
        c.description = { "Rider de veu: aprèn la presa i en puja i baixa el volum frase a frase, sense aixafar-la.",
                          "Rider de voz: aprende la toma y sube y baja el volumen frase a frase, sin aplastarla.",
                          "Vocal rider: it learns the take and rides the level phrase by phrase, without squashing it." };
        c.knobs[0] = { "range",  { "Rang", "Rango", "Range" } };
        c.knobs[1] = { "speed",  { "Velocitat", "Velocidad", "Speed" } };
        c.knobs[2] = { "breath", { "Alens", "Alientos", "Breaths" } };
        // Base: l'objectiu de volum. Si el toques, deixa de ser automàtic.
        {
            champin::CardKnob k; k.label = { "Base", "Base", "Base" };
            k.lo = -40; k.hi = -6; k.step = 0.1; k.def = -20;
            k.get = [&p] { return (double) p.apvts.getRawParameterValue ("target")->load(); };
            k.set = [&p] (double v)
            {
                auto set = [&p] (const char* id, float x) { if (auto* q = p.apvts.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (x)); q->endChangeGesture(); } };
                set ("target", (float) v); set ("targetAuto", 0.0f);
            };
            k.text = [] (double v) { return juce::String (v, 1) + " dB"; };
            c.knobs[3] = k;
        }
        c.presets = {
            { { "Inici", "Inicio", "Default" }, { { "range", 9.0f }, { "speed", 250.0f }, { "breath", 8.0f }, { "gate", 6.0f }, { "sib", 30.0f }, { "targetAuto", 1.0f }, { "mode", 0.0f } } },
            { { "Estrofa íntima", "Estrofa íntima", "Intimate verse" }, { { "range", 6.0f }, { "speed", 400.0f }, { "breath", 10.0f }, { "gate", 4.0f }, { "sib", 25.0f }, { "targetAuto", 1.0f }, { "mode", 0.0f } } },
            { { "Tornada potent", "Estribillo potente", "Big chorus" }, { { "range", 10.0f }, { "speed", 180.0f }, { "breath", 6.0f }, { "gate", 6.0f }, { "sib", 35.0f }, { "targetAuto", 1.0f }, { "mode", 0.0f } } },
            { { "Balada", "Balada", "Ballad" }, { { "range", 7.0f }, { "speed", 500.0f }, { "breath", 12.0f }, { "gate", 4.0f }, { "sib", 20.0f }, { "targetAuto", 1.0f }, { "mode", 0.0f } } },
            { { "Rap i parlat", "Rap y hablado", "Rap and spoken" }, { { "range", 12.0f }, { "speed", 90.0f }, { "breath", 4.0f }, { "gate", 8.0f }, { "sib", 40.0f }, { "targetAuto", 1.0f }, { "mode", 0.0f } } },
            { { "Podcast i locució", "Podcast y locución", "Podcast and voice-over" }, { { "range", 9.0f }, { "speed", 250.0f }, { "breath", 14.0f }, { "gate", 10.0f }, { "sib", 30.0f }, { "targetAuto", 1.0f }, { "mode", 0.0f } } },
            { { "Cors de fons", "Coros de fondo", "Backing vocals" }, { { "range", 5.0f }, { "speed", 600.0f }, { "breath", 18.0f }, { "gate", 6.0f }, { "sib", 20.0f }, { "targetAuto", 1.0f }, { "mode", 0.0f } } },
            { { "Rock", "Rock", "Rock" }, { { "range", 12.0f }, { "speed", 150.0f }, { "breath", 6.0f }, { "gate", 6.0f }, { "sib", 40.0f }, { "targetAuto", 1.0f }, { "mode", 0.0f } } },
            { { "Jazz suau", "Jazz suave", "Soft jazz" }, { { "range", 6.0f }, { "speed", 450.0f }, { "breath", 10.0f }, { "gate", 4.0f }, { "sib", 20.0f }, { "targetAuto", 1.0f }, { "mode", 0.0f } } },
            { { "Flamenc: quejío", "Flamenco: quejío", "Flamenco: quejío" }, { { "range", 14.0f }, { "speed", 200.0f }, { "breath", 6.0f }, { "gate", 4.0f }, { "sib", 25.0f }, { "targetAuto", 1.0f }, { "mode", 0.0f } } },
            { { "Natural", "Natural", "Natural" }, { { "range", 4.0f }, { "speed", 700.0f }, { "breath", 4.0f }, { "gate", 2.0f }, { "sib", 15.0f }, { "targetAuto", 1.0f }, { "mode", 0.0f } } },
        };
        c.getLang = [&p] { return (champin::Lang) juce::jlimit (0, 2, p.lang.load()); };
        c.setLang = [&p] (champin::Lang l) { p.lang = (int) l; };
        c.level = [&p] { return juce::jlimit (0.0f, 1.0f, (p.outDb.load() + 60.0f) / 60.0f); };
        c.status = [&p] (champin::Lang L)
        {
            const float g = p.engine.curGainDb.load();
            if (! p.engine.playingNow.load()) return juce::String();
            const auto s = (g >= 0 ? "+" : "") + juce::String (g, 1) + " dB";
            return (L == champin::Lang::ca ? juce::String::fromUTF8 ("Ara ajusta ") : L == champin::Lang::es ? juce::String ("Ahora ajusta ") : juce::String ("Riding ")) + s;
        };
        c.makeMore = [&p] { return std::make_unique<GenetEditor> (p); };
        return c;
    }
};
