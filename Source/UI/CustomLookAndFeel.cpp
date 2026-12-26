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
    setColour(juce::ComboBox::arrowColourId, Theme::cyan);
    setColour(juce::PopupMenu::backgroundColourId, Theme::bgCardRaised);
    setColour(juce::PopupMenu::textColourId, Theme::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Theme::cyanSoft);
    setColour(juce::PopupMenu::highlightedTextColourId, Theme::cyan);
    setColour(juce::TextEditor::backgroundColourId, Theme::bgControl);
    setColour(juce::TextEditor::textColourId, Theme::textPrimary);
    setColour(juce::TextEditor::outlineColourId, Theme::borderSubtle);
    setColour(juce::TextEditor::focusedOutlineColourId, Theme::cyan);
    setColour(juce::Slider::textBoxTextColourId, Theme::textPrimary);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void CustomLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle,
                                         float rotaryEndAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const bool isHovered = slider.isMouseOverOrDragging();
    const bool bipolar = slider.getProperties().contains("bipolar") && static_cast<bool>(slider.getProperties()["bipolar"]);

    juce::Colour accent = Theme::cyan;
    if (slider.getProperties().contains("accentColour"))
        accent = juce::Colour(static_cast<juce::uint32>(static_cast<int>(slider.getProperties()["accentColour"])));

    const float arcRadius = radius - 3.5f;
    const float lineW = std::max(2.6f, radius * 0.115f);

    // Subtle outer ticks
    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
        const float r1 = radius + 0.5f;
        const float r2 = radius + (i == 0 || i == 5 || i == 10 ? 3.5f : 2.0f);
        g.setColour((bipolar ? std::abs(t - 0.5f) <= std::abs(sliderPos - 0.5f) && ((t - 0.5f) * (sliderPos - 0.5f) >= 0.0f)
                             : t <= sliderPos + 0.01f)
                        ? accent.withAlpha(0.75f)
                        : Theme::borderStrong.withAlpha(0.55f));
        g.drawLine(cx + std::cos(a) * r1, cy + std::sin(a) * r1,
                   cx + std::cos(a) * r2, cy + std::sin(a) * r2, 1.1f);
    }

    // Background track arc
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(Theme::bgControl);
    g.strokePath(bgArc, juce::PathStrokeType(lineW + 1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(Theme::borderSubtle);
    g.strokePath(bgArc, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active value arc (with glow pass!)
    const float startArcAngle = bipolar ? (rotaryStartAngle + 0.5f * (rotaryEndAngle - rotaryStartAngle)) : rotaryStartAngle;
    if (std::abs(angle - startArcAngle) > 0.01f)
    {
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f,
                             std::min(startArcAngle, angle), std::max(startArcAngle, angle), true);
        g.setColour(accent.withAlpha(isHovered ? 0.30f : 0.18f));
        g.strokePath(valArc, juce::PathStrokeType(lineW + 5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(isHovered ? accent.brighter(0.25f) : accent);
        g.strokePath(valArc, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Brushed metallic dark knob body
    const float capRadius = arcRadius - lineW * 1.15f;
    if (capRadius > 4.0f)
    {
        juce::ColourGradient bodyGrad(isHovered ? Theme::bgCardRaised.brighter(0.12f) : Theme::bgCardRaised,
                                      cx, cy - capRadius,
                                      Theme::bgOuter,
                                      cx, cy + capRadius, false);
        g.setGradientFill(bodyGrad);
        g.fillEllipse(cx - capRadius, cy - capRadius, capRadius * 2.0f, capRadius * 2.0f);

        g.setColour(isHovered ? accent.withAlpha(0.55f) : Theme::borderStrong.withAlpha(0.8f));
        g.drawEllipse(cx - capRadius, cy - capRadius, capRadius * 2.0f, capRadius * 2.0f, 1.0f);

        // Inner bevel ring
        const float innerR = capRadius * 0.72f;
        g.setColour(juce::Colour(0x28FFFFFF));
        g.drawEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 0.7f);

        // Pointer needle + dot
        const float a = angle - juce::MathConstants<float>::halfPi;
        const float pIn = capRadius * 0.28f;
        const float pOut = capRadius * 0.84f;
        g.setColour(accent.brighter(0.35f));
        g.drawLine(cx + std::cos(a) * pIn, cy + std::sin(a) * pIn,
                   cx + std::cos(a) * pOut, cy + std::sin(a) * pOut, 2.2f);
        g.setColour(juce::Colours::white);
        g.fillEllipse(cx + std::cos(a) * (pOut - 0.5f) - 1.6f,
                      cy + std::sin(a) * (pOut - 0.5f) - 1.6f, 3.2f, 3.2f);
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

    juce::Colour accent = Theme::purple;
    if (slider.getProperties().contains("accentColour"))
        accent = juce::Colour(static_cast<juce::uint32>(static_cast<int>(slider.getProperties()["accentColour"])));

    const bool bipolar = slider.getProperties().contains("bipolar") && static_cast<bool>(slider.getProperties()["bipolar"]);
    const float trackH = 5.0f;
    const float trackY = static_cast<float>(y) + (static_cast<float>(height) - trackH) * 0.5f;
    const float fx = static_cast<float>(x);
    const float fw = static_cast<float>(width);

    // Track groove
    g.setColour(Theme::bgControl);
    g.fillRoundedRectangle(fx, trackY, fw, trackH, trackH * 0.5f);
    g.setColour(Theme::borderSubtle);
    g.drawRoundedRectangle(fx, trackY, fw, trackH, trackH * 0.5f, 0.8f);

    // Active fill
    const float fillStart = bipolar ? (fx + fw * 0.5f) : fx;
    const float fillX = std::min(fillStart, sliderPos);
    const float fillW = std::abs(sliderPos - fillStart);
    if (fillW > 1.0f)
    {
        g.setColour(accent.withAlpha(0.26f));
        g.fillRoundedRectangle(fillX, trackY - 1.5f, fillW, trackH + 3.0f, trackH);
        g.setColour(accent);
        g.fillRoundedRectangle(fillX, trackY, fillW, trackH, trackH * 0.5f);
    }

    // Thumb
    const bool hot = slider.isMouseOverOrDragging();
    const float thumbR = hot ? 6.5f : 5.5f;
    const float cy = trackY + trackH * 0.5f;
    g.setColour(accent.withAlpha(hot ? 0.35f : 0.18f));
    g.fillEllipse(sliderPos - thumbR - 3.0f, cy - thumbR - 3.0f, (thumbR + 3.0f) * 2.0f, (thumbR + 3.0f) * 2.0f);
    g.setColour(Theme::bgCardRaised);
    g.fillEllipse(sliderPos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
    g.setColour(hot ? juce::Colours::white : accent);
    g.drawEllipse(sliderPos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f, 1.8f);
}

void CustomLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                             const juce::Colour& backgroundColour,
                                             bool shouldDrawButtonAsHighlighted,
                                             bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const float corner = button.getProperties().contains("pill") ? bounds.getHeight() * 0.5f : 5.5f;

    juce::Colour accent = Theme::cyan;
    if (button.getProperties().contains("accentColour"))
        accent = juce::Colour(static_cast<juce::uint32>(static_cast<int>(button.getProperties()["accentColour"])));

    const bool toggled = button.getToggleState();

    juce::Colour bg = backgroundColour.isTransparent() ? Theme::bgCardRaised : backgroundColour;
    juce::Colour border = Theme::borderSubtle;

    if (toggled)
    {
        bg = accent.withAlpha(shouldDrawButtonAsHighlighted ? 0.26f : 0.18f);
        border = accent.withAlpha(0.85f);
    }
    else if (shouldDrawButtonAsDown)
    {
        bg = Theme::bgControl;
        border = accent.withAlpha(0.6f);
    }
    else if (shouldDrawButtonAsHighlighted)
    {
        bg = bg.brighter(0.14f);
        border = Theme::borderStrong;
    }

    g.setColour(bg);
    g.fillRoundedRectangle(bounds, corner);
    g.setColour(border);
    g.drawRoundedRectangle(bounds, corner, toggled ? 1.25f : 1.0f);
}

void CustomLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                       bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/)
{
    juce::Colour accent = Theme::cyan;
    if (button.getProperties().contains("accentColour"))
        accent = juce::Colour(static_cast<juce::uint32>(static_cast<int>(button.getProperties()["accentColour"])));

    const bool toggled = button.getToggleState();
    const bool enabled = button.isEnabled();

    juce::Colour textCol = toggled ? accent.brighter(0.2f)
                                   : (shouldDrawButtonAsHighlighted ? Theme::textPrimary : Theme::textSecondary);
    if (!enabled)
        textCol = Theme::textMuted.withAlpha(0.55f);

    g.setFont(getTextButtonFont(button, button.getHeight()));
    g.setColour(textCol);
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(5, 1),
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

    juce::Colour accent = Theme::cyan;
    if (button.getProperties().contains("accentColour"))
        accent = juce::Colour(static_cast<juce::uint32>(static_cast<int>(button.getProperties()["accentColour"])));

    g.setColour(on ? accent.withAlpha(0.28f) : Theme::bgControl);
    g.fillRoundedRectangle(sx, sy, sw, sh, sh * 0.5f);
    g.setColour(on ? accent : (isHighlighted ? Theme::borderStrong : Theme::borderSubtle));
    g.drawRoundedRectangle(sx, sy, sw, sh, sh * 0.5f, 1.0f);

    const float knobD = 10.0f;
    const float kx = on ? (sx + sw - knobD - 3.0f) : (sx + 3.0f);
    const float ky = sy + (sh - knobD) * 0.5f;
    g.setColour(on ? accent.brighter(0.3f) : Theme::textMuted);
    g.fillEllipse(kx, ky, knobD, knobD);

    g.setFont(Theme::font(11.5f, on));
    g.setColour(on ? Theme::textPrimary : Theme::textSecondary);
    g.drawFittedText(button.getButtonText(),
                     juce::Rectangle<int>(static_cast<int>(sw + 9.0f), 0,
                                          std::max(10, button.getWidth() - static_cast<int>(sw + 10.0f)),
                                          button.getHeight()),
                     juce::Justification::centredLeft, 1);
}

void CustomLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                                     int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                     juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    const bool hot = box.isMouseOver() || box.isPopupActive();

    g.setColour(Theme::bgControl);
    g.fillRoundedRectangle(bounds, 5.5f);
    g.setColour(hot ? Theme::cyan.withAlpha(0.75f) : Theme::borderSubtle);
    g.drawRoundedRectangle(bounds, 5.5f, 1.0f);

    // Sleek chevron
    const float ax = static_cast<float>(width) - 13.0f;
    const float ay = static_cast<float>(height) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath(ax - 3.5f, ay - 2.0f);
    arrow.lineTo(ax, ay + 2.0f);
    arrow.lineTo(ax + 3.5f, ay - 2.0f);
    g.setColour(hot ? Theme::cyan : Theme::textSecondary);
    g.strokePath(arrow, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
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
        g.setColour(Theme::cyanSoft);
        g.fillRoundedRectangle(r, 4.0f);
    }

    if (isTicked)
    {
        g.setColour(Theme::cyan);
        g.fillEllipse(r.getX() + 6.0f, r.getCentreY() - 2.5f, 5.0f, 5.0f);
    }

    g.setFont(Theme::font(12.5f, isTicked || isHighlighted));
    g.setColour(!isActive ? Theme::textMuted : (isTicked || isHighlighted ? Theme::cyan.brighter(0.25f) : Theme::textPrimary));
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

    g.setColour((isMouseOver || isMouseDown) ? Theme::cyan.withAlpha(0.65f) : Theme::borderStrong);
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
    const int labelH = isHero_ ? 16 : 14;
    const int valH = isHero_ ? 16 : 14;
    auto area = getLocalBounds().withTrimmedTop(labelH).withTrimmedBottom(valH);
    const int size = std::min(area.getWidth(), area.getHeight());
    slider_.setBounds(area.withSizeKeepingCentre(size, size));
}

void StudioKnob::paint(juce::Graphics& g)
{
    const int labelH = isHero_ ? 16 : 14;
    const int valH = isHero_ ? 16 : 14;

    g.setFont(Theme::font(isHero_ ? 10.5f : 9.5f, true));
    g.setColour(Theme::textSecondary);
    g.drawFittedText(labelText_.toUpperCase(), 0, 0, getWidth(), labelH, juce::Justification::centred, 1);

    const juce::String valStr = formatter_ ? formatter_(slider_.getValue())
                                           : slider_.getTextFromValue(slider_.getValue());
    g.setFont(Theme::monoFont(isHero_ ? 11.5f : 10.0f, true));
    g.setColour(accent_.brighter(0.2f));
    g.drawFittedText(valStr, 0, getHeight() - valH, getWidth(), valH, juce::Justification::centred, 1);
}

} // namespace pulsearc::ui
