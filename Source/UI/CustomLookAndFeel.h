#pragma once

#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace pulsearc::ui
{

/** Bespoke LookAndFeel giving PulseArc luminous rotary knobs, sleek horizontal faders,
    crisp pill buttons, and high-contrast studio dropdowns. */
class CustomLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    CustomLookAndFeel();

    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;

    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle, juce::Slider&) override;

    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics&, juce::TextButton&,
                        bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawToggleButton(juce::Graphics&, juce::ToggleButton&,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;

    void drawPopupMenuBackground(juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                           bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                           const juce::Drawable* icon, const juce::Colour* textColour) override;

    void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int x, int y, int width, int height,
                       bool isScrollbarVertical, int thumbStartPosition, int thumbSize,
                       bool isMouseOver, bool isMouseDown) override;

    juce::Font getComboBoxFont(juce::ComboBox&) override { return Theme::font(12.5f, true); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return Theme::font(11.5f, true); }
    juce::Font getPopupMenuFont() override { return Theme::font(12.5f, false); }
};

/** Helper widget bundling a labeled rotary knob with live tabular readout. */
class StudioKnob final : public juce::Component
{
public:
    StudioKnob(const juce::String& label, juce::Colour accent = Theme::cyan, bool hero = false);

    juce::Slider& getSlider() noexcept { return slider_; }
    void setValueFormatter(std::function<juce::String(double)> fmt);
    void setAccentColour(juce::Colour c);
    void resized() override;
    void paint(juce::Graphics& g) override;

private:
    juce::String labelText_;
    juce::Colour accent_;
    bool isHero_;
    juce::Slider slider_;
    std::function<juce::String(double)> formatter_;
};

} // namespace pulsearc::ui
