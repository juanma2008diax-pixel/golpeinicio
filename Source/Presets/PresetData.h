#pragma once

#include "../DSP/CurveData.h"
#include "../ParameterIDs.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace pulsearc::presets
{

struct PresetData
{
    juce::String name        = "Classic Sidechain";
    juce::String category    = "EDM / House";
    juce::String author      = "AetherDSP";
    juce::String description = "Punchy four-on-the-floor sidechain ducking";
    bool isFactory           = true;

    // Core DSP parameters
    float mix          = 1.0f;
    float depth        = 0.90f;
    float attackMs     = 2.0f;
    float releaseMs    = 12.0f;
    float outputGainDb = 0.0f;
    float timingOffset = 0.0f;
    float bpm          = 128.0f;
    int   syncMode     = static_cast<int>(SyncMode::HostSync);
    int   divisionIdx  = static_cast<int>(BeatDivision::Div_1_4);
    int   stereoMode   = static_cast<int>(StereoMode::Linked);
    float stereoOffset = 0.0f;

    // Trigger parameters
    float scThreshold   = -18.0f;
    float scSensitivity = 0.55f;
    float scHoldMs      = 50.0f;
    float scReleaseMs   = 120.0f;
    int   scFilter      = static_cast<int>(SidechainFilterMode::LowKick);
    bool  scFallback    = true;
    bool  scOneShot     = true;
    bool  loopLink      = false;

    // Dual curves (A = Linked/L/Mid, B = R/Side)
    dsp::CurveData curveA;
    dsp::CurveData curveB;

    juce::String toJsonString() const;
    static bool fromJsonString(const juce::String& json, PresetData& outPreset);
    juce::var toVar() const;
    static bool fromVar(const juce::var& v, PresetData& outPreset);
};

/** Returns all 22 musically crafted factory presets. */
const std::vector<PresetData>& getFactoryPresets();

} // namespace pulsearc::presets
