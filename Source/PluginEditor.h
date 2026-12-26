#pragma once

#include "PluginProcessor.h"
#include "UI/CurveEditor.h"
#include "UI/CustomLookAndFeel.h"
#include "UI/MeterComponent.h"
#include "UI/PresetBrowser.h"
#include "UI/SettingsPanel.h"
#include "UI/Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace pulsearc
{

class PulseArcAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                           private juce::Timer
{
public:
    explicit PulseArcAudioProcessorEditor(PulseArcAudioProcessor&);
    ~PulseArcAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

    /** Exposed for headless snapshot verification to push one telemetry frame cleanly. */
    void refreshFromProcessor();

    ui::CurveEditor& getCurveEditor() noexcept { return curveEditor_; }
    ui::PresetBrowserOverlay& getPresetBrowser() noexcept { return presetBrowser_; }
    ui::SettingsPanel& getSettingsPanel() noexcept { return settingsPanel_; }

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    void timerCallback() override;
    void syncCurvesToEditor();
    void updateModeButtonStates();
    void updatePresetHeader();
    void applyUiScale(float scale);
    void configureSlider(juce::Slider& s, juce::Colour accent, bool bipolar = false);

    PulseArcAudioProcessor& processor_;
    ui::CustomLookAndFeel lnf_;

    // Top bar
    juce::TextButton prevPresetBtn_ { "<" };
    juce::TextButton presetNameBtn_ { "Classic Sidechain" };
    juce::TextButton nextPresetBtn_ { ">" };
    juce::TextButton savePresetBtn_ { "SAVE" };
    juce::TextButton undoBtn_       { "UNDO" };
    juce::TextButton redoBtn_       { "REDO" };
    juce::TextButton bypassBtn_     { "BYPASS" };
    juce::TextButton settingsBtn_   { "SETTINGS" };

    // Curve toolbar
    juce::TextButton chanABtn_     { "L / M" };
    juce::TextButton chanBBtn_     { "R / S" };
    juce::TextButton drawBtn_      { "DRAW" };
    juce::TextButton snapXBtn_     { "SNAP X" };
    juce::TextButton snapYBtn_     { "SNAP Y" };
    juce::TextButton loopLinkBtn_  { "LOOP" };
    juce::ComboBox   gridCombo_;
    juce::TextButton segSmoothBtn_ { "SMOOTH" };
    juce::TextButton segLinearBtn_ { "LINEAR" };
    juce::TextButton segHoldBtn_   { "HOLD" };
    juce::TextButton flipBtn_      { "FLIP" };
    juce::TextButton mirrorBtn_    { "MIRROR" };
    juce::TextButton copyLRBtn_    { "COPY A>B" };
    juce::TextButton resetFlatBtn_ { "FLAT" };

    // Main center canvas
    ui::CurveEditor curveEditor_;

    // Side panel
    ui::SidePresetList sidePresetList_;
    ui::SidechainMeterBar scMeter_;
    juce::ComboBox syncModeCombo_;
    juce::Slider scThreshSlider_, scSensSlider_, scHoldSlider_, scReleaseSlider_;
    juce::ComboBox scFilterCombo_;
    juce::ToggleButton scFallbackToggle_ { "Fallback" };
    juce::ToggleButton scOneShotToggle_  { "1-Shot" };
    juce::ToggleButton scListenToggle_   { "SC Listen" };
    juce::ComboBox stereoModeCombo_;
    juce::Slider stereoOffsetSlider_;

    // Bottom bar
    juce::Slider bpmSlider_;
    juce::ComboBox divisionCombo_;
    juce::TextButton retriggerBtn_ { "RETRIG" };
    ui::StudioKnob timingKnob_  { "Timing", ui::Theme::purpleBright, false };
    ui::StudioKnob mixKnob_     { "Mix", ui::Theme::cyan, true };
    ui::StudioKnob depthKnob_   { "Depth", ui::Theme::cyan, true };
    ui::StudioKnob attackKnob_  { "Attack", ui::Theme::purpleBright, true };
    ui::StudioKnob releaseKnob_ { "Release", ui::Theme::purpleBright, true };
    ui::StudioKnob outputKnob_  { "Output", ui::Theme::emerald, true };
    ui::MeterComponent meters_;

    // Overlays
    ui::PresetBrowserOverlay presetBrowser_;
    ui::SettingsPanel settingsPanel_;

    // Cached card rectangles for painting crisp headers/backgrounds
    juce::Rectangle<int> topBarBounds_;
    juce::Rectangle<int> toolbarBounds_;
    juce::Rectangle<int> sidePresetsCard_;
    juce::Rectangle<int> sideTriggerCard_;
    juce::Rectangle<int> sideStereoCard_;
    juce::Rectangle<int> bottomBarBounds_;
    juce::Rectangle<int> syncCardBounds_;

    // Attachments
    std::unique_ptr<SliderAtt> mixAtt_, depthAtt_, attackAtt_, releaseAtt_, outputAtt_, timingAtt_, bpmAtt_;
    std::unique_ptr<SliderAtt> scThreshAtt_, scSensAtt_, scHoldAtt_, scRelAtt_, stereoOffsetAtt_;
    std::unique_ptr<ComboAtt>  syncModeAtt_, divisionAtt_, scFilterAtt_, stereoModeAtt_;
    std::unique_ptr<ButtonAtt> scFallbackAtt_, scOneShotAtt_, scListenAtt_, loopLinkAtt_, bypassAtt_;

    uint64_t lastUiRev_ = 0;
    double lastDisplayBpm_ = 128.0;
    bool   lastHostLocked_ = false;
    bool   lastExtActive_  = false;
    std::array<float, dsp::PhaseScopeBuffer::kNumBins> scopeDry_ {};
    std::array<float, dsp::PhaseScopeBuffer::kNumBins> scopeWet_ {};
    std::array<float, dsp::PhaseScopeBuffer::kNumBins> scopeGain_ {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PulseArcAudioProcessorEditor)
};

} // namespace pulsearc
