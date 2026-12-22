// ChampinAudio Master Check · portada de la família (targeta del PDF); «Més» obre l'analitzador complet
#pragma once
#include "ChampinCardEditor.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"

class MasterCheckCardEditor : public champin::CardEditor
{
public:
    explicit MasterCheckCardEditor (MasterCheckProcessor& p) : champin::CardEditor (p, nullptr, make (p)) {}

private:
    struct Target { champin::Tr name; float lufs, ceiling; };
    static const std::vector<Target>& targets()
    {
        static const std::vector<Target> t = {
            { { "Spotify · −14 LUFS", "Spotify · −14 LUFS", "Spotify · −14 LUFS" }, -14.0f, -1.0f },
            { { "Apple Music · −16 LUFS", "Apple Music · −16 LUFS", "Apple Music · −16 LUFS" }, -16.0f, -1.0f },
            { { "YouTube · −14 LUFS", "YouTube · −14 LUFS", "YouTube · −14 LUFS" }, -14.0f, -1.0f },
            { { "Pop i electrònica · −9 LUFS", "Pop y electrónica · −9 LUFS", "Pop and electronic · −9 LUFS" }, -9.0f, -1.0f },
            { { "Club i EDM · −7 LUFS", "Club y EDM · −7 LUFS", "Club and EDM · −7 LUFS" }, -7.0f, -1.0f },
            { { "Pop-rock · −10 LUFS", "Pop-rock · −10 LUFS", "Pop-rock · −10 LUFS" }, -10.0f, -1.0f },
            { { "Balada i acústic · −12 LUFS", "Balada y acústico · −12 LUFS", "Ballad and acoustic · −12 LUFS" }, -12.0f, -1.0f },
            { { "Jazz i clàssica · −16 LUFS", "Jazz y clásica · −16 LUFS", "Jazz and classical · −16 LUFS" }, -16.0f, -1.5f },
            { { "Podcast i veu · −16 LUFS", "Podcast y voz · −16 LUFS", "Podcast and speech · −16 LUFS" }, -16.0f, -1.0f },
            { { "CD fort · −8 LUFS", "CD fuerte · −8 LUFS", "Loud CD · −8 LUFS" }, -8.0f, -0.3f },
        };
        return t;
    }

    static champin::CardConfig make (MasterCheckProcessor& p)
    {
        champin::CardConfig c;
        c.name = "master check"; c.hex = "#FFE14D"; c.pal = champin::palettes::master(); c.live = champin::LiveStyle::master;
        c.subtitle = { "Revisió del màster", "Revisión del máster", "Master review" };
        c.description = { "Revisa el màster abans d'enviar-lo: loudness, true peak, to i estèreo, amb un veredicte clar.",
                          "Revisa el máster antes de enviarlo: loudness, true peak, tono y estéreo, con un veredicto claro.",
                          "Checks the master before you send it: loudness, true peak, tone and stereo, with a clear verdict." };
        auto mark = [&p] { p.presetIndex = 0; };
        {
            champin::CardKnob k; k.label = { "Objectiu", "Objetivo", "Target" };
            k.lo = -20; k.hi = -5; k.step = 0.5; k.def = -14;
            k.get = [&p] { return (double) p.targetLufs.load(); };
            k.set = [&p, mark] (double v) { p.targetLufs = (float) v; mark(); };
            k.text = [] (double v) { return juce::String (v, 1) + " LUFS"; };
            c.knobs[0] = k;
        }
        {
            champin::CardKnob k; k.label = { "True peak", "True peak", "True peak" };
            k.lo = -3; k.hi = 0; k.step = 0.1; k.def = -1;
            k.get = [&p] { return (double) p.targetCeiling.load(); };
            k.set = [&p, mark] (double v) { p.targetCeiling = (float) v; mark(); };
            k.text = [] (double v) { return juce::String (v, 1) + " dBTP"; };
            c.knobs[1] = k;
        }
        {
            champin::CardKnob k; k.label = { "Banda", "Banda", "Band" };
            k.lo = 0; k.hi = 1; k.step = 1; k.def = 0;
            k.get = [&p] { return p.monitorMode.load() == 3 ? 1.0 : 0.0; };
            k.set = [&p] (double v) { if (v > 0.5) p.monitorMode = 3; else if (p.monitorMode.load() == 3) p.monitorMode = 0; };
            k.text = [] (double v) { return v > 0.5 ? juce::String::fromUTF8 ("Greus < 150 Hz") : juce::String::fromUTF8 ("Tot l'espectre"); };
            c.knobs[2] = k;
        }
        {
            champin::CardKnob k; k.label = { "Estèreo", "Estéreo", "Stereo" };
            k.lo = 0; k.hi = 2; k.step = 1; k.def = 0;
            k.get = [&p] { const int m = p.monitorMode.load(); return m == 1 ? 1.0 : m == 2 ? 2.0 : 0.0; };
            k.set = [&p] (double v) { const int m = juce::roundToInt (v); if (m > 0) p.monitorMode = m; else if (p.monitorMode.load() != 3) p.monitorMode = 0; };
            k.text = [] (double v) { const int m = juce::roundToInt (v); return juce::String (m == 1 ? "Mono" : m == 2 ? "Side" : "L / R"); };
            c.knobs[3] = k;
        }
        c.presetNames = [] (champin::Lang L) { juce::StringArray s; for (auto& t : targets()) s.add (champin::tr (t.name, L)); return s; };
        c.getPreset = [&p] { return p.presetIndex.load() == 0 && p.cardPreset.load() < 0 ? -1 : p.cardPreset.load(); };
        c.setPreset = [&p] (int i)
        {
            if (i < 0 || i >= (int) targets().size()) return;
            p.cardPreset = i; p.targetLufs = targets()[(size_t) i].lufs; p.targetCeiling = targets()[(size_t) i].ceiling; p.presetIndex = 0;
        };
        c.getLang = [&p] { return (champin::Lang) juce::jlimit (0, 2, p.uiLang.load()); };
        c.setLang = [&p] (champin::Lang l) { p.uiLang = (int) l; };
        auto res = std::make_shared<mc::Results>();
        c.series = [&p, res] (std::vector<float>& out)
        {
            p.getSnapshot (*res);
            const int n = juce::jmin (res->historyCount, 120);
            for (int i = 0; i < n; ++i)
            {
                const int idx = (res->historyStart + res->historyCount - n + i) % mc::kHistoryLen;
                out.push_back (juce::jlimit (0.0f, 1.0f, (res->history[(size_t) ((idx + mc::kHistoryLen) % mc::kHistoryLen)] + 30.0f) / 30.0f));
            }
        };
        c.marker = [&p] { return juce::jlimit (0.0f, 1.0f, (p.targetLufs.load() + 30.0f) / 30.0f); };
        c.status = [&p, res] (champin::Lang L)
        {
            if (! res->integratedValid) return juce::String (L == champin::Lang::ca ? juce::String::fromUTF8 ("Reprodueix el tema sencer per tenir el veredicte.")
                                                          : L == champin::Lang::es ? juce::String::fromUTF8 ("Reproduce el tema entero para tener el veredicto.")
                                                                                   : juce::String ("Play the whole song to get the verdict."));
            const float d = res->integrated - p.targetLufs.load();
            const bool tpOk = res->truePeakMax <= p.targetCeiling.load() + 0.05f;
            juce::String s = juce::String (res->integrated, 1) + " LUFS  ·  TP " + juce::String (res->truePeakMax, 1) + " dBTP  ·  ";
            if (std::abs (d) <= 1.0f && tpOk) s << (L == champin::Lang::ca ? juce::String::fromUTF8 ("A punt per enviar") : L == champin::Lang::es ? juce::String::fromUTF8 ("Listo para enviar") : juce::String ("Ready to send"));
            else if (! tpOk) s << (L == champin::Lang::ca ? juce::String::fromUTF8 ("Baixa el sostre del limitador") : L == champin::Lang::es ? juce::String::fromUTF8 ("Baja el techo del limitador") : juce::String ("Lower the limiter ceiling"));
            else if (d < 0) s << (L == champin::Lang::ca ? juce::String::fromUTF8 ("Fluix: puja ") : L == champin::Lang::es ? juce::String::fromUTF8 ("Flojo: sube ") : juce::String ("Quiet: raise ")) << juce::String (-d, 1) << " dB";
            else s << (L == champin::Lang::ca ? juce::String::fromUTF8 ("Fort: baixa ") : L == champin::Lang::es ? juce::String::fromUTF8 ("Fuerte: baja ") : juce::String ("Loud: lower ")) << juce::String (d, 1) << " dB";
            return s;
        };
        c.actionLabel = { "REINICIA", "REINICIAR", "RESET" };
        c.onAction = [&p] { p.requestReset(); };
        c.abTip = { "Compara dos objectius (A i B)", "Compara dos objetivos (A y B)", "Compare two targets (A and B)" };
        c.makeMore = [&p] { return std::make_unique<MasterCheckEditor> (p); };
        return c;
    }
};
