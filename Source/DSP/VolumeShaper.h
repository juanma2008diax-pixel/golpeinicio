#pragma once

#include "../ParameterIDs.h"
#include "CurveEngine.h"
#include "Metering.h"
#include "SidechainDetector.h"
#include "Smoothing.h"

#include <atomic>

namespace pulsearc::dsp
{

struct ShaperParams
{
    float mix          = 1.0f;    // 0..1
    float depth        = 1.0f;    // 0..1
    float attackMs     = 2.0f;    // 0.1..150 ms
    float releaseMs    = 12.0f;   // 1..500 ms
    float outputGainDb = 0.0f;    // -24..+12 dB
    float timingOffset = 0.0f;    // -0.5..+0.5 cycles
    float bpm          = 128.0f;  // 20..300 BPM (fallback / free-run)
    int   divisionIdx  = static_cast<int>(BeatDivision::Div_1_4);
    SyncMode   syncMode   = SyncMode::HostSync;
    StereoMode stereoMode = StereoMode::Linked;
    float stereoOffset    = 0.0f; // -0.5..+0.5 cycles applied to R/Side
    bool  scFallback      = true;
    bool  scListen        = false;
    bool  scOneShot       = true;
    bool  bypass          = false;
    bool  softClip        = false;
    SidechainParams sidechain {};
};

struct HostTransportInfo
{
    bool   isValid   = false;
    bool   isPlaying = false;
    double bpm       = 128.0;
    double ppqPosition = 0.0;
};

/** Complete real-time safe rhythmic volume shaper DSP engine.
    Zero heap allocation, zero mutexes, zero file I/O in process(). */
class VolumeShaper
{
public:
    VolumeShaper();

    void prepare(double sampleRate, int maxBlockSize) noexcept;
    void reset() noexcept;

    /** Push updated curve from UI/message thread (triple-buffered). */
    void setCurve(int channel, const CurveData& curve) noexcept { curveEngine_.publishCurve(channel, curve); }

    /** Thread-safe one-shot manual retrigger request (callable from UI or automation). */
    void requestRetrigger() noexcept { retriggerRequested_.store(true, std::memory_order_release); }

    /** Main block processing routine. Supports mono (numChannels=1) or stereo (numChannels>=2),
        and optional external sidechain pointers (nullptr when disconnected). */
    void process(float* const* mainChannels,
                 int numMainChannels,
                 const float* const* sidechainChannels,
                 int numSidechainChannels,
                 int numSamples,
                 const ShaperParams& params,
                 const HostTransportInfo& transport) noexcept;

    // Telemetry for UI (lock-free atomics)
    double getCurrentPhase() const noexcept { return uiPhase_.load(std::memory_order_relaxed); }
    double getEffectiveBpm() const noexcept { return uiBpm_.load(std::memory_order_relaxed); }
    bool   isUsingExternalTrigger() const noexcept { return uiExternalActive_.load(std::memory_order_relaxed); }
    bool   isHostSyncLocked() const noexcept { return uiHostLocked_.load(std::memory_order_relaxed); }

    AtomicMeterState& getMeters() noexcept { return meters_; }
    const AtomicMeterState& getMeters() const noexcept { return meters_; }
    PhaseScopeBuffer& getScope() noexcept { return scope_; }
    const PhaseScopeBuffer& getScope() const noexcept { return scope_; }

private:
    double sampleRate_ = 44100.0;
    CurveEngine curveEngine_;
    SidechainDetector detector_;
    AtomicMeterState meters_;
    PhaseScopeBuffer scope_;

    OnePoleSmoother mixSmoother_;
    OnePoleSmoother depthSmoother_;
    OnePoleSmoother outputGainSmoother_;
    OnePoleSmoother timingSmoother_;
    OnePoleSmoother stereoOffsetSmoother_;
    OnePoleSmoother bypassWetSmoother_; // 1 = active, 0 = bypassed (click-free bypass)

    AsymmetricGainSmoother envSmootherL_;
    AsymmetricGainSmoother envSmootherR_;

    double internalPhase_ = 0.0;
    double oneShotPhase_  = 1.0; // >= 1.0 means finished holding at end
    bool   oneShotActive_ = false;
    int    samplesSinceLastTrigger_ = 10000000;
    bool   wasPlaying_ = false;

    std::atomic<bool>   retriggerRequested_ { false };
    std::atomic<double> uiPhase_ { 0.0 };
    std::atomic<double> uiBpm_ { 128.0 };
    std::atomic<bool>   uiExternalActive_ { false };
    std::atomic<bool>   uiHostLocked_ { false };
};

} // namespace pulsearc::dsp
