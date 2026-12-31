// ChampinAudio Masclet — interfície de treball: masclets a dalt, corbes o ritme al mig, i a sota tot el que es toca
#pragma once
#include <JuceHeader.h>
#include "../../ChampinShared/ChampinCard.h"
#include "PluginProcessor.h"
#include "MascletCurveView.h"
#include "MascletPads.h"
#include "MascletGroove.h"

// Knob amb nom i valor a la vista
class MascletKnob : public juce::Component
{
public:
    juce::Slider s; champin::Tr name {};
    MascletKnob (champin::Palette p, bool bigOne) : pal (p), big (bigOne), f1 (champin::ui (bigOne ? 20.0f : 14.5f, ! bigOne)), f2 (champin::ui (14.0f))
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true); s.onValueChange = [this] { repaint(); }; addAndMakeVisible (s);
    }
    void bind (juce::AudioProcessorValueTreeState& st, const juce::String& id)
    {
        att.reset(); par = st.getParameter (id); att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, id, s);
        if (par != nullptr) s.setDoubleClickReturnValue (true, par->convertFrom0to1 (par->getDefaultValue())); repaint();
    }
    void setColour (juce::Colour c) { s.getProperties().set ("acc", (juce::int64) c.getARGB()); }
    void setHelp (const juce::String& h) { s.setTooltip (h); }
    void setText (const juce::String& t, const juce::String& sub = {}) { title = t; what = sub; resized(); repaint(); }
    void release() { att.reset(); }
    void resized() override { auto b = getLocalBounds(); const int d = juce::jmin (b.getWidth(), b.getHeight() - (title.isEmpty() ? 22 : big ? 44 : 34)); s.setBounds (b.removeFromTop (d).withSizeKeepingCentre (d, d)); }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().withTop (s.getBottom()); g.setColour (pal.ink); g.setFont (f1); if (title.isNotEmpty()) g.drawText (title, b.removeFromTop (big ? 24 : 17), juce::Justification::centred, false);
        g.setColour (pal.ink.withAlpha (0.78f)); g.setFont (f2); if (par != nullptr) g.drawText (what.isEmpty() ? par->getCurrentValueAsText() : what + "  " + par->getCurrentValueAsText(), b.removeFromTop (16), juce::Justification::centred, false);
    }
private:
    champin::Palette pal; bool big; juce::Font f1, f2; juce::String title, what; juce::RangedAudioParameter* par = nullptr; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// Play i stop, amb el dibuix a dins
class MascletPlay : public juce::Button
{
public:
    explicit MascletPlay (champin::Palette p) : juce::Button ("play"), pal (p), font (champin::ui (15.0f, true)) { tri.addTriangle (0, 0, 0, 14, 12, 7); }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat().reduced (0.5f); const bool on = getToggleState(); g.setColour ((on ? pal.accent2 : pal.accent).brighter (down ? -0.1f : over ? 0.12f : 0.0f)); g.fillRoundedRectangle (b, b.getHeight() * 0.5f);
        g.setColour (pal.onAccent); const float y = b.getCentreY() - 7; if (on) g.fillRoundedRectangle (b.getX() + 17, y + 1, 12, 12, 2); else g.fillPath (tri, juce::AffineTransform::translation (b.getX() + 18, y));
        g.setFont (font); g.drawText (getButtonText(), b.withTrimmedLeft (38).withTrimmedRight (12), juce::Justification::centredLeft, false);
    }
private:
    champin::Palette pal; juce::Font font; juce::Path tri;
};

// Etiqueta que s'arrossega fora del plugin: porta un fitxer acabat de fer
class MascletDrag : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<juce::File()> make; juce::String text;
    explicit MascletDrag (champin::Palette p) : pal (p), font (champin::ui (14.5f, true)) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced (0.5f); g.setColour (isMouseOver() ? pal.chip.brighter (0.12f) : pal.chip); g.fillRoundedRectangle (b, 8); g.setColour (pal.accent);
        for (int i = 0; i < 6; ++i) g.fillEllipse (b.getX() + 11 + (i % 2) * 5, b.getCentreY() - 7 + (i / 2) * 5, 2.6f, 2.6f);
        g.setColour (pal.ink); g.setFont (font); g.drawText (text, b.withTrimmedLeft (26).withTrimmedRight (8), juce::Justification::centredLeft, false);
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent&) override { sent = false; }
    void mouseDrag (const juce::MouseEvent& e) override { if (! sent && e.getDistanceFromDragStart() > 5 && make) { sent = true; const auto f = make(); if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); } }
private:
    champin::Palette pal; juce::Font font; bool sent = false;
};

class MascletBody : public juce::Component, private juce::Timer
{
public:
    static constexpr int kW = 1080, kH = 760;
    explicit MascletBody (MascletProcessor&);
    ~MascletBody() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void pickVoice (int v, bool play);
    void setView (int);                    // 0 so, 1 ritme
    void setPage (int);                    // invents, ajustos fins, tot el kit
    void addInvent (int type);
    std::function<void (int)> onSize; void showSize (int pct) { sizePct = pct; }
private:
    void timerCallback() override; void refreshTexts(); void bind(); void layoutInvents (bool force); void inventMenu(); void options();
    champin::Lang lang() const { return (champin::Lang) proc.getLanguage(); }
    juce::String t (const champin::Tr& x) const { return champin::tr (x, lang()); }
    juce::String invId (int slot) const { return MascletProcessor::pid (voice, "inv") + juce::String (slot + 1); }
    float value (const juce::String& id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    MascletProcessor& proc; champin::CardLook look;
    MascletPads pads; MascletCurveView curves; MascletGroove groove;
    juce::ComboBox kitBox, styleBox, invBox[4], modelBox, clickBox;
    juce::TextButton prev, next, undo, redo, diceKit, langBtn[3], optBtn, grooveBtn, luck, pageBtn[3], follow, newGroove, chip[4], addBtn;
    MascletKnob main[4], inv[4], pol[6], bus[6], swing; MascletDrag dragVoice, dragLoop, dragMidi; MascletPlay play;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> invAtt[4], modelAtt, clickAtt; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> followAtt;
    juce::Rectangle<int> live, left, right, foot; juce::Font big, small, foots; juce::MemoryBlock slot[2]; bool sideB = false; int voice = 0, view = 0, page = 0, shownKit = -2, shownStyle = -3, quiet = 0, used = -1, sizePct = 100; float mL = 0, mR = 0; juce::String help;
};

class MascletEditor : public juce::AudioProcessorEditor
{
public:
    // Finestra de mida fixa, com la resta de la família: la tria l'usuari al menú «Mida» i val per a tots els Masclets
    static constexpr int kSizes[] { 80, 100, 115, 130, 150, 175 };
    explicit MascletEditor (MascletProcessor& p) : AudioProcessorEditor (p), body (p)
    {
        addAndMakeVisible (body); setResizable (false, false); body.onSize = [this] (int pct) { settings().setValue ("mida", pct); settings().saveIfNeeded(); apply (pct); }; apply (preferred());
    }
    void resized() override { if (getWidth() < 100) return; body.setTransform (juce::AffineTransform::scale ((float) getWidth() / MascletBody::kW)); body.setBounds (0, 0, MascletBody::kW, MascletBody::kH); }
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff2a2c30)); }
    MascletBody body;
private:
    static juce::PropertiesFile& settings()
    {
        static juce::PropertiesFile f ([] { juce::PropertiesFile::Options o; o.applicationName = "Masclet"; o.filenameSuffix = "settings"; o.folderName = "ChampinAudio"; o.osxLibrarySubFolder = "Application Support"; return o; }());
        return f;
    }
    // si encara no se n'ha triat cap, la més gran que hi càpiga amb folgança
    static int preferred()
    {
        if (const int s = settings().getIntValue ("mida", 0); s >= kSizes[0] && s <= 175) return s;
        int best = 100; if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) for (int s : kSizes) if (s <= 130 && MascletBody::kH * s / 100 < d->userBounds.getHeight() - 170 && MascletBody::kW * s / 100 < d->userBounds.getWidth() - 60) best = s;
        return best;
    }
    void apply (int pct) { body.showSize (pct); setSize (MascletBody::kW * pct / 100, MascletBody::kH * pct / 100); }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MascletEditor)
};
