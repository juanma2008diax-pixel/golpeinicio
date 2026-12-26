#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>

namespace pulsearc::dsp
{

/** Lock-free peak/GR meter snapshot shared between audio thread and UI thread. */
class AtomicMeterState
{
public:
    void reset() noexcept
    {
        inPeakL.store(0.0f, std::memory_order_relaxed);
        inPeakR.store(0.0f, std::memory_order_relaxed);
        outPeakL.store(0.0f, std::memory_order_relaxed);
        outPeakR.store(0.0f, std::memory_order_relaxed);
        scPeak.store(0.0f, std::memory_order_relaxed);
        minGain.store(1.0f, std::memory_order_relaxed);
        triggerFlash.store(0.0f, std::memory_order_relaxed);
    }

    void updateInputPeak(float l, float r) noexcept
    {
        updateMax(inPeakL, l);
        updateMax(inPeakR, r);
    }

    void updateOutputPeak(float l, float r) noexcept
    {
        updateMax(outPeakL, l);
        updateMax(outPeakR, r);
    }

    void updateSidechainPeak(float p) noexcept
    {
        updateMax(scPeak, p);
    }

    void updateMinGain(float g) noexcept
    {
        float cur = minGain.load(std::memory_order_relaxed);
        while (g < cur && !minGain.compare_exchange_weak(cur, g, std::memory_order_relaxed))
        {
        }
    }

    void fireTriggerFlash() noexcept
    {
        triggerFlash.store(1.0f, std::memory_order_relaxed);
    }

    // Consumed by the UI timer (resets peaks back down so every frame catches fresh transients)
    float consumeInL() noexcept  { return inPeakL.exchange(0.0f, std::memory_order_relaxed); }
    float consumeInR() noexcept  { return inPeakR.exchange(0.0f, std::memory_order_relaxed); }
    float consumeOutL() noexcept { return outPeakL.exchange(0.0f, std::memory_order_relaxed); }
    float consumeOutR() noexcept { return outPeakR.exchange(0.0f, std::memory_order_relaxed); }
    float consumeSc() noexcept   { return scPeak.exchange(0.0f, std::memory_order_relaxed); }
    float consumeMinGain() noexcept { return minGain.exchange(1.0f, std::memory_order_relaxed); }
    float consumeTriggerFlash() noexcept { return triggerFlash.exchange(0.0f, std::memory_order_relaxed); }

private:
    static void updateMax(std::atomic<float>& atom, float val) noexcept
    {
        float cur = atom.load(std::memory_order_relaxed);
        while (val > cur && !atom.compare_exchange_weak(cur, val, std::memory_order_relaxed))
        {
        }
    }

    std::atomic<float> inPeakL { 0.0f };
    std::atomic<float> inPeakR { 0.0f };
    std::atomic<float> outPeakL { 0.0f };
    std::atomic<float> outPeakR { 0.0f };
    std::atomic<float> scPeak { 0.0f };
    std::atomic<float> minGain { 1.0f };
    std::atomic<float> triggerFlash { 0.0f };
};

/** Phase-aligned dry/wet waveform scope buffer for rendering live audio behind the curve.
    Zero allocations, lock-free relaxed atomic bins indexed by cycle phase [0, 1). */
class PhaseScopeBuffer
{
public:
    static constexpr size_t kNumBins = 256;

    void reset() noexcept
    {
        for (size_t i = 0; i < kNumBins; ++i)
        {
            dryBins_[i].store(0.0f, std::memory_order_relaxed);
            wetBins_[i].store(0.0f, std::memory_order_relaxed);
            gainBins_[i].store(1.0f, std::memory_order_relaxed);
        }
        lastBin_ = kNumBins;
    }

    void writeSample(double phase, float dryAbs, float wetAbs, float gainApplied) noexcept
    {
        size_t idx = static_cast<size_t>(std::clamp(phase, 0.0, 0.999999) * static_cast<double>(kNumBins));
        if (idx >= kNumBins)
            idx = kNumBins - 1;

        if (idx != lastBin_)
        {
            // Clear skipped bins lightly on phase advance so loop refreshes crisply
            if (lastBin_ < kNumBins)
            {
                size_t step = (idx + kNumBins - lastBin_) % kNumBins;
                if (step > 0 && step < 16)
                {
                    for (size_t s = 1; s < step; ++s)
                    {
                        const size_t clearIdx = (lastBin_ + s) % kNumBins;
                        dryBins_[clearIdx].store(0.0f, std::memory_order_relaxed);
                        wetBins_[clearIdx].store(0.0f, std::memory_order_relaxed);
                    }
                }
            }
            dryBins_[idx].store(dryAbs, std::memory_order_relaxed);
            wetBins_[idx].store(wetAbs, std::memory_order_relaxed);
            gainBins_[idx].store(gainApplied, std::memory_order_relaxed);
            lastBin_ = idx;
        }
        else
        {
            const float curDry = dryBins_[idx].load(std::memory_order_relaxed);
            if (dryAbs > curDry)
                dryBins_[idx].store(dryAbs, std::memory_order_relaxed);

            const float curWet = wetBins_[idx].load(std::memory_order_relaxed);
            if (wetAbs > curWet)
                wetBins_[idx].store(wetAbs, std::memory_order_relaxed);

            gainBins_[idx].store(gainApplied, std::memory_order_relaxed);
        }
    }

    void snapshot(std::array<float, kNumBins>& dryOut,
                  std::array<float, kNumBins>& wetOut,
                  std::array<float, kNumBins>& gainOut) const noexcept
    {
        for (size_t i = 0; i < kNumBins; ++i)
        {
            dryOut[i]  = dryBins_[i].load(std::memory_order_relaxed);
            wetOut[i]  = wetBins_[i].load(std::memory_order_relaxed);
            gainOut[i] = gainBins_[i].load(std::memory_order_relaxed);
        }
    }

private:
    std::array<std::atomic<float>, kNumBins> dryBins_ {};
    std::array<std::atomic<float>, kNumBins> wetBins_ {};
    std::array<std::atomic<float>, kNumBins> gainBins_ {};
    size_t lastBin_ = kNumBins;
};

} // namespace pulsearc::dsp
