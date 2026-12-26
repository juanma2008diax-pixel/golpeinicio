#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace pulsearc
{

namespace param
{
    inline constexpr const char* mix           = "mix";
    inline constexpr const char* depth         = "depth";
    inline constexpr const char* attack        = "attack";
    inline constexpr const char* release       = "release";
    inline constexpr const char* outputGain    = "outputGain";
    inline constexpr const char* timing        = "timing";
    inline constexpr const char* bpm           = "bpm";
    inline constexpr const char* syncMode      = "syncMode";
    inline constexpr const char* division      = "division";
    inline constexpr const char* presetIndex   = "presetIndex";
    inline constexpr const char* stereoMode    = "stereoMode";
    inline constexpr const char* stereoOffset  = "stereoOffset";
    inline constexpr const char* scThreshold   = "scThreshold";
    inline constexpr const char* scSensitivity = "scSensitivity";
    inline constexpr const char* scHold        = "scHold";
    inline constexpr const char* scRelease     = "scRelease";
    inline constexpr const char* scFilter      = "scFilter";
    inline constexpr const char* scFallback    = "scFallback";
    inline constexpr const char* scListen      = "scListen";
    inline constexpr const char* scOneShot     = "scOneShot";
    inline constexpr const char* loopLink      = "loopLink";
    inline constexpr const char* retrigger     = "retrigger";
    inline constexpr const char* bypass        = "bypass";
    inline constexpr const char* softClip      = "softClip";
    inline constexpr const char* bandEnabled   = "bandEnabled";
    inline constexpr const char* bandFreq      = "bandFreq";
} // namespace param

enum class SyncMode : int
{
    HostSync     = 0,
    FreeRun      = 1,
    AudioTrigger = 2,
    MidiTrigger  = 3
};

enum class StereoMode : int
{
    Linked  = 0,
    DualLR  = 1,
    MidSide = 2
};

enum class SidechainFilterMode : int
{
    FullBand = 0,
    LowKick  = 1,
    HighSnap = 2
};

enum class BeatDivision : int
{
    Div_1_1   = 0,
    Div_1_2   = 1,
    Div_1_2T  = 2,
    Div_1_4   = 3,
    Div_1_4T  = 4,
    Div_1_8   = 5,
    Div_1_8T  = 6,
    Div_1_16  = 7,
    Div_1_16T = 8,
    Div_1_32  = 9,
    Div_1_32T = 10,
    Count     = 11
};

struct DivisionInfo
{
    const char* label;
    double beats; // length of one full curve cycle in quarter-note beats
};

inline constexpr std::array<DivisionInfo, static_cast<std::size_t>(BeatDivision::Count)> kDivisions {{
    { "1/1",   4.0 },
    { "1/2",   2.0 },
    { "1/2 T", 4.0 / 3.0 },
    { "1/4",   1.0 },
    { "1/4 T", 2.0 / 3.0 },
    { "1/8",   0.5 },
    { "1/8 T", 1.0 / 3.0 },
    { "1/16",  0.25 },
    { "1/16 T", 1.0 / 6.0 },
    { "1/32",  0.125 },
    { "1/32 T", 1.0 / 12.0 }
}};

inline double divisionToBeats(int index) noexcept
{
    const int clamped = (index < 0) ? 0
                      : (index >= static_cast<int>(kDivisions.size()) ? static_cast<int>(kDivisions.size()) - 1 : index);
    return kDivisions[static_cast<std::size_t>(clamped)].beats;
}

inline constexpr int kNumFactoryPresets = 24;

} // namespace pulsearc
