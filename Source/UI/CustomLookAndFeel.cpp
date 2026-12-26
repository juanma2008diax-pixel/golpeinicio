#include "CustomLookAndFeel.h"

#include <cmath>

namespace pulsearc::ui
{

CustomLookAndFeel::CustomLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, Theme::bgOuter);
    setColour(juce::Label::textColourId, Theme::textPrimary);
    setColour(juce::ComboBox::backgroundColourId, Theme::bgControl);
    setColour(juce::ComboBox::textColourId, Theme::textPrimary);
    setColour(juce::ComboBox::outlineColourId, Theme::borderSubtle);
    setColour(juce::ComboBox::arrowColourId, Theme::yellow);
    setColour(juce::PopupMenu::backgroundColourId, Theme::bgCardRaised);
    setColour(juce::PopupMenu::textColourId, Theme::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Theme::yellowSoft);
    setColour(juce::PopupMenu::highlightedTextColourId, Theme::yellowBright);
    setColour(juce::TextEditor::backgroundColourId, Theme::bgCanvas);
    setColour(juce::TextEditor::textColourId, Theme::textPrimary);
    setColour(juce::TextEditor::outlineColourId, Theme::borderSubtle);
    setColour(juce::TextEditor::focusedOutlineColourId, Theme::yellow);
    setColour(juce::TextButton::buttonColourId, Theme::bgControl);
    setColour(juce::TextButton::buttonOnColourId, Theme::yellow);
    setColour(juce::TextButton::textColourOffId, Theme::textSecondary);
    setColour(juce::TextButton::textColourOnId, Theme::textOnAccent);
    setColour(juce::Slider::textBoxTextColourId, Theme::textPrimary);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void CustomLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle,
                                         float rotaryEndAngle, juce::Slider& slider)
{
    const bool isHeroMix = slider.getProperties().contains("heroMix") && static_cast<bool>(slider.getProperties()["heroMix"]);
    const bool isHovered = slider.isMouseOverOrDragging();
    const bool bipolar = slider.getProperties().contains("bipolar") && static_cast<bool>(slider.getProperties()["bipolar"]);

    juce::Colour accent = Theme::yellow;
    if (slider.getProperties().contains("accentColour"))
        accent = juce::Colour(static_cast<juce::uint32>(static_cast<int>(slider.getProperties()["accentColour"])));

    if (isHeroMix)
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const float arcRadius = radius - 6.0f;
        const float arcW = std::max(5.5f, radius * 0.068f);

        // Background track arc
        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xFF141517));
        g.strokePath(bgArc, juce::PathStrokeType(arcW + 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(Theme::borderSubtle);
        g.strokePath(bgArc, juce::PathStrokeType(arcW * 0.85f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Luminous yellow outer halo + crisp bright core arc
        if (sliderPos > 0.004f)
        {
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);

            g.setColour(accent.withAlpha(isHovered ? 0.18f : 0.12f));
            g.strokePath(valArc, juce::PathStrokeType(arcW + 16.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(accent.withAlpha(isHovered ? 0.34f : 0.25f));
            g.strokePath(valArc, juce::PathStrokeType(arcW + 7.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(accent);
            g.strokePath(valArc, juce::PathStrokeType(arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(Theme::yellowBright.withAlpha(0.75f));
            g.strokePath(valArc, juce::PathStrokeType(arcW * 0.42f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Tactile hardware dark knob body
        const float bodyR = arcRadius - arcW * 1.65f;
        if (bodyR > 16.0f)
        {
            // Soft drop shadow
            g.setColour(juce::Colour(0x70000000));
            g.fillEllipse(cx - bodyR, cy - bodyR + 5.0f, bodyR * 2.0f, bodyR * 2.0f);

            // Outer chamfer bezel
            juce::ColourGradient outerGrad(juce::Colour(0xFF34363C), cx, cy - bodyR,
                                           juce::Colour(0xFF151618), cx, cy + bodyR, false);
            g.setGradientFill(outerGrad);
            g.fillEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);

            // Recessed dial skirt
            const float faceR = bodyR * 0.87f;
            juce::ColourGradient faceGrad(isHovered ? juce::Colour(0xFF2B2D32) : juce::Colour(0xFF26282C),
                                          cx, cy - faceR,
                                          juce::Colour(0xFF18191C),
                                          cx, cy + faceR, false);
            g.setGradientFill(faceGrad);
            g.fillEllipse(cx - faceR, cy - faceR, faceR * 2.0f, faceR * 2.0f);

            g.setColour(juce::Colour(0x1CFFFFFF));
            g.drawEllipse(cx - faceR, cy - faceR, faceR * 2.0f, faceR * 2.0f, 1.0f);

            // Center machined dish
            const float centerR = faceR * 0.44f;
            juce::ColourGradient dishGrad(juce::Colour(0xFF17181B), cx, cy - centerR,
                                          juce::Colour(0xFF2A2C31), cx, cy + centerR, false);
            g.setGradientFill(dishGrad);
            g.fillEllipse(cx - centerR, cy - centerR, centerR * 2.0f, centerR * 2.0f);
            g.setColour(juce::Colour(0x28000000));
            g.drawEllipse(cx - centerR, cy - centerR, centerR * 2.0f, centerR * 2.0f, 1.5f);

            // Machined inner cap highlight
            const float capR = centerR * 0.56f;
            g.setColour(juce::Colour(0xFF1F2125));
            g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
            g.setColour(juce::Colour(0x16FFFFFF));
            g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 0.8f);

            // Rotating indicator lobe + glowing yellow LED dot
            const float a = angle - juce::MathConstants<float>::halfPi;
            const float dotDist = faceR * 0.72f;
            const float dx = cx + std::cos(a) * dotDist;
            const float dy = cy + std::sin(a) * dotDist;

            // Subtle pointer groove line from center ring towards LED
            g.setColour(juce::Colour(0x55000000));
            g.drawLine(cx + std::cos(a) * (centerR + 2.0f), cy + std::sin(a) * (centerR + 2.0f),
                       cx + std::cos(a) * (faceR - 3.0f), cy + std::sin(a) * (faceR - 3.0f), 2.5f);

            // Glowing yellow LED
            const float ledR = std::max(4.0f, faceR * 0.088f);
            g.setColour(accent.withAlpha(0.32f));
            g.fillEllipse(dx - ledR - 4.5f, dy - ledR - 4.5f, (ledR + 4.5f) * 2.0f, (ledR + 4.5f) * 2.0f);
            g.setColour(accent);
            g.fillEllipse(dx - ledR, dy - ledR, ledR * 2.0f, ledR * 2.0f);
            g.setColour(Theme::yellowBright);
            g.fillEllipse(dx - ledR * 0.45f, dy - ledR * 0.45f, ledR * 0.9f, ledR * 0.9f);
        }
        return;
    }

    // Compact rotary knob (used in Advanced/Settings drawer)
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(3.0f);
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const float arcRadius = radius - 3.0f;
    const float lineW = std::max(2.6f, radius * 0.13f);

    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(Theme::borderSubtle);
    g.strokePath(bgArc, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float startArcAngle = bipolar ? (rotaryStartAngle + 0.5f * (rotaryEndAngle - rotaryStartAngle)) : rotaryStartAngle;
    if (std::abs(angle - startArcAngle) > 0.01f)
    {
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f,
                             std::min(startArcAngle, angle), std::max(startArcAngle, angle), true);
        g.setColour(accent.withAlpha(isHovered ? 0.28f : 0.16f));
        g.strokePath(valArc, juce::PathStrokeType(lineW + 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(isHovered ? accent.brighter(0.2f) : accent);
        g.strokePath(valArc, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float capRadius = arcRadius - lineW * 1.15f;
    if (capRadius > 4.0f)
    {
        juce::ColourGradient bodyGrad(isHovered ? Theme::bgCardRaised.brighter(0.10f) : Theme::bgCardRaised,
                                      cx, cy - capRadius, Theme::bgOuter, cx, cy + capRadius, false);
        g.setGradientFill(bodyGrad);
        g.fillEllipse(cx - capRadius, cy - capRadius, capRadius * 2.0f, capRadius * 2.0f);
        g.setColour(isHovered ? accent.withAlpha(0.55f) : Theme::borderStrong);
        g.drawEllipse(cx - capRadius, cy - capRadius, capRadius * 2.0f, capRadius * 2.0f, 1.0f);

        const float a = angle - juce::MathConstants<float>::halfPi;
        const float pOut = capRadius * 0.78f;
        g.setColour(accent.brighter(0.25f));
        g.drawLine(cx + std::cos(a) * (capRadius * 0.28f), cy + std::sin(a) * (capRadius * 0.28f),
                   cx + std::cos(a) * pOut, cy + std::sin(a) * pOut, 2.0f);
    }
}

void CustomLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
                                         juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal)
    {
        LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos, 0, 0, style, slider);
        return;
    }

    // Minimalist Kickstart-style vertical thumb bar for BAND split slider
    if (slider.getProperties().contains("bandSlider") && static_cast<bool>(slider.getProperties()["bandSlider"]))
    {
        const float fx = static_cast<float>(x);
        const float fw = static_cast<float>(width);
        const float fy = static_cast<float>(y);
        const float fh = static_cast<float>(height);
        const bool enabled = slider.isEnabled();
        const bool hot = slider.isMouseOverOrDragging();

        // Dark recessed slot
        const juce::Rectangle<float> track(fx, fy, fw, fh);
        g.setColour(juce::Colour(0xFF131417));
        g.fillRoundedRectangle(track, 5.0f);

        // Filled region left of thumb (subtle dark highlight indicating active LOW END zone)
        const float thumbW = 8.0f;
        const float tx = std::clamp(sliderPos - thumbW * 0.5f, fx + 1.0f, fx + fw - thumbW - 1.0f);
        if (enabled)
        {
            g.setColour(Theme::yellow.withAlpha(0.14f));
            g.fillRoundedRectangle(fx + 1.0f, fy + 1.0f, std::max(0.0f, tx - fx + 2.0f), fh - 2.0f, 4.0f);
        }

        g.setColour(hot && enabled ? Theme::yellow.withAlpha(0.65f) : Theme::borderStrong);
        g.drawRoundedRectangle(track.reduced(0.5f), 5.0f, 1.0f);

        // Integrated text labels inside the bar (never occluded by slider component bounds)
        const int freqHz = juce::roundToInt(slider.getValue());
        g.setFont(Theme::font(9.5f, true));
        g.setColour(enabled ? Theme::yellowBright : Theme::textSecondary);
        g.drawFittedText("LOW END < " + juce::String(freqHz) + " Hz",
                         static_cast<int>(fx + 8.0f), static_cast<int>(fy),
                         static_cast<int>(fw * 0.62f), static_cast<int>(fh),
                         juce::Justification::centredLeft, 1);

        g.setFont(Theme::font(8.8f, true));
        g.setColour(enabled ? Theme::textSecondary : Theme::textMuted);
        g.drawFittedText("BAND SPLIT",
                         static_cast<int>(fx + fw * 0.56f), static_cast<int>(fy),
                         static_cast<int>(fw * 0.44f - 8.0f), static_cast<int>(fh),
                         juce::Justification::centredRight, 1);

        // Vertical machined metallic thumb
        const juce::Rectangle<float> thumb(tx, fy - 1.0f, thumbW, fh + 2.0f);
        juce::ColourGradient tg(enabled ? juce::Colour(0xFFB6BAC4) : juce::Colour(0xFF565A64),
                                tx, fy,
                                enabled ? juce::Colour(0xFF6B6F79) : juce::Colour(0xFF393C43),
                                tx + thumbW, fy, false);
        g.setGradientFill(tg);
        g.fillRoundedRectangle(thumb, 2.5f);
        g.setColour(enabled ? (hot ? Theme::yellow : juce::Colour(0xFF141517)) : juce::Colour(0xFF202226));
        g.drawRoundedRectangle(thumb.reduced(0.3f), 2.5f, 0.9f);
        return;
    }

    juce::Colour accent = Theme::yellow;
    if (slider.getProperties().contains("accentColour"))
        accent = juce::Colour(static_cast<juce::uint32>(static_cast<int>(slider.getProperties()["accentColour"])));

    const bool bipolar = slider.getProperties().contains("bipolar") && static_cast<bool>(slider.getProperties()["bipolar"]);
    const float trackH = 4.5f;
    const float trackY = static_cast<float>(y) + (static_cast<float>(height) - trackH) * 0.5f;
    const float fx = static_cast<float>(x);
    const float fw = static_cast<float>(width);

    g.setColour(Theme::bgCanvas);
    g.fillRoundedRectangle(fx, trackY, fw, trackH, trackH * 0.5f);
    g.setColour(Theme::borderSubtle);
    g.drawRoundedRectangle(fx, trackY, fw, trackH, trackH * 0.5f, 0.8f);

    const float fillStart = bipolar ? (fx + fw * 0.5f) : fx;
    const float fillX = std::min(fillStart, sliderPos);
    const float fillW = std::abs(sliderPos - fillStart);
    if (fillW > 1.0f)
    {
        g.setColour(accent);
        g.fillRoundedRectangle(fillX, trackY, fillW, trackH, trackH * 0.5f);
    }

    const bool hot = slider.isMouseOverOrDragging();
    const float thumbR = hot ? 6.0f : 5.0f;
    const float cy = trackY + trackH * 0.5f;
    g.setColour(Theme::bgCardRaised);
    g.fillEllipse(sliderPos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
    g.setColour(hot ? juce::Colours::white : accent);
    g.drawEllipse(sliderPos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f, 1.7f);
}

void CustomLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                             const juce::Colour& backgroundColour,
                                             bool shouldDrawButtonAsHighlighted,
                                             bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const bool isYellowPill = button.getProperties().contains("yellowPill") && static_cast<bool>(button.getProperties()["yellowPill"]);
    const bool isFlatTab    = button.getProperties().contains("flatTab") && static_cast<bool>(button.getProperties()["flatTab"]);
    const bool isPill       = isYellowPill || button.getProperties().contains("pill");
    const float corner      = isPill ? bounds.getHeight() * 0.5f : 5.0f;

    juce::Colour accent = Theme::yellow;
    if (button.getProperties().contains("accentColour"))
        accent = juce::Colour(static_cast<juce::uint32>(static_cast<int>(button.getProperties()["accentColour"])));

    const bool toggled = button.getToggleState();

    if (isFlatTab && !toggled)
    {
        if (shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown)
        {
            g.setColour(Theme::bgCardRaised.withAlpha(shouldDrawButtonAsDown ? 0.9f : 0.6f));
            g.fillRoundedRectangle(bounds, corner);
        }
        return;
    }

    if (isYellowPill && toggled)
    {
        // Warm glow around solid bright yellow active pill
        g.setColour(accent.withAlpha(0.22f));
        g.fillRoundedRectangle(bounds.expanded(1.5f), corner + 1.5f);
        juce::ColourGradient grad(Theme::yellowBright, bounds.getCentreX(), bounds.getY(),
                                  accent, bounds.getCentreX(), bounds.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(bounds, corner);
        g.setColour(accent.brighter(0.2f));
        g.drawRoundedRectangle(bounds, corner, 0.8f);
        return;
    }

    juce::Colour bg = backgroundColour.isTransparent() ? Theme::bgControl : backgroundColour;
    juce::Colour border = Theme::borderSubtle;

    if (toggled)
    {
        bg = accent.withAlpha(shouldDrawButtonAsHighlighted ? 0.25f : 0.16f);
        border = accent.withAlpha(0.85f);
    }
    else if (shouldDrawButtonAsDown)
    {
        bg = Theme::bgCanvas;
        border = accent.withAlpha(0.65f);
    }
    else if (shouldDrawButtonAsHighlighted)
    {
        bg = bg.brighter(0.14f);
        border = Theme::borderStrong;
    }

    g.setColour(bg);
    g.fillRoundedRectangle(bounds, corner);
    g.setColour(border);
    g.drawRoundedRectangle(bounds, corner, toggled ? 1.2f : 1.0f);
}

void CustomLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                       bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/)
{
    const bool isYellowPill = button.getProperties().contains("yellowPill") && static_cast<bool>(button.getProperties()["yellowPill"]);
    const bool isFlatTab    = button.getProperties().contains("flatTab") && static_cast<bool>(button.getProperties()["flatTab"]);
    juce::Colour accent = Theme::yellow;
    if (button.getProperties().contains("accentColour"))
        accent = juce::Colour(static_cast<juce::uint32>(static_cast<int>(button.getProperties()["accentColour"])));

    const bool toggled = button.getToggleState();
    const bool enabled = button.isEnabled();

    juce::Colour textCol;
    if (!enabled)
        textCol = Theme::textMuted.withAlpha(0.55f);
    else if (isYellowPill && toggled)
        textCol = Theme::textOnAccent;
    else if (toggled)
        textCol = accent.brighter(0.2f);
    else if (shouldDrawButtonAsHighlighted)
        textCol = Theme::textPrimary;
    else
        textCol = isFlatTab ? Theme::textPrimary.withAlpha(0.85f) : Theme::textSecondary;

    g.setFont(Theme::font(isFlatTab || isYellowPill ? 12.0f : 11.0f, true));
    g.setColour(textCol);
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(4, 1),
                     juce::Justification::centred, 1);
}

void CustomLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                         bool isHighlighted, bool /*isDown*/)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const bool on = button.getToggleState();
    const float sw = 30.0f;
    const float sh = 16.0f;
    const float sx = 2.0f;
    const float sy = (bounds.getHeight() - sh) * 0.5f;

    juce::Colour accent = Theme::yellow;
    if (button.getProperties().contains("accentColour"))
        accent = juce::Colour(static_cast<juce::uint32>(static_cast<int>(button.getProperties()["accentColour"])));

    g.setColour(on ? accent.withAlpha(0.28f) : Theme::bgCanvas);
    g.fillRoundedRectangle(sx, sy, sw, sh, sh * 0.5f);
    g.setColour(on ? accent : (isHighlighted ? Theme::borderStrong : Theme::borderSubtle));
    g.drawRoundedRectangle(sx, sy, sw, sh, sh * 0.5f, 1.0f);

    const float knobD = 10.0f;
    const float kx = on ? (sx + sw - knobD - 3.0f) : (sx + 3.0f);
    const float ky = sy + (sh - knobD) * 0.5f;
    g.setColour(on ? accent.brighter(0.2f) : Theme::textMuted);
    g.fillEllipse(kx, ky, knobD, knobD);

    g.setFont(Theme::font(11.0f, on));
    g.setColour(on ? Theme::textPrimary : Theme::textSecondary);
    g.drawFittedText(button.getButtonText(),
                     juce::Rectangle<int>(static_cast<int>(sw + 8.0f), 0,
                                          std::max(10, button.getWidth() - static_cast<int>(sw + 9.0f)),
                                          button.getHeight()),
                     juce::Justification::centredLeft, 1);
}

void CustomLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                                     int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                     juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    const bool hot = box.isMouseOver() || box.isPopupActive();

    g.setColour(Theme::bgCanvas);
    g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour(hot ? Theme::yellow.withAlpha(0.75f) : Theme::borderSubtle);
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

    const float ax = static_cast<float>(width) - 12.0f;
    const float ay = static_cast<float>(height) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath(ax - 3.5f, ay - 2.0f);
    arrow.lineTo(ax, ay + 2.0f);
    arrow.lineTo(ax + 3.5f, ay - 2.0f);
    g.setColour(hot ? Theme::yellow : Theme::textSecondary);
    g.strokePath(arrow, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void CustomLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    const auto r = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
    g.setColour(Theme::bgCardRaised);
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(Theme::borderStrong);
    g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.0f);
}

void CustomLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                          bool isSeparator, bool isActive, bool isHighlighted,
                                          bool isTicked, bool /*hasSubMenu*/, const juce::String& text,
                                          const juce::String& /*shortcut*/, const juce::Drawable* /*icon*/,
                                          const juce::Colour* /*textColour*/)
{
    if (isSeparator)
    {
        g.setColour(Theme::borderSubtle);
        g.drawHorizontalLine(area.getCentreY(), static_cast<float>(area.getX() + 8), static_cast<float>(area.getRight() - 8));
        return;
    }

    auto r = area.reduced(4, 1).toFloat();
    if (isHighlighted && isActive)
    {
        g.setColour(Theme::yellowSoft);
        g.fillRoundedRectangle(r, 4.0f);
    }

    if (isTicked)
    {
        g.setColour(Theme::yellow);
        g.fillEllipse(r.getX() + 6.0f, r.getCentreY() - 2.5f, 5.0f, 5.0f);
    }

    g.setFont(Theme::font(12.0f, isTicked || isHighlighted));
    g.setColour(!isActive ? Theme::textMuted : (isTicked || isHighlighted ? Theme::yellowBright : Theme::textPrimary));
    g.drawFittedText(text, area.withTrimmedLeft(18).withTrimmedRight(8), juce::Justification::centredLeft, 1);
}

void CustomLookAndFeel::drawScrollbar(juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height,
                                      bool isVertical, int thumbStart, int thumbSize,
                                      bool isMouseOver, bool isMouseDown)
{
    if (thumbSize <= 0)
        return;

    juce::Rectangle<float> thumb = isVertical
        ? juce::Rectangle<float>(static_cast<float>(x + 2), static_cast<float>(thumbStart),
                                 static_cast<float>(std::max(3, width - 4)), static_cast<float>(thumbSize))
        : juce::Rectangle<float>(static_cast<float>(thumbStart), static_cast<float>(y + 2),
                                 static_cast<float>(thumbSize), static_cast<float>(std::max(3, height - 4)));

    g.setColour((isMouseOver || isMouseDown) ? Theme::yellow.withAlpha(0.7f) : Theme::borderStrong);
    g.fillRoundedRectangle(thumb, 3.0f);
}

//==============================================================================
StudioKnob::StudioKnob(const juce::String& label, juce::Colour accent, bool hero)
    : labelText_(label), accent_(accent), isHero_(hero)
{
    slider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider_.setPopupDisplayEnabled(false, false, nullptr);
    slider_.getProperties().set("accentColour", static_cast<int>(accent.getARGB()));
    slider_.onValueChange = [this] { repaint(); };
    addAndMakeVisible(slider_);
}

void StudioKnob::setValueFormatter(std::function<juce::String(double)> fmt)
{
    formatter_ = std::move(fmt);
    repaint();
}

void StudioKnob::setAccentColour(juce::Colour c)
{
    accent_ = c;
    slider_.getProperties().set("accentColour", static_cast<int>(c.getARGB()));
    repaint();
}

void StudioKnob::resized()
{
    const int labelH = isHero_ ? 16 : 13;
    const int valH = isHero_ ? 16 : 13;
    auto area = getLocalBounds().withTrimmedTop(labelH).withTrimmedBottom(valH);
    const int size = std::min(area.getWidth(), area.getHeight());
    slider_.setBounds(area.withSizeKeepingCentre(size, size));
}

void StudioKnob::paint(juce::Graphics& g)
{
    const int labelH = isHero_ ? 16 : 13;
    const int valH = isHero_ ? 16 : 13;

    g.setFont(Theme::font(isHero_ ? 10.0f : 9.0f, true));
    g.setColour(Theme::textSecondary);
    g.drawFittedText(labelText_.toUpperCase(), 0, 0, getWidth(), labelH, juce::Justification::centred, 1);

    const juce::String valStr = formatter_ ? formatter_(slider_.getValue())
                                           : slider_.getTextFromValue(slider_.getValue());
    g.setFont(Theme::monoFont(isHero_ ? 11.0f : 9.5f, true));
    g.setColour(accent_.brighter(0.15f));
    g.drawFittedText(valStr, 0, getHeight() - valH, getWidth(), valH, juce::Justification::centred, 1);
}

} // namespace pulsearc::ui
