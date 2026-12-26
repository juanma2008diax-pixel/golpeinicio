#include "VolumeShaper.h"

#include <algorithm>
#include <cmath>

namespace pulsearc::dsp
{

VolumeShaper::VolumeShaper() = default;

void VolumeShaper::prepare(double sampleRate, int /*maxBlockSize*/) noexcept
{
    sampleRate_ = (sampleRate > 1.0) ? sampleRate : 44100.0;

    curveEngine_.prepare(sampleRate_);
    detector_.prepare(sampleRate_);

    mixSmoother_.prepare(sampleRate_, 8.0f);
    depthSmoother_.prepare(sampleRate_, 8.0f);
    outputGainSmoother_.prepare(sampleRate_, 10.0f);
    timingSmoother_.prepare(sampleRate_, 15.0f);
    stereoOffsetSmoother_.prepare(sampleRate_, 15.0f);
    bypassWetSmoother_.prepare(sampleRate_, 6.0f);
    bandWetSmoother_.prepare(sampleRate_, 8.0f);
    bandFreqSmoother_.prepare(sampleRate_, 15.0f);

    envSmootherL_.prepare(sampleRate_);
    envSmootherR_.prepare(sampleRate_);

    reset();
}

void VolumeShaper::reset() noexcept
{
    detector_.reset();
    meters_.reset();
    scope_.reset();

    mixSmoother_.reset(1.0f);
    depthSmoother_.reset(1.0f);
    outputGainSmoother_.reset(1.0f);
    timingSmoother_.reset(0.0f);
    stereoOffsetSmoother_.reset(0.0f);
    bypassWetSmoother_.reset(1.0f);
    bandWetSmoother_.reset(0.0f);
    bandFreqSmoother_.reset(190.0f);

    lrLp1L_.reset(); lrLp2L_.reset(); lrHp1L_.reset(); lrHp2L_.reset();
    lrLp1R_.reset(); lrLp2R_.reset(); lrHp1R_.reset(); lrHp2R_.reset();

    envSmootherL_.reset(1.0f);
    envSmootherR_.reset(1.0f);

    internalPhase_ = 0.0;
    oneShotPhase_ = 1.0;
    oneShotActive_ = false;
    samplesSinceLastTrigger_ = static_cast<int>(sampleRate_ * 10.0);
    samplesSinceLastMidi_    = static_cast<int>(sampleRate_ * 10.0);
    wasPlaying_ = false;
    retriggerRequested_.store(false, std::memory_order_relaxed);
    uiPhase_.store(0.0, std::memory_order_relaxed);
    uiExternalActive_.store(false, std::memory_order_relaxed);
    uiHostLocked_.store(false, std::memory_order_relaxed);
}

void VolumeShaper::process(float* const* mainChannels,
                           int numMainChannels,
                           const float* const* sidechainChannels,
                           int numSidechainChannels,
                           int numSamples,
                           const ShaperParams& params,
                           const HostTransportInfo& transport,
                           int midiTriggerSampleOffset) noexcept
{
    if (mainChannels == nullptr || numMainChannels <= 0 || numSamples <= 0)
        return;

    // Pull any freshly published LUT curves without locking or allocating
    curveEngine_.pullUpdates();

    // Update control smoother targets
    mixSmoother_.setTarget(std::clamp(params.mix, 0.0f, 1.0f));
    depthSmoother_.setTarget(std::clamp(params.depth, 0.0f, 1.0f));
    outputGainSmoother_.setTarget(dbToGain(std::clamp(params.outputGainDb, -24.0f, 12.0f)));
    timingSmoother_.setTarget(std::clamp(params.timingOffset, -0.5f, 0.5f));
    stereoOffsetSmoother_.setTarget(std::clamp(params.stereoOffset, -0.5f, 0.5f));
    bypassWetSmoother_.setTarget(params.bypass ? 0.0f : 1.0f);
    bandWetSmoother_.setTarget(params.bandEnabled ? 1.0f : 0.0f);
    bandFreqSmoother_.setTarget(std::clamp(params.bandFreqHz, 40.0f, 1000.0f));

    envSmootherL_.setAttackReleaseMs(std::clamp(params.attackMs, 0.1f, 150.0f),
                                     std::clamp(params.releaseMs, 1.0f, 500.0f));
    envSmootherR_.setAttackReleaseMs(std::clamp(params.attackMs, 0.1f, 150.0f),
                                     std::clamp(params.releaseMs, 1.0f, 500.0f));
    detector_.setParams(params.sidechain);

    const bool hasValidHostBpm = transport.isValid && transport.bpm > 10.0 && transport.bpm < 600.0;
    const double userBpm = std::clamp(static_cast<double>(params.bpm), 20.0, 300.0);
    const double effectiveBpm = (params.syncMode != SyncMode::FreeRun && hasValidHostBpm)
                                  ? transport.bpm
                                  : userBpm;

    const double cycleBeats = std::max(1.0 / 24.0, divisionToBeats(params.divisionIdx));
    const double beatsPerSecond = effectiveBpm / 60.0;
    const double beatsPerSample = beatsPerSecond / sampleRate_;
    const double phaseInc = beatsPerSample / cycleBeats;

    const bool hostSyncActive = (params.syncMode == SyncMode::HostSync
                                 || ((params.syncMode == SyncMode::AudioTrigger || params.syncMode == SyncMode::MidiTrigger) && params.scFallback))
                                && transport.isValid && transport.isPlaying && hasValidHostBpm;
    const bool hasSidechainInput = (sidechainChannels != nullptr && numSidechainChannels > 0 && sidechainChannels[0] != nullptr);
    const int fallbackTimeoutSamples = std::max(static_cast<int>(sampleRate_ * 0.2),
                                                static_cast<int>((cycleBeats / std::max(0.001, beatsPerSecond)) * 2.2 * sampleRate_));

    // Align phase cleanly on transport start
    if (transport.isPlaying && !wasPlaying_ && params.syncMode == SyncMode::HostSync && transport.isValid)
        internalPhase_ = wrapPhase(transport.ppqPosition / cycleBeats);
    wasPlaying_ = transport.isPlaying;

    const bool handleManualRetrigger = retriggerRequested_.exchange(false, std::memory_order_acq_rel);
    if (handleManualRetrigger)
    {
        internalPhase_ = 0.0;
        oneShotPhase_ = 0.0;
        oneShotActive_ = true;
        meters_.fireTriggerFlash();
    }

    const bool isStereo = (numMainChannels >= 2 && mainChannels[1] != nullptr);
    float* chL = mainChannels[0];
    float* chR = isStereo ? mainChannels[1] : nullptr;

    double lastDisplayPhase = internalPhase_;
    bool extTriggerInUse = false;

    constexpr float kTwoPi = 6.28318530717958647692f;
    constexpr float kInvSqrt2 = 0.7071067811865475244f;
    auto updateLr4Coeffs = [this, kTwoPi, kInvSqrt2](float cutoffHz) noexcept
    {
        const float fc = std::clamp(cutoffHz, 40.0f, static_cast<float>(sampleRate_ * 0.42));
        const float w0 = kTwoPi * fc / static_cast<float>(sampleRate_);
        const float cosW = std::cos(w0);
        const float sinW = std::sin(w0);
        const float alpha = sinW * 0.5f / kInvSqrt2;
        const float invA0 = 1.0f / (1.0f + alpha);

        lrLpC_.b0 = ((1.0f - cosW) * 0.5f) * invA0;
        lrLpC_.b1 = (1.0f - cosW) * invA0;
        lrLpC_.b2 = lrLpC_.b0;
        lrLpC_.a1 = (-2.0f * cosW) * invA0;
        lrLpC_.a2 = (1.0f - alpha) * invA0;

        lrHpC_.b0 = ((1.0f + cosW) * 0.5f) * invA0;
        lrHpC_.b1 = (-(1.0f + cosW)) * invA0;
        lrHpC_.b2 = lrHpC_.b0;
        lrHpC_.a1 = lrLpC_.a1;
        lrHpC_.a2 = lrLpC_.a2;
    };
    updateLr4Coeffs(bandFreqSmoother_.getCurrent());

    for (int i = 0; i < numSamples; ++i)
    {
        // 0. Sample-accurate MIDI trigger check
        if (midiTriggerSampleOffset >= 0 && i == midiTriggerSampleOffset)
        {
            samplesSinceLastMidi_ = 0;
            meters_.fireTriggerFlash();
            if (params.syncMode == SyncMode::MidiTrigger)
            {
                internalPhase_ = 0.0;
                oneShotPhase_ = 0.0;
                oneShotActive_ = true;
            }
        }
        if (samplesSinceLastMidi_ < 100000000)
            ++samplesSinceLastMidi_;

        // 1. External sidechain input detection (always run detector when SC connected so meter & listen work)
        float scFiltered = 0.0f;
        bool scTriggered = false;
        if (hasSidechainInput)
        {
            float scMono = sanitizeSample(sidechainChannels[0][i]);
            if (numSidechainChannels >= 2 && sidechainChannels[1] != nullptr)
                scMono = 0.5f * (scMono + sanitizeSample(sidechainChannels[1][i]));

            scTriggered = detector_.processSample(scMono, scFiltered);
            meters_.updateSidechainPeak(std::abs(scFiltered));
            if (scTriggered)
            {
                samplesSinceLastTrigger_ = 0;
                meters_.fireTriggerFlash();
                if (params.syncMode == SyncMode::AudioTrigger)
                {
                    internalPhase_ = 0.0;
                    oneShotPhase_ = 0.0;
                    oneShotActive_ = true;
                }
            }
        }
        else
        {
            // Keep detector decaying gracefully when disconnected
            detector_.processSample(0.0f, scFiltered);
        }

        if (samplesSinceLastTrigger_ < 100000000)
            ++samplesSinceLastTrigger_;

        // 2. Compute current cycle phase in [0, 1)
        const float timingShift = timingSmoother_.getNext();
        const float stereoShift = stereoOffsetSmoother_.getNext();

        double basePhase = 0.0;
        const bool isTriggerMode = (params.syncMode == SyncMode::AudioTrigger || params.syncMode == SyncMode::MidiTrigger);
        if (isTriggerMode)
        {
            const bool recent = (params.syncMode == SyncMode::AudioTrigger)
                ? (hasSidechainInput && (samplesSinceLastTrigger_ <= fallbackTimeoutSamples))
                : (samplesSinceLastMidi_ <= fallbackTimeoutSamples);
            if (recent || !params.scFallback)
            {
                extTriggerInUse = recent;
                if (params.scOneShot)
                {
                    if (oneShotActive_)
                    {
                        basePhase = oneShotPhase_;
                        oneShotPhase_ += phaseInc;
                        if (oneShotPhase_ >= 1.0)
                        {
                            oneShotPhase_ = 1.0;
                            oneShotActive_ = false;
                        }
                    }
                    else
                    {
                        basePhase = 1.0; // Hold cleanly at end point until next kick/MIDI hit arrives
                    }
                }
                else
                {
                    basePhase = internalPhase_;
                    internalPhase_ = wrapPhase(internalPhase_ + phaseInc);
                }
            }
            else
            {
                // Graceful internal tempo-sync fallback when no external trigger is present
                if (hostSyncActive)
                {
                    basePhase = wrapPhase((transport.ppqPosition + static_cast<double>(i) * beatsPerSample) / cycleBeats);
                    internalPhase_ = basePhase;
                }
                else
                {
                    basePhase = internalPhase_;
                    internalPhase_ = wrapPhase(internalPhase_ + phaseInc);
                }
            }
        }
        else if (params.syncMode == SyncMode::HostSync && hostSyncActive)
        {
            const double samplePpq = transport.ppqPosition + static_cast<double>(i) * beatsPerSample;
            basePhase = wrapPhase(samplePpq / cycleBeats);
            internalPhase_ = basePhase;
        }
        else
        {
            basePhase = internalPhase_;
            internalPhase_ = wrapPhase(internalPhase_ + phaseInc);
        }

        const bool holdOneShotEnd = (isTriggerMode
                                     && params.scOneShot
                                     && !oneShotActive_
                                     && (extTriggerInUse || !params.scFallback)
                                     && basePhase >= 0.9999);

        const double phaseA = holdOneShotEnd ? 0.999999 : wrapPhase(basePhase - static_cast<double>(timingShift));
        const double phaseB = (params.stereoMode == StereoMode::Linked)
                                ? phaseA
                                : (holdOneShotEnd ? 0.999999 : wrapPhase(phaseA + static_cast<double>(stereoShift)));
        lastDisplayPhase = phaseA;

        // 3. Evaluate curve LUTs + asymmetric Attack/Release gain smoother + Depth + Mix
        const float mixVal     = mixSmoother_.getNext();
        const float depthVal   = depthSmoother_.getNext();
        const float outGain    = outputGainSmoother_.getNext();
        const float activeFrac = bypassWetSmoother_.getNext();
        const float bandWet    = bandWetSmoother_.getNext();
        const float cutoffHz   = bandFreqSmoother_.getNext();
        if ((i & 15) == 0)
            updateLr4Coeffs(cutoffHz);

        const float rawCurveA = curveEngine_.evaluate(0, phaseA);
        const float rawCurveB = (params.stereoMode == StereoMode::Linked)
                                  ? rawCurveA
                                  : curveEngine_.evaluate(1, phaseB);

        const float shapedA = envSmootherL_.process(rawCurveA);
        const float shapedB = (params.stereoMode == StereoMode::Linked)
                                ? (envSmootherR_.process(rawCurveA), shapedA)
                                : envSmootherR_.process(rawCurveB);

        // Depth controls ducking intensity; Mix blends wet shaped signal with dry signal
        const float modGainA = 1.0f - depthVal * (1.0f - shapedA);
        const float modGainB = 1.0f - depthVal * (1.0f - shapedB);

        const float finalWetGainA = 1.0f - mixVal + mixVal * modGainA;
        const float finalWetGainB = 1.0f - mixVal + mixVal * modGainB;

        const float gainA = 1.0f - activeFrac + activeFrac * finalWetGainA;
        const float gainB = 1.0f - activeFrac + activeFrac * finalWetGainB;

        // 4. Read, meter input, process mono / stereo / Mid-Side with optional LR4 Split-Band
        const float inL = sanitizeSample(chL[i]);
        const float inR = isStereo ? sanitizeSample(chR[i]) : inL;
        meters_.updateInputPeak(std::abs(inL), isStereo ? std::abs(inR) : std::abs(inL));

        float outL = 0.0f;
        float outR = 0.0f;

        if (params.scListen && hasSidechainInput)
        {
            outL = scFiltered * outGain;
            outR = outL;
        }
        else
        {
            // Full-band gain shaping
            float fullL = 0.0f, fullR = 0.0f;
            if (!isStereo)
            {
                fullL = inL * gainA;
                fullR = fullL;
            }
            else if (params.stereoMode == StereoMode::MidSide)
            {
                const float mid  = 0.5f * (inL + inR) * gainA;
                const float side = 0.5f * (inL - inR) * gainB;
                fullL = mid + side;
                fullR = mid - side;
            }
            else
            {
                fullL = inL * gainA;
                fullR = inR * gainB;
            }

            // Always run LR4 filter state so toggling BAND mid-playback is click-free
            const float lowL  = sanitizeSample(tickBiquad(tickBiquad(inL, lrLpC_, lrLp1L_), lrLpC_, lrLp2L_));
            const float highL = sanitizeSample(tickBiquad(tickBiquad(inL, lrHpC_, lrHp1L_), lrHpC_, lrHp2L_));
            float lowR = lowL;
            float highR = highL;
            if (isStereo)
            {
                lowR  = sanitizeSample(tickBiquad(tickBiquad(inR, lrLpC_, lrLp1R_), lrLpC_, lrLp2R_));
                highR = sanitizeSample(tickBiquad(tickBiquad(inR, lrHpC_, lrHp1R_), lrHpC_, lrHp2R_));
            }

            if (bandWet > 0.0005f)
            {
                float splitL = 0.0f, splitR = 0.0f;
                if (!isStereo)
                {
                    splitL = lowL * gainA + highL;
                    splitR = splitL;
                }
                else if (params.stereoMode == StereoMode::MidSide)
                {
                    const float midLow  = 0.5f * (lowL + lowR) * gainA;
                    const float sideLow = 0.5f * (lowL - lowR) * gainB;
                    splitL = (midLow + sideLow) + highL;
                    splitR = (midLow - sideLow) + highR;
                }
                else
                {
                    splitL = lowL * gainA + highL;
                    splitR = lowR * gainB + highR;
                }

                outL = (fullL + bandWet * (splitL - fullL)) * outGain;
                outR = (fullR + bandWet * (splitR - fullR)) * outGain;
            }
            else
            {
                outL = fullL * outGain;
                outR = fullR * outGain;
            }
        }

        if (params.softClip)
        {
            outL = softClipSample(outL);
            outR = softClipSample(outR);
        }

        outL = sanitizeSample(outL);
        outR = sanitizeSample(outR);

        chL[i] = outL;
        if (isStereo)
            chR[i] = outR;

        meters_.updateOutputPeak(std::abs(outL), isStereo ? std::abs(outR) : std::abs(outL));
        const float minG = std::min(gainA, isStereo ? gainB : gainA);
        meters_.updateMinGain(minG);

        // Update phase-aligned waveform scope (display sidechain kick when in Audio Trigger w/ active SC, else dry audio)
        const float scopeRef = (params.syncMode == SyncMode::AudioTrigger && hasSidechainInput)
                                   ? std::abs(scFiltered)
                                   : (isStereo ? std::max(std::abs(inL), std::abs(inR)) : std::abs(inL));
        const float wetAbs = isStereo ? std::max(std::abs(outL), std::abs(outR)) : std::abs(outL);
        scope_.writeSample(basePhase, scopeRef, wetAbs, minG);
    }

    uiPhase_.store(lastDisplayPhase, std::memory_order_relaxed);
    uiBpm_.store(effectiveBpm, std::memory_order_relaxed);
    uiExternalActive_.store(extTriggerInUse, std::memory_order_relaxed);
    uiHostLocked_.store(hostSyncActive, std::memory_order_relaxed);
}

} // namespace pulsearc::dsp
