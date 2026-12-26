#include "SettingsPanel.h"

namespace pulsearc::ui
{

SettingsPanel::SettingsPanel(PulseArcAudioProcessor& proc)
    : processor_(proc)
{
    scaleCombo_.addItem("75%", 1);
    scaleCombo_.addItem("100% (Default)", 2);
    scaleCombo_.addItem("125%", 3);
    scaleCombo_.addItem("150%", 4);
    scaleCombo_.onChange = [this]
    {
        float scale = 1.0f;
        switch (scaleCombo_.getSelectedId())
        {
            case 1: scale = 0.75f; break;
            case 2: scale = 1.00f; break;
            case 3: scale = 1.25f; break;
            case 4: scale = 1.50f; break;
            default: break;
        }
        processor_.getUiPreferences().uiScale = scale;
        if (onScaleChanged) onScaleChanged(scale);
    };
    addAndMakeVisible(scaleCombo_);

    showWaveToggle_.onClick = [this]
    {
        processor_.getUiPreferences().showWaveform = showWaveToggle_.getToggleState();
        if (onPrefsChanged) onPrefsChanged();
    };
    addAndMakeVisible(showWaveToggle_);

    showGridToggle_.onClick = [this]
    {
        processor_.getUiPreferences().showGrid = showGridToggle_.getToggleState();
        if (onPrefsChanged) onPrefsChanged();
    };
    addAndMakeVisible(showGridToggle_);

    softClipToggle_.getProperties().set("accentColour", static_cast<int>(Theme::purpleBright.getARGB()));
    addAndMakeVisible(softClipToggle_);
    softClipAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor_.getAPVTS(), param::softClip, softClipToggle_);

    closeBtn_.getProperties().set("accentColour", static_cast<int>(Theme::cyan.getARGB()));
    closeBtn_.onClick = [this] { setVisible(false); };
    addAndMakeVisible(closeBtn_);
}

void SettingsPanel::open()
{
    const float sc = processor_.getUiPreferences().uiScale;
    int id = 2;
    if (sc < 0.85f) id = 1;
    else if (sc > 1.38f) id = 4;
    else if (sc > 1.12f) id = 3;
    scaleCombo_.setSelectedId(id, juce::dontSendNotification);

    showWaveToggle_.setToggleState(processor_.getUiPreferences().showWaveform, juce::dontSendNotification);
    showGridToggle_.setToggleState(processor_.getUiPreferences().showGrid, juce::dontSendNotification);
    setVisible(true);
    toFront(true);
    resized();
}

void SettingsPanel::mouseDown(const juce::MouseEvent& e)
{
    if (!cardBounds_.contains(e.getPosition()))
        setVisible(false);
}

void SettingsPanel::paint(juce::Graphics& g)
{
    g.setColour(juce::Colour(0xAA05070B));
    g.fillRect(getLocalBounds());

    Theme::drawCard(g, cardBounds_.toFloat(), 10.0f, Theme::bgPanel, Theme::cyan.withAlpha(0.45f));

    g.setFont(Theme::font(15.0f, true));
    g.setColour(Theme::textPrimary);
    g.drawFittedText("SETTINGS", cardBounds_.getX() + 20, cardBounds_.getY() + 14, 180, 24,
                     juce::Justification::centredLeft, 1);

    g.setFont(Theme::font(11.5f, true));
    g.setColour(Theme::textSecondary);
    g.drawFittedText("Interface Scale", cardBounds_.getX() + 20, cardBounds_.getY() + 54, 130, 24,
                     juce::Justification::centredLeft, 1);

    const auto statusLine = processor_.isSidechainBusEnabled()
        ? juce::String("AUX SIDECHAIN BUS: ACTIVE")
        : juce::String("AUX SIDECHAIN BUS: STANDBY (INTERNAL SYNC)");
    g.setFont(Theme::monoFont(9.5f, true));
    g.setColour(processor_.isSidechainBusEnabled() ? Theme::emerald : Theme::amber);
    g.drawFittedText(statusLine, cardBounds_.getX() + 20, cardBounds_.getY() + 204,
                     cardBounds_.getWidth() - 40, 18, juce::Justification::centredLeft, 1);

    g.setFont(Theme::monoFont(9.5f, false));
    g.setColour(Theme::textMuted);
    g.drawFittedText("PulseArc v1.0.0  |  AetherDSP\nVST3 & Standalone  |  Zero-Latency Real-Time Engine",
                     cardBounds_.getX() + 20, cardBounds_.getY() + 230,
                     cardBounds_.getWidth() - 40, 32, juce::Justification::centredLeft, 2);
}

void SettingsPanel::resized()
{
    cardBounds_ = getLocalBounds().withSizeKeepingCentre(390, 316);
    scaleCombo_.setBounds(cardBounds_.getRight() - 165, cardBounds_.getY() + 52, 145, 26);
    showWaveToggle_.setBounds(cardBounds_.getX() + 20, cardBounds_.getY() + 94, cardBounds_.getWidth() - 40, 26);
    showGridToggle_.setBounds(cardBounds_.getX() + 20, cardBounds_.getY() + 126, cardBounds_.getWidth() - 40, 26);
    softClipToggle_.setBounds(cardBounds_.getX() + 20, cardBounds_.getY() + 158, cardBounds_.getWidth() - 40, 26);
    closeBtn_.setBounds(cardBounds_.getRight() - 96, cardBounds_.getBottom() - 42, 76, 26);
}

} // namespace pulsearc::ui
