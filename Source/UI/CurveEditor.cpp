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
    return getLocalBounds().toFloat().withTrimmedLeft(42.0f).withTrimmedRight(14.0f)
                                     .withTrimmedTop(20.0f).withTrimmedBottom(24.0f);
}

juce::Point<float> CurveEditor::curveToScreen(float x, float y) const noexcept
{
    const auto plot = getPlotArea();
    return {
        plot.getX() + std::clamp(x, 0.0f, 1.0f) * plot.getWidth(),
        plot.getBottom() - std::clamp(y, 0.0f, 1.0f) * plot.getHeight()
    };
}

juce::Point<float> CurveEditor::screenToCurve(juce::Point<float> p) const noexcept
{
    const auto plot = getPlotArea();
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
            continue; // Too narrow for tension diamond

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
    const juce::Colour accent = (activeChannel_ == 0) ? Theme::cyan : Theme::purpleBright;
    const juce::Colour secAccent = (activeChannel_ == 0) ? Theme::purple : Theme::cyan;

    // Outer recessed canvas frame
    Theme::drawCard(g, full, 8.0f, Theme::bgCanvas, Theme::borderSubtle);

    // Subtle interior vignette gradient
    juce::ColourGradient bgGrad(juce::Colour(0xFF10141F), plot.getCentreX(), plot.getY(),
                                Theme::bgCanvas, plot.getCentreX(), plot.getBottom(), false);
    g.setGradientFill(bgGrad);
    g.fillRoundedRectangle(plot, 4.0f);

    // Clip dynamic layers strictly to plot box
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(plot.toNearestInt());

        // 1. Grid lines (horizontal gain levels + vertical time subdivisions)
        if (showGrid_)
        {
            const std::array<float, 5> gainMarks { 1.0f, 0.5012f, 0.2512f, 0.0631f, 0.0f }; // 0, -6, -12, -24, -inf dB
            for (size_t i = 0; i < gainMarks.size(); ++i)
            {
                const float py = curveToScreen(0.0f, gainMarks[i]).y;
                g.setColour(i == 0 ? Theme::borderStrong.withAlpha(0.65f) : Theme::borderSubtle.withAlpha(0.55f));
                g.drawHorizontalLine(static_cast<int>(std::round(py)), plot.getX(), plot.getRight());
            }

            // Linear quarter-height faint lines for easier visual balance
            for (int i = 1; i < 4; ++i)
            {
                const float py = plot.getBottom() - (static_cast<float>(i) * 0.25f) * plot.getHeight();
                g.setColour(Theme::borderSubtle.withAlpha(0.22f));
                g.drawHorizontalLine(static_cast<int>(std::round(py)), plot.getX(), plot.getRight());
            }

            const int divs = std::max(4, gridSubdiv_);
            for (int i = 0; i <= divs; ++i)
            {
                const float frac = static_cast<float>(i) / static_cast<float>(divs);
                const float px = plot.getX() + frac * plot.getWidth();
                const bool isMajor = (i % (divs / 4) == 0);
                g.setColour(isMajor ? Theme::borderStrong.withAlpha(0.60f) : Theme::borderSubtle.withAlpha(0.32f));
                g.drawVerticalLine(static_cast<int>(std::round(px)), plot.getY(), plot.getBottom());
            }
        }

        // 2. Live phase-aligned waveform scope behind the curve
        if (showWaveform_)
        {
            const float centerY = plot.getBottom();
            const float maxH = plot.getHeight() * 0.92f;
            juce::Path dryPath;
            juce::Path wetPath;
            dryPath.startNewSubPath(plot.getX(), centerY);
            wetPath.startNewSubPath(plot.getX(), centerY);

            constexpr size_t N = dsp::PhaseScopeBuffer::kNumBins;
            for (size_t i = 0; i < N; ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(N - 1);
                const float x = plot.getX() + t * plot.getWidth();
                const float dryH = std::min(1.0f, dryScope_[i]) * maxH;
                const float wetH = std::min(1.0f, wetScope_[i]) * maxH;
                dryPath.lineTo(x, centerY - dryH);
                wetPath.lineTo(x, centerY - wetH);
            }
            dryPath.lineTo(plot.getRight(), centerY);
            wetPath.lineTo(plot.getRight(), centerY);
            dryPath.closeSubPath();
            wetPath.closeSubPath();

            g.setColour(Theme::textMuted.withAlpha(0.16f));
            g.fillPath(dryPath);
            g.setColour(Theme::textSecondary.withAlpha(0.18f));
            g.strokePath(dryPath, juce::PathStrokeType(1.0f));

            juce::ColourGradient wetGrad(accent.withAlpha(0.28f), plot.getCentreX(), plot.getY(),
                                         accent.withAlpha(0.05f), plot.getCentreX(), plot.getBottom(), false);
            g.setGradientFill(wetGrad);
            g.fillPath(wetPath);
        }

        // 3. Inactive secondary curve ghost (when Dual L/R or Mid/Side mode)
        if (showSecondary_)
        {
            juce::Path secPath;
            constexpr int steps = 220;
            for (int i = 0; i <= steps; ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(steps);
                const float y = secondaryCurve_.evaluate(t);
                const auto pt = curveToScreen(t, y);
                if (i == 0) secPath.startNewSubPath(pt);
                else secPath.lineTo(pt);
            }
            g.setColour(secAccent.withAlpha(0.38f));
            g.strokePath(secPath, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 4. Build effective curve path (raw editable + depth preview!)
        constexpr int kSteps = 320;
        juce::Path rawLine;
        juce::Path underFill;
        juce::Path duckMask;

        underFill.startNewSubPath(plot.getX(), plot.getBottom());
        duckMask.startNewSubPath(plot.getX(), plot.getY());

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
            duckMask.lineTo(ptEff);
        }

        underFill.lineTo(plot.getRight(), plot.getBottom());
        underFill.closeSubPath();
        duckMask.lineTo(plot.getRight(), plot.getY());
        duckMask.closeSubPath();

        // Translucent purple gain-reduction mask above the effective curve
        juce::ColourGradient maskGrad(Theme::purple.withAlpha(0.18f), plot.getCentreX(), plot.getY(),
                                      Theme::purple.withAlpha(0.03f), plot.getCentreX(), plot.getBottom(), false);
        g.setGradientFill(maskGrad);
        g.fillPath(duckMask);

        // Soft neon fill under raw curve
        juce::ColourGradient fillGrad(accent.withAlpha(0.24f), plot.getCentreX(), plot.getY(),
                                      accent.withAlpha(0.02f), plot.getCentreX(), plot.getBottom(), false);
        g.setGradientFill(fillGrad);
        g.fillPath(underFill);

        // Show faint dashed/thin effective line when Depth or Mix < 100%
        if (effAmt < 0.99f)
        {
            g.setColour(accent.withAlpha(0.45f));
            g.strokePath(effLine, juce::PathStrokeType(1.3f));
        }

        // Glow pass + crisp core curve stroke
        g.setColour(accent.withAlpha(0.14f));
        g.strokePath(rawLine, juce::PathStrokeType(8.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(accent.withAlpha(0.32f));
        g.strokePath(rawLine, juce::PathStrokeType(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(accent.brighter(0.3f));
        g.strokePath(rawLine, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // 5. Animated Playhead + Trail + Riding Spark Dot
        const float playX = plot.getX() + static_cast<float>(playPhase_) * plot.getWidth();
        const float trailW = std::min(playX - plot.getX(), plot.getWidth() * 0.14f);
        if (trailW > 2.0f)
        {
            juce::ColourGradient trail(accent.withAlpha(0.0f), playX - trailW, plot.getCentreY(),
                                       accent.withAlpha(0.16f), playX, plot.getCentreY(), false);
            g.setGradientFill(trail);
            g.fillRect(playX - trailW, plot.getY(), trailW, plot.getHeight());
        }

        g.setColour(accent.withAlpha(0.35f));
        g.fillRect(playX - 2.0f, plot.getY(), 4.0f, plot.getHeight());
        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.drawVerticalLine(static_cast<int>(std::round(playX)), plot.getY(), plot.getBottom());

        const float playCurveY = curve_.evaluate(static_cast<float>(playPhase_));
        const float playEffY = 1.0f - effAmt * (1.0f - playCurveY);
        const auto sparkPt = curveToScreen(static_cast<float>(playPhase_), playEffY);
        g.setColour(accent.withAlpha(0.45f));
        g.fillEllipse(sparkPt.x - 10.0f, sparkPt.y - 10.0f, 20.0f, 20.0f);
        g.setColour(accent);
        g.fillEllipse(sparkPt.x - 5.5f, sparkPt.y - 5.5f, 11.0f, 11.0f);
        g.setColour(juce::Colours::white);
        g.fillEllipse(sparkPt.x - 2.8f, sparkPt.y - 2.8f, 5.6f, 5.6f);

        // Draw mode indicator pill inside canvas corner
        if (drawMode_)
        {
            const juce::Rectangle<float> pill(plot.getRight() - 94.0f, plot.getY() + 8.0f, 86.0f, 20.0f);
            g.setColour(Theme::purple.withAlpha(0.28f));
            g.fillRoundedRectangle(pill, 10.0f);
            g.setColour(Theme::purpleBright);
            g.drawRoundedRectangle(pill, 10.0f, 1.0f);
            g.setFont(Theme::font(9.5f, true));
            g.setColour(juce::Colours::white);
            g.drawFittedText("DRAW MODE", pill.toNearestInt(), juce::Justification::centred, 1);
        }
    }

    // Plot inner border
    g.setColour(Theme::borderStrong.withAlpha(0.65f));
    g.drawRoundedRectangle(plot, 4.0f, 1.0f);

    // 6. Midpoint Tension Diamonds (drawn unclipped so 0dB / -inf edges stay crisp)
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
        const float r = hot ? 5.6f : 3.9f;

        juce::Path diamond;
        diamond.startNewSubPath(tp.x, tp.y - r);
        diamond.lineTo(tp.x + r, tp.y);
        diamond.lineTo(tp.x, tp.y + r);
        diamond.lineTo(tp.x - r, tp.y);
        diamond.closeSubPath();

        g.setColour(hot ? Theme::purpleBright : Theme::bgOuter);
        g.fillPath(diamond);
        g.setColour(hot ? juce::Colours::white : Theme::purpleBright.withAlpha(0.85f));
        g.strokePath(diamond, juce::PathStrokeType(hot ? 1.8f : 1.2f));
    }

    // 7. Control Points (drawn unclipped so boundary nodes are full circles)
    for (size_t i = 0; i < pts.size(); ++i)
    {
        const auto sp = curveToScreen(pts[i].x, pts[i].y);
        const bool isSel = (static_cast<int>(i) == selectedPoint_);
        const bool isHov = (static_cast<int>(i) == hoveredPoint_);
        const bool isEnd = (i == 0 || i + 1 == pts.size());

        const float r = (isSel || isHov) ? 7.2f : (isEnd ? 5.8f : 5.4f);

        if (isSel || isHov)
        {
            g.setColour(accent.withAlpha(0.32f));
            g.fillEllipse(sp.x - r - 4.5f, sp.y - r - 4.5f, (r + 4.5f) * 2.0f, (r + 4.5f) * 2.0f);
        }

        g.setColour(Theme::bgOuter);
        g.fillEllipse(sp.x - r, sp.y - r, r * 2.0f, r * 2.0f);

        g.setColour(isSel ? juce::Colours::white : accent.brighter(0.25f));
        g.drawEllipse(sp.x - r, sp.y - r, r * 2.0f, r * 2.0f, isSel ? 2.2f : 1.8f);

        if (isSel || isHov)
        {
            g.setColour(accent);
            g.fillEllipse(sp.x - 2.6f, sp.y - 2.6f, 5.2f, 5.2f);
        }
    }

    // 8. Hover Crosshair + Floating Readout Badge
    if (hasMouseHover_ && plot.contains(hoverPos_) && dragKind_ != DragKind::Freehand)
    {
        g.setColour(Theme::textMuted.withAlpha(0.30f));
        g.drawHorizontalLine(static_cast<int>(hoverPos_.y), plot.getX(), plot.getRight());
        g.drawVerticalLine(static_cast<int>(hoverPos_.x), plot.getY(), plot.getBottom());

        const auto cv = screenToCurve(hoverPos_);
        const float db = dsp::gainToDb(cv.y);
        const juce::String dbStr = (cv.y <= 0.002f) ? "-inf dB" : (juce::String(db, 1) + " dB");
        const juce::String readout = (dragKind_ == DragKind::Tension && dragTensionSeg_ >= 0)
            ? ("TENSION: " + juce::String(curve_.getPoints()[static_cast<size_t>(dragTensionSeg_)].tension, 2))
            : (juce::String(cv.x * 100.0f, 1) + "%  |  " + dbStr + " (" + juce::String(juce::roundToInt(cv.y * 100.0f)) + "%)");

        const float bw = 138.0f;
        const float bh = 20.0f;
        float bx = hoverPos_.x + 12.0f;
        float by = hoverPos_.y - 26.0f;
        if (bx + bw > plot.getRight() - 4.0f) bx = hoverPos_.x - bw - 12.0f;
        if (by < plot.getY() + 4.0f) by = hoverPos_.y + 12.0f;

        g.setColour(Theme::bgCardRaised.withAlpha(0.92f));
        g.fillRoundedRectangle(bx, by, bw, bh, 4.0f);
        g.setColour(accent.withAlpha(0.55f));
        g.drawRoundedRectangle(bx, by, bw, bh, 4.0f, 0.9f);
        g.setFont(Theme::monoFont(9.5f, true));
        g.setColour(Theme::textPrimary);
        g.drawFittedText(readout, static_cast<int>(bx), static_cast<int>(by),
                         static_cast<int>(bw), static_cast<int>(bh), juce::Justification::centred, 1);
    }

    // 9. Axis Labels (Gain dB left gutter + Time fraction bottom gutter)
    g.setFont(Theme::monoFont(9.5f, false));
    g.setColour(Theme::textMuted);

    const std::pair<float, const char*> yLabels[] = {
        { 1.0000f, " 0dB" },
        { 0.5012f, "-6dB" },
        { 0.2512f, "-12" },
        { 0.0631f, "-24" },
        { 0.0000f, "-inf" }
    };
    for (const auto& [val, txt] : yLabels)
    {
        const float py = curveToScreen(0.0f, val).y;
        g.drawFittedText(txt, 4, static_cast<int>(py - 7.0f), 34, 14, juce::Justification::centredRight, 1);
    }

    const int safeDiv = std::clamp(divisionIdx_, 0, static_cast<int>(kDivisions.size()) - 1);
    const char* divText = kDivisions[static_cast<size_t>(safeDiv)].label;
    const char* pctLabels[4] = { "0%", "25%", "50%", "75%" };
    for (int i = 0; i <= 4; ++i)
    {
        const float frac = static_cast<float>(i) * 0.25f;
        const float px = plot.getX() + frac * plot.getWidth();
        const juce::String lbl = (i == 4) ? ("[" + juce::String(divText) + "]") : juce::String(pctLabels[i]);
        g.setColour(i == 4 ? accent.withAlpha(0.85f) : Theme::textMuted);
        g.drawFittedText(lbl, static_cast<int>(px - (i == 4 ? 32.0f : 18.0f)), static_cast<int>(plot.getBottom() + 5.0f),
                         (i == 4 ? 42 : 36), 14, i == 4 ? juce::Justification::centredRight : juce::Justification::centred, 1);
    }

    // Subtle hint in top header strip above plot
    if (full.getWidth() > 480.0f)
    {
        g.setFont(Theme::font(9.0f, false));
        g.setColour(Theme::textMuted.withAlpha(0.72f));
        g.drawFittedText("Double-click: add / remove point   |   Drag diamond: bend tension   |   Right-click: options",
                         static_cast<int>(plot.getX()), static_cast<int>(full.getY() + 3.0f),
                         static_cast<int>(plot.getWidth()), 14, juce::Justification::centredRight, 1);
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
        const float dy = dragStartMouseY_ - pos.y; // Drag UP => positive tension (bends UP)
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
        // Delete interior control point on double click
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

    // Bin freehand samples into 24 horizontal buckets for a clean editable curve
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

    // Remove existing interior points within the painted span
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
            curve_.addPoint(x, y, 0.0f, dsp::SegmentMode::Linear);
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
    menu.addItem(10, "Reset Classic Sidechain");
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
