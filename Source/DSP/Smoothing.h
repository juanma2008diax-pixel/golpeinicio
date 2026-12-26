#pragma once

#include <algorithm>
#include <cmath>

namespace pulsearc::dsp
{

/** Guards audio samples against NaN, Inf, and subnormal/denormal values. */
inline float sanitizeSample(float x) noexcept
{
    if (!std::isfinite(x))
        return 0.0f;
    // Flush denormals (< ~1e-24) to zero
    if (std::abs(x) < 1.0e-24f)
        return 0.0f;
    return x;
}

/** Converts decibels to linear amplitude gain. */
inline float dbToGain(float dB) noexcept
{
    if (dB <= -96.0f)
        return 0.0f;
    return std::pow(10.0f, dB * 0.05f);
}

/** Converts linear amplitude gain to decibels (floored at -96 dB). */
inline float gainToDb(float gain) noexcept
{
    if (gain <= 1.584893e-5f)
        return -96.0f;
    return 20.0f * std::log10(gain);
}

/** Wraps any floating-point phase value cleanly into [0.0, 1.0). */
inline double wrapPhase(double phase) noexcept
{
    phase -= std::floor(phase);
    if (phase >= 1.0 || !std::isfinite(phase))
        return 0.0;
    if (phase < 0.0)
        return 0.0;
    return phase;
}

/** Soft limiter curve used only when the optional Soft Clip toggle is enabled. */
inline float softClipSample(float x) noexcept
{
    constexpr float threshold = 0.92f;
    const float absX = std::abs(x);
    if (absX <= threshold)
        return x;
    const float excess = (absX - threshold) / (1.0f - threshold);
    const float shaped = threshold + (1.0f - threshold) * std::tanh(excess);
    return (x >= 0.0f) ? shaped : -shaped;
}

/** One-pole exponential smoother for click-free control parameter transitions. */
class OnePoleSmoother
{
public:
    void prepare(double sampleRate, float smoothingTimeMs) noexcept
    {
        sampleRate_ = (sampleRate > 1.0) ? sampleRate : 44100.0;
        setTimeMs(smoothingTimeMs);
    }

    void setTimeMs(float smoothingTimeMs) noexcept
    {
        const float timeSec = std::max(0.0001f, smoothingTimeMs * 0.001f);
        coeff_ = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate_ * timeSec));
    }

    void reset(float value) noexcept
    {
        current_ = value;
        target_ = value;
    }

    void setTarget(float target) noexcept
    {
        target_ = target;
    }

    float getNext() noexcept
    {
        current_ += coeff_ * (target_ - current_);
        if (std::abs(target_ - current_) < 1.0e-7f)
            current_ = target_;
        return current_;
    }

    float getCurrent() const noexcept { return current_; }
    float getTarget() const noexcept { return target_; }

private:
    double sampleRate_ = 44100.0;
    float coeff_ = 0.05f;
    float current_ = 0.0f;
    float target_ = 0.0f;
};

/** Asymmetric ballistic smoother (independent attack/down and release/up rates)
    for click-free gain-envelope shaping without losing transient punch. */
class AsymmetricGainSmoother
{
public:
    void prepare(double sampleRate) noexcept
    {
        sampleRate_ = (sampleRate > 1.0) ? sampleRate : 44100.0;
        setAttackReleaseMs(2.0f, 12.0f);
    }

    void setAttackReleaseMs(float attackMs, float releaseMs) noexcept
    {
        // Note: For a volume ducker envelope, dropping gain downward is the duck "attack"
        // and recovering gain upward toward 1.0 is the "release".
        const float attSec = std::max(0.00005f, attackMs * 0.001f);
        const float relSec = std::max(0.0001f, releaseMs * 0.001f);
        // Multiply time constant slightly so ~90% settling matches the user-displayed ms value
        attackCoeff_  = 1.0f - std::exp(-2.302585f / static_cast<float>(sampleRate_ * attSec));
        releaseCoeff_ = 1.0f - std::exp(-2.302585f / static_cast<float>(sampleRate_ * relSec));
    }

    void reset(float initialGain = 1.0f) noexcept
    {
        current_ = initialGain;
    }

    float process(float targetGain) noexcept
    {
        const float coeff = (targetGain < current_) ? attackCoeff_ : releaseCoeff_;
        current_ += coeff * (targetGain - current_);
        if (std::abs(targetGain - current_) < 1.0e-6f)
            current_ = targetGain;
        return std::clamp(current_, 0.0f, 1.0f);
    }

    float getCurrent() const noexcept { return current_; }

private:
    double sampleRate_ = 44100.0;
    float attackCoeff_ = 0.1f;
    float releaseCoeff_ = 0.02f;
    float current_ = 1.0f;
};

} // namespace pulsearc::dsp
