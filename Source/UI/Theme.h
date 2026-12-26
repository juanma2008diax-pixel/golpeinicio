#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace pulsearc::ui
{

namespace Theme
{
    // Kickstart 2-inspired dark charcoal palette (PulseArc original identity)
    inline const juce::Colour bgOuter      { 0xFF141517 };
    inline const juce::Colour bgPanel      { 0xFF1E1F22 };
    inline const juce::Colour bgCard       { 0xFF18191B };
    inline const juce::Colour bgCardRaised { 0xFF282A2F };
    inline const juce::Colour bgCanvas     { 0xFF141517 };
    inline const juce::Colour bgControl    { 0xFF23252A };

    // Subtle crisp borders
    inline const juce::Colour borderSubtle { 0xFF2D2F35 };
    inline const juce::Colour borderStrong { 0xFF41444C };
    inline const juce::Colour borderGlow   { 0x55FFD400 };

    // Primary luminous yellow / gold accent
    inline const juce::Colour yellow       { 0xFFFFD400 };
    inline const juce::Colour yellowBright { 0xFFFFE45C };
    inline const juce::Colour yellowDim    { 0xFFB89600 };
    inline const juce::Colour yellowSoft   { 0x26FFD400 };

    // Secondary semantic aliases aligned to the unified yellow/dark theme
    inline const juce::Colour cyan         { 0xFFFFD400 };
    inline const juce::Colour cyanDim      { 0xFFB89600 };
    inline const juce::Colour cyanSoft     { 0x26FFD400 };
    inline const juce::Colour purple       { 0xFFD9A300 };
    inline const juce::Colour purpleBright { 0xFFFFE066 };
    inline const juce::Colour purpleSoft   { 0x22FFD400 };

    // Status & metering
    inline const juce::Colour emerald      { 0xFF39D98A };
    inline const juce::Colour amber        { 0xFFFFB020 };
    inline const juce::Colour crimson      { 0xFFFF5263 };

    // Light crisp typography
    inline const juce::Colour textPrimary   { 0xFFF2F3F5 };
    inline const juce::Colour textSecondary { 0xFFA4A8B2 };
    inline const juce::Colour textMuted     { 0xFF6B707B };
    inline const juce::Colour textOnAccent  { 0xFF151618 };

    inline juce::Font font(float size, bool bold = false)
    {
        return juce::Font(juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain));
    }

    inline juce::Font monoFont(float size, bool bold = false)
    {
        return juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(),
                                            size,
                                            bold ? juce::Font::bold : juce::Font::plain));
    }

    inline void drawCard(juce::Graphics& g, juce::Rectangle<float> bounds, float radius = 8.0f,
                         juce::Colour fill = bgCard, juce::Colour border = borderSubtle)
    {
        g.setColour(fill);
        g.fillRoundedRectangle(bounds, radius);
        g.setColour(border);
        g.drawRoundedRectangle(bounds.reduced(0.5f), radius, 1.0f);
    }

    /** Minimal original geometric PulseArc mark (small emblem for navigation bar / brand). */
    inline void drawBrandMark(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour col)
    {
        const float w = bounds.getWidth();
        const float h = bounds.getHeight();
        const float x = bounds.getX();
        const float y = bounds.getY();

        juce::Path arc;
        arc.startNewSubPath(x + w * 0.12f, y + h * 0.62f);
        arc.cubicTo(x + w * 0.24f, y + h * 0.90f,
                    x + w * 0.42f, y + h * 0.90f,
                    x + w * 0.64f, y + h * 0.30f);
        arc.quadraticTo(x + w * 0.76f, y + h * 0.10f,
                        x + w * 0.90f, y + h * 0.24f);

        g.setColour(col);
        g.strokePath(arc, juce::PathStrokeType(std::max(1.5f, w * 0.13f),
                                               juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
        g.fillEllipse(x + w * 0.28f, y + h * 0.64f, w * 0.16f, w * 0.16f);
    }
} // namespace Theme

} // namespace pulsearc::ui
