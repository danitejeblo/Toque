// ChampinAudio Fusta — tipografies incrustades (SIL OFL: Young Serif, Fira Sans)
#pragma once
#include <JuceHeader.h>
#include "BinaryData.h"

namespace fusta::fonts
{
inline juce::Typeface::Ptr load (const char* data, int size) { return juce::Typeface::createSystemTypefaceFor (data, (size_t) size); }

inline juce::Font title (float h)
{
    static auto t = load (BinaryData::YoungSerifRegular_ttf, BinaryData::YoungSerifRegular_ttfSize);
    return juce::Font (juce::FontOptions (t).withHeight (h));
}

inline juce::Font ui (float h, bool bold = false)
{
    static auto r = load (BinaryData::FiraSansRegular_ttf, BinaryData::FiraSansRegular_ttfSize);
    static auto b = load (BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
    return juce::Font (juce::FontOptions (bold ? b : r).withHeight (h));
}

// text amb espaiat entre lletres (per a rètols en majúscules)
inline void drawTracked (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, const juce::Font& f,
                         float tracking, juce::Justification j)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, s, 0, 0);
    float total = 0;
    for (int i = 0; i < ga.getNumGlyphs(); ++i) total += ga.getGlyph (i).getBounds().getWidth();
    juce::Font ff (f);
    ff.setExtraKerningFactor (tracking);
    g.setFont (ff);
    g.drawText (s, r, j, false);
    juce::ignoreUnused (total);
}
} // namespace fusta::fonts
