#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace pulsearc::dsp
{

enum class SegmentMode : int
{
    Smooth = 0,
    Linear = 1,
    Hold   = 2
};

struct CurvePoint
{
    float x = 0.0f;           // Normalized cycle time [0.0, 1.0]
    float y = 1.0f;           // Normalized linear gain [0.0, 1.0]
    float tension = 0.0f;     // Vertical segment bend [-1.0, +1.0] (positive bends upward)
    SegmentMode mode = SegmentMode::Smooth;

    bool operator==(const CurvePoint& other) const noexcept
    {
        return std::abs(x - other.x) < 1.0e-5f
            && std::abs(y - other.y) < 1.0e-5f
            && std::abs(tension - other.tension) < 1.0e-5f
            && mode == other.mode;
    }
};

/** Editable envelope curve model with smooth/linear/hold interpolation and tension shaping. */
class CurveData
{
public:
    static constexpr size_t kMaxPoints = 64;
    static constexpr size_t kLutSize   = 2048;

    CurveData();
    explicit CurveData(std::vector<CurvePoint> initialPoints);

    void resetToDefault();
    void resetFlatUnity();
    void normalize(bool linkEndpoints = false);

    const std::vector<CurvePoint>& getPoints() const noexcept { return points_; }
    std::vector<CurvePoint>& getMutablePoints() noexcept { return points_; }
    size_t getNumPoints() const noexcept { return points_.size(); }

    int addPoint(float x, float y, float tension = 0.0f, SegmentMode mode = SegmentMode::Smooth);
    bool removePoint(size_t index);
    void movePoint(size_t index, float newX, float newY, bool linkEndpoints);
    void setSegmentTension(size_t segmentIndex, float tension);
    void setSegmentMode(size_t segmentIndex, SegmentMode mode);
    void setAllSegmentModes(SegmentMode mode);

    // Musical transform utilities
    void flipVertical();
    void mirrorHorizontal();
    void shiftPhase(float deltaX);
    void applyPresetPoints(const std::vector<CurvePoint>& pts);

    /** Evaluates gain [0, 1] at normalized phase t in [0, 1]. */
    float evaluate(float t) const noexcept;

    /** Bakes the curve into a fixed-size LUT for ultra-fast O(1) real-time audio lookup. */
    void bakeToLut(std::array<float, kLutSize>& destLut) const noexcept;

    /** Evaluates a single segment between p0 and p1 for normalized u in [0, 1]. */
    static float evaluateSegment(const CurvePoint& p0, const CurvePoint& p1, float u) noexcept;

    /** JSON serialization helpers. */
    juce::var toVar() const;
    static CurveData fromVar(const juce::var& v);

    bool operator==(const CurveData& other) const noexcept { return points_ == other.points_; }
    bool operator!=(const CurveData& other) const noexcept { return !(*this == other); }

private:
    std::vector<CurvePoint> points_;
};

} // namespace pulsearc::dsp
