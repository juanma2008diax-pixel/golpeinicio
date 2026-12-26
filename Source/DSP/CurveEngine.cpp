#include "CurveEngine.h"

#include <algorithm>

namespace pulsearc::dsp
{

CurveEngine::CurveEngine()
{
    CurveData defaultCurve;
    Lut baked {};
    defaultCurve.bakeToLut(baked);
    channels_[0].init(baked);
    channels_[1].init(baked);
}

void CurveEngine::prepare(double sampleRate) noexcept
{
    const double sr = (sampleRate > 1.0) ? sampleRate : 44100.0;
    // ~3 ms crossfade when switching curves live to avoid clicks without smearing shape
    crossfadeSamples_ = std::max(16, static_cast<int>(sr * 0.003));
}

void CurveEngine::publishCurve(int channel, const CurveData& curve) noexcept
{
    if (channel < 0 || channel > 1)
        return;

    Lut baked {};
    curve.bakeToLut(baked);
    channels_[static_cast<size_t>(channel)].publish(baked);
}

void CurveEngine::pullUpdates() noexcept
{
    channels_[0].pull(crossfadeSamples_);
    channels_[1].pull(crossfadeSamples_);
}

float CurveEngine::evaluate(int channel, double phase) noexcept
{
    const int idx = (channel == 1) ? 1 : 0;
    return channels_[static_cast<size_t>(idx)].eval(phase);
}

float CurveEngine::evaluateImmediate(int channel, double phase) const noexcept
{
    const int idx = (channel == 1) ? 1 : 0;
    return channels_[static_cast<size_t>(idx)].evalImmediate(phase);
}

} // namespace pulsearc::dsp
