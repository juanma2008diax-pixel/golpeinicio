#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace pulsearc
{

PulseArcAudioProcessorEditor::PulseArcAudioProcessorEditor(PulseArcAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processor_(p),
      curveGrid_(p),
      presetBrowser_(p),
      settingsPanel_(p)
{
    setLookAndFeel(&lnf_);
    setResizable(true, true);
    setResizeLimits(680, 440, 1400, 900);
    setWantsKeyboardFocus(true);

    // -------------------------------------------------------------------------
    // Left Minimalist Panel: Hero MIX knob + BAND split control
    // -------------------------------------------------------------------------
    mixSlider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    mixSlider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    mixSlider_.setDoubleClickReturnValue(true, 1.0);
    mixSlider_.getProperties().set("heroMix", true);
    mixSlider_.getProperties().set("accentColour", static_cast<int>(ui::Theme::yellow.getARGB()));
    mixSlider_.onValueChange = [this] { repaint(leftPanelBounds_); };
    addAndMakeVisible(mixSlider_);

    bandBtn_.setClickingTogglesState(true);
    bandBtn_.getProperties().set("yellowPill", true);
    bandBtn_.onClick = [this]
    {
        bandFreqSlider_.setEnabled(bandBtn_.getToggleState());
        repaint(leftPanelBounds_);
    };
    addAndMakeVisible(bandBtn_);

    bandFreqSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    bandFreqSlider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    bandFreqSlider_.setDoubleClickReturnValue(true, 190.0);
    bandFreqSlider_.getProperties().set("bandSlider", true);
    bandFreqSlider_.onValueChange = [this] { repaint(bandLabelBounds_); };
    addAndMakeVisible(bandFreqSlider_);

    // -------------------------------------------------------------------------
    // Top Row Bar: 1/8 1/4 1/2 1/1 | SYNC MIDI AUDIO | Retrigger | Settings ≡
    // -------------------------------------------------------------------------
    auto setupDurationBtn = [this](juce::TextButton& b, BeatDivision d)
    {
        b.getProperties().set("flatTab", true);
        b.getProperties().set("yellowPill", true);
        b.onClick = [this, d] { setDivisionFromButton(d); };
        addAndMakeVisible(b);
    };
    setupDurationBtn(div18Btn_, BeatDivision::Div_1_8);
    setupDurationBtn(div14Btn_, BeatDivision::Div_1_4);
    setupDurationBtn(div12Btn_, BeatDivision::Div_1_2);
    setupDurationBtn(div11Btn_, BeatDivision::Div_1_1);

    auto setupModeBtn = [this](juce::TextButton& b, SyncMode m)
    {
        b.getProperties().set("flatTab", true);
        b.getProperties().set("yellowPill", true);
        b.onClick = [this, m] { setSyncModeFromButton(m); };
        addAndMakeVisible(b);
    };
    setupModeBtn(syncBtn_, SyncMode::HostSync);
    setupModeBtn(midiBtn_, SyncMode::MidiTrigger);
    setupModeBtn(audioBtn_, SyncMode::AudioTrigger);

    retriggerBtn_.setTooltip("Retrigger curve phase");
    retriggerBtn_.getProperties().set("flatTab", true);
    retriggerBtn_.onClick = [this] { processor_.triggerManualRetrigger(); };
    addAndMakeVisible(retriggerBtn_);

    menuBtn_.setTooltip("Advanced settings & sidechain options");
    menuBtn_.getProperties().set("flatTab", true);
    menuBtn_.onClick = [this] { settingsPanel_.open(); };
    addAndMakeVisible(menuBtn_);

    // -------------------------------------------------------------------------
    // Center Curve Visualizer
    // -------------------------------------------------------------------------
    curveEditor_.setSnapX(processor_.getUiPreferences().snapX);
    curveEditor_.setSnapY(processor_.getUiPreferences().snapY);
    curveEditor_.setShowGrid(processor_.getUiPreferences().showGrid);
    curveEditor_.setShowWaveform(processor_.getUiPreferences().showWaveform);
    curveEditor_.setGridSubdivisions(processor_.getUiPreferences().gridSubdiv);

    curveEditor_.onCurveChangedLive = [this](const dsp::CurveData& c)
    {
        processor_.setCurve(processor_.getUiPreferences().activeCurveChannel, c, false, true);
        curveGrid_.repaint();
    };
    curveEditor_.onCurveCommitted = [this](const dsp::CurveData& c)
    {
        processor_.setCurve(processor_.getUiPreferences().activeCurveChannel, c, true, true);
        curveGrid_.repaint();
        repaint(navBarBounds_);
    };
    curveEditor_.onUndoRequested = [this] { processor_.performUndo(); refreshFromProcessor(); };
    curveEditor_.onRedoRequested = [this] { processor_.performRedo(); refreshFromProcessor(); };
    addAndMakeVisible(curveEditor_);

    // -------------------------------------------------------------------------
    // Bottom Navigation Bar + 2x8 Curve Thumbnail Grid
    // -------------------------------------------------------------------------
    bankPrevBtn_.setTooltip("Previous curve bank");
    bankNextBtn_.setTooltip("Next curve bank");
    shiftLeftBtn_.setTooltip("Shift curve left (-5%)");
    shiftRightBtn_.setTooltip("Shift curve right (+5%)");
    presetLinkBtn_.setTooltip("Open Preset Browser (save / load / rename / delete)");
    presetLinkBtn_.getProperties().set("flatTab", true);

    bankPrevBtn_.onClick = [this] { curveGrid_.prevBank(); repaint(navBarBounds_); };
    bankNextBtn_.onClick = [this] { curveGrid_.nextBank(); repaint(navBarBounds_); };
    shiftLeftBtn_.onClick = [this] { shiftActiveCurve(-0.05f); };
    shiftRightBtn_.onClick = [this] { shiftActiveCurve(0.05f); };
    presetLinkBtn_.onClick = [this] { presetBrowser_.open(false); };

    addAndMakeVisible(bankPrevBtn_);
    addAndMakeVisible(shiftLeftBtn_);
    addAndMakeVisible(presetLinkBtn_);
    addAndMakeVisible(shiftRightBtn_);
    addAndMakeVisible(bankNextBtn_);

    curveGrid_.onPresetSelected = [this](int idx)
    {
        processor_.applyPreset(idx, true);
        refreshFromProcessor();
    };
    addAndMakeVisible(curveGrid_);

    // -------------------------------------------------------------------------
    // APVTS Attachments
    // -------------------------------------------------------------------------
    auto& apvts = processor_.getAPVTS();
    mixAtt_         = std::make_unique<SliderAtt>(apvts, param::mix, mixSlider_);
    bandFreqAtt_    = std::make_unique<SliderAtt>(apvts, param::bandFreq, bandFreqSlider_);
    bandEnabledAtt_ = std::make_unique<ButtonAtt>(apvts, param::bandEnabled, bandBtn_);

    bandFreqSlider_.setEnabled(bandBtn_.getToggleState());

    // -------------------------------------------------------------------------
    // Non-modal Overlays
    // -------------------------------------------------------------------------
    presetBrowser_.onPresetChanged = [this]
    {
        const int bank = processor_.getCurrentPresetIndex() / ui::CurveThumbnailGrid::kPerBank;
        curveGrid_.setBank(bank);
        refreshFromProcessor();
    };
    addChildComponent(presetBrowser_);

    settingsPanel_.onScaleChanged = [this](float scale) { applyUiScale(scale); };
    settingsPanel_.onPrefsChanged = [this]
    {
        const auto& prefs = processor_.getUiPreferences();
        curveEditor_.setShowWaveform(prefs.showWaveform);
        curveEditor_.setShowGrid(prefs.showGrid);
        curveEditor_.setSnapX(prefs.snapX);
        curveEditor_.setSnapY(prefs.snapY);
        syncCurvesToEditor();
    };
    settingsPanel_.onOpenPresetBrowser = [this] { presetBrowser_.open(false); };
    settingsPanel_.onUndoRequested = [this] { processor_.performUndo(); refreshFromProcessor(); };
    settingsPanel_.onRedoRequested = [this] { processor_.performRedo(); refreshFromProcessor(); };
    settingsPanel_.onCurveTransform = [this] { syncCurvesToEditor(); curveGrid_.repaint(); };
    addChildComponent(settingsPanel_);

    // Default clean studio proportions
    const float initialScale = processor_.getUiPreferences().uiScale;
    setSize(juce::roundToInt(820.0f * initialScale), juce::roundToInt(520.0f * initialScale));

    refreshFromProcessor();
    startTimerHz(60);
}

PulseArcAudioProcessorEditor::~PulseArcAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void PulseArcAudioProcessorEditor::applyUiScale(float scale)
{
    scale = std::clamp(scale, 0.75f, 1.5f);
    setSize(juce::roundToInt(820.0f * scale), juce::roundToInt(520.0f * scale));
}

void PulseArcAudioProcessorEditor::setDivisionFromButton(BeatDivision div)
{
    if (auto* p = processor_.getAPVTS().getParameter(param::division))
    {
        const float norm = p->convertTo0to1(static_cast<float>(static_cast<int>(div)));
        p->setValueNotifyingHost(norm);
    }
    updateTopBarActiveStates();
}

void PulseArcAudioProcessorEditor::setSyncModeFromButton(SyncMode mode)
{
    if (auto* p = processor_.getAPVTS().getParameter(param::syncMode))
    {
        const float norm = p->convertTo0to1(static_cast<float>(static_cast<int>(mode)));
        p->setValueNotifyingHost(norm);
    }
    updateTopBarActiveStates();
}

void PulseArcAudioProcessorEditor::shiftActiveCurve(float delta)
{
    const int ch = processor_.getUiPreferences().activeCurveChannel;
    auto c = processor_.getCurve(ch);
    c.shiftPhase(delta);
    processor_.setCurve(ch, c, true, true);
    syncCurvesToEditor();
    curveGrid_.repaint();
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

void PulseArcAudioProcessorEditor::updateTopBarActiveStates()
{
    const auto& apvts = processor_.getAPVTS();
    const int divIdx = static_cast<int>(apvts.getRawParameterValue(param::division)->load());
    const int sMode  = static_cast<int>(apvts.getRawParameterValue(param::syncMode)->load());

    div18Btn_.setToggleState(divIdx == static_cast<int>(BeatDivision::Div_1_8), juce::dontSendNotification);
    div14Btn_.setToggleState(divIdx == static_cast<int>(BeatDivision::Div_1_4), juce::dontSendNotification);
    div12Btn_.setToggleState(divIdx == static_cast<int>(BeatDivision::Div_1_2), juce::dontSendNotification);
    div11Btn_.setToggleState(divIdx == static_cast<int>(BeatDivision::Div_1_1), juce::dontSendNotification);

    syncBtn_.setToggleState(sMode == static_cast<int>(SyncMode::HostSync), juce::dontSendNotification);
    midiBtn_.setToggleState(sMode == static_cast<int>(SyncMode::MidiTrigger), juce::dontSendNotification);
    audioBtn_.setToggleState(sMode == static_cast<int>(SyncMode::AudioTrigger), juce::dontSendNotification);

    const bool showEnd = (sMode == static_cast<int>(SyncMode::AudioTrigger)
                          || sMode == static_cast<int>(SyncMode::MidiTrigger)
                          || apvts.getRawParameterValue(param::loopLink)->load() > 0.5f);
    curveEditor_.setShowEndBadge(showEnd);

    bandFreqSlider_.setEnabled(bandBtn_.getToggleState());
}

void PulseArcAudioProcessorEditor::refreshFromProcessor()
{
    lastUiRev_ = processor_.getUiSyncRevision();
    syncCurvesToEditor();
    updateTopBarActiveStates();

    const int curPreset = processor_.getCurrentPresetIndex();
    curveGrid_.setBank(curPreset / ui::CurveThumbnailGrid::kPerBank);
    curveGrid_.refresh();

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
    (void) m.consumeInL(); (void) m.consumeInR();
    (void) m.consumeOutL(); (void) m.consumeOutR();
    (void) m.consumeMinGain();
    settingsPanel_.updateLiveTelemetry(m.consumeSc(), thresh, m.consumeTriggerFlash());
    repaint();
}

void PulseArcAudioProcessorEditor::timerCallback()
{
    if (processor_.getUiSyncRevision() != lastUiRev_)
    {
        lastUiRev_ = processor_.getUiSyncRevision();
        syncCurvesToEditor();
        curveGrid_.refresh();
        repaint(navBarBounds_);
    }

    updateTopBarActiveStates();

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
    (void) m.consumeInL(); (void) m.consumeInR();
    (void) m.consumeOutL(); (void) m.consumeOutR();
    (void) m.consumeMinGain();
    settingsPanel_.updateLiveTelemetry(m.consumeSc(), thresh, m.consumeTriggerFlash());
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
    // Main dark charcoal matte background (#1E1F22 -> #18191B)
    juce::ColourGradient bg(juce::Colour(0xFF232428), static_cast<float>(getWidth()) * 0.5f, 0.0f,
                            ui::Theme::bgCard, static_cast<float>(getWidth()) * 0.5f, static_cast<float>(getHeight()), false);
    g.setGradientFill(bg);
    g.fillAll();

    // Subtle hairline separator between left control panel and right editor area
    g.setColour(ui::Theme::borderSubtle.withAlpha(0.75f));
    g.drawVerticalLine(leftPanelBounds_.getRight(), 14.0f, static_cast<float>(getHeight() - 14));

    // -------------------------------------------------------------------------
    // Left Panel Branding: AetherDSP / PulseArc
    // -------------------------------------------------------------------------
    const int lx = leftPanelBounds_.getX();
    const int lw = leftPanelBounds_.getWidth();
    const int brandY = leftPanelBounds_.getY() + 14;

    g.setFont(ui::Theme::font(11.5f, false));
    g.setColour(ui::Theme::textSecondary);
    g.drawFittedText("AetherDSP", lx, brandY, lw, 16, juce::Justification::centred, 1);

    const auto titleFont = ui::Theme::font(29.0f, true);
    g.setFont(titleFont);
    const float wPulse = juce::GlyphArrangement::getStringWidth(titleFont, "Pulse");
    const float wArc   = juce::GlyphArrangement::getStringWidth(titleFont, "Arc");
    const float startX = static_cast<float>(lx) + (static_cast<float>(lw) - (wPulse + wArc)) * 0.5f;

    g.setColour(ui::Theme::yellow);
    g.drawText("Pulse", juce::roundToInt(startX), brandY + 14, juce::roundToInt(wPulse) + 2, 34,
               juce::Justification::centredLeft, false);
    g.setColour(ui::Theme::textPrimary);
    g.drawText("Arc", juce::roundToInt(startX + wPulse), brandY + 14, juce::roundToInt(wArc) + 4, 34,
               juce::Justification::centredLeft, false);

    // MIX XX% readout centered below hero knob
    const int mixPct = juce::roundToInt(mixSlider_.getValue() * 100.0);
    g.setFont(ui::Theme::font(15.5f, true));
    g.setColour(ui::Theme::textPrimary.withAlpha(0.92f));
    g.drawFittedText("MIX  " + juce::String(mixPct) + "%",
                     lx, mixSlider_.getBottom() + 8, lw, 22,
                     juce::Justification::centred, 1);

    // -------------------------------------------------------------------------
    // Right Top Bar subtle separator + vector icons for Retrigger & Menu (≡)
    // -------------------------------------------------------------------------
    const int sepX = (div11Btn_.getRight() + syncBtn_.getX()) / 2;
    g.setColour(ui::Theme::borderStrong.withAlpha(0.7f));
    g.drawVerticalLine(sepX, static_cast<float>(topBarBounds_.getY() + 6), static_cast<float>(topBarBounds_.getBottom() - 6));

    // Retrigger loop icon (↻)
    {
        const auto r = retriggerBtn_.getBounds().toFloat().reduced(8.0f);
        const float cx = r.getCentreX();
        const float cy = r.getCentreY();
        const float rad = std::min(r.getWidth(), r.getHeight()) * 0.44f;
        juce::Path p;
        p.addCentredArc(cx, cy, rad, rad, 0.0f, 0.4f, juce::MathConstants<float>::twoPi - 0.55f, true);
        g.setColour(retriggerBtn_.isMouseOver() ? ui::Theme::yellow : ui::Theme::textSecondary);
        g.strokePath(p, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        // Arrowhead
        const float ax = cx + std::sin(0.4f) * rad;
        const float ay = cy - std::cos(0.4f) * rad;
        juce::Path tip;
        tip.startNewSubPath(ax - 3.5f, ay - 2.0f);
        tip.lineTo(ax + 1.0f, ay + 1.0f);
        tip.lineTo(ax - 2.0f, ay + 4.5f);
        g.strokePath(tip, juce::PathStrokeType(1.4f));
    }

    // Hamburger menu icon (≡)
    {
        const auto r = menuBtn_.getBounds().toFloat().reduced(7.5f, 9.0f);
        g.setColour(menuBtn_.isMouseOver() ? ui::Theme::yellow : ui::Theme::textPrimary.withAlpha(0.85f));
        for (int i = 0; i < 3; ++i)
        {
            const float ly = r.getY() + (static_cast<float>(i) * 0.5f) * r.getHeight();
            g.fillRoundedRectangle(r.getX(), ly - 1.0f, r.getWidth(), 2.0f, 1.0f);
        }
    }

    // -------------------------------------------------------------------------
    // Bottom navigation center emblem: AetherDSP mark + current preset label
    // -------------------------------------------------------------------------
    {
        const auto nb = presetLinkBtn_.getBounds().toFloat();
        const float markSize = 15.0f;
        const juce::String name = processor_.getCurrentPresetName()
            + "  ·  " + juce::String(curveGrid_.getBank() + 1) + "/" + juce::String(curveGrid_.getNumBanks());

        const auto f = ui::Theme::font(11.0f, true);
        const float textW = juce::GlyphArrangement::getStringWidth(f, name);
        const float totalW = markSize + 6.0f + textW;
        const float sx = nb.getCentreX() - totalW * 0.5f;

        ui::Theme::drawBrandMark(g, { sx, nb.getCentreY() - markSize * 0.5f, markSize, markSize },
                                 presetLinkBtn_.isMouseOver() ? ui::Theme::yellow : ui::Theme::textSecondary);
        g.setFont(f);
        g.setColour(presetLinkBtn_.isMouseOver() ? ui::Theme::yellowBright : ui::Theme::textMuted.brighter(0.25f));
        g.drawText(name, juce::roundToInt(sx + markSize + 6.0f), juce::roundToInt(nb.getY()),
                   juce::roundToInt(textW) + 4, juce::roundToInt(nb.getHeight()),
                   juce::Justification::centredLeft, false);
    }
}

void PulseArcAudioProcessorEditor::resized()
{
    const int W = getWidth();
    const int H = getHeight();
    const int pad = 16;

    // Left minimalist panel (~31% width, clamped cleanly)
    const int leftW = std::clamp(juce::roundToInt(static_cast<float>(W) * 0.31f), 220, 320);
    leftPanelBounds_ = { 0, 0, leftW, H };

    // Large MIX hero knob centered vertically in left panel
    const int knobMaxW = leftW - 36;
    const int knobMaxH = H - 196;
    const int knobSize = std::clamp(std::min(knobMaxW, knobMaxH), 140, 260);
    mixSlider_.setBounds((leftW - knobSize) / 2, 92 + std::max(0, (knobMaxH - knobSize) / 2 - 12),
                         knobSize, knobSize);

    // Bottom BAND split control
    const int bandY = H - 78;
    bandBtn_.setBounds(18, bandY, 68, 24);
    bandFreqSlider_.setBounds(18, bandY + 34, leftW - 36, 22);
    bandLabelBounds_ = { 18, bandY + 34, leftW - 36, 22 };

    // Right main area
    const int mainX = leftW + pad;
    const int mainW = W - mainX - pad;

    // 1. Single-row top bar
    topBarBounds_ = { mainX, 14, mainW, 30 };
    {
        int x = mainX;
        const int y = topBarBounds_.getY() + 2;
        const int bh = 26;
        const int dw = std::clamp(mainW / 12, 38, 50);

        div18Btn_.setBounds(x, y, dw, bh); x += dw + 2;
        div14Btn_.setBounds(x, y, dw, bh); x += dw + 2;
        div12Btn_.setBounds(x, y, dw, bh); x += dw + 2;
        div11Btn_.setBounds(x, y, dw, bh);

        // Right-aligned menu + retrigger
        int rx = mainX + mainW;
        menuBtn_.setBounds(rx - 30, y, 30, bh); rx -= 34;
        retriggerBtn_.setBounds(rx - 28, y, 28, bh); rx -= 36;

        // Mode selector pills
        const int mw = std::clamp(mainW / 9, 50, 66);
        audioBtn_.setBounds(rx - mw, y, mw, bh); rx -= (mw + 4);
        midiBtn_.setBounds(rx - mw, y, mw, bh); rx -= (mw + 4);
        syncBtn_.setBounds(rx - mw, y, mw, bh);
    }

    // 2. Bottom preset grid (2 rows x 8 columns) + nav bar
    const int gridH = std::clamp(juce::roundToInt(static_cast<float>(H) * 0.165f), 74, 112);
    const int gridY = H - pad - gridH;
    curveGrid_.setBounds(mainX, gridY, mainW, gridH);

    const int navH = 24;
    navBarBounds_ = { mainX, gridY - 6 - navH, mainW, navH };
    bankPrevBtn_.setBounds(navBarBounds_.getX(), navBarBounds_.getY(), 46, navH);
    shiftLeftBtn_.setBounds(bankPrevBtn_.getRight() + 5, navBarBounds_.getY(), 46, navH);
    bankNextBtn_.setBounds(navBarBounds_.getRight() - 46, navBarBounds_.getY(), 46, navH);
    shiftRightBtn_.setBounds(bankNextBtn_.getX() - 5 - 46, navBarBounds_.getY(), 46, navH);
    presetLinkBtn_.setBounds(shiftLeftBtn_.getRight() + 8, navBarBounds_.getY(),
                             std::max(80, shiftRightBtn_.getX() - shiftLeftBtn_.getRight() - 16), navH);

    // 3. Large center CurveEditor visualizer
    const int editorY = topBarBounds_.getBottom() + 10;
    const int editorH = std::max(140, navBarBounds_.getY() - 10 - editorY);
    curveEditor_.setBounds(mainX, editorY, mainW, editorH);

    // Overlays cover full editor window
    presetBrowser_.setBounds(getLocalBounds());
    settingsPanel_.setBounds(getLocalBounds());
}

} // namespace pulsearc
