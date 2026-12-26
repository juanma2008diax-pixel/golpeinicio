#include "CurveData.h"

#include <algorithm>
#include <cmath>

namespace pulsearc::dsp
{

namespace
{
    constexpr float kPi = 3.14159265358979323846f;
    constexpr float kMinGap = 0.002f;

    float applyVerticalTension(float u, float tension, bool rising) noexcept
    {
        const float b = std::clamp(tension, -1.0f, 1.0f);
        if (std::abs(b) < 1.0e-4f)
            return u;

        const float exponent = std::exp(std::abs(b) * 2.5f); // 1.0 .. ~12.18
        // Positive tension always bows the curve UP vertically; negative always bows DOWN.
        const bool bowTowardsOne = rising ? (b > 0.0f) : (b < 0.0f);
        if (bowTowardsOne)
            return 1.0f - std::pow(std::max(0.0f, 1.0f - u), exponent);
        return std::pow(std::max(0.0f, u), exponent);
    }
} // namespace

CurveData::CurveData()
{
    resetToDefault();
}

CurveData::CurveData(std::vector<CurvePoint> initialPoints)
    : points_(std::move(initialPoints))
{
    normalize(false);
}

void CurveData::resetToDefault()
{
    // Classic punchy sidechain curve
    points_ = {
        { 0.00f, 0.00f, -0.35f, SegmentMode::Smooth },
        { 0.08f, 0.04f,  0.22f, SegmentMode::Smooth },
        { 0.38f, 0.85f,  0.15f, SegmentMode::Smooth },
        { 0.65f, 1.00f,  0.00f, SegmentMode::Smooth },
        { 1.00f, 0.00f,  0.00f, SegmentMode::Smooth }
    };
    // Ensure seamless loop: start near 0, recover to 1.0, sharp dip at end for click-free cycle wrap
    points_.back() = { 1.00f, 1.00f, 0.00f, SegmentMode::Smooth };
    points_[0]     = { 0.00f, 0.00f, 0.25f, SegmentMode::Smooth };
    points_[1]     = { 0.14f, 0.18f, 0.18f, SegmentMode::Smooth };
    points_[2]     = { 0.45f, 0.88f, 0.10f, SegmentMode::Smooth };
    points_[3]     = { 0.72f, 1.00f, 0.00f, SegmentMode::Smooth };
    points_[4]     = { 1.00f, 1.00f, 0.00f, SegmentMode::Smooth };
    normalize(false);
}

void CurveData::resetFlatUnity()
{
    points_ = {
        { 0.00f, 1.00f, 0.00f, SegmentMode::Linear },
        { 1.00f, 1.00f, 0.00f, SegmentMode::Linear }
    };
}

void CurveData::normalize(bool linkEndpoints)
{
    if (points_.empty())
    {
        resetFlatUnity();
        return;
    }

    for (auto& pt : points_)
    {
        pt.x = std::clamp(pt.x, 0.0f, 1.0f);
        pt.y = std::clamp(pt.y, 0.0f, 1.0f);
        pt.tension = std::clamp(pt.tension, -1.0f, 1.0f);
    }

    std::stable_sort(points_.begin(), points_.end(),
        [](const CurvePoint& a, const CurvePoint& b) { return a.x < b.x; });

    // Ensure endpoints at x=0 and x=1 exist
    if (points_.front().x > 0.0001f)
    {
        CurvePoint start = points_.front();
        start.x = 0.0f;
        points_.insert(points_.begin(), start);
    }
    else
    {
        points_.front().x = 0.0f;
    }

    if (points_.back().x < 0.9999f)
    {
        CurvePoint end = points_.back();
        end.x = 1.0f;
        points_.push_back(end);
    }
    else
    {
        points_.back().x = 1.0f;
    }

    // Clamp interior count and enforce monotonicity with slight spacing
    if (points_.size() > kMaxPoints)
    {
        const CurvePoint last = points_.back();
        points_.resize(kMaxPoints - 1);
        points_.push_back(last);
    }

    for (size_t i = 1; i + 1 < points_.size(); ++i)
    {
        const float minX = points_[i - 1].x + kMinGap;
        const float maxX = 1.0f - kMinGap * static_cast<float>(points_.size() - 1 - i);
        if (points_[i].x < minX)
            points_[i].x = std::min(minX, std::max(0.0f, maxX));
    }

    if (linkEndpoints && points_.size() >= 2)
        points_.back().y = points_.front().y;
}

int CurveData::addPoint(float x, float y, float tension, SegmentMode mode)
{
    if (points_.size() >= kMaxPoints)
        return -1;

    x = std::clamp(x, kMinGap, 1.0f - kMinGap);
    y = std::clamp(y, 0.0f, 1.0f);
    tension = std::clamp(tension, -1.0f, 1.0f);

    // Avoid duplicating an existing point right on top of x
    for (size_t i = 0; i < points_.size(); ++i)
    {
        if (std::abs(points_[i].x - x) < kMinGap)
            return static_cast<int>(i);
    }

    CurvePoint pt { x, y, tension, mode };
    auto it = std::lower_bound(points_.begin(), points_.end(), pt,
        [](const CurvePoint& a, const CurvePoint& b) { return a.x < b.x; });
    const int insertedIndex = static_cast<int>(std::distance(points_.begin(), it));
    points_.insert(it, pt);
    return insertedIndex;
}

bool CurveData::removePoint(size_t index)
{
    // Preserve loop endpoints at index 0 and last
    if (index == 0 || index + 1 >= points_.size() || points_.size() <= 2)
        return false;

    points_.erase(points_.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

void CurveData::movePoint(size_t index, float newX, float newY, bool linkEndpoints)
{
    if (index >= points_.size())
        return;

    newY = std::clamp(newY, 0.0f, 1.0f);
    points_[index].y = newY;

    if (index == 0)
    {
        points_[0].x = 0.0f;
        if (linkEndpoints && points_.size() >= 2)
            points_.back().y = newY;
    }
    else if (index + 1 == points_.size())
    {
        points_.back().x = 1.0f;
        if (linkEndpoints && points_.size() >= 2)
            points_.front().y = newY;
    }
    else
    {
        const float minX = points_[index - 1].x + kMinGap;
        const float maxX = points_[index + 1].x - kMinGap;
        points_[index].x = std::clamp(newX, minX, std::max(minX, maxX));
    }
}

void CurveData::setSegmentTension(size_t segmentIndex, float tension)
{
    if (segmentIndex + 1 >= points_.size())
        return;
    points_[segmentIndex].tension = std::clamp(tension, -1.0f, 1.0f);
}

void CurveData::setSegmentMode(size_t segmentIndex, SegmentMode mode)
{
    if (segmentIndex + 1 >= points_.size())
        return;
    points_[segmentIndex].mode = mode;
}

void CurveData::setAllSegmentModes(SegmentMode mode)
{
    for (size_t i = 0; i + 1 < points_.size(); ++i)
        points_[i].mode = mode;
}

void CurveData::flipVertical()
{
    for (auto& pt : points_)
    {
        pt.y = 1.0f - pt.y;
        pt.tension = -pt.tension;
    }
}

void CurveData::mirrorHorizontal()
{
    if (points_.size() < 2)
        return;

    std::vector<CurvePoint> mirrored;
    mirrored.reserve(points_.size());

    for (size_t i = points_.size(); i-- > 0;)
    {
        CurvePoint p;
        p.x = 1.0f - points_[i].x;
        p.y = points_[i].y;
        if (i > 0)
        {
            p.tension = points_[i - 1].tension;
            p.mode = points_[i - 1].mode;
        }
        else
        {
            p.tension = 0.0f;
            p.mode = SegmentMode::Smooth;
        }
        mirrored.push_back(p);
    }

    points_ = std::move(mirrored);
    normalize(false);
}

void CurveData::shiftPhase(float deltaX)
{
    if (points_.size() < 2)
        return;

    const float shift = deltaX - std::floor(deltaX);
    if (shift < 1.0e-5f || shift > 1.0f - 1.0e-5f)
        return;

    const float boundaryVal = evaluate(1.0f - shift);
    std::vector<CurvePoint> shifted;
    shifted.reserve(points_.size() + 2);
    shifted.push_back({ 0.0f, boundaryVal, 0.0f, SegmentMode::Smooth });

    for (size_t i = 0; i + 1 < points_.size(); ++i)
    {
        float nx = points_[i].x + shift;
        if (nx >= 1.0f)
            nx -= 1.0f;
        if (nx > kMinGap && nx < 1.0f - kMinGap)
            shifted.push_back({ nx, points_[i].y, points_[i].tension, points_[i].mode });
    }

    shifted.push_back({ 1.0f, boundaryVal, 0.0f, SegmentMode::Smooth });
    points_ = std::move(shifted);
    normalize(true);
}

void CurveData::applyPresetPoints(const std::vector<CurvePoint>& pts)
{
    points_ = pts;
    normalize(false);
}

float CurveData::evaluateSegment(const CurvePoint& p0, const CurvePoint& p1, float u) noexcept
{
    u = std::clamp(u, 0.0f, 1.0f);

    if (p0.mode == SegmentMode::Hold)
        return (u >= 1.0f) ? p1.y : p0.y;

    const bool rising = (p1.y >= p0.y);
    float shaped = u;

    if (p0.mode == SegmentMode::Smooth)
    {
        // Cosine S-curve base when tension is near zero, smoothly warped by vertical tension
        shaped = 0.5f - 0.5f * std::cos(kPi * u);
    }

    shaped = applyVerticalTension(shaped, p0.tension, rising);
    return std::clamp(p0.y + (p1.y - p0.y) * shaped, 0.0f, 1.0f);
}

float CurveData::evaluate(float t) const noexcept
{
    if (points_.empty())
        return 1.0f;
    if (points_.size() == 1)
        return points_.front().y;

    t = std::clamp(t, 0.0f, 1.0f);

    if (t <= points_.front().x)
        return points_.front().y;
    if (t >= points_.back().x)
        return points_.back().y;

    // Binary search for segment [p0, p1] containing t
    size_t lo = 0;
    size_t hi = points_.size() - 1;
    while (lo + 1 < hi)
    {
        const size_t mid = lo + (hi - lo) / 2;
        if (points_[mid].x <= t)
            lo = mid;
        else
            hi = mid;
    }

    const CurvePoint& p0 = points_[lo];
    const CurvePoint& p1 = points_[hi];
    const float span = p1.x - p0.x;
    if (span <= 1.0e-6f)
        return p1.y;

    return evaluateSegment(p0, p1, (t - p0.x) / span);
}

void CurveData::bakeToLut(std::array<float, kLutSize>& destLut) const noexcept
{
    constexpr float invMax = 1.0f / static_cast<float>(kLutSize - 1);
    for (size_t i = 0; i < kLutSize; ++i)
        destLut[i] = evaluate(static_cast<float>(i) * invMax);
}

juce::var CurveData::toVar() const
{
    juce::Array<juce::var> arr;
    arr.ensureStorageAllocated(static_cast<int>(points_.size()));

    for (const auto& pt : points_)
    {
        auto* obj = new juce::DynamicObject();
        obj->setProperty("x", static_cast<double>(pt.x));
        obj->setProperty("y", static_cast<double>(pt.y));
        obj->setProperty("tension", static_cast<double>(pt.tension));
        obj->setProperty("mode", static_cast<int>(pt.mode));
        arr.add(juce::var(obj));
    }

    return juce::var(arr);
}

CurveData CurveData::fromVar(const juce::var& v)
{
    CurveData result;
    if (!v.isArray())
        return result;

    const auto* arr = v.getArray();
    if (arr == nullptr || arr->isEmpty())
        return result;

    std::vector<CurvePoint> pts;
    pts.reserve(static_cast<size_t>(arr->size()));

    for (const auto& item : *arr)
    {
        if (auto* obj = item.getDynamicObject())
        {
            CurvePoint pt;
            pt.x = static_cast<float>(static_cast<double>(obj->getProperty("x")));
            pt.y = static_cast<float>(static_cast<double>(obj->getProperty("y")));
            pt.tension = static_cast<float>(static_cast<double>(obj->getProperty("tension")));
            const int modeInt = static_cast<int>(obj->getProperty("mode"));
            if (modeInt == static_cast<int>(SegmentMode::Linear))
                pt.mode = SegmentMode::Linear;
            else if (modeInt == static_cast<int>(SegmentMode::Hold))
                pt.mode = SegmentMode::Hold;
            else
                pt.mode = SegmentMode::Smooth;
            pts.push_back(pt);
        }
    }

    if (pts.size() >= 2)
        result.applyPresetPoints(pts);

    return result;
}

} // namespace pulsearc::dsp
