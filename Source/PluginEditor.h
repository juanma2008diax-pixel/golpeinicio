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

    void timerCallback() override;
    void syncCurvesToEditor();
    void updateTopBarActiveStates();
    void applyUiScale(float scale);
    void setDivisionFromButton(BeatDivision div);
    void setSyncModeFromButton(SyncMode mode);
    void shiftActiveCurve(float delta);

    PulseArcAudioProcessor& processor_;
    ui::CustomLookAndFeel lnf_;

    // Left minimalist panel controls
    juce::Slider mixSlider_;
    juce::TextButton bandBtn_ { "BAND" };
    juce::Slider bandFreqSlider_;

    // Right top single-row bar: quick durations | trigger modes | retrigger | menu
    juce::TextButton div18Btn_   { "1/8" };
    juce::TextButton div14Btn_   { "1/4" };
    juce::TextButton div12Btn_   { "1/2" };
    juce::TextButton div11Btn_   { "1/1" };

    juce::TextButton syncBtn_    { "SYNC" };
    juce::TextButton midiBtn_    { "MIDI" };
    juce::TextButton audioBtn_   { "AUDIO" };

    juce::TextButton retriggerBtn_ {}; // custom-drawn circular arrow icon
    juce::TextButton menuBtn_      {}; // custom-drawn hamburger icon

    // Center curve visualizer
    ui::CurveEditor curveEditor_;

    // Bottom preset curve bank navigation & 2x8 thumbnail grid
    juce::TextButton bankPrevBtn_   { "<<" };
    juce::TextButton shiftLeftBtn_  { "<" };
    juce::TextButton presetLinkBtn_ {}; // centered AetherDSP mark + active preset name
    juce::TextButton shiftRightBtn_ { ">" };
    juce::TextButton bankNextBtn_   { ">>" };
    ui::CurveThumbnailGrid curveGrid_;

    // Overlays (non-modal)
    ui::PresetBrowserOverlay presetBrowser_;
    ui::SettingsPanel settingsPanel_;

    // Cached layout areas
    juce::Rectangle<int> leftPanelBounds_;
    juce::Rectangle<int> topBarBounds_;
    juce::Rectangle<int> navBarBounds_;
    juce::Rectangle<int> bandLabelBounds_;

    // Attachments
    std::unique_ptr<SliderAtt> mixAtt_;
    std::unique_ptr<SliderAtt> bandFreqAtt_;
    std::unique_ptr<ButtonAtt> bandEnabledAtt_;

    uint64_t lastUiRev_ = 0;
    std::array<float, dsp::PhaseScopeBuffer::kNumBins> scopeDry_ {};
    std::array<float, dsp::PhaseScopeBuffer::kNumBins> scopeWet_ {};
    std::array<float, dsp::PhaseScopeBuffer::kNumBins> scopeGain_ {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PulseArcAudioProcessorEditor)
};

} // namespace pulsearc
