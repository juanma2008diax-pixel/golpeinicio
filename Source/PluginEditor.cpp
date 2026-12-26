#include "PluginEditor.h"

#include <algorithm>

namespace pulsearc
{

PulseArcAudioProcessorEditor::PulseArcAudioProcessorEditor(PulseArcAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processor_(p),
      sidePresetList_(p),
      presetBrowser_(p),
      settingsPanel_(p)
{
    setLookAndFeel(&lnf_);
    setResizable(true, true);
    setResizeLimits(960, 600, 1680, 1020);
    setWantsKeyboardFocus(true);

    // Top bar controls
    auto styleAccentBtn = [](juce::TextButton& b, juce::Colour accent, bool pill = false)
    {
        b.getProperties().set("accentColour", static_cast<int>(accent.getARGB()));
        if (pill) b.getProperties().set("pill", true);
    };

    styleAccentBtn(prevPresetBtn_, ui::Theme::cyan);
    prevPresetBtn_.onClick = [this]
    {
        const int n = processor_.getPresetManager().getNumPresets();
        const int next = (processor_.getCurrentPresetIndex() - 1 + n) % std::max(1, n);
        processor_.applyPreset(next, true);
        refreshFromProcessor();
    };
    addAndMakeVisible(prevPresetBtn_);

    styleAccentBtn(presetNameBtn_, ui::Theme::cyan);
    presetNameBtn_.onClick = [this] { presetBrowser_.open(false); };
    addAndMakeVisible(presetNameBtn_);

    styleAccentBtn(nextPresetBtn_, ui::Theme::cyan);
    nextPresetBtn_.onClick = [this]
    {
        const int n = processor_.getPresetManager().getNumPresets();
        const int next = (processor_.getCurrentPresetIndex() + 1) % std::max(1, n);
        processor_.applyPreset(next, true);
        refreshFromProcessor();
    };
    addAndMakeVisible(nextPresetBtn_);

    styleAccentBtn(savePresetBtn_, ui::Theme::purpleBright);
    savePresetBtn_.onClick = [this] { presetBrowser_.open(true); };
    addAndMakeVisible(savePresetBtn_);

    undoBtn_.onClick = [this] { processor_.performUndo(); refreshFromProcessor(); };
    redoBtn_.onClick = [this] { processor_.performRedo(); refreshFromProcessor(); };
    addAndMakeVisible(undoBtn_);
    addAndMakeVisible(redoBtn_);

    bypassBtn_.setClickingTogglesState(true);
    styleAccentBtn(bypassBtn_, ui::Theme::crimson, true);
    addAndMakeVisible(bypassBtn_);

    styleAccentBtn(settingsBtn_, ui::Theme::cyan);
    settingsBtn_.onClick = [this] { settingsPanel_.open(); };
    addAndMakeVisible(settingsBtn_);

    // Curve toolbar controls
    styleAccentBtn(chanABtn_, ui::Theme::cyan);
    styleAccentBtn(chanBBtn_, ui::Theme::purpleBright);
    chanABtn_.onClick = [this]
    {
        processor_.getUiPreferences().activeCurveChannel = 0;
        syncCurvesToEditor();
        updateModeButtonStates();
    };
    chanBBtn_.onClick = [this]
    {
        processor_.getUiPreferences().activeCurveChannel = 1;
        syncCurvesToEditor();
        updateModeButtonStates();
    };
    addAndMakeVisible(chanABtn_);
    addAndMakeVisible(chanBBtn_);

    drawBtn_.setClickingTogglesState(true);
    styleAccentBtn(drawBtn_, ui::Theme::purpleBright);
    drawBtn_.onClick = [this] { curveEditor_.setDrawMode(drawBtn_.getToggleState()); };
    addAndMakeVisible(drawBtn_);

    snapXBtn_.setClickingTogglesState(true);
    snapXBtn_.setToggleState(processor_.getUiPreferences().snapX, juce::dontSendNotification);
    styleAccentBtn(snapXBtn_, ui::Theme::cyan);
    snapXBtn_.onClick = [this]
    {
        processor_.getUiPreferences().snapX = snapXBtn_.getToggleState();
        curveEditor_.setSnapX(snapXBtn_.getToggleState());
    };
    addAndMakeVisible(snapXBtn_);

    snapYBtn_.setClickingTogglesState(true);
    snapYBtn_.setToggleState(processor_.getUiPreferences().snapY, juce::dontSendNotification);
    styleAccentBtn(snapYBtn_, ui::Theme::cyan);
    snapYBtn_.onClick = [this]
    {
        processor_.getUiPreferences().snapY = snapYBtn_.getToggleState();
        curveEditor_.setSnapY(snapYBtn_.getToggleState());
    };
    addAndMakeVisible(snapYBtn_);

    loopLinkBtn_.setClickingTogglesState(true);
    styleAccentBtn(loopLinkBtn_, ui::Theme::cyan);
    loopLinkBtn_.onClick = [this] { curveEditor_.setLoopLink(loopLinkBtn_.getToggleState()); };
    addAndMakeVisible(loopLinkBtn_);

    gridCombo_.addItem("1/4", 4);
    gridCombo_.addItem("1/8", 8);
    gridCombo_.addItem("1/16", 16);
    gridCombo_.addItem("1/32", 32);
    gridCombo_.setSelectedId(processor_.getUiPreferences().gridSubdiv, juce::dontSendNotification);
    gridCombo_.onChange = [this]
    {
        const int subdiv = std::max(4, gridCombo_.getSelectedId());
        processor_.getUiPreferences().gridSubdiv = subdiv;
        curveEditor_.setGridSubdivisions(subdiv);
    };
    addAndMakeVisible(gridCombo_);

    styleAccentBtn(segSmoothBtn_, ui::Theme::cyan);
    styleAccentBtn(segLinearBtn_, ui::Theme::cyan);
    styleAccentBtn(segHoldBtn_, ui::Theme::cyan);
    segSmoothBtn_.onClick = [this] { curveEditor_.setSelectedSegmentMode(dsp::SegmentMode::Smooth); updateModeButtonStates(); };
    segLinearBtn_.onClick = [this] { curveEditor_.setSelectedSegmentMode(dsp::SegmentMode::Linear); updateModeButtonStates(); };
    segHoldBtn_.onClick   = [this] { curveEditor_.setSelectedSegmentMode(dsp::SegmentMode::Hold);   updateModeButtonStates(); };
    addAndMakeVisible(segSmoothBtn_);
    addAndMakeVisible(segLinearBtn_);
    addAndMakeVisible(segHoldBtn_);

    flipBtn_.onClick = [this]
    {
        const int ch = processor_.getUiPreferences().activeCurveChannel;
        auto c = processor_.getCurve(ch);
        c.flipVertical();
        processor_.setCurve(ch, c, true, true);
        syncCurvesToEditor();
    };
    mirrorBtn_.onClick = [this]
    {
        const int ch = processor_.getUiPreferences().activeCurveChannel;
        auto c = processor_.getCurve(ch);
        c.mirrorHorizontal();
        processor_.setCurve(ch, c, true, true);
        syncCurvesToEditor();
    };
    styleAccentBtn(copyLRBtn_, ui::Theme::purpleBright);
    copyLRBtn_.onClick = [this]
    {
        processor_.copyCurveAToB();
        syncCurvesToEditor();
    };
    resetFlatBtn_.onClick = [this]
    {
        const int ch = processor_.getUiPreferences().activeCurveChannel;
        dsp::CurveData flat;
        flat.resetFlatUnity();
        processor_.setCurve(ch, flat, true, true);
        syncCurvesToEditor();
    };
    addAndMakeVisible(flipBtn_);
    addAndMakeVisible(mirrorBtn_);
    addAndMakeVisible(copyLRBtn_);
    addAndMakeVisible(resetFlatBtn_);

    // CurveEditor callbacks
    curveEditor_.setSnapX(processor_.getUiPreferences().snapX);
    curveEditor_.setSnapY(processor_.getUiPreferences().snapY);
    curveEditor_.setShowGrid(processor_.getUiPreferences().showGrid);
    curveEditor_.setShowWaveform(processor_.getUiPreferences().showWaveform);
    curveEditor_.setGridSubdivisions(processor_.getUiPreferences().gridSubdiv);

    curveEditor_.onCurveChangedLive = [this](const dsp::CurveData& c)
    {
        processor_.setCurve(processor_.getUiPreferences().activeCurveChannel, c, false, true);
        updatePresetHeader();
    };
    curveEditor_.onCurveCommitted = [this](const dsp::CurveData& c)
    {
        processor_.setCurve(processor_.getUiPreferences().activeCurveChannel, c, true, true);
        updatePresetHeader();
        updateModeButtonStates();
    };
    curveEditor_.onUndoRequested = [this] { processor_.performUndo(); refreshFromProcessor(); };
    curveEditor_.onRedoRequested = [this] { processor_.performRedo(); refreshFromProcessor(); };
    addAndMakeVisible(curveEditor_);

    // Side panel presets
    sidePresetList_.onPresetSelected = [this](int idx)
    {
        processor_.applyPreset(idx, true);
        refreshFromProcessor();
    };
    addAndMakeVisible(sidePresetList_);

    // Trigger & Sidechain panel
    addAndMakeVisible(scMeter_);

    syncModeCombo_.addItemList({ "Host Sync", "Free Run", "Audio Trigger" }, 1);
    addAndMakeVisible(syncModeCombo_);

    configureSlider(scThreshSlider_, ui::Theme::amber);
    configureSlider(scSensSlider_, ui::Theme::purpleBright);
    configureSlider(scHoldSlider_, ui::Theme::purpleBright);
    configureSlider(scReleaseSlider_, ui::Theme::purpleBright);
    addAndMakeVisible(scThreshSlider_);
    addAndMakeVisible(scSensSlider_);
    addAndMakeVisible(scHoldSlider_);
    addAndMakeVisible(scReleaseSlider_);

    scFilterCombo_.addItemList({ "Full Band", "Low Kick (<190Hz)", "High Snap" }, 1);
    addAndMakeVisible(scFilterCombo_);

    scFallbackToggle_.getProperties().set("accentColour", static_cast<int>(ui::Theme::emerald.getARGB()));
    scOneShotToggle_.getProperties().set("accentColour", static_cast<int>(ui::Theme::cyan.getARGB()));
    scListenToggle_.getProperties().set("accentColour", static_cast<int>(ui::Theme::amber.getARGB()));
    addAndMakeVisible(scFallbackToggle_);
    addAndMakeVisible(scOneShotToggle_);
    addAndMakeVisible(scListenToggle_);

    // Stereo panel
    stereoModeCombo_.addItemList({ "Stereo Linked", "Dual L / R", "Mid / Side" }, 1);
    stereoModeCombo_.onChange = [this] { updateModeButtonStates(); syncCurvesToEditor(); };
    addAndMakeVisible(stereoModeCombo_);

    configureSlider(stereoOffsetSlider_, ui::Theme::cyan, true);
    addAndMakeVisible(stereoOffsetSlider_);

    // Bottom bar controls
    bpmSlider_.setSliderStyle(juce::Slider::LinearBarVertical);
    bpmSlider_.setTextBoxStyle(juce::Slider::TextBoxAbove, false, 78, 24);
    bpmSlider_.setColour(juce::Slider::trackColourId, juce::Colours::transparentBlack);
    bpmSlider_.setColour(juce::Slider::thumbColourId, juce::Colours::transparentBlack);
    bpmSlider_.setColour(juce::Slider::backgroundColourId, ui::Theme::bgOuter);
    bpmSlider_.setColour(juce::Slider::textBoxTextColourId, ui::Theme::cyan.brighter(0.25f));
    bpmSlider_.setColour(juce::Slider::textBoxBackgroundColourId, ui::Theme::bgOuter);
    bpmSlider_.setColour(juce::Slider::textBoxOutlineColourId, ui::Theme::borderSubtle);
    bpmSlider_.setDoubleClickReturnValue(true, 128.0);
    addAndMakeVisible(bpmSlider_);

    for (size_t i = 0; i < kDivisions.size(); ++i)
        divisionCombo_.addItem(kDivisions[i].label, static_cast<int>(i) + 1);
    addAndMakeVisible(divisionCombo_);

    styleAccentBtn(retriggerBtn_, ui::Theme::emerald, true);
    retriggerBtn_.onClick = [this] { processor_.triggerManualRetrigger(); };
    addAndMakeVisible(retriggerBtn_);

    timingKnob_.getSlider().getProperties().set("bipolar", true);
    timingKnob_.getSlider().setDoubleClickReturnValue(true, 0.0);
    timingKnob_.setValueFormatter([](double v)
    {
        const int pct = juce::roundToInt(v * 100.0);
        return (pct > 0 ? "+" : "") + juce::String(pct) + "%";
    });
    mixKnob_.setValueFormatter([](double v) { return juce::String(juce::roundToInt(v * 100.0)) + "%"; });
    depthKnob_.setValueFormatter([](double v) { return juce::String(juce::roundToInt(v * 100.0)) + "%"; });
    attackKnob_.setValueFormatter([](double v)
    {
        return (v < 10.0 ? juce::String(v, 1) : juce::String(juce::roundToInt(v))) + " ms";
    });
    releaseKnob_.setValueFormatter([](double v)
    {
        return (v < 10.0 ? juce::String(v, 1) : juce::String(juce::roundToInt(v))) + " ms";
    });
    outputKnob_.getSlider().getProperties().set("bipolar", true);
    outputKnob_.getSlider().setDoubleClickReturnValue(true, 0.0);
    outputKnob_.setValueFormatter([](double v)
    {
        return (v > 0.05 ? "+" : "") + juce::String(v, 1) + " dB";
    });

    addAndMakeVisible(timingKnob_);
    addAndMakeVisible(mixKnob_);
    addAndMakeVisible(depthKnob_);
    addAndMakeVisible(attackKnob_);
    addAndMakeVisible(releaseKnob_);
    addAndMakeVisible(outputKnob_);
    addAndMakeVisible(meters_);

    // APVTS attachments
    auto& apvts = processor_.getAPVTS();
    mixAtt_          = std::make_unique<SliderAtt>(apvts, param::mix, mixKnob_.getSlider());
    depthAtt_        = std::make_unique<SliderAtt>(apvts, param::depth, depthKnob_.getSlider());
    attackAtt_       = std::make_unique<SliderAtt>(apvts, param::attack, attackKnob_.getSlider());
    releaseAtt_      = std::make_unique<SliderAtt>(apvts, param::release, releaseKnob_.getSlider());
    outputAtt_       = std::make_unique<SliderAtt>(apvts, param::outputGain, outputKnob_.getSlider());
    timingAtt_       = std::make_unique<SliderAtt>(apvts, param::timing, timingKnob_.getSlider());
    bpmAtt_          = std::make_unique<SliderAtt>(apvts, param::bpm, bpmSlider_);
    scThreshAtt_     = std::make_unique<SliderAtt>(apvts, param::scThreshold, scThreshSlider_);
    scSensAtt_       = std::make_unique<SliderAtt>(apvts, param::scSensitivity, scSensSlider_);
    scHoldAtt_       = std::make_unique<SliderAtt>(apvts, param::scHold, scHoldSlider_);
    scRelAtt_        = std::make_unique<SliderAtt>(apvts, param::scRelease, scReleaseSlider_);
    stereoOffsetAtt_ = std::make_unique<SliderAtt>(apvts, param::stereoOffset, stereoOffsetSlider_);

    syncModeAtt_     = std::make_unique<ComboAtt>(apvts, param::syncMode, syncModeCombo_);
    divisionAtt_     = std::make_unique<ComboAtt>(apvts, param::division, divisionCombo_);
    scFilterAtt_     = std::make_unique<ComboAtt>(apvts, param::scFilter, scFilterCombo_);
    stereoModeAtt_   = std::make_unique<ComboAtt>(apvts, param::stereoMode, stereoModeCombo_);

    scFallbackAtt_   = std::make_unique<ButtonAtt>(apvts, param::scFallback, scFallbackToggle_);
    scOneShotAtt_    = std::make_unique<ButtonAtt>(apvts, param::scOneShot, scOneShotToggle_);
    scListenAtt_     = std::make_unique<ButtonAtt>(apvts, param::scListen, scListenToggle_);
    loopLinkAtt_     = std::make_unique<ButtonAtt>(apvts, param::loopLink, loopLinkBtn_);
    bypassAtt_       = std::make_unique<ButtonAtt>(apvts, param::bypass, bypassBtn_);

    // Overlays
    presetBrowser_.onPresetChanged = [this] { refreshFromProcessor(); };
    addChildComponent(presetBrowser_);

    settingsPanel_.onScaleChanged = [this](float scale) { applyUiScale(scale); };
    settingsPanel_.onPrefsChanged = [this]
    {
        curveEditor_.setShowWaveform(processor_.getUiPreferences().showWaveform);
        curveEditor_.setShowGrid(processor_.getUiPreferences().showGrid);
    };
    addChildComponent(settingsPanel_);

    // Initialize dimensions & state
    const float initialScale = processor_.getUiPreferences().uiScale;
    setSize(juce::roundToInt(1120.0f * initialScale), juce::roundToInt(680.0f * initialScale));

    refreshFromProcessor();
    startTimerHz(60);
}

PulseArcAudioProcessorEditor::~PulseArcAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void PulseArcAudioProcessorEditor::configureSlider(juce::Slider& s, juce::Colour accent, bool bipolar)
{
    s.setSliderStyle(juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 16);
    s.setColour(juce::Slider::textBoxTextColourId, accent.brighter(0.25f));
    s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.getProperties().set("accentColour", static_cast<int>(accent.getARGB()));
    if (bipolar)
        s.getProperties().set("bipolar", true);
}

void PulseArcAudioProcessorEditor::applyUiScale(float scale)
{
    scale = std::clamp(scale, 0.75f, 1.5f);
    setSize(juce::roundToInt(1120.0f * scale), juce::roundToInt(680.0f * scale));
}

void PulseArcAudioProcessorEditor::syncCurvesToEditor()
{
    const auto& apvts = processor_.getAPVTS();
    const int sMode = static_cast<int>(apvts.getRawParameterValue(param::stereoMode)->load());
    const bool dualMode = (sMode != static_cast<int>(StereoMode::Linked));
    int activeCh = processor_.getUiPreferences().activeCurveChannel;
    if (!dualMode)
        activeCh = 0;

    curveEditor_.setActiveChannel(activeCh);
    curveEditor_.setCurveData(processor_.getCurve(activeCh),
                              processor_.getCurve(activeCh == 0 ? 1 : 0),
                              dualMode);
}

void PulseArcAudioProcessorEditor::updateModeButtonStates()
{
    const auto& apvts = processor_.getAPVTS();
    const int sMode = static_cast<int>(apvts.getRawParameterValue(param::stereoMode)->load());
    const bool dualMode = (sMode != static_cast<int>(StereoMode::Linked));
    const int activeCh = dualMode ? processor_.getUiPreferences().activeCurveChannel : 0;

    chanABtn_.setButtonText(sMode == static_cast<int>(StereoMode::MidSide) ? "MID" : (dualMode ? "LEFT" : "L / R"));
    chanBBtn_.setButtonText(sMode == static_cast<int>(StereoMode::MidSide) ? "SIDE" : "RIGHT");
    chanABtn_.setToggleState(activeCh == 0, juce::dontSendNotification);
    chanBBtn_.setToggleState(activeCh == 1, juce::dontSendNotification);
    chanBBtn_.setEnabled(dualMode);
    copyLRBtn_.setEnabled(dualMode);
    stereoOffsetSlider_.setEnabled(dualMode);

    const auto segMode = curveEditor_.getSelectedSegmentMode();
    segSmoothBtn_.setToggleState(segMode == dsp::SegmentMode::Smooth, juce::dontSendNotification);
    segLinearBtn_.setToggleState(segMode == dsp::SegmentMode::Linear, juce::dontSendNotification);
    segHoldBtn_.setToggleState(segMode == dsp::SegmentMode::Hold, juce::dontSendNotification);

    undoBtn_.setEnabled(processor_.canUndo());
    redoBtn_.setEnabled(processor_.canRedo());
}

void PulseArcAudioProcessorEditor::updatePresetHeader()
{
    const juce::String name = processor_.getCurrentPresetName() + (processor_.isPresetModified() ? " *" : "");
    presetNameBtn_.setButtonText(name);
}

void PulseArcAudioProcessorEditor::refreshFromProcessor()
{
    lastUiRev_ = processor_.getUiSyncRevision();
    syncCurvesToEditor();
    updateModeButtonStates();
    updatePresetHeader();
    sidePresetList_.refresh();

    auto& shaper = processor_.getVolumeShaper();
    const auto& apvts = processor_.getAPVTS();
    const float depth  = apvts.getRawParameterValue(param::depth)->load();
    const float mix    = apvts.getRawParameterValue(param::mix)->load();
    const float timing = apvts.getRawParameterValue(param::timing)->load();
    const int divIdx   = static_cast<int>(apvts.getRawParameterValue(param::division)->load());
    const float thresh = apvts.getRawParameterValue(param::scThreshold)->load();

    curveEditor_.setLoopLink(apvts.getRawParameterValue(param::loopLink)->load() > 0.5f);
    shaper.getScope().snapshot(scopeDry_, scopeWet_, scopeGain_);
    curveEditor_.setWaveformData(scopeDry_, scopeWet_);
    curveEditor_.setPlaybackState(shaper.getCurrentPhase(), depth, mix, timing, divIdx);

    auto& m = shaper.getMeters();
    meters_.pushLevels(m.consumeInL(), m.consumeInR(), m.consumeOutL(), m.consumeOutR(), m.consumeMinGain());
    scMeter_.pushValues(m.consumeSc(), thresh, m.consumeTriggerFlash());

    lastDisplayBpm_ = shaper.getEffectiveBpm();
    lastHostLocked_ = shaper.isHostSyncLocked();
    lastExtActive_  = shaper.isUsingExternalTrigger();
    repaint();
}

void PulseArcAudioProcessorEditor::timerCallback()
{
    if (processor_.getUiSyncRevision() != lastUiRev_)
    {
        lastUiRev_ = processor_.getUiSyncRevision();
        syncCurvesToEditor();
        updateModeButtonStates();
        updatePresetHeader();
        sidePresetList_.refresh();
    }

    auto& shaper = processor_.getVolumeShaper();
    const auto& apvts = processor_.getAPVTS();
    const float depth  = apvts.getRawParameterValue(param::depth)->load();
    const float mix    = apvts.getRawParameterValue(param::mix)->load();
    const float timing = apvts.getRawParameterValue(param::timing)->load();
    const int divIdx   = static_cast<int>(apvts.getRawParameterValue(param::division)->load());
    const float thresh = apvts.getRawParameterValue(param::scThreshold)->load();

    shaper.getScope().snapshot(scopeDry_, scopeWet_, scopeGain_);
    curveEditor_.setWaveformData(scopeDry_, scopeWet_);
    curveEditor_.setPlaybackState(shaper.getCurrentPhase(), depth, mix, timing, divIdx);

    auto& m = shaper.getMeters();
    meters_.pushLevels(m.consumeInL(), m.consumeInR(), m.consumeOutL(), m.consumeOutR(), m.consumeMinGain());
    scMeter_.pushValues(m.consumeSc(), thresh, m.consumeTriggerFlash());

    lastDisplayBpm_ = shaper.getEffectiveBpm();
    lastHostLocked_ = shaper.isHostSyncLocked();
    lastExtActive_  = shaper.isUsingExternalTrigger();

    repaint(syncCardBounds_);
}

bool PulseArcAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    if (key.getModifiers().isCommandDown())
    {
        if (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z')
        {
            if (key.getModifiers().isShiftDown()) processor_.performRedo();
            else processor_.performUndo();
            refreshFromProcessor();
            return true;
        }
        if (key.getKeyCode() == 'Y' || key.getKeyCode() == 'y')
        {
            processor_.performRedo();
            refreshFromProcessor();
            return true;
        }
    }
    return false;
}

void PulseArcAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Main outer studio backdrop
    juce::ColourGradient bg(juce::Colour(0xFF131620), 0.0f, 0.0f,
                            ui::Theme::bgOuter, static_cast<float>(getWidth()), static_cast<float>(getHeight()), false);
    g.setGradientFill(bg);
    g.fillAll();

    // Subtle top accent hairline
    juce::ColourGradient topLine(ui::Theme::purple.withAlpha(0.75f), 0.0f, 0.0f,
                                 ui::Theme::cyan.withAlpha(0.95f), static_cast<float>(getWidth()), 0.0f, false);
    g.setGradientFill(topLine);
    g.fillRect(0, 0, getWidth(), 2);

    // Top bar card
    ui::Theme::drawCard(g, topBarBounds_.toFloat(), 0.0f, ui::Theme::bgPanel, ui::Theme::borderSubtle);

    // Original PulseArc Logo + Wordmark
    const juce::Rectangle<float> logoRect(static_cast<float>(topBarBounds_.getX() + 14),
                                          static_cast<float>(topBarBounds_.getY() + 10), 34.0f, 34.0f);
    ui::Theme::drawLogo(g, logoRect);

    const auto titleFont = ui::Theme::font(17.5f, true);
    g.setFont(titleFont);
    const float pulseW = juce::GlyphArrangement::getStringWidth(titleFont, "PULSE");
    g.setColour(ui::Theme::textPrimary);
    g.drawText("PULSE", topBarBounds_.getX() + 56, topBarBounds_.getY() + 8,
               juce::roundToInt(pulseW) + 2, 22, juce::Justification::centredLeft, false);
    g.setColour(ui::Theme::cyan);
    g.drawText("ARC", topBarBounds_.getX() + 56 + juce::roundToInt(pulseW) + 1, topBarBounds_.getY() + 8,
               56, 22, juce::Justification::centredLeft, false);

    g.setFont(ui::Theme::monoFont(8.2f, true));
    g.setColour(ui::Theme::textMuted);
    g.drawFittedText("RHYTHMIC VOLUME SHAPER  |  AETHERDSP",
                     topBarBounds_.getX() + 56, topBarBounds_.getY() + 29, 200, 14,
                     juce::Justification::centredLeft, 1);

    // Curve toolbar background
    ui::Theme::drawCard(g, toolbarBounds_.toFloat(), 6.0f, ui::Theme::bgPanel, ui::Theme::borderSubtle);

    // Side Panel Cards
    ui::Theme::drawCard(g, sidePresetsCard_.toFloat(), 8.0f, ui::Theme::bgPanel, ui::Theme::borderSubtle);
    g.setFont(ui::Theme::font(10.0f, true));
    g.setColour(ui::Theme::cyan);
    g.drawFittedText("CURVE PRESETS", sidePresetsCard_.getX() + 12, sidePresetsCard_.getY() + 7, 140, 16,
                     juce::Justification::centredLeft, 1);
    g.setFont(ui::Theme::monoFont(9.0f, false));
    g.setColour(ui::Theme::textMuted);
    g.drawFittedText(juce::String(processor_.getPresetManager().getNumPresets()) + " TOTAL",
                     sidePresetsCard_.getRight() - 78, sidePresetsCard_.getY() + 7, 68, 16,
                     juce::Justification::centredRight, 1);

    ui::Theme::drawCard(g, sideTriggerCard_.toFloat(), 8.0f, ui::Theme::bgPanel, ui::Theme::borderSubtle);
    g.setFont(ui::Theme::font(10.0f, true));
    g.setColour(ui::Theme::purpleBright);
    g.drawFittedText("TRIGGER & SIDECHAIN", sideTriggerCard_.getX() + 12, sideTriggerCard_.getY() + 7, 150, 16,
                     juce::Justification::centredLeft, 1);

    // Tiny status badge on Trigger card
    const juce::String trigBadge = lastExtActive_ ? "EXT SC" : (processor_.isSidechainBusEnabled() ? "SC READY" : "INTERNAL");
    const juce::Colour trigCol   = lastExtActive_ ? ui::Theme::emerald : (processor_.isSidechainBusEnabled() ? ui::Theme::cyan : ui::Theme::textMuted);
    g.setFont(ui::Theme::monoFont(8.5f, true));
    g.setColour(trigCol);
    g.drawFittedText(trigBadge, sideTriggerCard_.getRight() - 76, sideTriggerCard_.getY() + 7, 66, 16,
                     juce::Justification::centredRight, 1);

    // Sidechain slider labels
    auto drawMiniLbl = [&](const juce::Slider& s, const juce::String& txt)
    {
        g.setFont(ui::Theme::font(9.5f, true));
        g.setColour(ui::Theme::textSecondary);
        g.drawFittedText(txt, sideTriggerCard_.getX() + 10, s.getY(), 56, s.getHeight(),
                         juce::Justification::centredLeft, 1);
    };
    drawMiniLbl(scThreshSlider_, "Thresh");
    drawMiniLbl(scSensSlider_, "Sens");
    drawMiniLbl(scHoldSlider_, "Hold");
    drawMiniLbl(scReleaseSlider_, "Release");

    ui::Theme::drawCard(g, sideStereoCard_.toFloat(), 8.0f, ui::Theme::bgPanel, ui::Theme::borderSubtle);
    g.setFont(ui::Theme::font(10.0f, true));
    g.setColour(ui::Theme::cyan);
    g.drawFittedText("STEREO ROUTING", sideStereoCard_.getX() + 12, sideStereoCard_.getY() + 6, 130, 16,
                     juce::Justification::centredLeft, 1);
    g.setFont(ui::Theme::font(9.5f, true));
    g.setColour(ui::Theme::textSecondary);
    g.drawFittedText("Offset", sideStereoCard_.getX() + 10, stereoOffsetSlider_.getY(), 50, stereoOffsetSlider_.getHeight(),
                     juce::Justification::centredLeft, 1);

    // Bottom bar container
    ui::Theme::drawCard(g, bottomBarBounds_.toFloat(), 8.0f, ui::Theme::bgPanel, ui::Theme::borderSubtle);
    ui::Theme::drawCard(g, syncCardBounds_.toFloat(), 6.0f, ui::Theme::bgControl, ui::Theme::borderSubtle);

    // Live BPM status badge in sync card
    const juce::String syncText = lastHostLocked_ ? "HOST SYNC" : (lastExtActive_ ? "EXT TRIG" : "FREE RUN");
    const juce::Colour syncCol  = lastHostLocked_ ? ui::Theme::emerald : (lastExtActive_ ? ui::Theme::purpleBright : ui::Theme::amber);
    g.setColour(syncCol);
    g.fillEllipse(static_cast<float>(syncCardBounds_.getX() + 10),
                  static_cast<float>(syncCardBounds_.getY() + 11), 6.0f, 6.0f);
    g.setFont(ui::Theme::monoFont(8.5f, true));
    g.drawFittedText(syncText + "  " + juce::String(lastDisplayBpm_, 1),
                     syncCardBounds_.getX() + 20, syncCardBounds_.getY() + 6, 118, 16,
                     juce::Justification::centredLeft, 1);

    g.setFont(ui::Theme::font(9.0f, true));
    g.setColour(ui::Theme::textMuted);
    g.drawFittedText("BPM", syncCardBounds_.getX() + 10, bpmSlider_.getY() - 12, 68, 12,
                     juce::Justification::centred, 1);
    g.drawFittedText("DIVISION", divisionCombo_.getX(), divisionCombo_.getY() - 12, divisionCombo_.getWidth(), 12,
                     juce::Justification::centred, 1);
}

void PulseArcAudioProcessorEditor::resized()
{
    const int W = getWidth();
    const int H = getHeight();
    const int pad = 10;

    // 1. Top bar
    topBarBounds_ = { 0, 2, W, 52 };
    const int tbY = topBarBounds_.getY() + 12;
    const int tbH = 28;

    settingsBtn_.setBounds(W - 86, tbY, 74, tbH);
    bypassBtn_.setBounds(W - 160, tbY, 68, tbH);
    redoBtn_.setBounds(W - 218, tbY, 50, tbH);
    undoBtn_.setBounds(W - 274, tbY, 50, tbH);

    const int presetClusterW = std::clamp(W - 560, 240, 390);
    const int presetClusterX = (W - presetClusterW) / 2 + 12;
    prevPresetBtn_.setBounds(presetClusterX, tbY, 26, tbH);
    savePresetBtn_.setBounds(presetClusterX + presetClusterW - 54, tbY, 54, tbH);
    nextPresetBtn_.setBounds(savePresetBtn_.getX() - 30, tbY, 26, tbH);
    presetNameBtn_.setBounds(prevPresetBtn_.getRight() + 4, tbY,
                             std::max(80, nextPresetBtn_.getX() - prevPresetBtn_.getRight() - 8), tbH);

    // 2. Bottom control strip
    const int bottomH = 116;
    bottomBarBounds_ = { pad, H - bottomH - pad, W - pad * 2, bottomH };

    const int meterW = 92;
    meters_.setBounds(bottomBarBounds_.getRight() - meterW - 10, bottomBarBounds_.getY() + 8,
                      meterW, bottomH - 16);

    const int syncW = std::min(300, std::max(252, W / 4));
    syncCardBounds_ = { bottomBarBounds_.getX() + 10, bottomBarBounds_.getY() + 10, syncW, bottomH - 20 };

    bpmSlider_.setBounds(syncCardBounds_.getX() + 10, syncCardBounds_.getY() + 36, 80, 24);
    divisionCombo_.setBounds(syncCardBounds_.getX() + 96, syncCardBounds_.getY() + 36, 68, 24);
    retriggerBtn_.setBounds(syncCardBounds_.getX() + 10, syncCardBounds_.getBottom() - 28, 154, 22);
    timingKnob_.setBounds(syncCardBounds_.getRight() - 82, syncCardBounds_.getY() + 8, 74, syncCardBounds_.getHeight() - 14);

    // 5 hero knobs centered cleanly between sync card and meters
    const int knobAreaX = syncCardBounds_.getRight() + 14;
    const int knobAreaW = meters_.getX() - 14 - knobAreaX;
    const int slotW = knobAreaW / 5;
    const int knobH = bottomH - 14;
    const int knobY = bottomBarBounds_.getY() + 7;

    mixKnob_.setBounds(knobAreaX + slotW * 0, knobY, slotW, knobH);
    depthKnob_.setBounds(knobAreaX + slotW * 1, knobY, slotW, knobH);
    attackKnob_.setBounds(knobAreaX + slotW * 2, knobY, slotW, knobH);
    releaseKnob_.setBounds(knobAreaX + slotW * 3, knobY, slotW, knobH);
    outputKnob_.setBounds(knobAreaX + slotW * 4, knobY, slotW, knobH);

    // 3. Main Workspace (Center Curve + Right Side Panel)
    const int bodyY = topBarBounds_.getBottom() + pad;
    const int bodyH = bottomBarBounds_.getY() - pad - bodyY;
    const int sideW = std::clamp(W / 4, 266, 300);
    const int sideX = W - pad - sideW;

    // Right side panel cards (compact Trigger/Stereo so 5 presets show cleanly)
    const int stereoH = 82;
    const int triggerH = 208;
    const int presetsH = std::max(130, bodyH - stereoH - triggerH - 16);

    sidePresetsCard_ = { sideX, bodyY, sideW, presetsH };
    sidePresetList_.setBounds(sidePresetsCard_.reduced(8).withTrimmedTop(22));

    sideTriggerCard_ = { sideX, sidePresetsCard_.getBottom() + 8, sideW, triggerH };
    {
        auto inner = sideTriggerCard_.reduced(10).withTrimmedTop(20);
        scMeter_.setBounds(inner.removeFromTop(17));
        inner.removeFromTop(4);

        auto topRow = inner.removeFromTop(22);
        syncModeCombo_.setBounds(topRow.removeFromLeft(inner.getWidth() / 2 - 2));
        topRow.removeFromLeft(4);
        scFilterCombo_.setBounds(topRow);
        inner.removeFromTop(5);

        const int lblW = 50;
        auto placeRow = [&](juce::Slider& s)
        {
            auto row = inner.removeFromTop(19);
            s.setBounds(row.withTrimmedLeft(lblW));
            inner.removeFromTop(3);
        };
        placeRow(scThreshSlider_);
        placeRow(scSensSlider_);
        placeRow(scHoldSlider_);
        placeRow(scReleaseSlider_);

        auto toggleRow = inner.removeFromTop(23);
        const int wTotal = toggleRow.getWidth();
        const int w1 = juce::roundToInt(wTotal * 0.34f);
        const int w2 = juce::roundToInt(wTotal * 0.29f);
        scFallbackToggle_.setBounds(toggleRow.removeFromLeft(w1));
        scOneShotToggle_.setBounds(toggleRow.removeFromLeft(w2));
        scListenToggle_.setBounds(toggleRow);
    }

    sideStereoCard_ = { sideX, sideTriggerCard_.getBottom() + 8, sideW, stereoH };
    {
        auto inner = sideStereoCard_.reduced(10).withTrimmedTop(19);
        stereoModeCombo_.setBounds(inner.removeFromTop(22));
        inner.removeFromTop(6);
        auto row = inner.removeFromTop(20);
        stereoOffsetSlider_.setBounds(row.withTrimmedLeft(48));
    }

    // Center toolbar + CurveEditor
    const int centerW = sideX - pad * 2;
    toolbarBounds_ = { pad, bodyY, centerW, 34 };
    {
        int x = toolbarBounds_.getX() + 6;
        const int y = toolbarBounds_.getY() + 5;
        const int h = 24;

        chanABtn_.setBounds(x, y, 44, h); x += 46;
        chanBBtn_.setBounds(x, y, 46, h); x += 54;

        drawBtn_.setBounds(x, y, 48, h); x += 52;
        snapXBtn_.setBounds(x, y, 54, h); x += 56;
        snapYBtn_.setBounds(x, y, 54, h); x += 56;
        loopLinkBtn_.setBounds(x, y, 46, h); x += 50;
        gridCombo_.setBounds(x, y, 58, h); x += 66;

        segSmoothBtn_.setBounds(x, y, 58, h); x += 60;
        segLinearBtn_.setBounds(x, y, 54, h); x += 56;
        segHoldBtn_.setBounds(x, y, 46, h); x += 54;

        // Right-aligned transforms
        int rx = toolbarBounds_.getRight() - 6;
        resetFlatBtn_.setBounds(rx - 42, y, 42, h); rx -= 45;
        if (rx - x > 140)
        {
            copyLRBtn_.setBounds(rx - 66, y, 66, h); rx -= 69;
        }
        else
        {
            copyLRBtn_.setBounds(0, 0, 0, 0);
        }
        if (rx - x > 86)
        {
            mirrorBtn_.setBounds(rx - 52, y, 52, h); rx -= 55;
            flipBtn_.setBounds(rx - 40, y, 40, h);
        }
        else
        {
            mirrorBtn_.setBounds(0, 0, 0, 0);
            flipBtn_.setBounds(0, 0, 0, 0);
        }
    }

    curveEditor_.setBounds(pad, toolbarBounds_.getBottom() + 6, centerW, bodyH - toolbarBounds_.getHeight() - 6);

    // Overlays fill entire editor
    presetBrowser_.setBounds(getLocalBounds());
    settingsPanel_.setBounds(getLocalBounds());
}

} // namespace pulsearc
