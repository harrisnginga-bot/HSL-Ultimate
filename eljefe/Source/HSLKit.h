#pragma once
#include <JuceHeader.h>
#include <cmath>

// ============================================================================
//  HSLKit -- shared 3D vector rendering kit for the HSL Ultimate editors.
//
//  Everything is drawn with JUCE vector primitives (no OpenGL, no images):
//  cylindrical knobs with drop shadow and specular highlight, recessed
//  fader slots with realistic caps, push buttons with relief, cream VU
//  meters behind glass, brushed metal / wood / hammered panel textures,
//  corner screws and engraved text. One consistent light source: top-left.
//
//  This header is copied identically into every plugin's Source folder.
//  ASCII only on purpose (see the encoding note in the editors).
// ============================================================================

namespace hsl
{

// ---------------------------------------------------------------- palette
struct Palette
{
    juce::Colour panelTop    { 0xff2a2d34 }, panelBottom { 0xff17181c };
    juce::Colour well        { 0xff101216 };
    juce::Colour text        { 0xfff2f3f7 }, muted { 0xff9aa1b5 };
    juce::Colour accent      { 0xffff8c42 }, accent2 { 0xff2dd4bf };
    juce::Colour knobTop     { 0xff3d414d }, knobBottom { 0xff171a22 };
    juce::Colour knobEdge    { 0xff454c57 };
    juce::Colour pointer     { 0xfff2f3f7 };
    juce::Colour capTop      { 0xff4a4f5a }, capBottom { 0xff22252c };
};

// ------------------------------------------------------------ paint helpers
inline void paintPanel (juce::Graphics& g, juce::Rectangle<float> b,
                        juce::Colour top, juce::Colour bottom, float radius = 14.0f)
{
    if (b.isEmpty()) return;
    g.setColour (juce::Colours::black.withAlpha (0.38f));
    g.fillRoundedRectangle (b.translated (0.0f, 3.0f), radius);
    juce::ColourGradient grad (top, b.getX(), b.getY(), bottom, b.getX(), b.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (b, radius);
    // bevel: light catches the top edge, the bottom edge falls into shadow
    g.setColour (juce::Colours::white.withAlpha (0.13f));
    g.drawLine (b.getX() + radius * 0.6f, b.getY() + 0.75f,
                b.getRight() - radius * 0.6f, b.getY() + 0.75f, 1.2f);
    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.drawLine (b.getX() + radius * 0.6f, b.getBottom() - 0.75f,
                b.getRight() - radius * 0.6f, b.getBottom() - 0.75f, 1.2f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawRoundedRectangle (b, radius, 1.0f);
}

inline void paintWell (juce::Graphics& g, juce::Rectangle<float> b,
                       juce::Colour base, float radius = 10.0f)
{
    if (b.isEmpty()) return;
    juce::ColourGradient grad (base.darker (0.55f), b.getX(), b.getY(),
                               base.darker (0.15f), b.getX(), b.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (b, radius);
    // inner shadow at the top, faint bounce light at the bottom
    auto inner = b.reduced (1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawLine (inner.getX() + radius * 0.5f, inner.getY() + 1.0f,
                inner.getRight() - radius * 0.5f, inner.getY() + 1.0f, 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawLine (inner.getX() + radius * 0.5f, inner.getBottom() - 1.0f,
                inner.getRight() - radius * 0.5f, inner.getBottom() - 1.0f, 1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawRoundedRectangle (b, radius, 1.0f);
}

inline void paintBrushedMetal (juce::Graphics& g, juce::Rectangle<float> b,
                               juce::Colour base, float radius = 14.0f)
{
    paintPanel (g, b, base.brighter (0.07f), base.darker (0.07f), radius);
    // fine horizontal brushing: deterministic pseudo-random hairlines
    g.saveState();
    juce::Path clip; clip.addRoundedRectangle (b, radius);
    g.reduceClipRegion (clip);
    for (float y = b.getY() + 1.0f; y < b.getBottom(); y += 2.0f)
    {
        const float n = std::sin (y * 12.9898f) * 43758.5453f;
        const float f = n - std::floor (n);
        g.setColour ((f > 0.5f ? juce::Colours::white : juce::Colours::black)
                         .withAlpha (0.028f + 0.03f * f));
        g.drawHorizontalLine (juce::roundToInt (y), b.getX(), b.getRight());
    }
    g.restoreState();
}

inline void paintWood (juce::Graphics& g, juce::Rectangle<float> b,
                       juce::Colour light, juce::Colour dark, float radius = 12.0f)
{
    paintPanel (g, b, light, dark, radius);
    g.saveState();
    juce::Path clip; clip.addRoundedRectangle (b, radius);
    g.reduceClipRegion (clip);
    // horizontal grain: wavy darker streaks
    for (int i = 0; i < 16; ++i)
    {
        const float yBase = b.getY() + b.getHeight() * (0.04f + 0.058f * (float) i);
        const float phase = 1.7f * (float) i, amp = 2.0f + (float) (i % 3);
        juce::Path grain;
        for (float x = b.getX(); x <= b.getRight(); x += 14.0f)
        {
            const float y = yBase + amp * std::sin (x * 0.012f + phase);
            if (x <= b.getX() + 1.0f) grain.startNewSubPath (x, y);
            else grain.lineTo (x, y);
        }
        g.setColour (juce::Colours::black.withAlpha (i % 2 == 0 ? 0.10f : 0.06f));
        g.strokePath (grain, juce::PathStrokeType (1.6f + (float) (i % 3)));
    }
    g.restoreState();
}

inline void paintHammered (juce::Graphics& g, juce::Rectangle<float> b,
                           juce::Colour base, float radius = 14.0f)
{
    paintPanel (g, b, base.brighter (0.05f), base.darker (0.08f), radius);
    g.saveState();
    juce::Path clip; clip.addRoundedRectangle (b, radius);
    g.reduceClipRegion (clip);
    // hammered pedal finish: soft dimples in a loose grid
    const float step = 26.0f;
    int row = 0;
    for (float y = b.getY() + step * 0.5f; y < b.getBottom(); y += step, ++row)
        for (float x = b.getX() + step * 0.5f + (row % 2) * step * 0.5f; x < b.getRight(); x += step)
        {
            auto d = juce::Rectangle<float> (step * 0.9f, step * 0.62f).withCentre ({ x, y });
            g.setColour (juce::Colours::white.withAlpha (0.045f));
            g.fillEllipse (d.translated (-1.0f, -1.5f));
            g.setColour (juce::Colours::black.withAlpha (0.05f));
            g.fillEllipse (d.translated (1.0f, 1.5f));
        }
    g.restoreState();
}

inline void drawScrew (juce::Graphics& g, juce::Point<float> c, float r, float slotAngle)
{
    auto disc = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillEllipse (disc.translated (0.0f, 1.2f));
    juce::ColourGradient grad (juce::Colour (0xffc9ccd4), c.x - r, c.y - r,
                               juce::Colour (0xff5c6068), c.x + r, c.y + r, false);
    g.setGradientFill (grad);
    g.fillEllipse (disc);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawEllipse (disc, 0.8f);
    // slot
    const auto dir = juce::Point<float> (std::cos (slotAngle), std::sin (slotAngle));
    g.setColour (juce::Colour (0xff2c2e33));
    g.drawLine (juce::Line<float> (c - dir * r * 0.72f, c + dir * r * 0.72f), r * 0.30f);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawLine (juce::Line<float> (c - dir * r * 0.72f + juce::Point<float> (0.0f, r * 0.16f),
                                   c + dir * r * 0.72f + juce::Point<float> (0.0f, r * 0.16f)),
                0.8f);
    // specular dot, light from top-left
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.fillEllipse (juce::Rectangle<float> (r * 0.5f, r * 0.34f).withCentre (c + juce::Point<float> (-r * 0.34f, -r * 0.38f)));
}

inline void drawPanelScrews (juce::Graphics& g, juce::Rectangle<float> b, float inset = 13.0f)
{
    drawScrew (g, { b.getX() + inset, b.getY() + inset }, 5.5f, 0.7f);
    drawScrew (g, { b.getRight() - inset, b.getY() + inset }, 5.5f, 2.1f);
    drawScrew (g, { b.getX() + inset, b.getBottom() - inset }, 5.5f, 1.3f);
    drawScrew (g, { b.getRight() - inset, b.getBottom() - inset }, 5.5f, 2.8f);
}

inline void drawEngravedText (juce::Graphics& g, const juce::String& text,
                              juce::Rectangle<float> area, juce::Font font,
                              juce::Colour colour,
                              juce::Justification just = juce::Justification::centred)
{
    g.setFont (font);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawText (text, area.translated (0.0f, 1.2f), just);
    g.setColour (colour);
    g.drawText (text, area, just);
}

inline void drawGlassSheen (juce::Graphics& g, juce::Rectangle<float> b,
                            float radius = 10.0f, float alpha = 0.09f)
{
    g.saveState();
    juce::Path clip; clip.addRoundedRectangle (b, radius);
    g.reduceClipRegion (clip);
    juce::Path sheen;
    const float w = b.getWidth(), h = b.getHeight();
    sheen.startNewSubPath (b.getX(), b.getY());
    sheen.lineTo (b.getX() + w * 0.52f, b.getY());
    sheen.lineTo (b.getX() + w * 0.20f, b.getBottom());
    sheen.lineTo (b.getX(), b.getBottom());
    sheen.closeSubPath();
    juce::ColourGradient grad (juce::Colours::white.withAlpha (alpha), b.getX(), b.getY(),
                               juce::Colours::white.withAlpha (0.0f),
                               b.getX() + w * 0.3f, b.getBottom(), false);
    g.setGradientFill (grad);
    g.fillPath (sheen);
    g.restoreState();
    juce::ignoreUnused (h);
}

inline void drawLED (juce::Graphics& g, juce::Point<float> c, float r,
                     bool on, juce::Colour colour)
{
    auto bezel = juce::Rectangle<float> ((r + 2.5f) * 2.0f, (r + 2.5f) * 2.0f).withCentre (c);
    g.setColour (juce::Colour (0xff15161a));
    g.fillEllipse (bezel);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawEllipse (bezel.reduced (0.5f), 0.8f);
    auto dome = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
    if (on)
    {
        g.setColour (colour.withAlpha (0.30f));
        g.fillEllipse (juce::Rectangle<float> (r * 4.4f, r * 4.4f).withCentre (c));
        juce::ColourGradient grad (colour.brighter (0.5f), c.x, c.y - r,
                                   colour.darker (0.25f), c.x, c.y + r, false);
        g.setGradientFill (grad);
        g.fillEllipse (dome);
    }
    else
    {
        juce::ColourGradient grad (colour.darker (0.75f), c.x, c.y - r,
                                   colour.darker (0.9f), c.x, c.y + r, false);
        g.setGradientFill (grad);
        g.fillEllipse (dome);
    }
    g.setColour (juce::Colours::white.withAlpha (on ? 0.85f : 0.35f));
    g.fillEllipse (juce::Rectangle<float> (r * 0.62f, r * 0.4f)
                       .withCentre (c + juce::Point<float> (-r * 0.3f, -r * 0.38f)));
}

// ------------------------------------------------------------- LookAndFeel
class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LookAndFeel() { applyColours(); }
    explicit LookAndFeel (const Palette& p) : pal (p) { applyColours(); }

    void setPalette (const Palette& p) { pal = p; applyColours(); }

    void applyColours()
    {
        setColour (juce::Slider::textBoxTextColourId, pal.text);
        setColour (juce::Slider::textBoxBackgroundColourId, pal.well);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, pal.text);
        setColour (juce::ComboBox::backgroundColourId, pal.well);
        setColour (juce::ComboBox::textColourId, pal.text);
        setColour (juce::ComboBox::outlineColourId, pal.knobEdge);
        setColour (juce::ComboBox::arrowColourId, pal.muted);
        setColour (juce::ComboBox::buttonColourId, pal.panelTop);
        setColour (juce::PopupMenu::backgroundColourId, pal.panelBottom);
        setColour (juce::PopupMenu::textColourId, pal.text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, pal.accent.darker (0.2f));
    }

    // ---- rotary knob: ticks, recessed arc, cylindrical body, specular ----
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float pos, float startAngle, float endAngle,
                           juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y,
                                              (float) width, (float) height).reduced (4.0f);
        const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
        const auto centre = bounds.getCentre();
        const float radius = diameter * 0.5f;
        const float angle = startAngle + pos * (endAngle - startAngle);

        // tick marks around the dial
        g.setColour (pal.muted.withAlpha (0.75f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = startAngle + (endAngle - startAngle) * (float) i / 10.0f;
            const bool major = (i == 0 || i == 5 || i == 10);
            const float r1 = radius - 1.0f, r2 = radius - (major ? 6.0f : 4.0f);
            g.drawLine (centre.x + std::sin (a) * r1, centre.y - std::cos (a) * r1,
                        centre.x + std::sin (a) * r2, centre.y - std::cos (a) * r2,
                        major ? 1.6f : 1.0f);
        }

        const float arcRadius = radius - 8.0f;
        // recessed track
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                             startAngle, endAngle, true);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.strokePath (track, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        // value arc with a soft glow underneath
        if (pos > 0.001f)
        {
            juce::Path value;
            value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                 startAngle, angle, true);
            juce::ColourGradient glow (pal.accent2, centre.x - arcRadius, centre.y + arcRadius,
                                       pal.accent, centre.x + arcRadius, centre.y - arcRadius, false);
            g.setGradientFill (glow);
            g.setColour (pal.accent.withAlpha (0.22f));
            g.strokePath (value, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
            g.setGradientFill (glow);
            g.strokePath (value, juce::PathStrokeType (3.4f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }

        // body: drop shadow, then cylindrical gradient
        const float bodyR = arcRadius - 5.0f;
        auto body = juce::Rectangle<float> (bodyR * 2.0f, bodyR * 2.0f).withCentre (centre);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillEllipse (body.translated (0.0f, 3.0f));
        juce::ColourGradient bodyGrad (pal.knobTop, centre.x, centre.y - bodyR,
                                       pal.knobBottom, centre.x, centre.y + bodyR, false);
        g.setGradientFill (bodyGrad);
        g.fillEllipse (body);
        // knurled rim: alternating light/dark dashes
        for (float a = 0.0f; a < juce::MathConstants<float>::twoPi; a += 0.16f)
        {
            const auto p1 = centre + juce::Point<float> (std::sin (a) * (bodyR - 0.5f),
                                                         -std::cos (a) * (bodyR - 0.5f));
            const auto p2 = centre + juce::Point<float> (std::sin (a) * (bodyR - 3.5f),
                                                         -std::cos (a) * (bodyR - 3.5f));
            g.setColour ((std::sin (a * 3.0f) > 0.0f ? juce::Colours::white
                                                    : juce::Colours::black).withAlpha (0.13f));
            g.drawLine (p1.x, p1.y, p2.x, p2.y, 1.6f);
        }
        g.setColour (pal.knobEdge);
        g.drawEllipse (body, 1.1f);
        // top-left specular crescent + soft top sheen
        juce::Path crescent;
        crescent.addCentredArc (centre.x, centre.y, bodyR - 2.0f, bodyR - 2.0f, 0.0f,
                                -2.45f, -0.75f, true);
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.strokePath (crescent, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.fillEllipse (body.reduced (bodyR * 0.30f).translated (-bodyR * 0.14f, -bodyR * 0.30f));
        // pointer
        const auto pIn = centre + juce::Point<float> (std::sin (angle) * bodyR * 0.42f,
                                                      -std::cos (angle) * bodyR * 0.42f);
        const auto pOut = centre + juce::Point<float> (std::sin (angle) * bodyR * 0.86f,
                                                       -std::cos (angle) * bodyR * 0.86f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawLine (juce::Line<float> (pIn + juce::Point<float> (0.8f, 1.2f),
                                       pOut + juce::Point<float> (0.8f, 1.2f)), 3.4f);
        g.setColour (pal.pointer);
        g.drawLine (juce::Line<float> (pIn, pOut), 3.0f);
        g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (pOut));
    }

    // ---- linear fader: recessed slot, ticks, realistic cap ----------------
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minPos, float maxPos,
                           juce::Slider::SliderStyle style, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y,
                                              (float) width, (float) height);
        if (style == juce::Slider::LinearVertical)
        {
            const float cx = bounds.getCentreX();
            auto slot = juce::Rectangle<float> (9.0f, maxPos - minPos)
                            .withCentre ({ cx, (minPos + maxPos) * 0.5f });
            // scale ticks
            g.setColour (pal.muted.withAlpha (0.65f));
            for (int i = 0; i <= 10; ++i)
            {
                const float ty = minPos + (maxPos - minPos) * (float) i / 10.0f;
                const bool major = (i % 5 == 0);
                g.drawLine (cx - 16.0f, ty, cx - (major ? 9.0f : 12.0f), ty, 1.0f);
                g.drawLine (cx + (major ? 9.0f : 12.0f), ty, cx + 16.0f, ty, 1.0f);
            }
            // slot well
            g.setColour (juce::Colours::black.withAlpha (0.62f));
            g.fillRoundedRectangle (slot, 4.0f);
            g.setColour (juce::Colours::white.withAlpha (0.10f));
            g.drawLine (slot.getX() + 1.0f, slot.getY() + 3.0f,
                        slot.getX() + 1.0f, slot.getBottom() - 3.0f, 1.0f);
            // filled portion below the cap
            auto fill = slot.withTop (sliderPos).reduced (2.0f, 0.0f);
            juce::ColourGradient fg (pal.accent2.withAlpha (0.85f), cx, maxPos,
                                     pal.accent.withAlpha (0.85f), cx, minPos, false);
            g.setGradientFill (fg);
            g.fillRoundedRectangle (fill, 3.0f);
            // cap: shadow, gradient body, centre line, top highlight
            const float capW = juce::jmin (52.0f, bounds.getWidth() - 6.0f);
            auto cap = juce::Rectangle<float> (capW, 24.0f)
                           .withCentre ({ cx, sliderPos });
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillRoundedRectangle (cap.translated (0.0f, 3.5f), 5.0f);
            juce::ColourGradient cg (pal.capTop, cx, cap.getY(),
                                     pal.capBottom, cx, cap.getBottom(), false);
            g.setGradientFill (cg);
            g.fillRoundedRectangle (cap, 5.0f);
            g.setColour (juce::Colours::white.withAlpha (0.22f));
            g.drawLine (cap.getX() + 4.0f, cap.getY() + 1.2f,
                        cap.getRight() - 4.0f, cap.getY() + 1.2f, 1.4f);
            g.setColour (pal.accent);
            g.fillRect (cap.getX() + 3.0f, sliderPos - 1.1f, capW - 6.0f, 2.2f);
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            for (float gy = -6.0f; gy <= 6.0f; gy += 4.0f)
                if (std::abs (gy) > 2.5f)
                    g.drawLine (cap.getX() + 6.0f, sliderPos + gy,
                                cap.getRight() - 6.0f, sliderPos + gy, 1.0f);
            g.setColour (pal.knobEdge);
            g.drawRoundedRectangle (cap, 5.0f, 1.0f);
        }
        else // horizontal fallback, same language
        {
            const float cy = bounds.getCentreY();
            auto slot = juce::Rectangle<float> (maxPos - minPos, 9.0f)
                            .withCentre ({ (minPos + maxPos) * 0.5f, cy });
            g.setColour (juce::Colours::black.withAlpha (0.62f));
            g.fillRoundedRectangle (slot, 4.0f);
            auto cap = juce::Rectangle<float> (24.0f, juce::jmin (52.0f, bounds.getHeight() - 6.0f))
                           .withCentre ({ sliderPos, cy });
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillRoundedRectangle (cap.translated (3.5f, 0.0f), 5.0f);
            juce::ColourGradient cg (pal.capTop, cap.getX(), cy,
                                     pal.capBottom, cap.getRight(), cy, false);
            g.setGradientFill (cg);
            g.fillRoundedRectangle (cap, 5.0f);
            g.setColour (pal.accent);
            g.fillRect (sliderPos - 1.1f, cap.getY() + 3.0f, 2.2f, cap.getHeight() - 6.0f);
            g.setColour (pal.knobEdge);
            g.drawRoundedRectangle (cap, 5.0f, 1.0f);
        }
    }

    // ---- push button with relief -------------------------------------------
    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool highlighted, bool down) override
    {
        auto b = button.getLocalBounds().toFloat().reduced (1.0f);
        const float corner = juce::jmin (9.0f, b.getHeight() * 0.30f);
        auto colour = backgroundColour;
        if (down) colour = colour.darker (0.28f);
        else if (highlighted) colour = colour.brighter (0.10f);
        if (! down)
        {
            g.setColour (juce::Colours::black.withAlpha (0.42f));
            g.fillRoundedRectangle (b.translated (0.0f, 2.2f), corner);
        }
        juce::ColourGradient grad (colour.brighter (0.16f), b.getX(), b.getY(),
                                   colour.darker (0.16f), b.getX(), b.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (b, corner);
        g.setColour (juce::Colours::white.withAlpha (down ? 0.05f : 0.20f));
        g.drawLine (b.getX() + corner, b.getY() + 1.1f,
                    b.getRight() - corner, b.getY() + 1.1f, 1.3f);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawLine (b.getX() + corner, b.getBottom() - 1.1f,
                    b.getRight() - corner, b.getBottom() - 1.1f, 1.3f);
        if (button.getToggleState())
        {
            g.setColour (pal.accent.withAlpha (0.9f));
            g.drawRoundedRectangle (b.reduced (0.6f), corner, 1.8f);
            g.setColour (pal.accent.withAlpha (0.16f));
            g.fillRoundedRectangle (b.reduced (2.5f), corner - 1.5f);
        }
        else
        {
            g.setColour (pal.knobEdge);
            g.drawRoundedRectangle (b, corner, 1.0f);
        }
    }

    juce::Font getTextButtonFont (juce::TextButton& button, int buttonHeight) override
    {
        if (heroTexts.contains (button.getButtonText()))
            return juce::FontOptions (heroFontPx, juce::Font::bold);
        return juce::FontOptions (juce::jmin (15.0f, buttonHeight * 0.44f),
                                  juce::Font::bold);
    }

    juce::Font getLabelFont (juce::Label& label) override { return label.getFont(); }

    juce::Font getComboBoxFont (juce::ComboBox&) override
    {
        return juce::FontOptions (14.0f);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override
    {
        auto b = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height)
                     .reduced (1.0f);
        paintWell (g, b, pal.well, 7.0f);
        auto btn = juce::Rectangle<float> ((float) buttonX, (float) buttonY,
                                           (float) buttonW, (float) buttonH).reduced (2.0f);
        juce::ColourGradient grad (pal.panelTop.brighter (0.12f), btn.getX(), btn.getY(),
                                   pal.panelBottom.darker (0.1f), btn.getX(), btn.getBottom(),
                                   false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (btn, 5.0f);
        g.setColour (pal.knobEdge);
        g.drawRoundedRectangle (btn, 5.0f, 0.8f);
        const float ax = btn.getCentreX(), ay = btn.getCentreY();
        const float s = isButtonDown ? 5.0f : 5.0f;
        juce::Path tri;
        tri.startNewSubPath (ax - s, ay - s * 0.45f);
        tri.lineTo (ax + s, ay - s * 0.45f);
        tri.lineTo (ax, ay + s * 0.6f);
        tri.closeSubPath();
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.fillPath (tri);
        juce::ignoreUnused (box);
    }

    Palette pal;
    // Buttons whose text is in this list get the big hero font (e.g. STOP).
    juce::StringArray heroTexts;
    float heroFontPx = 24.0f;
};

// ---------------------------------------------------------------- VU meter
// Cream-faced analog meter behind glass. Level mode: rest at left, value in
// dB mapped over [rangeMinDb, rangeMaxDb]. Gain-reduction mode: rest at
// right, value is a positive GR amount in dB over [0, grMaxDb].
class VUMeter final : public juce::Component
{
public:
    enum class Mode { level, gainReduction };

    void setMode (Mode m) { mode = m; repaint(); }
    void setLevelRange (float minDb, float maxDb) { rangeMin = minDb; rangeMax = maxDb; }
    void setValueDb (float v)
    {
        if (std::abs (v - value) > 0.01f) { value = v; repaint(); }
    }
    void setTitle (const juce::String& t) { title = t; repaint(); }
    void setReadout (const juce::String& t) { readout = t; repaint(); }
    void setScaleLabels (std::vector<std::pair<float, juce::String>> labels)
    {
        scaleLabels = std::move (labels); repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        // bezel
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (b.translated (0.0f, 2.5f), 10.0f);
        juce::ColourGradient bezel (juce::Colour (0xff3a3d44), b.getX(), b.getY(),
                                    juce::Colour (0xff17181c), b.getX(), b.getBottom(), false);
        g.setGradientFill (bezel);
        g.fillRoundedRectangle (b, 10.0f);
        g.setColour (juce::Colours::white.withAlpha (0.14f));
        g.drawRoundedRectangle (b.reduced (0.6f), 10.0f, 1.0f);

        auto face = b.reduced (5.0f);
        juce::ColourGradient cream (juce::Colour (0xfffdf3d8), face.getX(), face.getY(),
                                    juce::Colour (0xfff3dfae), face.getX(), face.getBottom(),
                                    false);
        g.setGradientFill (cream);
        g.fillRoundedRectangle (face, 7.0f);

        const auto pivot = juce::Point<float> (face.getCentreX(),
                                               face.getBottom() - face.getHeight() * 0.16f);
        const float needleLen = face.getHeight() * 0.78f;
        const float tickR1 = needleLen * 0.86f, tickR2 = needleLen * 0.99f;
        auto angleFor = [this] (float frac)
        {
            return juce::degreesToRadians (-46.0f + 92.0f * juce::jlimit (0.0f, 1.0f, frac));
        };
        auto pointAt = [&] (float angle, float r)
        {
            return pivot + juce::Point<float> (std::sin (angle) * r, -std::cos (angle) * r);
        };

        // red zone (level mode: above 0 dB)
        if (mode == Mode::level && rangeMax > 0.0f)
        {
            const float f0 = (0.0f - rangeMin) / (rangeMax - rangeMin);
            juce::Path red;
            red.addCentredArc (pivot.x, pivot.y, tickR2, tickR2, 0.0f,
                               angleFor (f0), angleFor (1.0f), true);
            g.setColour (juce::Colour (0xffc23b2a).withAlpha (0.85f));
            g.strokePath (red, juce::PathStrokeType (3.0f));
        }
        // ticks + scale labels
        for (int i = 0; i <= 20; ++i)
        {
            const float f = (float) i / 20.0f;
            const bool major = (i % 5 == 0);
            g.setColour (juce::Colour (0xff4a3a22));
            g.drawLine (juce::Line<float> (pointAt (angleFor (f), tickR1 + (major ? -3.0f : 0.0f)),
                                           pointAt (angleFor (f), tickR2)),
                        major ? 1.6f : 0.9f);
        }
        g.setColour (juce::Colour (0xff4a3a22));
        g.setFont (juce::FontOptions (juce::jmin (11.0f, face.getHeight() * 0.16f),
                                      juce::Font::bold));
        for (auto& [f, txt] : scaleLabels)
        {
            auto p = pointAt (angleFor (f), tickR1 - face.getHeight() * 0.13f);
            g.drawText (txt, juce::Rectangle<float> (30.0f, 12.0f).withCentre (p),
                        juce::Justification::centred);
        }
        // title
        g.setFont (juce::FontOptions (juce::jmin (10.5f, face.getHeight() * 0.15f),
                                      juce::Font::bold));
        g.setColour (juce::Colour (0xff6b5836));
        g.drawText (title, face.withHeight (face.getHeight() * 0.24f)
                             .withY (face.getY() + face.getHeight() * 0.30f),
                    juce::Justification::centred);

        // needle fraction
        float frac = 0.0f;
        if (mode == Mode::level)
            frac = (juce::jlimit (rangeMin, rangeMax, value) - rangeMin)
                 / juce::jmax (0.001f, rangeMax - rangeMin);
        else
            frac = 1.0f - juce::jlimit (0.0f, 1.0f, value / 20.0f);
        const float a = angleFor (frac);
        const auto tip = pointAt (a, needleLen);
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.drawLine (juce::Line<float> (pivot.translated (1.6f, 2.2f),
                                       tip.translated (1.6f, 2.2f)), 2.2f);
        g.setColour (juce::Colour (0xff2a1c10));
        g.drawLine (juce::Line<float> (pivot, tip), 2.2f);
        // pivot cap
        juce::ColourGradient cap (juce::Colour (0xff8f939c), pivot.x - 6.0f, pivot.y - 6.0f,
                                  juce::Colour (0xff3a3d44), pivot.x + 6.0f, pivot.y + 6.0f,
                                  false);
        g.setGradientFill (cap);
        g.fillEllipse (juce::Rectangle<float> (13.0f, 13.0f).withCentre (pivot));
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawEllipse (juce::Rectangle<float> (13.0f, 13.0f).withCentre (pivot), 0.8f);

        // digital readout at the bottom of the face
        if (readout.isNotEmpty())
        {
            g.setFont (juce::FontOptions (juce::jmin (11.0f, face.getHeight() * 0.16f),
                                          juce::Font::bold));
            g.setColour (juce::Colour (0xff4a3a22));
            g.drawText (readout,
                        face.withY (face.getBottom() - face.getHeight() * 0.17f)
                            .withHeight (face.getHeight() * 0.15f),
                        juce::Justification::centred);
        }
        drawGlassSheen (g, face, 7.0f, 0.10f);
        // corner screws of the meter window
        drawScrew (g, { face.getX() + 8.0f, face.getY() + 8.0f }, 3.2f, 0.6f);
        drawScrew (g, { face.getRight() - 8.0f, face.getY() + 8.0f }, 3.2f, 2.0f);
    }

private:
    Mode mode = Mode::level;
    float rangeMin = -20.0f, rangeMax = 3.0f;
    float value = -20.0f;
    juce::String title, readout;
    std::vector<std::pair<float, juce::String>> scaleLabels;
};

} // namespace hsl
