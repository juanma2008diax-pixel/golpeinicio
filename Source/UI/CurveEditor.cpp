#include "CurveEditor.h"
#include "../DSP/Smoothing.h"

#include <algorithm>
#include <cmath>

namespace pulsearc::ui
{

CurveEditor::CurveEditor()
{
    setWantsKeyboardFocus(true);
    setOpaque(false);
}

void CurveEditor::setCurveData(const dsp::CurveData& activeCurve,
                               const dsp::CurveData& secondaryCurve,
                               bool showSecondary)
{
    if (dragKind_ == DragKind::None)
        curve_ = activeCurve;
    secondaryCurve_ = secondaryCurve;
    showSecondary_ = showSecondary;
    repaint();
}

void CurveEditor::setActiveChannel(int channel) noexcept
{
    activeChannel_ = (channel == 1) ? 1 : 0;
    repaint();
}

void CurveEditor::setPlaybackState(double phase, float depth, float mix, float timingOffset, int divisionIdx) noexcept
{
    playPhase_ = dsp::wrapPhase(phase);
    depth_ = std::clamp(depth, 0.0f, 1.0f);
    mix_ = std::clamp(mix, 0.0f, 1.0f);
    timingOffset_ = timingOffset;
    divisionIdx_ = divisionIdx;
    repaint();
}

void CurveEditor::setWaveformData(const std::array<float, dsp::PhaseScopeBuffer::kNumBins>& dry,
                                  const std::array<float, dsp::PhaseScopeBuffer::kNumBins>& wet) noexcept
{
    dryScope_ = dry;
    wetScope_ = wet;
}

dsp::SegmentMode CurveEditor::getSelectedSegmentMode() const noexcept
{
    const auto& pts = curve_.getPoints();
    if (pts.size() < 2)
        return dsp::SegmentMode::Smooth;
    if (selectedPoint_ >= 0 && static_cast<size_t>(selectedPoint_) + 1 < pts.size())
        return pts[static_cast<size_t>(selectedPoint_)].mode;
    return pts[0].mode;
}

void CurveEditor::setSelectedSegmentMode(dsp::SegmentMode mode)
{
    if (selectedPoint_ >= 0 && static_cast<size_t>(selectedPoint_) + 1 < curve_.getNumPoints())
        curve_.setSegmentMode(static_cast<size_t>(selectedPoint_), mode);
    else
        curve_.setAllSegmentModes(mode);

    if (onCurveCommitted) onCurveCommitted(curve_);
    repaint();
}

juce::Rectangle<float> CurveEditor::getPlotArea() const noexcept
{
    // Clean full-bleed canvas matching the minimalist studio aesthetic
    return getLocalBounds().toFloat().reduced(1.0f);
}

juce::Point<float> CurveEditor::curveToScreen(float x, float y) const noexcept
{
    const auto plot = getPlotArea().reduced(0.0f, 8.0f);
    return {
        plot.getX() + std::clamp(x, 0.0f, 1.0f) * plot.getWidth(),
        plot.getBottom() - std::clamp(y, 0.0f, 1.0f) * plot.getHeight()
    };
}

juce::Point<float> CurveEditor::screenToCurve(juce::Point<float> p) const noexcept
{
    const auto plot = getPlotArea().reduced(0.0f, 8.0f);
    const float nx = (p.x - plot.getX()) / std::max(1.0f, plot.getWidth());
    const float ny = (plot.getBottom() - p.y) / std::max(1.0f, plot.getHeight());
    return { std::clamp(nx, 0.0f, 1.0f), std::clamp(ny, 0.0f, 1.0f) };
}

juce::Point<float> CurveEditor::getTensionHandlePos(size_t segIdx) const noexcept
{
    const auto& pts = curve_.getPoints();
    if (segIdx + 1 >= pts.size())
        return {};
    const auto& p0 = pts[segIdx];
    const auto& p1 = pts[segIdx + 1];
    const float mx = 0.5f * (p0.x + p1.x);
    const float my = dsp::CurveData::evaluateSegment(p0, p1, 0.5f);
    return curveToScreen(mx, my);
}

int CurveEditor::hitTestPoint(juce::Point<float> pos, float radius) const noexcept
{
    const auto& pts = curve_.getPoints();
    int best = -1;
    float bestDist = radius;
    for (size_t i = 0; i < pts.size(); ++i)
    {
        const float d = pos.getDistanceFrom(curveToScreen(pts[i].x, pts[i].y));
        if (d < bestDist)
        {
            bestDist = d;
            best = static_cast<int>(i);
        }
    }
    return best;
}

int CurveEditor::hitTestTensionHandle(juce::Point<float> pos, float radius) const noexcept
{
    const auto& pts = curve_.getPoints();
    int best = -1;
    float bestDist = radius;
    for (size_t i = 0; i + 1 < pts.size(); ++i)
    {
        if (pts[i].mode == dsp::SegmentMode::Hold)
            continue;
        const auto s0 = curveToScreen(pts[i].x, pts[i].y);
        const auto s1 = curveToScreen(pts[i + 1].x, pts[i + 1].y);
        if (s1.x - s0.x < 34.0f)
            continue;

        const float d = pos.getDistanceFrom(getTensionHandlePos(i));
        if (d < bestDist)
        {
            bestDist = d;
            best = static_cast<int>(i);
        }
    }
    return best;
}

float CurveEditor::snapCoordX(float x) const noexcept
{
    if (!snapX_)
        return std::clamp(x, 0.0f, 1.0f);
    const float step = 1.0f / static_cast<float>(std::max(2, gridSubdiv_));
    return std::clamp(std::round(x / step) * step, 0.0f, 1.0f);
}

float CurveEditor::snapCoordY(float y) const noexcept
{
    if (!snapY_)
        return std::clamp(y, 0.0f, 1.0f);
    constexpr float step = 1.0f / 16.0f;
    return std::clamp(std::round(y / step) * step, 0.0f, 1.0f);
}

void CurveEditor::resized()
{
    repaint();
}

void CurveEditor::paint(juce::Graphics& g)
{
    const auto full = getLocalBounds().toFloat();
    const auto plot = getPlotArea();
    const auto curveBox = plot.reduced(0.0f, 8.0f);

    const juce::Colour accent = (activeChannel_ == 0) ? Theme::yellow : juce::Colour(0xFFE5E7EB);
    const juce::Colour secAccent = (activeChannel_ == 0) ? juce::Colour(0xFF8B909B) : Theme::yellow;

    // Dark recessed plot container
    g.setColour(Theme::bgCanvas);
    g.fillRoundedRectangle(full, 8.0f);

    // Subtle top-to-bottom charcoal depth gradient
    {
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path clipPath;
        clipPath.addRoundedRectangle(plot, 7.0f);
        g.reduceClipRegion(clipPath);

        juce::ColourGradient bgGrad(juce::Colour(0xFF191B1F), plot.getCentreX(), plot.getY(),
                                    juce::Colour(0xFF131417), plot.getCentreX(), plot.getBottom(), false);
        g.setGradientFill(bgGrad);
        g.fillRect(plot);

        // 1. Subtle minimalist grid
        if (showGrid_)
        {
            const int vDivs = 16;
            for (int i = 1; i < vDivs; ++i)
            {
                const float px = plot.getX() + (static_cast<float>(i) / static_cast<float>(vDivs)) * plot.getWidth();
                const bool isMajor = (i % 4 == 0);
                g.setColour(juce::Colours::white.withAlpha(isMajor ? 0.075f : 0.032f));
                g.drawVerticalLine(static_cast<int>(std::round(px)), plot.getY(), plot.getBottom());
            }

            const int hDivs = 8;
            for (int i = 1; i < hDivs; ++i)
            {
                const float py = plot.getY() + (static_cast<float>(i) / static_cast<float>(hDivs)) * plot.getHeight();
                const bool isCenter = (i == 4);
                g.setColour(juce::Colours::white.withAlpha(isCenter ? 0.14f : 0.038f));
                g.drawHorizontalLine(static_cast<int>(std::round(py)), plot.getX(), plot.getRight());
            }
        }

        // 2. Centered bipolar translucent gray waveform overlay behind curve
        if (showWaveform_)
        {
            const float midY = plot.getCentreY();
            const float maxAmp = plot.getHeight() * 0.44f;
            constexpr size_t N = dsp::PhaseScopeBuffer::kNumBins;

            // Draw clean vertical audio waveform bars + translucent silhouette
            juce::Path upperWave;
            upperWave.startNewSubPath(plot.getX(), midY);
            for (size_t i = 0; i < N; ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(N - 1);
                const float x = plot.getX() + t * plot.getWidth();
                const float env = std::min(1.0f, dryScope_[i]) * maxAmp;
                // Modulate smoothly for natural bipolar waveform appearance while honoring exact envelope peak
                const float waveSign = std::sin(static_cast<float>(i) * 1.45f) * 0.30f + 0.70f;
                const float amp = env * waveSign;
                upperWave.lineTo(x, midY - amp);
                if (amp > 1.2f)
                {
                    g.setColour(juce::Colour(0x28D4D8DF));
                    g.drawVerticalLine(static_cast<int>(std::round(x)), midY - env, midY + env);
                }
            }
            for (size_t i = N; i-- > 0;)
            {
                const float t = static_cast<float>(i) / static_cast<float>(N - 1);
                const float x = plot.getX() + t * plot.getWidth();
                const float env = std::min(1.0f, dryScope_[i]) * maxAmp;
                const float waveSign = std::sin(static_cast<float>(i) * 1.45f) * 0.30f + 0.70f;
                upperWave.lineTo(x, midY + env * waveSign);
            }
            upperWave.closeSubPath();
            g.setColour(juce::Colour(0x18B5B9C4));
            g.fillPath(upperWave);
            g.setColour(juce::Colour(0x2AE2E5EB));
            g.strokePath(upperWave, juce::PathStrokeType(0.9f));
        }

        // 3. Inactive secondary curve ghost (in Dual L/R or Mid/Side mode)
        if (showSecondary_)
        {
            juce::Path secPath;
            constexpr int steps = 220;
            for (int i = 0; i <= steps; ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(steps);
                const auto pt = curveToScreen(t, secondaryCurve_.evaluate(t));
                if (i == 0) secPath.startNewSubPath(pt);
                else secPath.lineTo(pt);
            }
            g.setColour(secAccent.withAlpha(0.35f));
            g.strokePath(secPath, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 4. Main thick luminous yellow volume curve + soft warm fill underneath
        constexpr int kSteps = 320;
        juce::Path rawLine;
        juce::Path underFill;
        underFill.startNewSubPath(curveBox.getX(), plot.getBottom());

        const float effAmt = std::clamp(depth_ * mix_, 0.0f, 1.0f);
        juce::Path effLine;

        for (int i = 0; i <= kSteps; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(kSteps);
            const float rawY = curve_.evaluate(t);
            const float effY = 1.0f - effAmt * (1.0f - rawY);
            const auto ptRaw = curveToScreen(t, rawY);
            const auto ptEff = curveToScreen(t, effY);

            if (i == 0)
            {
                rawLine.startNewSubPath(ptRaw);
                effLine.startNewSubPath(ptEff);
            }
            else
            {
                rawLine.lineTo(ptRaw);
                effLine.lineTo(ptEff);
            }
            underFill.lineTo(ptRaw);
        }

        underFill.lineTo(curveBox.getRight(), plot.getBottom());
        underFill.closeSubPath();

        // Warm translucent yellow fill beneath curve
        juce::ColourGradient fillGrad(accent.withAlpha(0.20f), plot.getCentreX(), curveBox.getY(),
                                      accent.withAlpha(0.02f), plot.getCentreX(), plot.getBottom(), false);
        g.setGradientFill(fillGrad);
        g.fillPath(underFill);

        // If Mix or Depth < 100%, show faint effective curve preview
        if (effAmt < 0.98f)
        {
            g.setColour(accent.withAlpha(0.32f));
            g.strokePath(effLine, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Multi-pass warm luminous yellow stroke (thick, clean, iconic)
        g.setColour(accent.withAlpha(0.14f));
        g.strokePath(rawLine, juce::PathStrokeType(11.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(accent.withAlpha(0.32f));
        g.strokePath(rawLine, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(accent);
        g.strokePath(rawLine, juce::PathStrokeType(3.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(Theme::yellowBright.withAlpha(0.65f));
        g.strokePath(rawLine, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // 5. Playhead (clean subtle vertical indicator when running)
        if (playPhase_ > 0.002)
        {
            const float playX = curveBox.getX() + static_cast<float>(playPhase_) * curveBox.getWidth();
            const float trailW = std::min(playX - curveBox.getX(), curveBox.getWidth() * 0.08f);
            if (trailW > 2.0f)
            {
                juce::ColourGradient trail(accent.withAlpha(0.0f), playX - trailW, plot.getCentreY(),
                                           accent.withAlpha(0.09f), playX, plot.getCentreY(), false);
                g.setGradientFill(trail);
                g.fillRect(playX - trailW, plot.getY(), trailW, plot.getHeight());
            }

            g.setColour(accent.withAlpha(0.28f));
            g.drawVerticalLine(static_cast<int>(std::round(playX)), plot.getY(), plot.getBottom());

            const float playCurveY = curve_.evaluate(static_cast<float>(playPhase_));
            const auto sparkPt = curveToScreen(static_cast<float>(playPhase_), playCurveY);
            g.setColour(accent.withAlpha(0.35f));
            g.fillEllipse(sparkPt.x - 8.5f, sparkPt.y - 8.5f, 17.0f, 17.0f);
            g.setColour(Theme::yellowBright);
            g.fillEllipse(sparkPt.x - 3.8f, sparkPt.y - 3.8f, 7.6f, 7.6f);
        }

        // 6. Discreet "END" label in top-right corner when applicable to loop / one-shot trigger mode
        if (showEndBadge_)
        {
            const juce::Rectangle<float> endPill(plot.getRight() - 48.0f, plot.getY() + 14.0f, 38.0f, 20.0f);
            g.setColour(juce::Colour(0xE030333A));
            g.fillRoundedRectangle(endPill, 4.0f);
            g.setColour(juce::Colour(0x55FFFFFF));
            g.drawRoundedRectangle(endPill, 4.0f, 0.9f);
            g.setFont(Theme::font(10.5f, true));
            g.setColour(Theme::textPrimary);
            g.drawFittedText("END", endPill.toNearestInt(), juce::Justification::centred, 1);
        }

        // Draw mode indicator pill if active
        if (drawMode_)
        {
            const juce::Rectangle<float> pill(plot.getX() + 10.0f, plot.getY() + 10.0f, 78.0f, 20.0f);
            g.setColour(Theme::yellow.withAlpha(0.24f));
            g.fillRoundedRectangle(pill, 10.0f);
            g.setColour(Theme::yellow);
            g.drawRoundedRectangle(pill, 10.0f, 1.0f);
            g.setFont(Theme::font(9.5f, true));
            g.setColour(Theme::yellowBright);
            g.drawFittedText("DRAW", pill.toNearestInt(), juce::Justification::centred, 1);
        }
    }

    // Crisp outer border
    g.setColour(Theme::borderSubtle.brighter(0.12f));
    g.drawRoundedRectangle(full.reduced(0.5f), 8.0f, 1.0f);

    // 7. Interactive points & tension diamonds (subtle when idle, crisp when hovering/dragging!)
    const bool showHandles = hasMouseHover_ || dragKind_ != DragKind::None || selectedPoint_ >= 0;
    if (showHandles)
    {
        const auto& pts = curve_.getPoints();
        for (size_t i = 0; i + 1 < pts.size(); ++i)
        {
            if (pts[i].mode == dsp::SegmentMode::Hold)
                continue;
            const auto s0 = curveToScreen(pts[i].x, pts[i].y);
            const auto s1 = curveToScreen(pts[i + 1].x, pts[i + 1].y);
            if (s1.x - s0.x < 34.0f)
                continue;

            const auto tp = getTensionHandlePos(i);
            const bool hot = (static_cast<int>(i) == hoveredTensionSeg_ || (dragKind_ == DragKind::Tension && static_cast<int>(i) == dragTensionSeg_));
            const float r = hot ? 5.2f : 3.6f;

            juce::Path diamond;
            diamond.startNewSubPath(tp.x, tp.y - r);
            diamond.lineTo(tp.x + r, tp.y);
            diamond.lineTo(tp.x, tp.y + r);
            diamond.lineTo(tp.x - r, tp.y);
            diamond.closeSubPath();

            g.setColour(hot ? Theme::yellowBright : Theme::bgOuter);
            g.fillPath(diamond);
            g.setColour(hot ? juce::Colours::white : Theme::yellow.withAlpha(0.75f));
            g.strokePath(diamond, juce::PathStrokeType(hot ? 1.6f : 1.1f));
        }

        for (size_t i = 0; i < pts.size(); ++i)
        {
            const auto sp = curveToScreen(pts[i].x, pts[i].y);
            const bool isSel = (static_cast<int>(i) == selectedPoint_);
            const bool isHov = (static_cast<int>(i) == hoveredPoint_);
            const float r = (isSel || isHov) ? 6.4f : 4.5f;

            if (isSel || isHov)
            {
                g.setColour(accent.withAlpha(0.32f));
                g.fillEllipse(sp.x - r - 4.0f, sp.y - r - 4.0f, (r + 4.0f) * 2.0f, (r + 4.0f) * 2.0f);
            }

            g.setColour(Theme::bgOuter);
            g.fillEllipse(sp.x - r, sp.y - r, r * 2.0f, r * 2.0f);
            g.setColour(isSel ? juce::Colours::white : accent);
            g.drawEllipse(sp.x - r, sp.y - r, r * 2.0f, r * 2.0f, isSel ? 2.0f : 1.6f);
        }

        // Hover readout pill
        if (hasMouseHover_ && plot.contains(hoverPos_) && dragKind_ != DragKind::Freehand)
        {
            const auto cv = screenToCurve(hoverPos_);
            const float db = dsp::gainToDb(cv.y);
            const juce::String dbStr = (cv.y <= 0.002f) ? "-inf dB" : (juce::String(db, 1) + " dB");
            const juce::String readout = (dragKind_ == DragKind::Tension && dragTensionSeg_ >= 0)
                ? ("TENSION: " + juce::String(curve_.getPoints()[static_cast<size_t>(dragTensionSeg_)].tension, 2))
                : (juce::String(cv.x * 100.0f, 0) + "%  |  " + dbStr);

            const float bw = 104.0f;
            const float bh = 18.0f;
            float bx = hoverPos_.x + 12.0f;
            float by = hoverPos_.y - 24.0f;
            if (bx + bw > plot.getRight() - 6.0f) bx = hoverPos_.x - bw - 12.0f;
            if (by < plot.getY() + 6.0f) by = hoverPos_.y + 12.0f;

            g.setColour(Theme::bgCardRaised.withAlpha(0.92f));
            g.fillRoundedRectangle(bx, by, bw, bh, 4.0f);
            g.setColour(accent.withAlpha(0.55f));
            g.drawRoundedRectangle(bx, by, bw, bh, 4.0f, 0.9f);
            g.setFont(Theme::monoFont(9.5f, true));
            g.setColour(Theme::textPrimary);
            g.drawFittedText(readout, static_cast<int>(bx), static_cast<int>(by),
                             static_cast<int>(bw), static_cast<int>(bh), juce::Justification::centred, 1);
        }
    }
}

void CurveEditor::mouseDown(const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    const auto pos = e.position;
    dirtyDuringDrag_ = false;

    const int ptHit = hitTestPoint(pos);
    const int tenHit = (ptHit < 0) ? hitTestTensionHandle(pos) : -1;

    if (e.mods.isPopupMenu())
    {
        int segIdx = tenHit;
        if (segIdx < 0 && ptHit >= 0 && static_cast<size_t>(ptHit) + 1 < curve_.getNumPoints())
            segIdx = ptHit;
        else if (segIdx < 0)
        {
            const float cx = screenToCurve(pos).x;
            const auto& pts = curve_.getPoints();
            for (size_t i = 0; i + 1 < pts.size(); ++i)
            {
                if (cx >= pts[i].x && cx <= pts[i + 1].x) { segIdx = static_cast<int>(i); break; }
            }
        }
        showContextMenu(e.getScreenPosition(), ptHit, segIdx);
        return;
    }

    if (drawMode_ && getPlotArea().contains(pos))
    {
        dragKind_ = DragKind::Freehand;
        freehandStroke_.clear();
        freehandStroke_.push_back(screenToCurve(pos));
        return;
    }

    if (ptHit >= 0)
    {
        selectedPoint_ = ptHit;
        dragKind_ = DragKind::Point;
        repaint();
        return;
    }

    if (tenHit >= 0)
    {
        dragKind_ = DragKind::Tension;
        dragTensionSeg_ = tenHit;
        dragStartTension_ = curve_.getPoints()[static_cast<size_t>(tenHit)].tension;
        dragStartMouseY_ = pos.y;
        repaint();
        return;
    }

    selectedPoint_ = -1;
    repaint();
}

void CurveEditor::mouseDrag(const juce::MouseEvent& e)
{
    const auto pos = e.position;
    hoverPos_ = pos;
    hasMouseHover_ = true;

    if (dragKind_ == DragKind::Point && selectedPoint_ >= 0)
    {
        auto cv = screenToCurve(pos);
        const bool fine = e.mods.isShiftDown();
        if (!fine)
        {
            if (selectedPoint_ > 0 && static_cast<size_t>(selectedPoint_) + 1 < curve_.getNumPoints())
                cv.x = snapCoordX(cv.x);
            cv.y = snapCoordY(cv.y);
        }
        curve_.movePoint(static_cast<size_t>(selectedPoint_), cv.x, cv.y, loopLink_);
        dirtyDuringDrag_ = true;
        if (onCurveChangedLive) onCurveChangedLive(curve_);
        repaint();
    }
    else if (dragKind_ == DragKind::Tension && dragTensionSeg_ >= 0)
    {
        const float sensitivity = e.mods.isShiftDown() ? 0.0025f : 0.009f;
        const float dy = dragStartMouseY_ - pos.y;
        curve_.setSegmentTension(static_cast<size_t>(dragTensionSeg_), dragStartTension_ + dy * sensitivity);
        dirtyDuringDrag_ = true;
        if (onCurveChangedLive) onCurveChangedLive(curve_);
        repaint();
    }
    else if (dragKind_ == DragKind::Freehand)
    {
        auto cv = screenToCurve(pos);
        if (snapY_) cv.y = snapCoordY(cv.y);
        freehandStroke_.push_back(cv);
        if (freehandStroke_.size() >= 2)
        {
            simplifyFreehandAndApply();
            dirtyDuringDrag_ = true;
            if (onCurveChangedLive) onCurveChangedLive(curve_);
            repaint();
        }
    }
}

void CurveEditor::mouseUp(const juce::MouseEvent&)
{
    if (dirtyDuringDrag_ && onCurveCommitted)
        onCurveCommitted(curve_);

    dragKind_ = DragKind::None;
    dragTensionSeg_ = -1;
    dirtyDuringDrag_ = false;
    freehandStroke_.clear();
    repaint();
}

void CurveEditor::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        return;

    const auto pos = e.position;
    const int ptHit = hitTestPoint(pos);
    if (ptHit >= 0)
    {
        if (curve_.removePoint(static_cast<size_t>(ptHit)))
        {
            selectedPoint_ = -1;
            if (onCurveCommitted) onCurveCommitted(curve_);
            repaint();
        }
        return;
    }

    const int tenHit = hitTestTensionHandle(pos);
    if (tenHit >= 0)
    {
        curve_.setSegmentTension(static_cast<size_t>(tenHit), 0.0f);
        if (onCurveCommitted) onCurveCommitted(curve_);
        repaint();
        return;
    }

    if (getPlotArea().contains(pos))
    {
        auto cv = screenToCurve(pos);
        if (!e.mods.isShiftDown())
        {
            cv.x = snapCoordX(cv.x);
            cv.y = snapCoordY(cv.y);
        }
        selectedPoint_ = curve_.addPoint(cv.x, cv.y, 0.0f, dsp::SegmentMode::Smooth);
        if (selectedPoint_ >= 0 && onCurveCommitted)
            onCurveCommitted(curve_);
        repaint();
    }
}

void CurveEditor::mouseMove(const juce::MouseEvent& e)
{
    hasMouseHover_ = true;
    hoverPos_ = e.position;
    hoveredPoint_ = hitTestPoint(e.position);
    hoveredTensionSeg_ = (hoveredPoint_ < 0) ? hitTestTensionHandle(e.position) : -1;

    if (drawMode_)
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
    else if (hoveredPoint_ >= 0)
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    else if (hoveredTensionSeg_ >= 0)
        setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    else
        setMouseCursor(juce::MouseCursor::NormalCursor);

    repaint();
}

void CurveEditor::mouseExit(const juce::MouseEvent&)
{
    hasMouseHover_ = false;
    hoveredPoint_ = -1;
    hoveredTensionSeg_ = -1;
    repaint();
}

bool CurveEditor::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
    {
        if (selectedPoint_ >= 0 && curve_.removePoint(static_cast<size_t>(selectedPoint_)))
        {
            selectedPoint_ = -1;
            if (onCurveCommitted) onCurveCommitted(curve_);
            repaint();
            return true;
        }
    }
    else if (key.getModifiers().isCommandDown())
    {
        if (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z')
        {
            if (key.getModifiers().isShiftDown())
            {
                if (onRedoRequested) onRedoRequested();
            }
            else
            {
                if (onUndoRequested) onUndoRequested();
            }
            return true;
        }
        if (key.getKeyCode() == 'Y' || key.getKeyCode() == 'y')
        {
            if (onRedoRequested) onRedoRequested();
            return true;
        }
    }
    return false;
}

void CurveEditor::simplifyFreehandAndApply()
{
    if (freehandStroke_.size() < 2)
        return;

    constexpr int kBins = 24;
    std::array<float, kBins> sum {};
    std::array<int, kBins> cnt {};

    for (const auto& p : freehandStroke_)
    {
        const int b = std::clamp(static_cast<int>(p.x * static_cast<float>(kBins - 1) + 0.5f), 0, kBins - 1);
        sum[static_cast<size_t>(b)] += p.y;
        cnt[static_cast<size_t>(b)] += 1;
    }

    auto pts = curve_.getPoints();
    float minX = 1.0f, maxX = 0.0f;
    for (const auto& p : freehandStroke_)
    {
        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
    }

    std::vector<dsp::CurvePoint> kept;
    kept.push_back(pts.front());
    for (size_t i = 1; i + 1 < pts.size(); ++i)
    {
        if (pts[i].x < minX - 0.01f || pts[i].x > maxX + 0.01f)
            kept.push_back(pts[i]);
    }
    kept.push_back(pts.back());

    curve_.applyPresetPoints(kept);
    for (int b = 0; b < kBins; ++b)
    {
        if (cnt[static_cast<size_t>(b)] <= 0)
            continue;
        const float x = static_cast<float>(b) / static_cast<float>(kBins - 1);
        const float y = sum[static_cast<size_t>(b)] / static_cast<float>(cnt[static_cast<size_t>(b)]);
        if (b == 0)
            curve_.movePoint(0, 0.0f, y, loopLink_);
        else if (b == kBins - 1)
            curve_.movePoint(curve_.getNumPoints() - 1, 1.0f, y, loopLink_);
        else
            curve_.addPoint(x, y, 0.0f, dsp::SegmentMode::Smooth);
    }
}

void CurveEditor::showContextMenu(juce::Point<int> screenPos, int ptIdx, int segIdx)
{
    juce::PopupMenu menu;
    const bool isInterior = (ptIdx > 0 && static_cast<size_t>(ptIdx) + 1 < curve_.getNumPoints());

    if (segIdx >= 0 && static_cast<size_t>(segIdx) + 1 < curve_.getNumPoints())
    {
        const auto curMode = curve_.getPoints()[static_cast<size_t>(segIdx)].mode;
        menu.addItem(1, "Segment: Smooth Curve", true, curMode == dsp::SegmentMode::Smooth);
        menu.addItem(2, "Segment: Linear", true, curMode == dsp::SegmentMode::Linear);
        menu.addItem(3, "Segment: Hold / Step", true, curMode == dsp::SegmentMode::Hold);
        menu.addItem(4, "Reset Segment Tension");
        menu.addSeparator();
    }

    if (isInterior)
    {
        menu.addItem(5, "Delete Control Point");
        menu.addSeparator();
    }

    menu.addItem(6, "Set All Segments Smooth");
    menu.addItem(7, "Set All Segments Linear");
    menu.addItem(8, "Flip Vertically");
    menu.addItem(9, "Mirror Horizontally");
    menu.addItem(10, "Reset Classic 4x4");
    menu.addItem(11, "Reset Flat (100% Unity)");

    juce::Component::SafePointer<CurveEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, 1, 1 }),
                       [safeThis, ptIdx, segIdx](int result)
    {
        if (safeThis == nullptr || result == 0)
            return;

        switch (result)
        {
            case 1: safeThis->curve_.setSegmentMode(static_cast<size_t>(segIdx), dsp::SegmentMode::Smooth); break;
            case 2: safeThis->curve_.setSegmentMode(static_cast<size_t>(segIdx), dsp::SegmentMode::Linear); break;
            case 3: safeThis->curve_.setSegmentMode(static_cast<size_t>(segIdx), dsp::SegmentMode::Hold); break;
            case 4: safeThis->curve_.setSegmentTension(static_cast<size_t>(segIdx), 0.0f); break;
            case 5:
                if (safeThis->curve_.removePoint(static_cast<size_t>(ptIdx)))
                    safeThis->selectedPoint_ = -1;
                break;
            case 6: safeThis->curve_.setAllSegmentModes(dsp::SegmentMode::Smooth); break;
            case 7: safeThis->curve_.setAllSegmentModes(dsp::SegmentMode::Linear); break;
            case 8: safeThis->curve_.flipVertical(); break;
            case 9: safeThis->curve_.mirrorHorizontal(); break;
            case 10: safeThis->curve_.resetToDefault(); break;
            case 11: safeThis->curve_.resetFlatUnity(); break;
            default: return;
        }
        if (safeThis->onCurveCommitted)
            safeThis->onCurveCommitted(safeThis->curve_);
        safeThis->repaint();
    });
}

} // namespace pulsearc::ui
