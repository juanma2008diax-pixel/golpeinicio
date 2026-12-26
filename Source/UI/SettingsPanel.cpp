#include "SettingsPanel.h"

namespace pulsearc::ui
{

SettingsPanel::SettingsPanel(PulseArcAudioProcessor& proc)
    : processor_(proc)
{
    auto& apvts = processor_.getAPVTS();

    // Sidechain & Trigger
    addAndMakeVisible(scMeter_);

    syncModeCombo_.addItemList({ "Host Sync", "Free Run", "Audio Trigger", "MIDI Trigger" }, 1);
    addAndMakeVisible(syncModeCombo_);

    scFilterCombo_.addItemList({ "Full Band", "Low Kick (<190Hz)", "High Snap" }, 1);
    addAndMakeVisible(scFilterCombo_);

    styleCompactSlider(scThreshSlider_, Theme::amber);
    styleCompactSlider(scSensSlider_, Theme::yellow);
    styleCompactSlider(scHoldSlider_, Theme::yellow);
    styleCompactSlider(scReleaseSlider_, Theme::yellow);
    addAndMakeVisible(scThreshSlider_);
    addAndMakeVisible(scSensSlider_);
    addAndMakeVisible(scHoldSlider_);
    addAndMakeVisible(scReleaseSlider_);

    scFallbackToggle_.getProperties().set("accentColour", static_cast<int>(Theme::emerald.getARGB()));
    scOneShotToggle_.getProperties().set("accentColour", static_cast<int>(Theme::yellow.getARGB()));
    scListenToggle_.getProperties().set("accentColour", static_cast<int>(Theme::amber.getARGB()));
    addAndMakeVisible(scFallbackToggle_);
    addAndMakeVisible(scOneShotToggle_);
    addAndMakeVisible(scListenToggle_);

    // Shaping & Stereo
    styleCompactSlider(depthSlider_, Theme::yellow);
    styleCompactSlider(attackSlider_, Theme::yellow);
    styleCompactSlider(releaseSlider_, Theme::yellow);
    styleCompactSlider(outputSlider_, Theme::emerald, true);
    styleCompactSlider(timingSlider_, Theme::yellow, true);
    styleCompactSlider(bpmSlider_, Theme::yellow);
    styleCompactSlider(stereoOffsetSlider_, Theme::yellow, true);

    addAndMakeVisible(depthSlider_);
    addAndMakeVisible(attackSlider_);
    addAndMakeVisible(releaseSlider_);
    addAndMakeVisible(outputSlider_);
    addAndMakeVisible(timingSlider_);
    addAndMakeVisible(bpmSlider_);
    addAndMakeVisible(stereoOffsetSlider_);

    stereoModeCombo_.addItemList({ "Stereo Linked", "Dual L / R", "Mid / Side" }, 1);
    addAndMakeVisible(stereoModeCombo_);

    editChannelCombo_.addItem("Edit: L / Mid", 1);
    editChannelCombo_.addItem("Edit: R / Side", 2);
    editChannelCombo_.onChange = [this]
    {
        processor_.getUiPreferences().activeCurveChannel = (editChannelCombo_.getSelectedId() == 2) ? 1 : 0;
        if (onPrefsChanged) onPrefsChanged();
    };
    addAndMakeVisible(editChannelCombo_);

    // Editor & UI prefs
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
    showGridToggle_.onClick = [this]
    {
        processor_.getUiPreferences().showGrid = showGridToggle_.getToggleState();
        if (onPrefsChanged) onPrefsChanged();
    };
    snapXToggle_.onClick = [this]
    {
        processor_.getUiPreferences().snapX = snapXToggle_.getToggleState();
        if (onPrefsChanged) onPrefsChanged();
    };
    snapYToggle_.onClick = [this]
    {
        processor_.getUiPreferences().snapY = snapYToggle_.getToggleState();
        if (onPrefsChanged) onPrefsChanged();
    };
    addAndMakeVisible(showWaveToggle_);
    addAndMakeVisible(showGridToggle_);
    addAndMakeVisible(snapXToggle_);
    addAndMakeVisible(snapYToggle_);
    addAndMakeVisible(loopLinkToggle_);
    addAndMakeVisible(softClipToggle_);

    undoBtn_.onClick = [this] { if (onUndoRequested) onUndoRequested(); };
    redoBtn_.onClick = [this] { if (onRedoRequested) onRedoRequested(); };
    flipBtn_.onClick = [this]
    {
        const int ch = processor_.getUiPreferences().activeCurveChannel;
        auto c = processor_.getCurve(ch);
        c.flipVertical();
        processor_.setCurve(ch, c, true, true);
        if (onCurveTransform) onCurveTransform();
    };
    mirrorBtn_.onClick = [this]
    {
        const int ch = processor_.getUiPreferences().activeCurveChannel;
        auto c = processor_.getCurve(ch);
        c.mirrorHorizontal();
        processor_.setCurve(ch, c, true, true);
        if (onCurveTransform) onCurveTransform();
    };
    presetsBtn_.getProperties().set("accentColour", static_cast<int>(Theme::yellow.getARGB()));
    presetsBtn_.onClick = [this]
    {
        setVisible(false);
        if (onOpenPresetBrowser) onOpenPresetBrowser();
    };
    bypassBtn_.setClickingTogglesState(true);
    bypassBtn_.getProperties().set("accentColour", static_cast<int>(Theme::crimson.getARGB()));

    closeBtn_.getProperties().set("yellowPill", true);
    closeBtn_.setToggleState(true, juce::dontSendNotification);
    closeBtn_.onClick = [this] { setVisible(false); };

    addAndMakeVisible(undoBtn_);
    addAndMakeVisible(redoBtn_);
    addAndMakeVisible(flipBtn_);
    addAndMakeVisible(mirrorBtn_);
    addAndMakeVisible(presetsBtn_);
    addAndMakeVisible(bypassBtn_);
    addAndMakeVisible(closeBtn_);

    // Attachments
    scThreshAtt_     = std::make_unique<SliderAtt>(apvts, param::scThreshold, scThreshSlider_);
    scSensAtt_       = std::make_unique<SliderAtt>(apvts, param::scSensitivity, scSensSlider_);
    scHoldAtt_       = std::make_unique<SliderAtt>(apvts, param::scHold, scHoldSlider_);
    scRelAtt_        = std::make_unique<SliderAtt>(apvts, param::scRelease, scReleaseSlider_);
    depthAtt_        = std::make_unique<SliderAtt>(apvts, param::depth, depthSlider_);
    attackAtt_       = std::make_unique<SliderAtt>(apvts, param::attack, attackSlider_);
    releaseAtt_      = std::make_unique<SliderAtt>(apvts, param::release, releaseSlider_);
    outputAtt_       = std::make_unique<SliderAtt>(apvts, param::outputGain, outputSlider_);
    timingAtt_       = std::make_unique<SliderAtt>(apvts, param::timing, timingSlider_);
    bpmAtt_          = std::make_unique<SliderAtt>(apvts, param::bpm, bpmSlider_);
    stereoOffsetAtt_ = std::make_unique<SliderAtt>(apvts, param::stereoOffset, stereoOffsetSlider_);

    scFilterAtt_     = std::make_unique<ComboAtt>(apvts, param::scFilter, scFilterCombo_);
    syncModeAtt_     = std::make_unique<ComboAtt>(apvts, param::syncMode, syncModeCombo_);
    stereoModeAtt_   = std::make_unique<ComboAtt>(apvts, param::stereoMode, stereoModeCombo_);

    scFallbackAtt_   = std::make_unique<ButtonAtt>(apvts, param::scFallback, scFallbackToggle_);
    scOneShotAtt_    = std::make_unique<ButtonAtt>(apvts, param::scOneShot, scOneShotToggle_);
    scListenAtt_     = std::make_unique<ButtonAtt>(apvts, param::scListen, scListenToggle_);
    loopLinkAtt_     = std::make_unique<ButtonAtt>(apvts, param::loopLink, loopLinkToggle_);
    softClipAtt_     = std::make_unique<ButtonAtt>(apvts, param::softClip, softClipToggle_);
    bypassAtt_       = std::make_unique<ButtonAtt>(apvts, param::bypass, bypassBtn_);
}

void SettingsPanel::styleCompactSlider(juce::Slider& s, juce::Colour accent, bool bipolar)
{
    s.setSliderStyle(juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 72, 16);
    s.setColour(juce::Slider::textBoxTextColourId, accent.brighter(0.15f));
    s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.getProperties().set("accentColour", static_cast<int>(accent.getARGB()));
    if (bipolar)
        s.getProperties().set("bipolar", true);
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
    snapXToggle_.setToggleState(processor_.getUiPreferences().snapX, juce::dontSendNotification);
    snapYToggle_.setToggleState(processor_.getUiPreferences().snapY, juce::dontSendNotification);
    editChannelCombo_.setSelectedId(processor_.getUiPreferences().activeCurveChannel == 1 ? 2 : 1, juce::dontSendNotification);

    setVisible(true);
    toFront(true);
    resized();
}

void SettingsPanel::updateLiveTelemetry(float scPeak, float threshDb, float triggerFlash)
{
    if (isVisible())
        scMeter_.pushValues(scPeak, threshDb, triggerFlash);
}

void SettingsPanel::mouseDown(const juce::MouseEvent& e)
{
    if (!cardBounds_.contains(e.getPosition()))
        setVisible(false);
}

void SettingsPanel::paint(juce::Graphics& g)
{
    g.setColour(juce::Colour(0xB80A0B0D));
    g.fillRect(getLocalBounds());

    Theme::drawCard(g, cardBounds_.toFloat(), 10.0f, Theme::bgPanel, Theme::yellow.withAlpha(0.55f));

    // Header
    g.setFont(Theme::font(15.0f, true));
    g.setColour(Theme::textPrimary);
    g.drawFittedText("ADVANCED SETTINGS", cardBounds_.getX() + 20, cardBounds_.getY() + 12, 240, 22,
                     juce::Justification::centredLeft, 1);

    const auto statusLine = processor_.isSidechainBusEnabled()
        ? juce::String("AUX SC: ACTIVE")
        : juce::String("AUX SC: STANDBY");
    g.setFont(Theme::monoFont(9.5f, true));
    g.setColour(processor_.isSidechainBusEnabled() ? Theme::emerald : Theme::amber);
    g.drawFittedText(statusLine, cardBounds_.getRight() - 230, cardBounds_.getY() + 14, 130, 18,
                     juce::Justification::centredRight, 1);

    // Column dividers
    const int midX = cardBounds_.getCentreX();
    g.setColour(Theme::borderSubtle);
    g.drawVerticalLine(midX, static_cast<float>(cardBounds_.getY() + 44), static_cast<float>(cardBounds_.getBottom() - 96));

    // Section titles
    g.setFont(Theme::font(10.0f, true));
    g.setColour(Theme::yellow);
    g.drawFittedText("SIDECHAIN & TRIGGER", cardBounds_.getX() + 20, cardBounds_.getY() + 44, 220, 16,
                     juce::Justification::centredLeft, 1);
    g.drawFittedText("SHAPING & STEREO", midX + 16, cardBounds_.getY() + 44, 220, 16,
                     juce::Justification::centredLeft, 1);

    auto drawLbl = [&](const juce::Slider& s, const juce::String& name, int leftX)
    {
        g.setFont(Theme::font(10.0f, true));
        g.setColour(Theme::textSecondary);
        g.drawFittedText(name, leftX, s.getY(), 56, s.getHeight(), juce::Justification::centredLeft, 1);
    };

    const int leftLbl = cardBounds_.getX() + 20;
    const int rightLbl = midX + 16;
    drawLbl(scThreshSlider_, "Thresh", leftLbl);
    drawLbl(scSensSlider_, "Sens", leftLbl);
    drawLbl(scHoldSlider_, "Hold", leftLbl);
    drawLbl(scReleaseSlider_, "SC Rel", leftLbl);

    drawLbl(depthSlider_, "Depth", rightLbl);
    drawLbl(attackSlider_, "Attack", rightLbl);
    drawLbl(releaseSlider_, "Release", rightLbl);
    drawLbl(outputSlider_, "Output", rightLbl);
    drawLbl(timingSlider_, "Timing", rightLbl);
    drawLbl(bpmSlider_, "BPM", rightLbl);
    drawLbl(stereoOffsetSlider_, "Offset", rightLbl);

    // Footer separator
    g.setColour(Theme::borderSubtle);
    g.drawHorizontalLine(cardBounds_.getBottom() - 90,
                         static_cast<float>(cardBounds_.getX() + 18),
                         static_cast<float>(cardBounds_.getRight() - 18));

    g.setFont(Theme::font(9.5f, true));
    g.setColour(Theme::textMuted);
    g.drawFittedText("SCALE", cardBounds_.getX() + 20, scaleCombo_.getY(), 46, scaleCombo_.getHeight(),
                     juce::Justification::centredLeft, 1);
}

void SettingsPanel::resized()
{
    const int cw = std::min(620, getWidth() - 32);
    const int ch = std::min(430, getHeight() - 32);
    cardBounds_ = getLocalBounds().withSizeKeepingCentre(cw, ch);

    const int midX = cardBounds_.getCentreX();
    closeBtn_.setBounds(cardBounds_.getRight() - 88, cardBounds_.getY() + 11, 68, 24);

    // Left column: Sidechain & Trigger
    auto left = juce::Rectangle<int>(cardBounds_.getX() + 20, cardBounds_.getY() + 64,
                                     (midX - cardBounds_.getX()) - 36, ch - 166);
    scMeter_.setBounds(left.removeFromTop(18));
    left.removeFromTop(8);
    auto modeRow = left.removeFromTop(24);
    syncModeCombo_.setBounds(modeRow.removeFromLeft(modeRow.getWidth() / 2 - 3));
    modeRow.removeFromLeft(6);
    scFilterCombo_.setBounds(modeRow);
    left.removeFromTop(10);

    auto placeSlider = [](juce::Rectangle<int>& col, juce::Slider& s, int h = 21, int gap = 6)
    {
        s.setBounds(col.removeFromTop(h).withTrimmedLeft(54));
        col.removeFromTop(gap);
    };
    placeSlider(left, scThreshSlider_);
    placeSlider(left, scSensSlider_);
    placeSlider(left, scHoldSlider_);
    placeSlider(left, scReleaseSlider_);
    left.removeFromTop(4);

    auto togRow = left.removeFromTop(24);
    const int tw = togRow.getWidth() / 3;
    scFallbackToggle_.setBounds(togRow.removeFromLeft(tw + 4));
    scOneShotToggle_.setBounds(togRow.removeFromLeft(tw - 6));
    scListenToggle_.setBounds(togRow);

    // Right column: Shaping & Stereo
    auto right = juce::Rectangle<int>(midX + 16, cardBounds_.getY() + 64,
                                      (cardBounds_.getRight() - midX) - 36, ch - 166);
    placeSlider(right, depthSlider_, 20, 4);
    placeSlider(right, attackSlider_, 20, 4);
    placeSlider(right, releaseSlider_, 20, 4);
    placeSlider(right, outputSlider_, 20, 4);
    placeSlider(right, timingSlider_, 20, 4);
    placeSlider(right, bpmSlider_, 20, 6);

    auto stRow = right.removeFromTop(23);
    stereoModeCombo_.setBounds(stRow.removeFromLeft(stRow.getWidth() / 2 - 3));
    stRow.removeFromLeft(6);
    editChannelCombo_.setBounds(stRow);
    right.removeFromTop(5);
    placeSlider(right, stereoOffsetSlider_, 20, 0);

    // Bottom footer: UI Scale, Display toggles, Actions
    const int fy1 = cardBounds_.getBottom() - 80;
    const int fy2 = cardBounds_.getBottom() - 42;

    scaleCombo_.setBounds(cardBounds_.getX() + 66, fy1, 120, 24);
    showWaveToggle_.setBounds(cardBounds_.getX() + 196, fy1, 88, 24);
    showGridToggle_.setBounds(cardBounds_.getX() + 286, fy1, 66, 24);
    snapXToggle_.setBounds(cardBounds_.getX() + 354, fy1, 74, 24);
    snapYToggle_.setBounds(cardBounds_.getX() + 430, fy1, 74, 24);
    loopLinkToggle_.setBounds(cardBounds_.getX() + 506, fy1, 92, 24);

    softClipToggle_.setBounds(cardBounds_.getX() + 20, fy2, 86, 24);
    undoBtn_.setBounds(cardBounds_.getX() + 114, fy2, 54, 24);
    redoBtn_.setBounds(cardBounds_.getX() + 172, fy2, 54, 24);
    flipBtn_.setBounds(cardBounds_.getX() + 234, fy2, 54, 24);
    mirrorBtn_.setBounds(cardBounds_.getX() + 292, fy2, 66, 24);
    bypassBtn_.setBounds(cardBounds_.getX() + 368, fy2, 68, 24);
    presetsBtn_.setBounds(cardBounds_.getRight() - 150, fy2, 130, 24);
}

} // namespace pulsearc::ui
