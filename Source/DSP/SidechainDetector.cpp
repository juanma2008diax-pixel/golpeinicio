#include "SidechainDetector.h"
#include "Smoothing.h"

#include <algorithm>
#include <cmath>

namespace pulsearc::dsp
{

namespace
{
    constexpr float kTwoPi = 6.28318530717958647692f;
}

void SidechainDetector::prepare(double sampleRate) noexcept
{
    sampleRate_ = (sampleRate > 1.0) ? sampleRate : 44100.0;
    lpCoeff_ = 1.0f - std::exp(-kTwoPi * 190.0f / static_cast<float>(sampleRate_));
    hpCoeff_ = 1.0f - std::exp(-kTwoPi * 2200.0f / static_cast<float>(sampleRate_));

    fastAttackCoeff_  = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate_ * 0.0004));
    slowAttackCoeff_  = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate_ * 0.035));
    slowReleaseCoeff_ = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate_ * 0.180));

    setParams(params_);
    reset();
}

void SidechainDetector::reset() noexcept
{
    lpState1_ = 0.0f;
    lpState2_ = 0.0f;
    hpState1_ = 0.0f;
    fastEnv_ = 0.0f;
    slowEnv_ = 0.0f;
    holdSamplesRemaining_ = 0;
    armed_ = true;
}

void SidechainDetector::setParams(const SidechainParams& params) noexcept
{
    params_ = params;
    thresholdLin_ = dbToGain(std::clamp(params_.thresholdDb, -60.0f, 0.0f));
    const float relSec = std::max(0.005f, params_.releaseMs * 0.001f);
    fastReleaseCoeff_ = 1.0f - std::exp(-2.302585f / static_cast<float>(sampleRate_ * relSec));
    holdSamples_ = std::max(1, static_cast<int>(std::clamp(params_.holdMs, 1.0f, 500.0f) * 0.001f * static_cast<float>(sampleRate_)));
}

bool SidechainDetector::processSample(float sidechainSample, float& filteredOut) noexcept
{
    const float cleanIn = sanitizeSample(sidechainSample);

    // Optional band-focus pre-filter for isolating kicks or snares/hats
    if (params_.filterMode == SidechainFilterMode::LowKick)
    {
        lpState1_ += lpCoeff_ * (cleanIn - lpState1_);
        lpState2_ += lpCoeff_ * (lpState1_ - lpState2_);
        filteredOut = sanitizeSample(lpState2_);
    }
    else if (params_.filterMode == SidechainFilterMode::HighSnap)
    {
        hpState1_ += hpCoeff_ * (cleanIn - hpState1_);
        filteredOut = sanitizeSample(cleanIn - hpState1_);
    }
    else
    {
        filteredOut = cleanIn;
    }

    const float absVal = std::abs(filteredOut);

    // Fast envelope tracks incoming peaks
    const float fastCoeff = (absVal > fastEnv_) ? fastAttackCoeff_ : fastReleaseCoeff_;
    fastEnv_ += fastCoeff * (absVal - fastEnv_);
    fastEnv_ = sanitizeSample(fastEnv_);

    // Slow envelope tracks sustained bed level for transient sensitivity
    const float slowCoeff = (absVal > slowEnv_) ? slowAttackCoeff_ : slowReleaseCoeff_;
    slowEnv_ += slowCoeff * (absVal - slowEnv_);
    slowEnv_ = sanitizeSample(slowEnv_);

    if (holdSamplesRemaining_ > 0)
        --holdSamplesRemaining_;

    // Sensitivity blends pure level threshold (0%) with transient rise over slow baseline (100%)
    const float sens = std::clamp(params_.sensitivity, 0.0f, 1.0f);
    const float transientRatio = std::max(0.0f, fastEnv_ - slowEnv_ * (0.65f * sens));
    const float effectiveLevel = fastEnv_ * (1.0f - 0.35f * sens) + transientRatio * (0.85f * sens);

    const float rearmThreshold = thresholdLin_ * (0.55f + 0.15f * (1.0f - sens));

    if (effectiveLevel < rearmThreshold && holdSamplesRemaining_ == 0)
    {
        armed_ = true;
    }

    bool triggered = false;
    if (armed_ && holdSamplesRemaining_ == 0 && fastEnv_ >= thresholdLin_ && effectiveLevel >= thresholdLin_ * (0.85f - 0.2f * sens))
    {
        triggered = true;
        armed_ = false;
        holdSamplesRemaining_ = holdSamples_;
    }

    return triggered;
}

} // namespace pulsearc::dsp
