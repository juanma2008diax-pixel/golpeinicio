#pragma once

#include "../DSP/CurveData.h"
#include "../DSP/Metering.h"
#include "../ParameterIDs.h"
#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <algorithm>
#include <array>
#include <functional>

namespace pulsearc::ui
{

/** Interactive high-DPI volume envelope curve editor with tension handles,
    grid snapping, freehand drawing, waveform overlay, dual-channel ghosting,
    and animated playhead indicator. */
class CurveEditor final : public juce::Component
{
public:
    CurveEditor();

    void setCurveData(const dsp::CurveData& activeCurve, const dsp::CurveData& secondaryCurve, bool showSecondary);
    void setActiveChannel(int channel) noexcept; // 0 = Cyan (Linked/L/Mid), 1 = Purple (R/Side)
    void setPlaybackState(double phase, float depth, float mix, float timingOffset, int divisionIdx) noexcept;
    void setWaveformData(const std::array<float, dsp::PhaseScopeBuffer::kNumBins>& dry,
                         const std::array<float, dsp::PhaseScopeBuffer::kNumBins>& wet) noexcept;

    void setSnapX(bool on) noexcept { snapX_ = on; repaint(); }
    void setSnapY(bool on) noexcept { snapY_ = on; repaint(); }
    void setLoopLink(bool on) noexcept { loopLink_ = on; }
    void setShowGrid(bool on) noexcept { showGrid_ = on; repaint(); }
    void setShowWaveform(bool on) noexcept { showWaveform_ = on; repaint(); }
    void setGridSubdivisions(int subdiv) noexcept { gridSubdiv_ = std::max(2, subdiv); repaint(); }
    void setDrawMode(bool on) noexcept { drawMode_ = on; setMouseCursor(on ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor); repaint(); }
    void setShowEndBadge(bool on) noexcept { showEndBadge_ = on; repaint(); }

    bool getDrawMode() const noexcept { return drawMode_; }
    int getSelectedPointIndex() const noexcept { return selectedPoint_; }
    dsp::SegmentMode getSelectedSegmentMode() const noexcept;
    void setSelectedSegmentMode(dsp::SegmentMode mode);

    // Callbacks back to Editor/Processor
    std::function<void(const dsp::CurveData&)> onCurveChangedLive;  // continuous during drag
    std::function<void(const dsp::CurveData&)> onCurveCommitted;    // mouseUp / menu action (pushes undo)
    std::function<void()> onUndoRequested;
    std::function<void()> onRedoRequested;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    juce::Rectangle<float> getPlotArea() const noexcept;
    juce::Point<float> curveToScreen(float x, float y) const noexcept;
    juce::Point<float> screenToCurve(juce::Point<float> p) const noexcept;
    juce::Point<float> getTensionHandlePos(size_t segIdx) const noexcept;

    int hitTestPoint(juce::Point<float> pos, float radius = 12.0f) const noexcept;
    int hitTestTensionHandle(juce::Point<float> pos, float radius = 11.0f) const noexcept;

    float snapCoordX(float x) const noexcept;
    float snapCoordY(float y) const noexcept;

    void showContextMenu(juce::Point<int> screenPos, int ptIdx, int segIdx);
    void simplifyFreehandAndApply();

    dsp::CurveData curve_;
    dsp::CurveData secondaryCurve_;
    bool showSecondary_ = false;
    int activeChannel_ = 0;

    double playPhase_ = 0.0;
    float depth_ = 1.0f;
    float mix_ = 1.0f;
    float timingOffset_ = 0.0f;
    int divisionIdx_ = static_cast<int>(BeatDivision::Div_1_4);

    std::array<float, dsp::PhaseScopeBuffer::kNumBins> dryScope_ {};
    std::array<float, dsp::PhaseScopeBuffer::kNumBins> wetScope_ {};

    bool snapX_ = true;
    bool snapY_ = false;
    bool loopLink_ = false;
    bool showGrid_ = true;
    bool showWaveform_ = true;
    int gridSubdiv_ = 16;
    bool drawMode_ = false;
    bool showEndBadge_ = false;

    enum class DragKind { None, Point, Tension, Freehand };
    DragKind dragKind_ = DragKind::None;
    int selectedPoint_ = -1;
    int hoveredPoint_ = -1;
    int dragTensionSeg_ = -1;
    int hoveredTensionSeg_ = -1;
    float dragStartTension_ = 0.0f;
    float dragStartMouseY_ = 0.0f;
    bool hasMouseHover_ = false;
    juce::Point<float> hoverPos_ {};
    bool dirtyDuringDrag_ = false;

    std::vector<juce::Point<float>> freehandStroke_;
};

} // namespace pulsearc::ui
