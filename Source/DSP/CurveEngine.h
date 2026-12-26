#pragma once

#include "CurveData.h"

#include <array>
#include <atomic>

namespace pulsearc::dsp
{

/** Lock-free, wait-free, zero-allocation triple-buffered curve lookup engine.
    Message thread calls publishCurve() (bakes a 2048-point LUT off the audio thread).
    Audio thread calls pullUpdates() once per block and evaluate(phase) per sample.
    Supports two independent curves (Channel A: Linked/L/Mid, Channel B: R/Side)
    with a brief crossfade on curve switch to eliminate clicks when changing curves live. */
class CurveEngine
{
public:
    static constexpr size_t kLutSize = CurveData::kLutSize;
    using Lut = std::array<float, kLutSize>;

    CurveEngine();

    void prepare(double sampleRate) noexcept;

    /** Called from message/non-RT thread to push an updated curve into channel 0 (A) or 1 (B). */
    void publishCurve(int channel, const CurveData& curve) noexcept;

    /** Called at start of audio block (real-time safe) to swap in any newly published LUT. */
    void pullUpdates() noexcept;

    /** Evaluates curve gain in [0, 1] for normalized phase [0, 1) with linear interpolation
        and smooth crossfade during live curve/preset transitions. Real-time safe. */
    float evaluate(int channel, double phase) noexcept;

    /** Direct read-only lookup without advancing crossfade (used by tests or secondary read). */
    float evaluateImmediate(int channel, double phase) const noexcept;

private:
    struct TripleLut
    {
        std::array<Lut, 3> buffers {};
        // Encodes (index << 1) | dirtyBit
        std::atomic<int> middle { 1 << 1 };
        int writeIndex = 2;
        int readIndex  = 0;

        // Crossfade state (audio thread only)
        int prevReadIndex = 0;
        int fadeSamplesRemaining = 0;
        int fadeTotalSamples = 64;

        void init(const Lut& initial) noexcept
        {
            for (auto& b : buffers)
                b = initial;
            middle.store(1 << 1, std::memory_order_relaxed);
            writeIndex = 2;
            readIndex = 0;
            prevReadIndex = 0;
            fadeSamplesRemaining = 0;
        }

        void publish(const Lut& next) noexcept
        {
            buffers[static_cast<size_t>(writeIndex)] = next;
            const int packed = (writeIndex << 1) | 1;
            const int old = middle.exchange(packed, std::memory_order_acq_rel);
            writeIndex = old >> 1;
        }

        void pull(int crossfadeSamples) noexcept
        {
            const int state = middle.load(std::memory_order_acquire);
            if ((state & 1) != 0)
            {
                const int oldRead = readIndex;
                const int swapped = middle.exchange(oldRead << 1, std::memory_order_acq_rel);
                if ((swapped & 1) != 0)
                {
                    prevReadIndex = oldRead;
                    readIndex = swapped >> 1;
                    fadeTotalSamples = std::max(1, crossfadeSamples);
                    fadeSamplesRemaining = fadeTotalSamples;
                }
            }
        }

        static float sampleLut(const Lut& lut, double phase) noexcept
        {
            double p = phase - std::floor(phase);
            if (p < 0.0) p = 0.0;
            const double pos = p * static_cast<double>(kLutSize - 1);
            const size_t i0 = static_cast<size_t>(pos);
            const size_t i1 = (i0 + 1 < kLutSize) ? (i0 + 1) : (kLutSize - 1);
            const float frac = static_cast<float>(pos - static_cast<double>(i0));
            const float v0 = lut[i0];
            const float v1 = lut[i1];
            return v0 + (v1 - v0) * frac;
        }

        float eval(double phase) noexcept
        {
            const float nextVal = sampleLut(buffers[static_cast<size_t>(readIndex)], phase);
            if (fadeSamplesRemaining <= 0)
                return nextVal;

            const float prevVal = sampleLut(buffers[static_cast<size_t>(prevReadIndex)], phase);
            const float alpha = 1.0f - (static_cast<float>(fadeSamplesRemaining) / static_cast<float>(fadeTotalSamples));
            --fadeSamplesRemaining;
            return prevVal + (nextVal - prevVal) * alpha;
        }

        float evalImmediate(double phase) const noexcept
        {
            return sampleLut(buffers[static_cast<size_t>(readIndex)], phase);
        }
    };

    std::array<TripleLut, 2> channels_;
    int crossfadeSamples_ = 128;
};

} // namespace pulsearc::dsp
