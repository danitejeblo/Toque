// ChampinAudio Pimentó · el plat: una espiral de pols de pimentó on
//   al voltant = freqüència (com un rellotge: greus a baix a l'esquerra, aguts a baix a la dreta)
//   cap a fora = més, cap a dins = menys
// Cada ingredient viu en el seu quart de plat i no en pot eixir: els punts mai es creuen ni salten.
#pragma once
#include <JuceHeader.h>
#include <complex>
#include "PluginProcessor.h"
#include "../../ChampinShared/ChampinCard.h"

namespace pimento
{
constexpr const char* kId[4] = { "terra", "fusta", "cara", "aire" };      // els ID interns no canvien
constexpr float kLo[4] = { 30, 200, 900, 5000 }, kHi[4] = { 200, 900, 5000, 20000 };
constexpr juce::uint32 kCol[4] = { 0xfff2b441, 0xffff7a35, 0xfffff0d8, 0xff9fd6d2 };
constexpr juce::uint32 kPowder[4] = { 0xffffb028, 0xffff5a1e, 0xffffe2b8, 0xff54c8c8 };    // la pols de cada quart
inline const champin::Tr kName[4] = { { "Fumet", "Fumet", "Stock" }, { "Sofregit", "Sofrito", "Sofrito" },
                                      { "Sal", "Sal", "Salt" },      { "Aire", "Aire", "Air" } };

inline juce::String comma (float v, int dec) { return juce::String (v, dec).replaceCharacter ('.', ','); }
inline juce::String hzText (double v)  { return v < 1000.0 ? juce::String (juce::roundToInt (v)) : comma ((float) v / 1000.0f, v < 10000.0 ? 2 : 1) + "k"; }
inline juce::String hzUnit (double v)  { return v < 1000.0 ? hzText (v) + " Hz" : hzText (v).dropLastCharacters (1) + " kHz"; }
inline juce::String dbText (double v)  { return (v > 0.049 ? "+" : "") + comma (std::abs (v) < 0.05 ? 0.0f : (float) v, 1); }
inline juce::String noteText (float hz)
{
    static const char* n[12] = { "Do", "Do#", "Re", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si" };
    const int m = juce::roundToInt (69.0f + 12.0f * std::log2 (hz / 440.0f));
    return n[((m % 12) + 12) % 12];
}

// dibuixets dels ingredients: només a les fitxes
struct Icons
{
    juce::Path bowl, steam, veg[3], salt, air;
    Icons()
    {
        bowl.startNewSubPath (-13.0f, 0.0f);
        bowl.cubicTo (-12.0f, 17.0f, 12.0f, 17.0f, 13.0f, 0.0f);
        bowl.closeSubPath();
        bowl.addRectangle (-16.0f, -2.0f, 32.0f, 2.6f);
        for (float x : { -7.0f, 0.0f, 7.0f })
        { steam.startNewSubPath (x, -6.0f); steam.cubicTo (x + 6.0f, -11.0f, x - 6.0f, -16.0f, x, -22.0f); }
        const float vx[3] = { -7, 6, 4 }, vy[3] = { 1, -5, 8 }, vr[3] = { 9, 7.5f, 6 };
        for (int i = 0; i < 3; ++i) veg[i].addEllipse (vx[i] - vr[i], vy[i] - vr[i] * 0.85f, vr[i] * 2.0f, vr[i] * 1.7f);
        const float sx[4] = { 0, -12, 10, 11 }, sy[4] = { 0, 7, -9, 8 }, sr[4] = { 10, 5.5f, 4.5f, 3.5f };
        for (int i = 0; i < 4; ++i)
        {
            salt.startNewSubPath (sx[i], sy[i] - sr[i]);
            salt.lineTo (sx[i] + sr[i] * 0.85f, sy[i]); salt.lineTo (sx[i], sy[i] + sr[i]); salt.lineTo (sx[i] - sr[i] * 0.85f, sy[i]);
            salt.closeSubPath();
        }
        const float ax[4] = { 0, 12, -12, 8 }, ay[4] = { 0, -10, -6, 11 }, ar[4] = { 11, 5.5f, 4, 3 };
        for (int i = 0; i < 4; ++i) air.addEllipse (ax[i] - ar[i], ay[i] - ar[i], ar[i] * 2.0f, ar[i] * 2.0f);
    }
    void draw (juce::Graphics& g, int i, juce::Point<float> p, float s) const
    {
        const auto t = juce::AffineTransform::scale (s).translated (p.x, p.y);
        const juce::PathStrokeType line (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        g.setColour (juce::Colour (kCol[i]));
        if (i == 0)      { g.fillPath (bowl, t); g.strokePath (steam, line, t); }
        else if (i == 1) { const juce::uint32 c[3] = { 0xffd9481f, 0xfff07a2e, 0xff8aab3f };
                           for (int k = 0; k < 3; ++k) { g.setColour (juce::Colour (c[k])); g.fillPath (veg[k], t); } }
        else if (i == 2) g.fillPath (salt, t);
        else             g.strokePath (air, line, t);
    }
};

class PlatView : public juce::Component
{
public:
    PlatView (PimentoAudioProcessor& p, champin::Palette c)
        : proc (p), pal (c), big (champin::serif (30.0f)), mid (champin::ui (14.0f, true)), small (champin::ui (11.0f, true)), tiny (champin::ui (10.5f))
    {
        juce::Random r (11);
        grains.resize ((size_t) kGrains);
        for (size_t i = 0; i < grains.size(); ++i)
        {
            auto& g = grains[i];
            const float t = std::sqrt ((float) i / (float) grains.size() * (1.0f - kU0 * kU0) + kU0 * kU0);   // densitat pareja en tot el plat
            const float turns = (t - kU0) / (1.0f - kU0) * kTurns;
            const float gauss = (r.nextFloat() + r.nextFloat() + r.nextFloat() - 1.5f) / 1.5f;
            const bool stray = r.nextFloat() < 0.16f;
            g.u = t; g.angle = turns - std::floor (turns);
            g.off = gauss * (stray ? 6.5f : 2.7f);
            g.lum = (stray ? 0.25f : 0.42f) + 0.5f * std::pow (r.nextFloat(), 2.0f);
            g.phase = r.nextFloat(); g.speed = 0.8f + 1.8f * r.nextFloat();
            g.jump = std::pow (r.nextFloat(), 3.0f);
            g.size = r.nextFloat() < 0.12f ? 2 : r.nextFloat() < 0.5f ? 1 : 0;
        }
        dust.resize (900);
        for (auto& d : dust) d = { r.nextFloat(), r.nextFloat(), r.nextFloat(), 0.05f + 0.07f * r.nextFloat() };
        for (int s = 0; s < 3; ++s)
            for (int y = 0; y < 5; ++y)
                for (int x = 0; x < 5; ++x)
                {
                    const float d2 = (float) ((x - 2) * (x - 2) + (y - 2) * (y - 2)), sg = s == 0 ? 0.55f : s == 1 ? 0.95f : 1.9f;
                    const float v = std::exp (-d2 / (2.0f * sg));
                    kernel[s][y][x] = v < 0.05f ? 0 : juce::roundToInt (v * 256.0f);
                }
        for (int i = 0; i < 4; ++i) { shownF[i] = std::log2 (freqOf (i)); shownG[i] = value (i, "G"); shownQ[i] = value (i, "Q"); shownT[i] = value (i, "T"); shownW[i] = i > 0 ? value (i, "W") : 0.0f; live[i] = 1.0f; }
        cutF[0] = cutHz (0); cutF[1] = cutHz (1);
        level.fill (0.0f); levelTarget.fill (0.0f); db.fill (0.0f);
        buildTint();
    }
    ~PlatView() override { proc.taste.store (-1); }

    // --- cap a fora
    std::function<void (int)> onSelect;
    int selected() const { return sel; }
    void select (int b) { if (b != sel) { sel = b; if (onSelect) onSelect (b); } }
    void setLang (champin::Lang l) { lang = l; }
    void setBurning (float b) { burn = b; }
    juce::Point<float> cutTab (int c) const { return cutAt (c); }
    juce::Point<float> handle (int i) const { return at (phiOf (std::exp2 (shownF[i])), kR + shownG[i] * kPxDb); }
    float freqOf (int i) const      // la que sona de veritat, amb l'escala aplicada
    {
        const float f = value (i, "F");
        return i == 3 ? f : snapToScale (f, (int) proc.apvts.getRawParameterValue ("key")->load(), (int) proc.apvts.getRawParameterValue ("scale")->load());
    }
    float curveDb (float hz) const { return juce::jlimit (-24.0f, 24.0f, response (hz)); }

    static float phiOf (float hz)   // graus, en sentit horari des de baix
    {
        int z = 0; while (z < 3 && hz > kHi[z]) ++z;
        return kGap + ((float) z + juce::jlimit (0.0f, 1.0f, std::log (hz / kLo[z]) / std::log (kHi[z] / kLo[z]))) * kSpan;
    }
    static float hzOf (float phi)
    {
        const float x = juce::jlimit (0.0f, 3.9999f, (phi - kGap) / kSpan);
        const int z = (int) x;
        return kLo[z] * std::pow (kHi[z] / kLo[z], x - (float) z);
    }

    //==========================================================================
    void resized() override
    {
        centre = getLocalBounds().toFloat().getCentre();
        const int w = juce::jmax (2, getWidth() * 2), h = juce::jmax (2, getHeight() * 2);
        back = juce::Image (juce::Image::RGB, w, h, true, juce::SoftwareImageType());
        front = juce::Image (juce::Image::RGB, w, h, true, juce::SoftwareImageType());
        juce::Graphics g (back);
        g.addTransform (juce::AffineTransform::scale (2.0f));
        g.fillAll (juce::Colour (kFloor));
        juce::ColourGradient glow (juce::Colour (0xff4a140a), centre.x, centre.y, juce::Colour (kFloor), centre.x, centre.y - 236.0f, true);
        glow.addColour (0.55, juce::Colour (0xff3a0f08));
        g.setGradientFill (glow); g.fillAll();
        // creu del plat: els quatre quarts
        g.setColour (pal.ink.withAlpha (0.10f));
        for (int i = 0; i <= 4; ++i)
        {
            const float ph = kGap + kSpan * (float) i;
            g.drawLine ({ at (ph, 62.0f), at (ph, 206.0f) }, 1.0f);
        }
        // hertzs al voltant
        g.setFont (tiny); g.setColour (pal.ink.withAlpha (0.62f));
        for (float f : { 50.0f, 100.0f, 200.0f, 400.0f, 900.0f, 2000.0f, 5000.0f, 10000.0f })
        {
            const auto p = at (phiOf (f), f == 200.0f || f == 5000.0f ? 224.0f : 232.0f);
            g.drawText (f < 1000 ? juce::String ((int) f) : juce::String ((int) f / 1000) + "k", juce::Rectangle<float> (34, 13).withCentre (p), juce::Justification::centred, false);
        }
        tick (0.0f);
    }

    // un fotograma. dt en segons
    void tick (float dt)
    {
        time += dt;
        const float ease = 1.0f - std::exp (-dt * 13.0f), fast = 1.0f - std::exp (-dt * 45.0f);
        for (int i = 0; i < 4; ++i)
        {
            const float e = i == drag ? fast : ease;
            shownF[i] += e * (std::log2 (freqOf (i)) - shownF[i]);
            shownG[i] += e * (value (i, "G") - shownG[i]);
            shownQ[i] += e * (value (i, "Q") - shownQ[i]);
            shownT[i] += ease * (value (i, "T") - shownT[i]);
            shownW[i] += ease * ((i > 0 ? value (i, "W") : 0.0f) - shownW[i]);
            focus[i]  += ease * ((i == drag || (drag < 0 && i == hover) ? 1.0f : 0.0f) - focus[i]);
        }
        shownPim += ease * (proc.apvts.getRawParameterValue ("pim")->load() - shownPim);
        rings += ease * ((drag >= 0 ? 1.0f : 0.0f) - rings);

        for (int c = 0; c < 2; ++c) cutF[c] *= std::pow (cutHz (c) / cutF[c], drag == 4 + c ? fast : ease);

        listen (dt);
        // Colp i cos: la pols respira amb cada colp; la corba blanca diu fins on arriba
        shownHit = juce::jmax (proc.hit.exchange (0.0f), shownHit * std::exp (-dt * 11.0f));
        playing += (1.0f - std::exp (-dt * 8.0f)) * ((silence < 0.3f && loud > 0.02f ? 1.0f : 0.0f) - playing);
        bool breathes = false;
        for (int i = 0; i < 4; ++i)
        {
            live[i] = 1.0f + playing * (share (shownT[i], shownHit) - 1.0f);
            breathes = breathes || std::abs (shownT[i]) > 0.01f;
        }
        fillTable (db, false);
        if (breathes) fillTable (dust3, true); else dust3 = db;
        renderPowder();
        rebuildCurve();
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.drawImage (front, getLocalBounds().toFloat());

        // 0 dB, sempre; els altres cercles només mentre arrossegues
        g.setColour (pal.ink.withAlpha (0.34f));
        g.strokePath (zeroRing, juce::PathStrokeType (1.2f));
        if (rings > 0.02f)
        {
            g.setFont (tiny);
            for (int d : { -12, -6, 6, 12 })
            {
                const float r = kR + (float) d * kPxDb;
                g.setColour (pal.ink.withAlpha (0.16f * rings));
                g.drawEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 1.0f);
                g.setColour (juce::Colour (kFloor).withAlpha (0.8f * rings));
                g.fillRoundedRectangle (juce::Rectangle<float> (26, 13).withCentre (at (0.0f, r)), 6.0f);
                g.setColour (pal.ink.withAlpha (0.85f * rings));
                g.drawText ((d > 0 ? "+" : "") + juce::String (d), juce::Rectangle<float> (26, 12).withCentre (at (0.0f, r)), juce::Justification::centred, false);
            }
        }
        // notes de l'escala
        const int sc = (int) proc.apvts.getRawParameterValue ("scale")->load(), key = (int) proc.apvts.getRawParameterValue ("key")->load();
        if (sc > 0)
            for (int n = 23; n < 112; ++n)
            {
                const int deg = ((n - key) % 12 + 12) % 12;
                if (! (scaleMask (sc) & (1 << deg))) continue;
                const float hz = 440.0f * std::exp2 ((n - 69) / 12.0f);
                if (hz < kLo[0] || hz > kLo[3]) continue;
                const auto p = at (phiOf (hz), 204.0f);
                const float s = deg == 0 ? 3.2f : 1.5f;
                g.setColour (deg == 0 ? pal.accent2 : pal.ink.withAlpha (0.6f));
                g.fillEllipse (p.x - s, p.y - s, s * 2.0f, s * 2.0f);
            }

        // la corba de veritat, amb el color de cada quart
        g.setColour (juce::Colour (kFloor).withAlpha (0.55f)); g.strokePath (curve, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved));
        g.setColour (pal.ink); g.strokePath (curve, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));

        drawCuts (g);
        for (int i = 0; i < 4; ++i) drawHandle (g, i);
        drawHeart (g);
    }

    //==========================================================================
    void mouseMove (const juce::MouseEvent& e) override
    {
        overCutNow = overCut (e.position);
        const int q = overCutNow >= 0 ? 1 : overNub (e.position);
        hover = inHeart (e.position) ? -1 : quarter (e.position);
        heart = inHeart (e.position);
        setMouseCursor (heart ? juce::MouseCursor::UpDownResizeCursor : q != 0 ? juce::MouseCursor::PointingHandCursor
                        : hover >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; heart = false; overCutNow = -1; }

    void mouseDown (const juce::MouseEvent& e) override
    {
        lastMouse = e.position; drag = -1; nub = 0; pimDrag = false;
        if (inHeart (e.position))
        {
            pimDrag = true; pimValue = proc.apvts.getRawParameterValue ("pim")->load();
            proc.apvts.getParameter ("pim")->beginChangeGesture();
            return;
        }
        if (const int c = overCut (e.position); c >= 0)
        {
            drag = 4 + c; cutPhi = phiOf (juce::jlimit (30.0f, 20000.0f, cutHz (c)));
            proc.apvts.getParameter (c == 0 ? "locut" : "hicut")->beginChangeGesture();
            return;
        }
        nub = overNub (e.position);
        drag = nub != 0 ? sel : quarter (e.position);
        if (drag < 0) return;
        select (drag);
        if (nub != 0) { param (drag, "Q")->beginChangeGesture(); return; }
        const float g0 = value (drag, "G"), stick = g0 > 0.01f ? 1.0f : g0 < -0.01f ? -1.0f : 0.0f;
        ghost = at (phiOf (value (drag, "F")), kR + (g0 * (12.0f - kStick) / 12.0f + stick * kStick) * kPxDb);      // el punt parteix d'on és: agafar no el mou
        param (drag, "F")->beginChangeGesture(); param (drag, "G")->beginChangeGesture();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const auto d = (e.position - lastMouse) * (e.mods.isShiftDown() ? 0.2f : 1.0f);
        lastMouse = e.position;
        if (pimDrag)
        {
            pimValue = juce::jlimit (0.0f, 1.0f, pimValue - d.y / 180.0f);
            proc.apvts.getParameter ("pim")->setValueNotifyingHost (pimValue);
            return;
        }
        if (drag < 0) return;
        if (drag >= 4)      // el filtre corre per la vora
        {
            const int c = drag - 4;
            cutPhi = juce::jlimit (c == 0 ? kGap : phiOf (3000.0f), c == 0 ? phiOf (400.0f) : 360.0f - kGap,
                                   cutPhi + wrap (polar (e.position).x - polar (e.position - d).x) * (e.mods.isShiftDown() ? 0.2f : 1.0f));
            set (proc.apvts.getParameter (c == 0 ? "locut" : "hicut"), juce::jlimit (c == 0 ? 30.0f : 3000.0f, c == 0 ? 400.0f : 20000.0f, hzOf (cutPhi)));
            return;
        }
        if (nub != 0)
        {
            const float f = phiOf (freqOf (drag));
            const float half = juce::jmax (0.15f, std::abs (std::log2 (hzOf (juce::jlimit (kGap, 360.0f - kGap, wrap (polar (e.position).x - f) + f)) / hzOf (f))));
            set (param (drag, "Q"), juce::jlimit (0.3f, 6.0f, 0.5f / std::sinh (half * 0.693147f)));
            return;
        }
        // el punt fa exactament el mateix camí que el ratolí, sense eixir del seu quart
        auto p = polar (ghost + d);
        const float mid0 = kGap + kSpan * ((float) drag + 0.5f);
        const float ph = mid0 + juce::jlimit (-kSpan * 0.5f, kSpan * 0.5f, wrap (p.x - mid0));
        const float r = juce::jlimit (kR - 12.0f * kPxDb, kR + 12.0f * kPxDb, p.y);
        ghost = at (ph, r);
        const float raw = (r - kR) / kPxDb;                                         // el zero s'enganxa una mica, sense bots
        const float gain = std::copysign (juce::jmax (0.0f, std::abs (raw) - kStick) * 12.0f / (12.0f - kStick), raw);
        set (param (drag, "F"), juce::jlimit (kLo[drag], kHi[drag], kLo[drag] * std::pow (kHi[drag] / kLo[drag], (ph - kGap) / kSpan - (float) drag)));
        set (param (drag, "G"), gain);
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (pimDrag) proc.apvts.getParameter ("pim")->endChangeGesture();
        else if (drag >= 4) proc.apvts.getParameter (drag == 4 ? "locut" : "hicut")->endChangeGesture();
        else if (drag >= 0 && nub != 0) param (drag, "Q")->endChangeGesture();
        else if (drag >= 0) { param (drag, "F")->endChangeGesture(); param (drag, "G")->endChangeGesture(); }
        drag = -1; nub = 0; pimDrag = false;
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (inHeart (e.position)) { gesture (proc.apvts.getParameter ("pim"), 0.3f); return; }
        if (const int c = overCut (e.position); c >= 0) { gesture (proc.apvts.getParameter (c == 0 ? "locut" : "hicut"), c == 0 ? 30.0f : 20000.0f); return; }
        const int i = quarter (e.position);
        if (i >= 0) gesture (param (i, "G"), 0.0f);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const float d = std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : w.deltaX;
        const int i = inHeart (e.position) ? -1 : quarter (e.position);
        if (i < 0 || d == 0.0f) return;
        select (i);
        gesture (param (i, "Q"), juce::jlimit (0.3f, 6.0f, value (i, "Q") * std::exp (d * 0.8f)));
    }

    static constexpr float kR = 139.0f, kPxDb = 5.5f, kGap = 8.0f, kSpan = (360.0f - 2.0f * kGap) / 4.0f;

private:
    struct Grain { float u, angle, off, lum, phase, speed, jump; int size; };
    struct Dust { float a, b, phase, speed; };
    static constexpr int kA = 720, kGrains = 30000, kBins = 120;
    static constexpr float kU0 = 0.42f, kTurns = 7.0f, kHeart = 54.0f, kStick = 0.35f, kCutR = 213.0f;
    static constexpr juce::uint32 kFloor = 0xff240905;

    static float wrap (float d) { while (d > 180.0f) d -= 360.0f; while (d < -180.0f) d += 360.0f; return d; }
    juce::Point<float> at (float phi, float r) const
    { const float a = juce::degreesToRadians (phi); return { centre.x - r * std::sin (a), centre.y + r * std::cos (a) }; }
    juce::Point<float> polar (juce::Point<float> p) const      // x = graus, y = radi
    {
        const auto v = p - centre;
        float a = juce::radiansToDegrees (std::atan2 (-v.x, v.y));
        return { a < 0 ? a + 360.0f : a, v.getDistanceFromOrigin() };
    }
    bool inHeart (juce::Point<float> p) const { return p.getDistanceFrom (centre) < kHeart; }
    int quarter (juce::Point<float> p) const
    {
        int best = -1; float d = 20.0f;                         // damunt d'un punt, mana el punt
        for (int i = 0; i < 4; ++i) { const float h = handle (i).getDistanceFrom (p); if (h < d) { d = h; best = i; } }
        if (best >= 0) return best;
        const auto q = polar (p);
        return q.y > 222.0f ? -1 : juce::jlimit (0, 3, (int) ((q.x - kGap) / kSpan));
    }
    float halfOct (int i) const { return std::asinh (0.5f / shownQ[i]) / 0.693147f; }
    juce::Point<float> nubAt (int i, int side) const
    {
        const float f = std::exp2 (shownF[i]), r = kR + shownG[i] * kPxDb;
        return at (juce::jlimit (kGap, 360.0f - kGap, phiOf (juce::jlimit (30.0f, 20000.0f, f * std::exp2 ((float) side * halfOct (i))))), r);
    }
    int overCut (juce::Point<float> p) const
    {
        for (int c = 0; c < 2; ++c) if (cutAt (c).getDistanceFrom (p) < 14.0f) return c;
        return -1;
    }
    int overNub (juce::Point<float> p) const
    {
        if (handle (sel).getDistanceFrom (p) < 15.0f) return 0;
        for (int s : { -1, 1 }) if (nubAt (sel, s).getDistanceFrom (p) < 10.0f) return s;
        return 0;
    }

    juce::RangedAudioParameter* param (int b, const char* s) const { return proc.apvts.getParameter (juce::String (kId[b]) + s); }
    float value (int b, const char* s) const { auto* r = param (b, s); return r->convertFrom0to1 (r->getValue()); }
    static void set (juce::RangedAudioParameter* r, float v) { r->setValueNotifyingHost (r->convertTo0to1 (v)); }
    static void gesture (juce::RangedAudioParameter* r, float v) { r->beginChangeGesture(); set (r, v); r->endChangeGesture(); }

    void fillTable (std::array<float, 720>& t, bool now) const
    {
        for (int a = 0; a < kA; ++a) t[(size_t) a] = response (hzOf ((float) a * 360.0f / kA), now);
        // al forat de baix (entre 20k i 30 Hz) la pols enllaça suaument
        const int g0 = (int) std::ceil (kGap * kA / 360.0f);
        const float hi = t[(size_t) (kA - g0)], lo = t[(size_t) g0];
        for (int k = -g0; k <= g0; ++k)
        {
            const float x = ((float) k + g0) / (2.0f * g0), s = x * x * (3.0f - 2.0f * x);
            t[(size_t) ((k + kA) % kA)] = hi + (lo - hi) * s;
        }
    }
    float cutHz (int c) const { return proc.apvts.getRawParameterValue (c == 0 ? "locut" : "hicut")->load(); }
    bool cutOn (int c) const { return c == 0 ? cutHz (0) > 30.5f : cutHz (1) < 19900.0f; }
    juce::Point<float> cutAt (int c) const { return at (phiOf (juce::jlimit (30.0f, 20000.0f, cutF[c])), kCutR); }

    float bent (float hz) const      // els filtres digitals es tanquen una mica a prop del límit: dibuixem el que sona
    {
        const float fs = juce::jmax (44100.0f, (float) proc.getSampleRate());
        return std::tan (kPi * juce::jmin (hz, fs * 0.45f) / fs);
    }
    float response (float hz, bool now = false) const
    {
        float sum = 0;
        if (cutF[0] > 30.5f)    { const float r = bent (hz) / bent (cutF[0]), r2 = r * r; sum += 20.0f * std::log10 (r2 / std::sqrt (1.0f + r2 * r2) + 1.0e-6f); }
        if (cutF[1] < 19900.0f) { const float r = bent (hz) / bent (cutF[1]), r2 = r * r; sum -= 10.0f * std::log10 (1.0f + r2 * r2); }
        for (int i = 0; i < 4; ++i)
        {
            if (std::abs (shownG[i]) < 0.01f) continue;
            const float A = std::pow (10.0f, shownG[i] / 40.0f), sA = std::sqrt (A), q = shownQ[i];
            const std::complex<float> s (0.0f, hz / std::exp2 (shownF[i])), s2 = s * s;
            const auto h = i == 3 ? A * (A * s2 + sA / q * s + 1.0f) / (s2 + sA / q * s + A)
                                  : (s2 + s * (A / q) + 1.0f) / (s2 + s / (A * q) + 1.0f);
            sum += 20.0f * std::log10 (std::abs (now ? 1.0f + live[i] * (h - 1.0f) : h));
        }
        return sum;
    }

    // color de cada angle: el de l'ingredient, fos suaument amb el del costat
    void buildTint()
    {
        for (int a = 0; a < kA; ++a)
        {
            // fosa de color a cada frontera, també a baix entre Aire i Fumet
            const float x = ((float) a * 360.0f / kA) / 90.0f;
            const int z = juce::jmin (3, (int) x); const float f = x - (float) z, w = 0.16f;
            auto c = juce::Colour (kPowder[z]);
            if (f < w)        c = juce::Colour (kPowder[(z + 3) % 4]).interpolatedWith (c, 0.5f + 0.5f * f / w);
            if (f > 1.0f - w) c = c.interpolatedWith (juce::Colour (kPowder[(z + 1) % 4]), 0.5f * (f - 1.0f + w) / w);
            tint[(size_t) a] = { c.getFloatRed(), c.getFloatGreen(), c.getFloatBlue() };
        }
    }

    // la música de veritat: espectre de l'eixida repartit pels angles del plat
    void listen (float dt)
    {
        const int got = proc.pull (history.data(), kFft);
        if (got > 0)
        {
            silence = 0;
            std::copy (history.begin(), history.end(), fftData.begin());
            std::fill (fftData.begin() + kFft, fftData.end(), 0.0f);
            window.multiplyWithWindowingTable (fftData.data(), (size_t) kFft);
            fft.performFrequencyOnlyForwardTransform (fftData.data(), true);
            const float hzBin = (float) proc.getSampleRate() / (float) kFft;
            for (int b = 0; b < kBins; ++b)
            {
                const float f0 = hzOf (((float) b) * 360.0f / kBins), f1 = hzOf (((float) b + 1.0f) * 360.0f / kBins);
                int i0 = (int) std::floor (f0 / hzBin), i1 = juce::jmax (i0 + 1, (int) std::ceil (f1 / hzBin));
                i1 = juce::jmin (i1, kFft / 2 - 1); i0 = juce::jmin (i0, i1);
                float m = 0; for (int i = i0; i <= i1; ++i) m = juce::jmax (m, fftData[(size_t) i]);
                const float d = 20.0f * std::log10 (m * 2.0f / (float) kFft + 1.0e-9f) + 3.0f * std::log2 (juce::jmax (30.0f, f0) / 1000.0f);
                levelTarget[(size_t) b] = juce::jlimit (0.0f, 1.0f, (d + 72.0f) / 54.0f);
            }
        }
        else if ((silence += dt) > 0.15f) levelTarget.fill (0.0f);
        float total = 0;
        for (int b = 0; b < kBins; ++b)
        {
            auto& l = level[(size_t) b]; const float t = levelTarget[(size_t) b];
            l += (1.0f - std::exp (-dt * (t > l ? 38.0f : 6.5f))) * (t - l);
            total += l;
        }
        loud = total / (float) kBins;
        spin += dt * (0.010f + 0.05f * loud);                   // el plat gira a poc a poc, i més viu si la música puja
        spin -= std::floor (spin);
    }

    void renderPowder()
    {
        if (! front.isValid()) return;
        const int tasting = proc.taste.load();
        struct Tone { float r, g, b, shift, dance, wide; };
        static thread_local std::array<Tone, (size_t) kA> tone;
        for (int a = 0; a < kA; ++a)
        {
            const auto k = (size_t) a;
            const float d = juce::jmax (-13.0f, dust3[k]), up = juce::jlimit (0.0f, 1.0f, d / 9.0f), down = juce::jlimit (0.0f, 1.0f, -d / 11.0f);
            const float slope = dust3[(size_t) ((a + 3) % kA)] - dust3[(size_t) ((a + kA - 3) % kA)];
            const float ph = juce::degreesToRadians ((float) a * 360.0f / kA);
            const float light = juce::jlimit (-0.35f, 0.45f, slope * 0.55f * std::cos (ph - 2.3f));   // llum de dalt a l'esquerra: relleu
            const float pos = (float) a * kBins / (float) kA - 0.5f; const int b0 = (int) std::floor (pos); const float bf = pos - (float) b0;
            const float lev = level[(size_t) ((b0 + kBins) % kBins)] * (1.0f - bf) + level[(size_t) ((b0 + 1) % kBins)] * bf;
            const float x = ((float) a * 360.0f / kA - kGap) / kSpan;
            const int z = juce::jlimit (0, 3, (int) x);
            const float lit = (0.60f + 0.70f * up + 0.50f * lev + 0.16f * focus[z]) * (1.0f - 0.80f * down) * (1.0f + light) * (tasting >= 0 && tasting != z ? 0.28f : 1.0f);
            const float mixT = juce::jlimit (0.0f, 1.0f, (z == 3 ? 0.66f : z == 2 ? 0.46f : 0.36f) + 0.5f * up + 0.16f * focus[z] - 0.2f * down);
            const auto& t = tint[k];
            tone[k] = { (0.86f + (t[0] - 0.86f) * mixT) * lit, (0.20f + (t[1] - 0.20f) * mixT) * lit, (0.07f + (t[2] - 0.07f) * mixT) * lit,
                        d * kPxDb, lev * (1.0f - 0.8f * down), shownW[z] * juce::jlimit (0.0f, 1.0f, d / 5.0f) };
        }

        juce::Image::BitmapData src (back, juce::Image::BitmapData::readOnly), dst (front, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < dst.height; ++y) std::memcpy (dst.getLinePointer (y), src.getLinePointer (y), (size_t) dst.width * (size_t) dst.pixelStride);
        const int W = dst.width, H = dst.height, ps = dst.pixelStride;
        auto splat = [&] (float px, float py, int size, float r, float g, float b)
        {
            const int x = (int) (px * 2.0f), y = (int) (py * 2.0f);
            if (x < 2 || y < 2 || x >= W - 2 || y >= H - 2) return;
            const int R = (int) (r * 255.0f), G = (int) (g * 255.0f), B = (int) (b * 255.0f);
            const int m = size == 0 ? 1 : 2;
            for (int j = -m; j <= m; ++j)
            {
                auto* p = dst.getPixelPointer (x - m, y + j);
                for (int i = -m; i <= m; ++i, p += ps)
                {
                    const int w = kernel[size][j + 2][i + 2];
                    if (w == 0) continue;
                    auto* c = reinterpret_cast<juce::PixelRGB*> (p);
                    c->setARGB (255, (juce::uint8) juce::jmin (255, c->getRed()   + ((R * w) >> 8)),
                                     (juce::uint8) juce::jmin (255, c->getGreen() + ((G * w) >> 8)),
                                     (juce::uint8) juce::jmin (255, c->getBlue()  + ((B * w) >> 8)));
                }
            }
        };

        float half = 1.0f;
        for (const auto& gr : grains)
        {
            half = -half;                                       // Escampa: mig plat cap a cada costat
            float a = gr.angle + spin; a -= std::floor (a);
            const float ai = a * (float) kA; const int i0 = juce::jmin (kA - 1, (int) ai); const float f = ai - (float) i0;
            const auto& t0 = tone[(size_t) i0]; const auto& t1 = tone[(size_t) ((i0 + 1) % kA)];
            const float u2 = gr.u * gr.u;
            const float open = 1.0f + juce::jmax (0.0f, t0.shift) * 0.022f;
            float hop = gr.phase + time * gr.speed; hop -= std::floor (hop);
            const float jump = t0.dance * gr.jump * 4.0f * hop * (1.0f - hop) * 34.0f;           // els grans boten amb la música
            const float r = gr.u * kR + (t0.shift + (t1.shift - t0.shift) * f) * u2 + gr.off * open * (1.0f + 1.6f * t0.wide) + jump * gr.u + half * t0.wide * 7.0f * gr.u;
            const float ph = juce::jlimit (0.0f, 6.2831f, a * juce::MathConstants<float>::twoPi + half * t0.wide * 0.035f);
            const float l = gr.lum * (1.0f - 0.45f * juce::jmin (1.0f, jump / 34.0f));
            splat (centre.x - r * juce::dsp::FastMathApproximations::sin (ph > 3.14159265f ? ph - 6.2831853f : ph),
                   centre.y + r * juce::dsp::FastMathApproximations::cos (ph > 3.14159265f ? ph - 6.2831853f : ph), gr.size, t0.r * l, t0.g * l, t0.b * l);
        }

        // el pimentó s'espolsa damunt del que realces
        const float amount = shownPim;
        for (const auto& d : dust)
        {
            const float ai = d.a * (float) kA; const auto& t = tone[(size_t) ai];
            const float boost = juce::jlimit (0.0f, 1.0f, t.shift / (8.0f * kPxDb)) * amount;
            if (boost < 0.02f || d.b > boost * 2.2f) continue;
            float life = d.phase + time * d.speed * 5.0f; life -= std::floor (life);
            const float fall = 1.0f - life, r = kR * (0.55f + 0.45f * d.phase) + t.shift * 0.6f + fall * fall * 46.0f;
            const auto p = at (d.a * 360.0f + fall * 5.0f, r);
            const float l = std::sin (life * 3.14159f) * (0.6f + 0.6f * amount);
            splat (p.x, p.y, life > 0.6f ? 1 : 2, l, l * 0.36f, l * 0.10f);
        }
    }

    void rebuildCurve()
    {
        curve.clear();
        for (int a = 0; a <= 344; ++a)
        {
            const float ph = kGap + (float) a, x = ph * (float) kA / 360.0f;
            const auto p = at (ph, kR + juce::jlimit (-16.0f, 14.5f, db[(size_t) x % kA]) * kPxDb);
            if (a == 0) curve.startNewSubPath (p); else curve.lineTo (p);
        }
        if (zeroRing.isEmpty() || zeroAt != centre)
        {
            zeroAt = centre; zeroRing.clear();
            for (float a = kGap; a < 360.0f - kGap; a += 3.0f)
            { zeroRing.startNewSubPath (at (a, kR)); zeroRing.lineTo (at (a + 1.3f, kR)); }
        }
    }

    void drawHandle (juce::Graphics& g, int i) const
    {
        const auto p = handle (i);
        const auto c = juce::Colour (kCol[i]);
        const bool on = i == sel;
        if (on || focus[i] > 0.05f)      // l'amplada: un arc amb dos pius que s'estiren
        {
            const float al = on ? 0.95f : focus[i] * 0.6f, r = kR + shownG[i] * kPxDb, f = std::exp2 (shownF[i]);
            const float p0 = phiOf (juce::jlimit (30.0f, 20000.0f, f * std::exp2 (-halfOct (i)))), p1 = phiOf (juce::jlimit (30.0f, 20000.0f, f * std::exp2 (halfOct (i))));
            juce::Path arc;
            arc.startNewSubPath (at (p0, r));
            for (float a = p0 + 2.0f; a < p1; a += 2.0f) arc.lineTo (at (a, r));
            arc.lineTo (at (p1, r));
            g.setColour (c.withAlpha (al * 0.8f)); g.strokePath (arc, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            for (float a : { p0, p1 })
            {
                const auto n = at (a, r);
                g.setColour (juce::Colour (kFloor)); g.fillEllipse (juce::Rectangle<float> (11, 11).withCentre (n));
                g.setColour (c.withAlpha (al)); g.drawEllipse (juce::Rectangle<float> (9, 9).withCentre (n), 2.0f);
            }
        }
        const float r = 10.0f + 3.0f * focus[i];
        g.setColour (juce::Colour (kFloor).withAlpha (0.8f)); g.fillEllipse (juce::Rectangle<float> (r * 2 + 8, r * 2 + 8).withCentre (p));
        g.setColour (c); g.fillEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (p));
        if (on) { g.setColour (pal.ink); g.drawEllipse (juce::Rectangle<float> (r * 2 + 7, r * 2 + 7).withCentre (p), 2.0f); }
    }

    // els filtres: dues llengüetes a la vora, aparcades a baix quan no fan res
    void drawCuts (juce::Graphics& g) const
    {
        for (int c = 0; c < 2; ++c)
        {
            const auto p = cutAt (c);
            const bool on = cutOn (c), hot = drag == 4 + c || overCutNow == c;
            const float ph = juce::degreesToRadians (phiOf (juce::jlimit (30.0f, 20000.0f, cutF[c])));
            if (on)
            {
                juce::Path gone;      // el tros que ja no sona
                const float a0 = c == 0 ? kGap : phiOf (cutF[1]), a1 = c == 0 ? phiOf (cutF[0]) : 360.0f - kGap;
                gone.startNewSubPath (at (a0, kCutR));
                for (float a = a0 + 2.0f; a < a1; a += 2.0f) gone.lineTo (at (a, kCutR));
                gone.lineTo (at (a1, kCutR));
                g.setColour (pal.ink.withAlpha (0.5f)); g.strokePath (gone, juce::PathStrokeType (2.0f));
                g.setColour (pal.ink.withAlpha (0.22f)); g.drawLine ({ at (juce::radiansToDegrees (ph), 60.0f), p }, 1.0f);
            }
            juce::Path tab; tab.addRoundedRectangle (-4.0f, -11.0f, 8.0f, 22.0f, 4.0f);
            const auto t = juce::AffineTransform::rotation (ph).translated (p.x, p.y);
            g.setColour (juce::Colour (kFloor)); g.strokePath (tab, juce::PathStrokeType (4.0f), t);
            g.setColour (hot ? pal.accent2 : pal.ink.withAlpha (on ? 0.95f : 0.5f)); g.fillPath (tab, t);
        }
    }

    // el cor: el pimentó. Mentre toques un ingredient, diu què estàs fent
    void drawHeart (juce::Graphics& g) const
    {
        const auto box = juce::Rectangle<float> (kHeart * 2.0f, kHeart * 2.0f).withCentre (centre);
        g.setColour (juce::Colour (0xff1c0603)); g.fillEllipse (box);
        const int i = drag >= 0 && drag < 4 ? drag : -1, cut = drag >= 4 ? drag - 4 : overCutNow;
        juce::Path tr, ar; const float a0 = 3.67f, a1 = 8.90f, rr = kHeart - 6.0f;
        tr.addCentredArc (centre.x, centre.y, rr, rr, 0, a0, a1, true);
        ar.addCentredArc (centre.x, centre.y, rr, rr, 0, a0, a0 + (a1 - a0) * juce::jmax (0.002f, shownPim), true);
        const juce::PathStrokeType st (heart || pimDrag ? 6.0f : 5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        g.setColour (pal.ink.withAlpha (0.13f)); g.strokePath (tr, st);
        g.setColour (pal.accent.interpolatedWith (juce::Colour (0xffffd36b), juce::jlimit (0.0f, 1.0f, burn * (0.7f + 0.3f * std::sin (time * 9.0f)))));
        g.strokePath (ar, st);
        auto line = [&] (const juce::String& t, float y, float h) { g.drawText (t, juce::Rectangle<float> (centre.x - 44.0f, centre.y + y, 88.0f, h), juce::Justification::centred, false); };
        if (cut >= 0)
        {
            const float f = cutHz (cut);
            g.setColour (pal.accent2); g.setFont (small);
            line (cut == 0 ? champin::tr ({ "TREU GREUS", "QUITA GRAVES", "LOW CUT" }, lang) : champin::tr ({ "TREU AGUTS", "QUITA AGUDOS", "HIGH CUT" }, lang), -20.0f, 14.0f);
            g.setColour (pal.ink); g.setFont (mid);
            line (cutOn (cut) ? hzUnit (f) : champin::tr ({ "apagat", "apagado", "off" }, lang), 0.0f, 18.0f);
            return;
        }
        if (i >= 0)
        {
            const float f = freqOf (i);
            g.setColour (juce::Colour (kCol[i])); g.setFont (big); line (nub != 0 ? "Q " + comma (value (i, "Q"), 1) : dbText (value (i, "G")), -26.0f, 30.0f);
            g.setColour (pal.ink); g.setFont (mid); line (hzUnit (f), 5.0f, 16.0f);
            g.setColour (pal.ink.withAlpha (0.7f)); g.setFont (small); line (noteText (f), 22.0f, 14.0f);
            return;
        }
        g.setColour (pal.ink); g.setFont (big); line (juce::String (juce::roundToInt (shownPim * 100.0f)), -26.0f, 30.0f);
        g.setColour (pal.accent2); g.setFont (small);
        if (burn > 0.25f) line (champin::tr ({ "Que se't crema!", "\xc2\xa1Se te quema!", "It's burning!" }, lang), 8.0f, 14.0f);
        else              line (champin::tr ({ "PIMENT\xc3\x93", "PIMENT\xc3\x93N", "PAPRIKA" }, lang), 8.0f, 14.0f);
    }

    PimentoAudioProcessor& proc;
    champin::Palette pal;
    champin::Lang lang = champin::Lang::ca;
    juce::Font big, mid, small, tiny;
    juce::Image back, front;
    std::vector<Grain> grains; std::vector<Dust> dust;
    int kernel[3][5][5] {};
    std::array<std::array<float, 3>, (size_t) kA> tint {};
    std::array<float, (size_t) kA> db {}, dust3 {};
    std::array<float, (size_t) kBins> level {}, levelTarget {};
    static constexpr int kFft = 4096;
    std::array<float, (size_t) kFft> history {};
    std::array<float, (size_t) kFft * 2> fftData {};
    juce::dsp::FFT fft { 12 };
    juce::dsp::WindowingFunction<float> window { (size_t) kFft, juce::dsp::WindowingFunction<float>::hann };
    juce::Path curve, zeroRing;
    juce::Point<float> centre, zeroAt, lastMouse, ghost;
    float shownF[4] {}, shownG[4] {}, shownQ[4] {}, shownT[4] {}, shownW[4] {}, live[4] {}, focus[4] {}, cutF[2] {};
    float shownHit = 0, playing = 0, cutPhi = 0;
    int overCutNow = -1;
    float time = 0, spin = 0, loud = 0, silence = 0, shownPim = 0.3f, rings = 0, burn = 0, pimValue = 0;
    int sel = 0, drag = -1, hover = -1, nub = 0;
    bool heart = false, pimDrag = false;
};
} // namespace pimento
