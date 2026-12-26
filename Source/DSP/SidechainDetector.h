#pragma once

#include "../ParameterIDs.h"

namespace pulsearc::dsp
{

struct SidechainParams
{
    float thresholdDb = -18.0f;
    float sensitivity = 0.5f;   // 0..1 (higher reacts more strongly to sharp transients)
    float holdMs      = 50.0f;
    float releaseMs   = 120.0f;
    SidechainFilterMode filterMode = SidechainFilterMode::FullBand;
};

/** Real-time external sidechain kick/transient detector.
    Supports optional low-kick / high-snap pre-filtering, dual-envelope transient detection,
    hysteresis, and hold lockout so single kick tails never double-trigger. */
class SidechainDetector
{
public:
    void prepare(double sampleRate) noexcept;
    void reset() noexcept;
    void setParams(const SidechainParams& params) noexcept;

    /** Feeds one mono sidechain sample and returns true on the exact sample a trigger fires.
        Also outputs the filtered sample (for optional SC Listen auditioning). */
    bool processSample(float sidechainSample, float& filteredOut) noexcept;

    float getDetectorLevel() const noexcept { return fastEnv_; }
    bool isInHold() const noexcept { return holdSamplesRemaining_ > 0; }

private:
    double sampleRate_ = 44100.0;
    SidechainParams params_ {};

    // Filter state (simple cascaded 1-pole LP/HP for zero-denormal stability & ultra-low CPU)
    float lpState1_ = 0.0f;
    float lpState2_ = 0.0f;
    float hpState1_ = 0.0f;
    float lpCoeff_  = 0.05f;
    float hpCoeff_  = 0.02f;

    // Envelope & trigger state
    float fastEnv_ = 0.0f;
    float slowEnv_ = 0.0f;
    float fastAttackCoeff_  = 0.5f;
    float fastReleaseCoeff_ = 0.01f;
    float slowAttackCoeff_  = 0.002f;
    float slowReleaseCoeff_ = 0.0005f;

    float thresholdLin_ = 0.12589f;
    int holdSamples_ = 2205;
    int holdSamplesRemaining_ = 0;
    bool armed_ = true;
};

} // namespace pulsearc::dsp
