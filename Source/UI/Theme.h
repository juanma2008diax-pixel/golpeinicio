#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace pulsearc::ui
{

namespace Theme
{
    // Core charcoal surfaces
    inline const juce::Colour bgOuter      { 0xFF0A0C11 };
    inline const juce::Colour bgPanel      { 0xFF12151D };
    inline const juce::Colour bgCard       { 0xFF171B25 };
    inline const juce::Colour bgCardRaised { 0xFF1D2230 };
    inline const juce::Colour bgCanvas     { 0xFF090B10 };
    inline const juce::Colour bgControl    { 0xFF10131B };

    // Crisp hairline borders
    inline const juce::Colour borderSubtle { 0xFF232938 };
    inline const juce::Colour borderStrong { 0xFF343D52 };
    inline const juce::Colour borderGlow   { 0x4400E5FF };

    // Neon accents
    inline const juce::Colour cyan         { 0xFF00E5FF };
    inline const juce::Colour cyanDim      { 0xFF008EA3 };
    inline const juce::Colour cyanSoft     { 0x2600E5FF };
    inline const juce::Colour purple       { 0xFFA855F7 };
    inline const juce::Colour purpleBright { 0xFFC084FC };
    inline const juce::Colour purpleSoft   { 0x28A855F7 };

    // Status & metering
    inline const juce::Colour emerald      { 0xFF22F5A8 };
    inline const juce::Colour amber        { 0xFFFFB020 };
    inline const juce::Colour crimson      { 0xFFFF4D6A };

    // Typography colors
    inline const juce::Colour textPrimary   { 0xFFF2F5FA };
    inline const juce::Colour textSecondary { 0xFF9BA6BC };
    inline const juce::Colour textMuted     { 0xFF5E687E };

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

    inline void drawLogo(juce::Graphics& g, juce::Rectangle<float> iconBounds)
    {
        const float w = iconBounds.getWidth();
        const float h = iconBounds.getHeight();
        const float x = iconBounds.getX();
        const float y = iconBounds.getY();

        // Outer badge
        juce::ColourGradient badgeGrad(juce::Colour(0xFF1A2233), x, y,
                                       juce::Colour(0xFF0E1118), x + w, y + h, false);
        g.setGradientFill(badgeGrad);
        g.fillRoundedRectangle(iconBounds, w * 0.24f);

        g.setColour(cyan.withAlpha(0.55f));
        g.drawRoundedRectangle(iconBounds.reduced(0.75f), w * 0.24f, 1.2f);

        // Signature rhythmic duck-arc waveform glyph
        juce::Path wave;
        wave.startNewSubPath(x + w * 0.16f, y + h * 0.28f);
        wave.cubicTo(x + w * 0.25f, y + h * 0.84f,
                     x + w * 0.44f, y + h * 0.86f,
                     x + w * 0.66f, y + h * 0.34f);
        wave.quadraticTo(x + w * 0.78f, y + h * 0.18f,
                         x + w * 0.85f, y + h * 0.30f);

        // Soft outer glow
        g.setColour(cyan.withAlpha(0.28f));
        g.strokePath(wave, juce::PathStrokeType(w * 0.19f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Core gradient arc
        juce::ColourGradient arcGrad(purpleBright, x + w * 0.16f, y + h * 0.75f,
                                     cyan, x + w * 0.85f, y + h * 0.25f, false);
        g.setGradientFill(arcGrad);
        g.strokePath(wave, juce::PathStrokeType(w * 0.095f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Spark node at bottom trough
        const float cx = x + w * 0.36f;
        const float cy = y + h * 0.72f;
        g.setColour(cyan.withAlpha(0.45f));
        g.fillEllipse(cx - w * 0.11f, cy - w * 0.11f, w * 0.22f, w * 0.22f);
        g.setColour(juce::Colours::white);
        g.fillEllipse(cx - w * 0.045f, cy - w * 0.045f, w * 0.09f, w * 0.09f);
    }
} // namespace Theme

} // namespace pulsearc::ui
