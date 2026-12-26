#include "../Source/DSP/CurveData.h"
#include "../Source/DSP/CurveEngine.h"
#include "../Source/DSP/SidechainDetector.h"
#include "../Source/DSP/Smoothing.h"
#include "../Source/DSP/VolumeShaper.h"
#include "../Source/PluginProcessor.h"
#include "../Source/Presets/PresetManager.h"
#include "../Source/Undo/UndoHistory.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <new>
#include <string>
#include <vector>

// Thread-local allocation hook solely inside unit test binary to prove zero allocations on the audio thread
thread_local bool gTrackAllocs = false;
thread_local size_t gAllocCount = 0;

void* operator new(std::size_t size)
{
    if (gTrackAllocs)
        ++gAllocCount;
    if (void* p = std::malloc(size == 0 ? 1 : size))
        return p;
    throw std::bad_alloc();
}

void operator delete(void* ptr) noexcept
{
    std::free(ptr);
}

void operator delete(void* ptr, std::size_t) noexcept
{
    std::free(ptr);
}

namespace
{

int gPassed = 0;
int gFailed = 0;

void check(bool cond, const std::string& name, const std::string& detail = "")
{
    if (cond)
    {
        ++gPassed;
    }
    else
    {
        ++gFailed;
        std::cerr << "[FAIL] " << name;
        if (!detail.empty())
            std::cerr << " -> " << detail;
        std::cerr << "\n";
    }
}

bool near(float a, float b, float tol = 1.0e-3f)
{
    return std::abs(a - b) <= tol;
}

class MockPlayHead final : public juce::AudioPlayHead
{
public:
    bool playing = true;
    double bpm = 128.0;
    double ppq = 0.0;

    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setIsPlaying(playing);
        info.setBpm(bpm);
        info.setPpqPosition(ppq);
        return info;
    }
};

void testCurveData()
{
    using namespace pulsearc::dsp;
    CurveData c({
        { 0.0f, 0.0f, 0.0f, SegmentMode::Linear },
        { 1.0f, 1.0f, 0.0f, SegmentMode::Linear }
    });
    check(near(c.evaluate(0.0f), 0.0f), "CurveData linear start");
    check(near(c.evaluate(0.5f), 0.5f), "CurveData linear mid");
    check(near(c.evaluate(1.0f), 1.0f), "CurveData linear end");

    // Vertical tension positive raises midpoint, negative lowers midpoint (both rising and falling)
    c.setSegmentTension(0, 0.75f);
    check(c.evaluate(0.5f) > 0.8f, "CurveData rising positive tension bows UP");
    c.setSegmentTension(0, -0.75f);
    check(c.evaluate(0.5f) < 0.2f, "CurveData rising negative tension bows DOWN");

    CurveData falling({
        { 0.0f, 1.0f, 0.75f, SegmentMode::Linear },
        { 1.0f, 0.0f, 0.0f, SegmentMode::Linear }
    });
    check(falling.evaluate(0.5f) > 0.8f, "CurveData falling positive tension bows UP");
    falling.setSegmentTension(0, -0.75f);
    check(falling.evaluate(0.5f) < 0.2f, "CurveData falling negative tension bows DOWN");

    // Hold mode
    CurveData hold({
        { 0.0f, 0.2f, 0.0f, SegmentMode::Hold },
        { 0.5f, 0.9f, 0.0f, SegmentMode::Hold },
        { 1.0f, 0.1f, 0.0f, SegmentMode::Hold }
    });
    check(near(hold.evaluate(0.25f), 0.2f), "CurveData hold first segment");
    check(near(hold.evaluate(0.75f), 0.9f), "CurveData hold second segment");

    // Smooth mode symmetry
    CurveData smooth({
        { 0.0f, 0.0f, 0.0f, SegmentMode::Smooth },
        { 1.0f, 1.0f, 0.0f, SegmentMode::Smooth }
    });
    check(near(smooth.evaluate(0.5f), 0.5f), "CurveData smooth midpoint");
    check(smooth.evaluate(0.25f) < 0.25f && smooth.evaluate(0.75f) > 0.75f, "CurveData smooth S-curve shape");

    // Point add/remove/move/link
    int idx = c.addPoint(0.4f, 0.8f, 0.1f, SegmentMode::Smooth);
    check(idx == 1 && c.getNumPoints() == 3, "CurveData addPoint");
    c.movePoint(0, 0.2f, 0.35f, true);
    check(near(c.getPoints().front().x, 0.0f) && near(c.getPoints().back().y, 0.35f), "CurveData loopLink endpoint move");
    check(!c.removePoint(0), "CurveData prevents removing start endpoint");
    check(c.removePoint(1) && c.getNumPoints() == 2, "CurveData removes interior point");

    // LUT baking accuracy
    CurveData complex;
    std::array<float, CurveData::kLutSize> lut {};
    complex.bakeToLut(lut);
    CurveEngine eng;
    eng.prepare(48000.0);
    eng.publishCurve(0, complex);
    eng.pullUpdates();
    float maxErr = 0.0f;
    for (int i = 0; i < 500; ++i)
    {
        const float t = static_cast<float>(i) / 500.0f;
        maxErr = std::max(maxErr, std::abs(complex.evaluate(t) - eng.evaluateImmediate(0, t)));
    }
    check(maxErr < 0.005f, "CurveEngine LUT accuracy vs direct evaluation", "maxErr=" + std::to_string(maxErr));

    // Flip, mirror, JSON round-trip
    CurveData flipped = complex;
    flipped.flipVertical();
    check(near(flipped.evaluate(0.3f), 1.0f - complex.evaluate(0.3f), 0.02f), "CurveData flipVertical");

    CurveData mirrored = complex;
    mirrored.mirrorHorizontal();
    check(near(mirrored.evaluate(0.25f), complex.evaluate(0.75f), 0.02f), "CurveData mirrorHorizontal");

    const auto roundTrip = CurveData::fromVar(complex.toVar());
    check(roundTrip == complex, "CurveData JSON var round-trip");
}

void testCurveEngineCrossfade()
{
    using namespace pulsearc::dsp;
    CurveEngine eng;
    eng.prepare(48000.0);

    CurveData lo, hi;
    lo.applyPresetPoints({ { 0.0f, 0.0f, 0.0f, SegmentMode::Linear }, { 1.0f, 0.0f, 0.0f, SegmentMode::Linear } });
    hi.applyPresetPoints({ { 0.0f, 1.0f, 0.0f, SegmentMode::Linear }, { 1.0f, 1.0f, 0.0f, SegmentMode::Linear } });

    eng.publishCurve(0, lo);
    eng.pullUpdates();
    for (int i = 0; i < 400; ++i) eng.evaluate(0, 0.5);
    const float vBefore = eng.evaluate(0, 0.5);
    check(near(vBefore, 0.0f), "CurveEngine settled at low curve");

    eng.publishCurve(0, hi);
    eng.pullUpdates();
    float maxJump = 0.0f;
    float prev = vBefore;
    for (int i = 0; i < 400; ++i)
    {
        const float cur = eng.evaluate(0, 0.5);
        maxJump = std::max(maxJump, std::abs(cur - prev));
        prev = cur;
    }
    check(near(prev, 1.0f), "CurveEngine settled at high curve");
    check(maxJump < 0.02f, "CurveEngine live switch crossfade prevents click", "maxJump=" + std::to_string(maxJump));
}

void testTempoSyncAndDivisions()
{
    using namespace pulsearc;
    using namespace pulsearc::dsp;

    constexpr double sr = 48000.0;
    VolumeShaper shaper;
    shaper.prepare(sr, 256);

    CurveData ramp;
    ramp.applyPresetPoints({
        { 0.0f, 0.0f, 0.0f, SegmentMode::Linear },
        { 1.0f, 1.0f, 0.0f, SegmentMode::Linear }
    });
    shaper.setCurve(0, ramp);

    ShaperParams sp;
    sp.syncMode = SyncMode::HostSync;
    sp.mix = 1.0f;
    sp.depth = 1.0f;
    sp.attackMs = 0.1f;
    sp.releaseMs = 1.0f;
    sp.bpm = 120.0f;

    HostTransportInfo tr;
    tr.isValid = true;
    tr.isPlaying = true;
    tr.bpm = 120.0;

    // Verify every single beat division including triplets locks to exact PPQ phase
    for (int d = 0; d < static_cast<int>(BeatDivision::Count); ++d)
    {
        sp.divisionIdx = d;
        const double beats = divisionToBeats(d);
        tr.ppqPosition = beats * 2.35; // 35% through cycle 3

        std::vector<float> l(64, 1.0f), r(64, 1.0f);
        float* ptrs[2] = { l.data(), r.data() };
        shaper.process(ptrs, 2, nullptr, 0, 64, sp, tr);

        const double expectedEndPhase = wrapPhase((tr.ppqPosition + 63.0 * (120.0 / 60.0 / sr)) / beats);
        check(std::abs(shaper.getCurrentPhase() - expectedEndPhase) < 0.002,
              std::string("Host sync phase accuracy div ") + kDivisions[static_cast<size_t>(d)].label);
    }

    // Free-run mode keeps advancing even when host transport is stopped
    sp.syncMode = SyncMode::FreeRun;
    sp.divisionIdx = static_cast<int>(BeatDivision::Div_1_4);
    sp.bpm = 120.0f; // 2 beats/sec => 0.5 sec per 1/4 cycle = 24000 samples
    tr.isPlaying = false;
    shaper.reset();
    shaper.setCurve(0, ramp);

    std::vector<float> bufL(12000, 1.0f), bufR(12000, 1.0f);
    float* ptrs[2] = { bufL.data(), bufR.data() };
    shaper.process(ptrs, 2, nullptr, 0, 12000, sp, tr);
    check(std::abs(shaper.getCurrentPhase() - 0.5) < 0.01,
          "Free-run advances half cycle in 250ms at 120 BPM", "phase=" + std::to_string(shaper.getCurrentPhase()));

    // Manual retrigger resets phase back to 0 immediately
    shaper.requestRetrigger();
    std::vector<float> tinyL(16, 1.0f), tinyR(16, 1.0f);
    float* tPtrs[2] = { tinyL.data(), tinyR.data() };
    shaper.process(tPtrs, 2, nullptr, 0, 16, sp, tr);
    check(shaper.getCurrentPhase() < 0.01, "Manual retrigger resets phase to 0");
}

void testMixDepthGainAttackRelease()
{
    using namespace pulsearc;
    using namespace pulsearc::dsp;
    constexpr double sr = 48000.0;
    VolumeShaper shaper;
    shaper.prepare(sr, 512);

    CurveData flatZero;
    flatZero.applyPresetPoints({ { 0.0f, 0.0f, 0.0f, SegmentMode::Linear }, { 1.0f, 0.0f, 0.0f, SegmentMode::Linear } });
    shaper.setCurve(0, flatZero);

    ShaperParams sp;
    sp.syncMode = SyncMode::FreeRun;
    sp.attackMs = 0.2f;
    sp.releaseMs = 1.0f;
    HostTransportInfo tr;

    auto settleAndMeasure = [&](float mix, float depth, float outDb) -> float
    {
        sp.mix = mix;
        sp.depth = depth;
        sp.outputGainDb = outDb;
        std::vector<float> l(4096, 1.0f), r(4096, 1.0f);
        float* p[2] = { l.data(), r.data() };
        shaper.process(p, 2, nullptr, 0, 4096, sp, tr);
        return l.back();
    };

    check(near(settleAndMeasure(0.0f, 1.0f, 0.0f), 1.0f, 0.005f), "Mix 0% passes dry signal");
    check(near(settleAndMeasure(0.5f, 1.0f, 0.0f), 0.5f, 0.005f), "Mix 50% blends dry/wet");
    check(near(settleAndMeasure(1.0f, 1.0f, 0.0f), 0.0f, 0.005f), "Mix 100% full duck");
    check(near(settleAndMeasure(1.0f, 0.4f, 0.0f), 0.6f, 0.005f), "Depth 40% scales ducking");
    check(near(settleAndMeasure(0.0f, 1.0f, -6.02f), 0.5f, 0.01f), "Output Gain -6dB scales accurately");
    check(near(settleAndMeasure(0.0f, 1.0f, 6.02f), 2.0f, 0.02f), "Output Gain +6dB scales accurately");

    // Attack/Release speed check
    auto runStep = [&](float attackMs, float releaseMs, bool rising) -> float
    {
        AsymmetricGainSmoother sm;
        sm.prepare(sr);
        sm.setAttackReleaseMs(attackMs, releaseMs);
        sm.reset(rising ? 0.0f : 1.0f);
        const float target = rising ? 1.0f : 0.0f;
        float v = 0.0f;
        for (int i = 0; i < 480; ++i) // 10 ms
            v = sm.process(target);
        return v;
    };

    const float fastAttVal = runStep(1.0f, 50.0f, false);
    const float slowAttVal = runStep(40.0f, 50.0f, false);
    check(fastAttVal < slowAttVal - 0.3f, "Faster attack ducks significantly faster than slow attack");

    const float fastRelVal = runStep(2.0f, 5.0f, true);
    const float slowRelVal = runStep(2.0f, 100.0f, true);
    check(fastRelVal > slowRelVal + 0.4f, "Faster release recovers significantly faster than slow release");
}

void testStereoModesAndMono()
{
    using namespace pulsearc;
    using namespace pulsearc::dsp;
    constexpr double sr = 48000.0;
    VolumeShaper shaper;
    shaper.prepare(sr, 512);

    CurveData flatZero, flatOne;
    flatZero.applyPresetPoints({ { 0.0f, 0.0f, 0.0f, SegmentMode::Linear }, { 1.0f, 0.0f, 0.0f, SegmentMode::Linear } });
    flatOne.applyPresetPoints({ { 0.0f, 1.0f, 0.0f, SegmentMode::Linear }, { 1.0f, 1.0f, 0.0f, SegmentMode::Linear } });

    ShaperParams sp;
    sp.syncMode = SyncMode::FreeRun;
    sp.attackMs = 0.2f;
    sp.releaseMs = 1.0f;
    HostTransportInfo tr;

    // 1. Mono processing
    shaper.setCurve(0, flatZero);
    std::vector<float> mono(4096, 0.8f);
    float* mPtr[1] = { mono.data() };
    sp.stereoMode = StereoMode::Linked;
    sp.depth = 0.5f;
    shaper.process(mPtr, 1, nullptr, 0, 4096, sp, tr);
    check(near(mono.back(), 0.4f, 0.01f), "Mono channel processing");

    // 2. Dual L/R independent curves (L ducks to 0, R stays at 1)
    sp.depth = 1.0f;
    sp.stereoMode = StereoMode::DualLR;
    shaper.setCurve(0, flatZero);
    shaper.setCurve(1, flatOne);
    std::vector<float> l(4096, 0.7f), r(4096, 0.7f);
    float* lrPtr[2] = { l.data(), r.data() };
    shaper.process(lrPtr, 2, nullptr, 0, 4096, sp, tr);
    check(near(l.back(), 0.0f, 0.01f) && near(r.back(), 0.7f, 0.01f), "Dual L/R independent curves");

    // 3. Mid/Side processing: duck Mid to 0 while keeping Side at 1
    sp.stereoMode = StereoMode::MidSide;
    shaper.setCurve(0, flatZero); // Mid = 0
    shaper.setCurve(1, flatOne);  // Side = 1
    std::vector<float> msL(4096, 0.8f), msR(4096, -0.2f); // Mid=0.3, Side=0.5 -> outL=0.5, outR=-0.5
    float* msPtr[2] = { msL.data(), msR.data() };
    shaper.process(msPtr, 2, nullptr, 0, 4096, sp, tr);
    check(near(msL.back(), 0.5f, 0.01f) && near(msR.back(), -0.5f, 0.01f), "Mid/Side ducks Mid while preserving Side");

    // 4. Mid/Side exact unity when both curves are 1.0
    shaper.setCurve(0, flatOne);
    shaper.setCurve(1, flatOne);
    std::vector<float> uL(4096, 0.65f), uR(4096, -0.35f);
    float* uPtr[2] = { uL.data(), uR.data() };
    shaper.process(uPtr, 2, nullptr, 0, 4096, sp, tr);
    check(near(uL.back(), 0.65f, 0.005f) && near(uR.back(), -0.35f, 0.005f), "Mid/Side exact unity reconstruction");
}

void testExternalSidechainTriggerAndFallback()
{
    using namespace pulsearc;
    using namespace pulsearc::dsp;
    constexpr double sr = 48000.0;
    VolumeShaper shaper;
    shaper.prepare(sr, 256);

    CurveData duck;
    duck.applyPresetPoints({
        { 0.0f, 0.0f, 0.0f, SegmentMode::Linear },
        { 0.25f, 0.0f, 0.0f, SegmentMode::Linear },
        { 0.55f, 1.0f, 0.0f, SegmentMode::Linear },
        { 1.0f, 1.0f, 0.0f, SegmentMode::Linear }
    });
    shaper.setCurve(0, duck);

    ShaperParams sp;
    sp.syncMode = SyncMode::AudioTrigger;
    sp.scFallback = true;
    sp.scOneShot = true;
    sp.bpm = 120.0f;
    sp.divisionIdx = static_cast<int>(BeatDivision::Div_1_4);
    sp.attackMs = 0.2f;
    sp.releaseMs = 2.0f;
    sp.sidechain.thresholdDb = -18.0f;
    sp.sidechain.sensitivity = 0.5f;
    sp.sidechain.holdMs = 80.0f;
    sp.sidechain.releaseMs = 100.0f;
    sp.sidechain.filterMode = SidechainFilterMode::LowKick;

    HostTransportInfo tr;
    tr.isValid = false;

    // Synthesize a 60 Hz kick burst for 20 ms
    std::vector<float> mainL(4096, 1.0f), mainR(4096, 1.0f);
    std::vector<float> sc(4096, 0.0f);
    for (int i = 200; i < 1200; ++i)
        sc[static_cast<size_t>(i)] = 0.9f * std::sin(2.0f * 3.1415926f * 65.0f * static_cast<float>(i - 200) / static_cast<float>(sr));

    float* mainPtrs[2] = { mainL.data(), mainR.data() };
    const float* scPtrs[1] = { sc.data() };
    shaper.process(mainPtrs, 2, scPtrs, 1, 4096, sp, tr);

    check(shaper.isUsingExternalTrigger(), "External sidechain activates on kick transient");
    check(mainL[2000] < 0.15f, "External kick triggers volume ducking trough", "val=" + std::to_string(mainL[2000]));

    // LowKick filter should reject high-frequency hi-hat click
    SidechainDetector det;
    det.prepare(sr);
    det.setParams(sp.sidechain);
    int hatTriggers = 0;
    for (int i = 0; i < 2000; ++i)
    {
        float fOut = 0.0f;
        const float hat = 0.6f * std::sin(2.0f * 3.1415926f * 9000.0f * static_cast<float>(i) / static_cast<float>(sr));
        if (det.processSample(hat, fOut)) ++hatTriggers;
    }
    check(hatTriggers == 0, "LowKick filter ignores 9 kHz hi-hat transient", "triggers=" + std::to_string(hatTriggers));

    // Verify internal fallback engages after > 2.2 cycles of silence (~1.2 s at 120 BPM)
    std::vector<float> silSc(4096, 0.0f);
    const float* silPtrs[1] = { silSc.data() };
    for (int blk = 0; blk < 20; ++blk)
    {
        std::fill(mainL.begin(), mainL.end(), 1.0f);
        std::fill(mainR.begin(), mainR.end(), 1.0f);
        shaper.process(mainPtrs, 2, silPtrs, 1, 4096, sp, tr);
    }
    check(!shaper.isUsingExternalTrigger(), "Internal fallback resumes when external sidechain goes silent");
}

void testNaNSafety()
{
    using namespace pulsearc::dsp;
    VolumeShaper shaper;
    shaper.prepare(48000.0, 128);
    ShaperParams sp;
    HostTransportInfo tr;

    std::vector<float> l(128, 0.0f), r(128, 0.0f);
    l[10] = std::numeric_limits<float>::quiet_NaN();
    l[20] = std::numeric_limits<float>::infinity();
    r[30] = -std::numeric_limits<float>::infinity();
    r[40] = 1.0e-32f; // denormal
    float* p[2] = { l.data(), r.data() };
    shaper.process(p, 2, nullptr, 0, 128, sp, tr);

    bool allFinite = true;
    for (int i = 0; i < 128; ++i)
        if (!std::isfinite(l[static_cast<size_t>(i)]) || !std::isfinite(r[static_cast<size_t>(i)]))
            allFinite = false;
    check(allFinite, "VolumeShaper sanitizes NaN/Inf/denormal samples");
}

void testPresetsAndUndo()
{
    using namespace pulsearc;
    using namespace pulsearc::presets;

    const auto& factory = getFactoryPresets();
    check(static_cast<int>(factory.size()) >= 24, "24 factory presets exist", "count=" + std::to_string(factory.size()));

    const std::vector<std::string> required = {
        "Nice & Tight", "Classic 4x4", "Free & Basic", "Sub Bass",
        "Sharp Drop", "Deep Pump", "Gentle Duck", "Punch",
        "Tight", "Pumping", "Steep", "Long Duck",
        "Half-Time Pump", "Reverse", "Double Pump", "Reggaeton Bounce",
        "Trap Bounce", "Vocal Duck", "Smooth Pads", "Fast Release",
        "Long Release", "Ghost Kick", "Stereo Ping-Pong", "Mid Focus Duck"
    };
    for (const auto& name : required)
    {
        bool found = false;
        for (const auto& p : factory)
            if (p.name.toStdString() == name) { found = true; break; }
        check(found, "Required factory preset present: " + name);
    }

    // User preset CRUD in isolated temp directory
    juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("pulsearc_test_presets_" + juce::String(juce::Time::currentTimeMillis()));
    tempDir.deleteRecursively();

    PresetManager pm;
    pm.setUserPresetDirectory(tempDir);
    const int baseCount = pm.getNumPresets();

    PresetData user = factory[0];
    user.name = "My Test Duck";
    user.category = "User";
    user.depth = 0.77f;
    juce::String err;
    check(pm.saveUserPreset(user, &err), "PresetManager saveUserPreset", err.toStdString());
    check(pm.getNumPresets() == baseCount + 1, "PresetManager count increments on save");
    const int savedIdx = pm.findPresetByName("My Test Duck");
    check(savedIdx >= baseCount, "PresetManager finds saved preset");
    check(near(pm.getPreset(savedIdx).depth, 0.77f), "PresetManager preserves saved DSP params");

    check(!pm.deleteUserPreset(0, &err), "PresetManager protects factory preset from delete");
    check(!pm.renameUserPreset(0, "Hacked", &err), "PresetManager protects factory preset from rename");

    check(pm.renameUserPreset(savedIdx, "Renamed Duck", &err), "PresetManager renameUserPreset", err.toStdString());
    const int renIdx = pm.findPresetByName("Renamed Duck");
    check(renIdx >= baseCount && pm.findPresetByName("My Test Duck") == -1, "PresetManager rename updated index");

    check(pm.deleteUserPreset(renIdx, &err), "PresetManager deleteUserPreset", err.toStdString());
    check(pm.getNumPresets() == baseCount, "PresetManager count restored after delete");
    tempDir.deleteRecursively();

    // Undo / Redo test
    UndoHistory hist;
    CurveUndoSnapshot s0, s1, s2;
    s0.curveA.resetFlatUnity();
    s1.curveA.resetToDefault();
    s2.curveA.resetToDefault();
    s2.curveA.flipVertical();
    hist.reset(s0);
    hist.push(s1);
    hist.push(s2);
    check(hist.canUndo() && !hist.canRedo(), "UndoHistory initial cursor");
    const auto* u1 = hist.undo();
    check(u1 != nullptr && *u1 == s1, "UndoHistory undo step 1");
    const auto* u0 = hist.undo();
    check(u0 != nullptr && *u0 == s0, "UndoHistory undo step 2");
    check(!hist.canUndo(), "UndoHistory reaches bottom");
    const auto* r1 = hist.redo();
    check(r1 != nullptr && *r1 == s1, "UndoHistory redo step 1");
}

void testProcessorAutomationStateAndRealtimeSafety()
{
    using namespace pulsearc;

    PulseArcAudioProcessor proc;
    MockPlayHead ph;
    proc.setPlayHead(&ph);

    // Check supported bus layouts
    auto stereoStereo = proc.getBusesLayout();
    check(proc.isBusesLayoutSupported(stereoStereo), "Processor supports stereo main + optional SC");

    juce::AudioProcessor::BusesLayout monoMono;
    monoMono.inputBuses.add(juce::AudioChannelSet::mono());
    monoMono.inputBuses.add(juce::AudioChannelSet::disabled());
    monoMono.outputBuses.add(juce::AudioChannelSet::mono());
    check(proc.isBusesLayoutSupported(monoMono), "Processor supports mono main");

    juce::AudioProcessor::BusesLayout scStereo = stereoStereo;
    scStereo.inputBuses.set(1, juce::AudioChannelSet::stereo());
    check(proc.isBusesLayoutSupported(scStereo), "Processor supports enabled stereo sidechain bus");

    // Check automatable parameters exposed
    const char* requiredParams[] = {
        param::mix, param::depth, param::attack, param::release,
        param::outputGain, param::presetIndex, param::scThreshold,
        param::timing, param::bpm, param::syncMode, param::division, param::stereoMode
    };
    for (const char* pid : requiredParams)
        check(proc.getAPVTS().getParameter(pid) != nullptr, std::string("APVTS exposes parameter: ") + pid);

    // Set custom state + curve and verify save/restore
    proc.applyPreset(5, true); // Reggaeton Bounce
    auto customCurve = proc.getCurve(0);
    customCurve.addPoint(0.27f, 0.33f, 0.4f, dsp::SegmentMode::Smooth);
    proc.setCurve(0, customCurve, true, true);
    proc.getAPVTS().getParameter(param::mix)->setValueNotifyingHost(0.64f);
    proc.getAPVTS().getParameter(param::outputGain)->setValueNotifyingHost(0.75f);
    proc.getUiPreferences().uiScale = 1.25f;

    juce::MemoryBlock stateBlob;
    proc.getStateInformation(stateBlob);
    check(stateBlob.getSize() > 100, "Processor getStateInformation non-empty");

    PulseArcAudioProcessor restored;
    restored.setStateInformation(stateBlob.getData(), static_cast<int>(stateBlob.getSize()));
    check(near(restored.getAPVTS().getRawParameterValue(param::mix)->load(), 0.64f, 0.01f), "State restore preserves Mix");
    check(restored.getCurve(0) == customCurve, "State restore preserves custom curve");
    check(near(restored.getUiPreferences().uiScale, 1.25f, 0.01f), "State restore preserves UI scale");

    // Zero-allocation real-time audio safety check + CPU benchmark
    proc.prepareToPlay(48000.0, 256);
    juce::AudioBuffer<float> buf(proc.getTotalNumInputChannels(), 256);
    juce::MidiBuffer midi;
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
        for (int i = 0; i < 256; ++i)
            buf.setSample(ch, i, 0.5f * std::sin(0.05f * static_cast<float>(i)));

    // Warm-up block
    proc.processBlock(buf, midi);

    gAllocCount = 0;
    gTrackAllocs = true;

    const auto t0 = std::chrono::steady_clock::now();
    constexpr int kBlocks = 500; // ~2.67 seconds of audio at 48k/256
    for (int b = 0; b < kBlocks; ++b)
    {
        ph.ppq = static_cast<double>(b * 256) * (128.0 / 60.0 / 48000.0);
        proc.processBlock(buf, midi);
    }
    const auto t1 = std::chrono::steady_clock::now();
    gTrackAllocs = false;

    const size_t rtAllocs = gAllocCount;
    check(rtAllocs == 0, "Zero heap allocations during processBlock", "allocs=" + std::to_string(rtAllocs));

    const double elapsedMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    const double audioMs = (static_cast<double>(kBlocks * 256) / 48000.0) * 1000.0;
    const double cpuPct = (elapsedMs / audioMs) * 100.0;
    std::cout << "[INFO] DSP Benchmark (48kHz / 256 spl / stereo): "
              << elapsedMs << " ms for " << audioMs << " ms audio => "
              << cpuPct << "% of single core\n";
    check(cpuPct < 5.0, "Low CPU usage (< 5% of single core)", "cpuPct=" + std::to_string(cpuPct));
}

void testSplitBandAndMidiTrigger()
{
    using namespace pulsearc;
    using namespace pulsearc::dsp;
    constexpr double sr = 48000.0;

    VolumeShaper shaper;
    shaper.prepare(sr, 512);

    CurveData flatZero;
    flatZero.applyPresetPoints({ { 0.0f, 0.0f, 0.0f, SegmentMode::Linear }, { 1.0f, 0.0f, 0.0f, SegmentMode::Linear } });
    shaper.setCurve(0, flatZero);

    ShaperParams sp;
    sp.syncMode = SyncMode::FreeRun;
    sp.attackMs = 0.2f;
    sp.releaseMs = 1.0f;
    sp.bandEnabled = true;
    sp.bandFreqHz = 190.0f;
    HostTransportInfo tr;

    auto measureRms = [&](float freqHz) -> float
    {
        shaper.reset();
        shaper.setCurve(0, flatZero);
        constexpr int N = 8192;
        std::vector<float> l(N), r(N);
        for (int i = 0; i < N; ++i)
        {
            const float s = 0.5f * std::sin(2.0f * 3.1415926f * freqHz * static_cast<float>(i) / static_cast<float>(sr));
            l[static_cast<size_t>(i)] = s;
            r[static_cast<size_t>(i)] = s;
        }
        float* ptrs[2] = { l.data(), r.data() };
        shaper.process(ptrs, 2, nullptr, 0, N, sp, tr);
        double sum = 0.0;
        for (int i = 4096; i < N; ++i)
            sum += static_cast<double>(l[static_cast<size_t>(i)] * l[static_cast<size_t>(i)]);
        return static_cast<float>(std::sqrt(sum / 4096.0));
    };

    const float lowRms  = measureRms(60.0f);
    const float highRms = measureRms(3000.0f);
    check(lowRms < 0.08f, "Split-Band ducks 60 Hz sub-bass strongly", "lowRms=" + std::to_string(lowRms));
    check(highRms > 0.30f, "Split-Band preserves 3 kHz highs cleanly", "highRms=" + std::to_string(highRms));

    // MIDI trigger resets phase cleanly on exact sample offset
    CurveData ramp;
    ramp.applyPresetPoints({ { 0.0f, 0.0f, 0.0f, SegmentMode::Linear }, { 1.0f, 1.0f, 0.0f, SegmentMode::Linear } });
    shaper.reset();
    shaper.setCurve(0, ramp);
    sp.bandEnabled = false;
    sp.syncMode = SyncMode::MidiTrigger;
    sp.scOneShot = true;
    sp.scFallback = false;
    sp.bpm = 120.0f;
    sp.divisionIdx = static_cast<int>(BeatDivision::Div_1_4);

    std::vector<float> ml(256, 1.0f), mr(256, 1.0f);
    float* mp[2] = { ml.data(), mr.data() };
    shaper.process(mp, 2, nullptr, 0, 256, sp, tr, 100);
    check(shaper.getCurrentPhase() > 0.0 && shaper.getCurrentPhase() < 0.05,
          "MIDI trigger restarts one-shot curve phase", "phase=" + std::to_string(shaper.getCurrentPhase()));

    // Check new APVTS parameters exist
    PulseArcAudioProcessor proc;
    check(proc.getAPVTS().getParameter(param::bandEnabled) != nullptr, "APVTS exposes bandEnabled");
    check(proc.getAPVTS().getParameter(param::bandFreq) != nullptr, "APVTS exposes bandFreq");
    check(proc.acceptsMidi(), "Processor accepts MIDI for MIDI Trigger mode");
}

} // namespace

int main()
{
    std::cout << "Running PulseArc Automated DSP & Processor Test Suite...\n";
    testCurveData();
    testCurveEngineCrossfade();
    testTempoSyncAndDivisions();
    testMixDepthGainAttackRelease();
    testStereoModesAndMono();
    testExternalSidechainTriggerAndFallback();
    testNaNSafety();
    testPresetsAndUndo();
    testSplitBandAndMidiTrigger();
    testProcessorAutomationStateAndRealtimeSafety();

    std::cout << "========================================\n";
    std::cout << "Passed: " << gPassed << " | Failed: " << gFailed << "\n";
    std::cout << "========================================\n";
    return (gFailed == 0) ? 0 : 1;
}
