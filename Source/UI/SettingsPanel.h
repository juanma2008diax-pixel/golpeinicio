#pragma once

#include "../PluginProcessor.h"
#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace pulsearc::ui
{

/** Non-modal Settings popover for UI scale, waveform/grid options, soft clip safety, and plugin info. */
class SettingsPanel final : public juce::Component
{
public:
    explicit SettingsPanel(PulseArcAudioProcessor& proc);

    void open();
    std::function<void(float)> onScaleChanged;
    std::function<void()> onPrefsChanged;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    PulseArcAudioProcessor& processor_;
    juce::Rectangle<int> cardBounds_;

    juce::ComboBox scaleCombo_;
    juce::ToggleButton showWaveToggle_ { "Show live waveform overlay" };
    juce::ToggleButton showGridToggle_ { "Show background beat grid" };
    juce::ToggleButton softClipToggle_ { "Safety soft clipper (+0 dBFS)" };
    juce::TextButton closeBtn_ { "DONE" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> softClipAtt_;
};

} // namespace pulsearc::ui
