#pragma once

#include "../PluginProcessor.h"
#include "MeterComponent.h"
#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace pulsearc::ui
{

/** Non-modal Advanced Options & Settings drawer opened via the top-right menu button.
    Keeps the main PulseArc UI minimal while preserving full control over sidechain triggering,
    envelope shaping, stereo routing, editor helpers, presets, and HiDPI UI scaling. */
class SettingsPanel final : public juce::Component
{
public:
    explicit SettingsPanel(PulseArcAudioProcessor& proc);

    void open();
    void updateLiveTelemetry(float scPeak, float threshDb, float triggerFlash);

    std::function<void(float)> onScaleChanged;
    std::function<void()> onPrefsChanged;
    std::function<void()> onOpenPresetBrowser;
    std::function<void()> onUndoRequested;
    std::function<void()> onRedoRequested;
    std::function<void()> onCurveTransform;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void styleCompactSlider(juce::Slider& s, juce::Colour accent, bool bipolar = false);

    PulseArcAudioProcessor& processor_;
    juce::Rectangle<int> cardBounds_;

    // Sidechain & Trigger section
    SidechainMeterBar scMeter_;
    juce::ComboBox scFilterCombo_;
    juce::ComboBox syncModeCombo_;
    juce::Slider scThreshSlider_, scSensSlider_, scHoldSlider_, scReleaseSlider_;
    juce::ToggleButton scFallbackToggle_ { "Fallback" };
    juce::ToggleButton scOneShotToggle_  { "1-Shot" };
    juce::ToggleButton scListenToggle_   { "SC Listen" };

    // Envelope & Stereo section
    juce::Slider depthSlider_, attackSlider_, releaseSlider_, outputSlider_, timingSlider_, bpmSlider_;
    juce::ComboBox stereoModeCombo_;
    juce::Slider stereoOffsetSlider_;
    juce::ComboBox editChannelCombo_;

    // UI & Editor section
    juce::ComboBox scaleCombo_;
    juce::ToggleButton showWaveToggle_ { "Waveform" };
    juce::ToggleButton showGridToggle_ { "Grid" };
    juce::ToggleButton snapXToggle_    { "Snap X" };
    juce::ToggleButton snapYToggle_    { "Snap Y" };
    juce::ToggleButton loopLinkToggle_ { "Loop Link" };
    juce::ToggleButton softClipToggle_ { "Soft Clip" };
    juce::TextButton undoBtn_          { "UNDO" };
    juce::TextButton redoBtn_          { "REDO" };
    juce::TextButton flipBtn_          { "FLIP" };
    juce::TextButton mirrorBtn_        { "MIRROR" };
    juce::TextButton presetsBtn_       { "PRESET BROWSER" };
    juce::TextButton bypassBtn_        { "BYPASS" };
    juce::TextButton closeBtn_         { "DONE" };

    std::unique_ptr<SliderAtt> scThreshAtt_, scSensAtt_, scHoldAtt_, scRelAtt_;
    std::unique_ptr<SliderAtt> depthAtt_, attackAtt_, releaseAtt_, outputAtt_, timingAtt_, bpmAtt_, stereoOffsetAtt_;
    std::unique_ptr<ComboAtt>  scFilterAtt_, syncModeAtt_, stereoModeAtt_;
    std::unique_ptr<ButtonAtt> scFallbackAtt_, scOneShotAtt_, scListenAtt_, loopLinkAtt_, softClipAtt_, bypassAtt_;
};

} // namespace pulsearc::ui
