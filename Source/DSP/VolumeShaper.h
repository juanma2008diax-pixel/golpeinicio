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
    bool  bandEnabled     = false;
    float bandFreqHz      = 190.0f; // 40..1000 Hz (split-band ducks frequencies below cutoff)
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
        optional external sidechain pointers (nullptr when disconnected),
        and optional sample-accurate MIDI note trigger offset (-1 if no MIDI trigger in this block). */
    void process(float* const* mainChannels,
                 int numMainChannels,
                 const float* const* sidechainChannels,
                 int numSidechainChannels,
                 int numSamples,
                 const ShaperParams& params,
                 const HostTransportInfo& transport,
                 int midiTriggerSampleOffset = -1) noexcept;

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
    OnePoleSmoother bandWetSmoother_;   // 0 = full band, 1 = split-band low end
    OnePoleSmoother bandFreqSmoother_;  // Hz cutoff smoothed

    AsymmetricGainSmoother envSmootherL_;
    AsymmetricGainSmoother envSmootherR_;

    struct BiquadState
    {
        float z1 = 0.0f;
        float z2 = 0.0f;
        void reset() noexcept { z1 = 0.0f; z2 = 0.0f; }
    };
    struct BiquadCoeffs
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    };
    static float tickBiquad(float x, const BiquadCoeffs& c, BiquadState& s) noexcept
    {
        const float y = c.b0 * x + s.z1;
        s.z1 = c.b1 * x - c.a1 * y + s.z2;
        s.z2 = c.b2 * x - c.a2 * y;
        return y;
    }

    // Linkwitz-Riley 4th-order crossover (2x cascaded Q=0.7071 Butterworth LP & HP per channel)
    BiquadCoeffs lrLpC_ {}, lrHpC_ {};
    BiquadState lrLp1L_ {}, lrLp2L_ {}, lrHp1L_ {}, lrHp2L_ {};
    BiquadState lrLp1R_ {}, lrLp2R_ {}, lrHp1R_ {}, lrHp2R_ {};

    double internalPhase_ = 0.0;
    double oneShotPhase_  = 1.0; // >= 1.0 means finished holding at end
    bool   oneShotActive_ = false;
    int    samplesSinceLastTrigger_ = 10000000;
    int    samplesSinceLastMidi_    = 10000000;
    bool   wasPlaying_ = false;

    std::atomic<bool>   retriggerRequested_ { false };
    std::atomic<double> uiPhase_ { 0.0 };
    std::atomic<double> uiBpm_ { 128.0 };
    std::atomic<bool>   uiExternalActive_ { false };
    std::atomic<bool>   uiHostLocked_ { false };
};

} // namespace pulsearc::dsp
