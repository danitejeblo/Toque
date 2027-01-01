// ChampinAudio Orella · menús i botons compartits entre la portada i el panell «Més»
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "OrellaStrings.h"

namespace orella
{
inline juce::String headphoneShortName (int index) // sense la marca
{
    const auto& hp = headphones()[(size_t) index];
    const juce::String name (hp.name), brand (hp.brand);
    return brand.isNotEmpty() && name.startsWith (brand + " ") ? name.fromFirstOccurrenceOf (brand + " ", false, false) : name;
}

inline juce::String headphoneFullName (int index, int lang)
{
    return index == kNoneIndex ? trS (lang, S::hpNone).upToFirstOccurrenceOf (" (", false, false) : juce::String (headphones()[(size_t) index].name);
}

// Menú d'auriculars per tipus i marca. withOwn hi posa al davant els quatre de les targetes.
inline juce::PopupMenu headphoneMenu (int selected, int lang, bool withOwn)
{
    const auto& list = headphones();
    juce::PopupMenu menu;
    if (withOwn)
    {
        for (int i = 0; i < kFirstExtra; ++i) menu.addItem (i + 1, headphoneFullName (i, lang), true, i == selected);
        menu.addSeparator();
    }
    static constexpr S catNames[kNumCategories] = { S::catStudio, S::catHome, S::catWireless, S::catInEar };
    for (int cat = 0; cat < kNumCategories; ++cat)
    {
        juce::StringArray brands;
        for (int i = kFirstExtra; i < (int) list.size(); ++i)
            if (list[(size_t) i].category == cat) brands.addIfNotAlreadyThere (list[(size_t) i].brand);
        brands.sort (true);

        juce::PopupMenu catMenu;
        for (const auto& brand : brands)
        {
            std::vector<int> models;
            for (int i = kFirstExtra; i < (int) list.size(); ++i)
                if (list[(size_t) i].category == cat && brand == list[(size_t) i].brand) models.push_back (i);
            std::sort (models.begin(), models.end(), [] (int a, int b) { return headphoneShortName (a).compareNatural (headphoneShortName (b)) < 0; });

            if (models.size() == 1) // un sol model: directe, sense submenú
            {
                catMenu.addItem (models[0] + 1, juce::String (list[(size_t) models[0]].name), true, models[0] == selected);
                continue;
            }
            juce::PopupMenu sub;
            bool hasSel = false;
            for (int i : models) { sub.addItem (i + 1, headphoneShortName (i), true, i == selected); hasSel |= i == selected; }
            catMenu.addSubMenu (brand, sub, true, nullptr, hasSel);
        }
        menu.addSubMenu (trS (lang, catNames[cat]), catMenu, true, nullptr,
                         selected >= kFirstExtra && list[(size_t) selected].category == cat);
    }
    return menu;
}

inline juce::String listenName (int index, int lang)
{
    return juce::String::fromUTF8 (listenTargets()[(size_t) index].name[juce::jlimit (0, 2, lang)]);
}

// Maneres de sentir-los nets: substitueixen els presets de la portada
struct HearMode { const char* name[3]; float target, amount, bass, treble, xfeed; };
inline constexpr HearMode hearModes[] =
{
    { { "Neutre, per mesclar",         "Neutro, para mezclar",        "Neutral, for mixing" },        1, 100,  0,  0, 30 },
    { { "Neutre amb més greus (Harman)", "Neutro con más graves (Harman)", "Neutral, fuller lows (Harman)" }, 0, 100, 0, 0, 30 },
    { { "Per jutjar l'estèreo",        "Para juzgar el estéreo",      "To judge the stereo" },        1, 100,  0,  0,  0 },
    { { "Mescla de nit, sense cansar", "Mezcla de noche, sin cansar", "Late-night, easy on the ears" }, 1, 100, -1, -1, 55 },
    { { "Correcció suau",              "Corrección suave",            "Gentle correction" },          0,  60,  0,  0, 20 },
};
inline constexpr int kNumHearModes = (int) std::size (hearModes);

inline float param (OrellaProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }

inline int currentHearMode (OrellaProcessor& p) // -1 = un ajust propi
{
    auto is = [&p] (const char* id, float v) { return std::abs (param (p, id) - v) < 0.05f; };
    for (int i = 0; i < kNumHearModes; ++i)
    {
        const auto& m = hearModes[i];
        if (is ("target", m.target) && is ("amount", m.amount) && is ("bass", m.bass) && is ("treble", m.treble) && is ("xfeed", m.xfeed)) return i;
    }
    return -1;
}

inline void setHearMode (OrellaProcessor& p, int i)
{
    const auto& m = hearModes[i];
    const std::pair<const char*, float> v[] = { { "target", m.target }, { "amount", m.amount }, { "bass", m.bass }, { "treble", m.treble }, { "xfeed", m.xfeed } };
    for (auto& [id, x] : v)
    {
        auto* q = p.apvts.getParameter (id);
        q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (x)); q->endChangeGesture();
    }
    p.chooseListenAs (0);
}

inline juce::String hearName (OrellaProcessor& p, int lang) // el que se sent ara mateix
{
    const int as = p.currentSettings().listenAs, m = currentHearMode (p);
    if (as > 0) return listenName (as, lang);
    return m >= 0 ? juce::String::fromUTF8 (hearModes[m].name[juce::jlimit (0, 2, lang)]) : trS (lang, S::asOwn);
}

// Un sol menú: nets, com si fossin uns altres, o de broma
inline juce::PopupMenu hearMenu (OrellaProcessor& p, int lang)
{
    const int as = p.currentSettings().listenAs, mode = currentHearMode (p);
    juce::PopupMenu m;
    m.addSectionHeader (trS (lang, S::asNeutral));
    for (int i = 0; i < kNumHearModes; ++i)
        m.addItem (101 + i, juce::String::fromUTF8 (hearModes[i].name[juce::jlimit (0, 2, lang)]), true, as == 0 && i == mode);
    if (mode < 0) m.addItem (1, trS (lang, S::asOwn), true, as == 0); // torna als teus knobs
    m.addSectionHeader (trS (lang, S::asReal));
    for (int i = 1; i < (int) listenTargets().size(); ++i)
    {
        if (i == kFirstFun) m.addSectionHeader (trS (lang, S::asFun));
        m.addItem (i + 1, listenName (i, lang), true, i == as);
    }
    return m;
}
inline void hearChosen (OrellaProcessor& p, int index) { if (index >= 100) setHearMode (p, index - 100); else p.chooseListenAs (index); }

inline void showMenu (juce::PopupMenu m, juce::Component& target, std::function<void (int)> chosen)
{
    target.getLookAndFeel().setColour (juce::PopupMenu::headerTextColourId, champin::palettes::orella().accent);
    m.setLookAndFeel (&target.getLookAndFeel());
    juce::Component::SafePointer<juce::Component> safe (&target);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target).withMinimumWidth (juce::jmin (240, target.getWidth())),
                     [safe, chosen] (int r) { if (safe != nullptr && r > 0) chosen (r - 1); });
}

// Botó de pastilla: el títol petit a dalt, el valor a sota i la fletxa
class Pill : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Pill (champin::Palette p) : pal (p) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    std::function<void()> onClick;

    void setText (const juce::String& t, const juce::String& v, bool on)
    {
        if (t == title && v == value && on == active) return;
        title = t; value = v; active = on; repaint();
    }
    void resized() override
    {
        chevron.clear();
        const float cx = (float) getWidth() - 21.f, cy = (float) getHeight() * 0.5f;
        chevron.startNewSubPath (cx - 4, cy - 2); chevron.lineTo (cx, cy + 2); chevron.lineTo (cx + 4, cy - 2);
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (active ? pal.accent : pal.chip); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (active ? pal.accent : pal.ink.withAlpha (isMouseOver() ? 0.45f : 0.16f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.f);
        const auto ink = active ? pal.onAccent : pal.ink;
        auto t = getLocalBounds().withTrimmedLeft (22).withTrimmedRight (34).reduced (0, juce::jmax (3, getHeight() / 9));
        g.setFont (titleFont); g.setColour (ink.withAlpha (0.65f));
        g.drawText (title, t.removeFromTop (t.getHeight() * 2 / 5), juce::Justification::centredLeft, false);
        g.setFont (valueFont); g.setColour (ink);
        g.drawFittedText (value, t, juce::Justification::centredLeft, 1, 0.75f);
        g.strokePath (chevron, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
private:
    champin::Palette pal;
    juce::String title, value;
    bool active = false;
    juce::Path chevron;
    juce::Font titleFont { champin::ui (12.f) }, valueFont { champin::ui (16.f, true) };
};

// Portada: quins auriculars portes, com els vols sentir i la corba de debò
class FrontPanel : public juce::Component, private juce::Timer
{
public:
    FrontPanel (OrellaProcessor& p, juce::Component* liveView, juce::Component* oldPresets, champin::Palette pl)
        : proc (p), live (liveView), pal (pl), hpPill (pl), asPill (pl)
    {
        setInterceptsMouseClicks (false, true);
        addAndMakeVisible (hpPill); addAndMakeVisible (asPill);
        hpPill.onClick = [this] { showMenu (headphoneMenu (last.headphone, lang, true), hpPill, [this] (int i) { proc.chooseHeadphone (i); }); };
        asPill.onClick = [this] { showMenu (hearMenu (proc, lang), asPill, [this] (int i) { hearChosen (proc, i); }); };
        if (oldPresets != nullptr) { oldPresets->setAlpha (0.f); oldPresets->setInterceptsMouseClicks (false, false); oldPresets->setWantsKeyboardFocus (false); }
        if (live != nullptr) live->setAlpha (0.f); // el dibuix decoratiu deixa lloc a la corba real
        last.headphone = -1;
        startTimerHz (20);
    }
    static constexpr int kRowH = 50;
    void resized() override
    {
        auto top = juce::Rectangle<int> (40, 0, getWidth() - 80 - 78 - 14, kRowH); // a l'esquerra de l'A/B
        hpPill.setBounds (top.removeFromLeft ((top.getWidth() - 12) / 2)); top.removeFromLeft (12); asPill.setBounds (top);
        plot = getLocalBounds().reduced (40, 0).withTrimmedTop (kRowH + 44).withTrimmedBottom (20).toFloat();
        rebuild();
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (pal.ink.withAlpha (0.14f)); g.fillRect (plot.getX(), plot.getCentreY(), plot.getWidth(), 1.f);
        g.setFont (small); g.setColour (pal.ink.withAlpha (0.5f));
        for (int i = 0; i < 4; ++i)
            g.drawText (marks[i], juce::Rectangle<float> (plot.getX() + xFor (markHz[i]) - 25.f, plot.getBottom() + 3.f, 50.f, 14.f), juce::Justification::centred, false);
        g.setColour (pal.accent2.withAlpha (0.85f)); g.strokePath (raw, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved));
        g.setColour (pal.accent); g.strokePath (corr, juce::PathStrokeType (4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setFont (small);
        auto k = plot.withHeight (14.f).withY (plot.getY() - 19.f); // llegenda, per damunt de la corba
        g.setColour (pal.accent); g.drawText (trS (lang, S::legCorr), k, juce::Justification::centredRight, false);
        if (hasRaw) { g.setColour (pal.accent2.darker (0.35f)); g.drawText (trS (lang, S::legRaw), k, juce::Justification::centredLeft, false); }
    }
private:
    OrellaProcessor& proc; juce::Component* live; champin::Palette pal;
    Pill hpPill, asPill;
    juce::Rectangle<float> plot; juce::Path corr, raw; bool hasRaw = false;
    Settings last; int lang = -1; juce::String lastHear;
    juce::Font small { champin::ui (11.5f) };
    static constexpr double markHz[4] = { 50, 200, 1000, 5000 };
    const juce::String marks[4] { "50 Hz", "200", "1k", "5k" };

    float xFor (double f) const { return plot.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); }
    void rebuild()
    {
        corr.clear(); raw.clear();
        if (plot.getWidth() < 20 || last.headphone < 0) return;
        Settings full; full.headphone = last.headphone; full.target = last.target;
        hasRaw = last.headphone != kNoneIndex;
        const float unit = plot.getHeight() / 28.f; // ±14 dB
        for (int i = 0; i <= 160; ++i)
        {
            const double f = 20.0 * std::pow (1000.0, i / 160.0);
            const float x = plot.getX() + xFor (f);
            auto y = [&] (double db) { return plot.getCentreY() - unit * (float) juce::jlimit (-14.0, 14.0, db); };
            const float yc = y (responseDb (last, f)), yr = y (-responseDb (full, f));
            if (i == 0) { corr.startNewSubPath (x, yc); raw.startNewSubPath (x, yr); } else { corr.lineTo (x, yc); raw.lineTo (x, yr); }
        }
        if (! hasRaw) raw.clear();
    }
    void timerCallback() override
    {
        if (live != nullptr && live->isVisible() != isVisible()) setVisible (live->isVisible());
        const auto s = proc.currentSettings(); const int l = proc.getLanguage();
        const auto hear = hearName (proc, l);
        if (s == last && l == lang && hear == lastHear) return;
        last = s; lang = l; lastHear = hear;
        hpPill.setText (trS (l, S::hpTitle), headphoneFullName (juce::jlimit (0, (int) headphones().size() - 1, s.headphone), l), false);
        asPill.setText (trS (l, S::asTitle), hear, s.listenAs > 0);
        rebuild(); repaint();
    }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FrontPanel)
};
} // namespace orella
