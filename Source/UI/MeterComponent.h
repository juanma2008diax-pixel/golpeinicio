#pragma once

#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace pulsearc::ui
{

/** Compact vertical studio meter group: Stereo IN, Gain Reduction (top-down), Stereo OUT. */
class MeterComponent final : public juce::Component
{
public:
    MeterComponent() = default;

    void pushLevels(float inL, float inR, float outL, float outR, float minGain) noexcept;
    void setSimulatedPreview(float inL, float inR, float outL, float outR, float grDb) noexcept;
    void paint(juce::Graphics& g) override;

private:
    static float toMeterNorm(float linAmp) noexcept;

    float inL_ = 0.0f, inR_ = 0.0f;
    float outL_ = 0.0f, outR_ = 0.0f;
    float holdInL_ = 0.0f, holdInR_ = 0.0f;
    float holdOutL_ = 0.0f, holdOutR_ = 0.0f;
    float grNorm_ = 0.0f; // 0 = no GR, 1 = -24 dB+ GR
    bool clipL_ = false, clipR_ = false;
    int clipHoldFrames_ = 0;
};

/** Compact horizontal sidechain input level meter with live threshold marker and trigger LED. */
class SidechainMeterBar final : public juce::Component
{
public:
    SidechainMeterBar() = default;

    void pushValues(float peakAmp, float thresholdDb, float triggerFlash) noexcept;
    void paint(juce::Graphics& g) override;

private:
    float levelNorm_ = 0.0f;
    float threshNorm_ = 0.7f;
    float flash_ = 0.0f;
};

} // namespace pulsearc::ui
