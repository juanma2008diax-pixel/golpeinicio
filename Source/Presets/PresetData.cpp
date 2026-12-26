#include "PresetData.h"

#include <algorithm>

namespace pulsearc::presets
{

using dsp::CurveData;
using dsp::CurvePoint;
using dsp::SegmentMode;

juce::var PresetData::toVar() const
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("format", "PulseArcPreset");
    obj->setProperty("version", 1);
    obj->setProperty("name", name);
    obj->setProperty("category", category);
    obj->setProperty("author", author);
    obj->setProperty("description", description);
    obj->setProperty("isFactory", isFactory);

    auto* params = new juce::DynamicObject();
    params->setProperty(param::mix, static_cast<double>(mix));
    params->setProperty(param::depth, static_cast<double>(depth));
    params->setProperty(param::attack, static_cast<double>(attackMs));
    params->setProperty(param::release, static_cast<double>(releaseMs));
    params->setProperty(param::outputGain, static_cast<double>(outputGainDb));
    params->setProperty(param::timing, static_cast<double>(timingOffset));
    params->setProperty(param::bpm, static_cast<double>(bpm));
    params->setProperty(param::syncMode, syncMode);
    params->setProperty(param::division, divisionIdx);
    params->setProperty(param::stereoMode, stereoMode);
    params->setProperty(param::stereoOffset, static_cast<double>(stereoOffset));
    params->setProperty(param::scThreshold, static_cast<double>(scThreshold));
    params->setProperty(param::scSensitivity, static_cast<double>(scSensitivity));
    params->setProperty(param::scHold, static_cast<double>(scHoldMs));
    params->setProperty(param::scRelease, static_cast<double>(scReleaseMs));
    params->setProperty(param::scFilter, scFilter);
    params->setProperty(param::scFallback, scFallback);
    params->setProperty(param::scOneShot, scOneShot);
    params->setProperty(param::loopLink, loopLink);

    obj->setProperty("parameters", juce::var(params));
    obj->setProperty("curveA", curveA.toVar());
    obj->setProperty("curveB", curveB.toVar());
    return juce::var(obj);
}

bool PresetData::fromVar(const juce::var& v, PresetData& out)
{
    auto* obj = v.getDynamicObject();
    if (obj == nullptr)
        return false;

    out = PresetData {};
    if (obj->hasProperty("name"))        out.name = obj->getProperty("name").toString();
    if (obj->hasProperty("category"))    out.category = obj->getProperty("category").toString();
    if (obj->hasProperty("author"))      out.author = obj->getProperty("author").toString();
    if (obj->hasProperty("description")) out.description = obj->getProperty("description").toString();
    if (obj->hasProperty("isFactory"))   out.isFactory = static_cast<bool>(obj->getProperty("isFactory"));

    if (auto* p = obj->getProperty("parameters").getDynamicObject())
    {
        auto readF = [p](const char* key, float fallback) -> float
        {
            return p->hasProperty(key) ? static_cast<float>(static_cast<double>(p->getProperty(key))) : fallback;
        };
        auto readI = [p](const char* key, int fallback) -> int
        {
            return p->hasProperty(key) ? static_cast<int>(p->getProperty(key)) : fallback;
        };
        auto readB = [p](const char* key, bool fallback) -> bool
        {
            return p->hasProperty(key) ? static_cast<bool>(p->getProperty(key)) : fallback;
        };

        out.mix           = std::clamp(readF(param::mix, 1.0f), 0.0f, 1.0f);
        out.depth         = std::clamp(readF(param::depth, 1.0f), 0.0f, 1.0f);
        out.attackMs      = std::clamp(readF(param::attack, 2.0f), 0.1f, 150.0f);
        out.releaseMs     = std::clamp(readF(param::release, 12.0f), 1.0f, 500.0f);
        out.outputGainDb  = std::clamp(readF(param::outputGain, 0.0f), -24.0f, 12.0f);
        out.timingOffset  = std::clamp(readF(param::timing, 0.0f), -0.5f, 0.5f);
        out.bpm           = std::clamp(readF(param::bpm, 128.0f), 20.0f, 300.0f);
        out.syncMode      = std::clamp(readI(param::syncMode, 0), 0, 2);
        out.divisionIdx   = std::clamp(readI(param::division, static_cast<int>(BeatDivision::Div_1_4)),
                                       0, static_cast<int>(BeatDivision::Count) - 1);
        out.stereoMode    = std::clamp(readI(param::stereoMode, 0), 0, 2);
        out.stereoOffset  = std::clamp(readF(param::stereoOffset, 0.0f), -0.5f, 0.5f);
        out.scThreshold   = std::clamp(readF(param::scThreshold, -18.0f), -60.0f, 0.0f);
        out.scSensitivity = std::clamp(readF(param::scSensitivity, 0.55f), 0.0f, 1.0f);
        out.scHoldMs      = std::clamp(readF(param::scHold, 50.0f), 1.0f, 500.0f);
        out.scReleaseMs   = std::clamp(readF(param::scRelease, 120.0f), 5.0f, 1000.0f);
        out.scFilter      = std::clamp(readI(param::scFilter, 1), 0, 2);
        out.scFallback    = readB(param::scFallback, true);
        out.scOneShot     = readB(param::scOneShot, true);
        out.loopLink      = readB(param::loopLink, false);
    }

    if (obj->hasProperty("curveA"))
        out.curveA = CurveData::fromVar(obj->getProperty("curveA"));
    if (obj->hasProperty("curveB"))
        out.curveB = CurveData::fromVar(obj->getProperty("curveB"));
    else
        out.curveB = out.curveA;

    return true;
}

juce::String PresetData::toJsonString() const
{
    return juce::JSON::toString(toVar(), false);
}

bool PresetData::fromJsonString(const juce::String& json, PresetData& outPreset)
{
    juce::var parsed;
    if (juce::JSON::parse(json, parsed).failed())
        return false;
    return fromVar(parsed, outPreset);
}

namespace
{
    PresetData makePreset(const char* name,
                          const char* category,
                          const char* desc,
                          float mix,
                          float depth,
                          float attackMs,
                          float releaseMs,
                          BeatDivision div,
                          std::vector<CurvePoint> ptsA,
                          StereoMode stereo = StereoMode::Linked,
                          float stereoOffset = 0.0f,
                          std::vector<CurvePoint> ptsB = {})
    {
        PresetData p;
        p.name = name;
        p.category = category;
        p.author = "AetherDSP";
        p.description = desc;
        p.isFactory = true;
        p.mix = mix;
        p.depth = depth;
        p.attackMs = attackMs;
        p.releaseMs = releaseMs;
        p.divisionIdx = static_cast<int>(div);
        p.stereoMode = static_cast<int>(stereo);
        p.stereoOffset = stereoOffset;
        p.curveA.applyPresetPoints(ptsA);
        if (!ptsB.empty())
            p.curveB.applyPresetPoints(ptsB);
        else
            p.curveB = p.curveA;
        return p;
    }

    std::vector<PresetData> buildFactoryPresets()
    {
        using M = SegmentMode;
        std::vector<PresetData> list;
        list.reserve(22);

        // 1. Classic Sidechain
        list.push_back(makePreset("Classic Sidechain", "EDM / House",
            "Clean, punchy quarter-note house duck with balanced recovery",
            1.0f, 0.92f, 1.5f, 10.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f,  0.30f, M::Smooth },
                { 0.14f, 0.12f,  0.22f, M::Smooth },
                { 0.44f, 0.86f,  0.12f, M::Smooth },
                { 0.72f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 1.00f,  0.00f, M::Smooth }
            }));

        // 2. Deep Pump
        list.push_back(makePreset("Deep Pump", "EDM / House",
            "Heavy trough leaving maximum headroom for a booming kick",
            1.0f, 1.00f, 1.2f, 14.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f, -0.20f, M::Smooth },
                { 0.30f, 0.03f, -0.35f, M::Smooth },
                { 0.68f, 0.78f,  0.15f, M::Smooth },
                { 0.90f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 1.00f,  0.00f, M::Smooth }
            }));

        // 3. Gentle Duck
        list.push_back(makePreset("Gentle Duck", "Subtle / Mix",
            "Transparent -6 dB kiss to glue kick and bass together",
            0.70f, 0.55f, 4.0f, 20.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.32f,  0.18f, M::Smooth },
                { 0.16f, 0.52f,  0.15f, M::Smooth },
                { 0.46f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 1.00f,  0.00f, M::Smooth }
            }));

        // 4. Hard Pump
        list.push_back(makePreset("Hard Pump", "EDM / House",
            "Aggressive festival drop pump with sharp cliff edge",
            1.0f, 1.00f, 0.5f, 6.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f,  0.00f, M::Hold },
                { 0.28f, 0.00f, -0.55f, M::Linear },
                { 0.58f, 0.96f,  0.30f, M::Smooth },
                { 0.94f, 1.00f, -0.30f, M::Linear },
                { 1.00f, 0.00f,  0.00f, M::Linear }
            }));

        // 5. Trap Bounce
        list.push_back(makePreset("Trap Bounce", "Urban / Bass",
            "Syncopated eighth-note groove for 808s and dark melodies",
            0.90f, 0.85f, 1.8f, 12.0f, BeatDivision::Div_1_2, {
                { 0.00f, 0.05f, -0.25f, M::Smooth },
                { 0.18f, 0.95f,  0.00f, M::Smooth },
                { 0.35f, 0.98f,  0.00f, M::Linear },
                { 0.38f, 0.12f,  0.22f, M::Smooth },
                { 0.55f, 1.00f,  0.00f, M::Smooth },
                { 0.75f, 0.40f,  0.15f, M::Smooth },
                { 0.92f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 1.00f,  0.00f, M::Smooth }
            }));

        // 6. Reggaeton Bounce
        list.push_back(makePreset("Reggaeton Bounce", "Urban / Bass",
            "Dembow-aligned pocket duck accentuating the snare bounce",
            0.92f, 0.88f, 1.5f, 11.0f, BeatDivision::Div_1_2, {
                { 0.00f, 0.00f,  0.28f, M::Smooth },
                { 0.16f, 0.88f,  0.15f, M::Smooth },
                { 0.34f, 1.00f, -0.20f, M::Linear },
                { 0.375f, 0.25f, 0.25f, M::Smooth },
                { 0.50f, 0.05f,  0.28f, M::Smooth },
                { 0.68f, 0.96f,  0.00f, M::Smooth },
                { 0.86f, 0.45f,  0.20f, M::Smooth },
                { 1.00f, 1.00f,  0.00f, M::Smooth }
            }));

        // 7. Hyperpop Pump
        list.push_back(makePreset("Hyperpop Pump", "Experimental",
            "Ultra-fast elastic eighth-note swell for bright supersaws",
            1.0f, 1.00f, 0.4f, 4.0f, BeatDivision::Div_1_8, {
                { 0.00f, 0.00f, -0.65f, M::Linear },
                { 0.42f, 0.18f,  0.65f, M::Smooth },
                { 0.72f, 1.00f,  0.10f, M::Smooth },
                { 0.92f, 0.92f, -0.60f, M::Linear },
                { 1.00f, 0.00f,  0.00f, M::Linear }
            }));

        // 8. EDM Sidechain
        list.push_back(makePreset("EDM Sidechain", "EDM / House",
            "Tight modern progressive house groove with clean transient room",
            1.0f, 0.96f, 1.0f, 8.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f, -0.10f, M::Hold },
                { 0.12f, 0.00f, -0.30f, M::Smooth },
                { 0.35f, 0.60f,  0.25f, M::Smooth },
                { 0.60f, 1.00f,  0.00f, M::Smooth },
                { 0.96f, 1.00f,  0.00f, M::Linear },
                { 1.00f, 0.08f,  0.00f, M::Linear }
            }));

        // 9. Vocal Duck
        list.push_back(makePreset("Vocal Duck", "Subtle / Mix",
            "Gentle fast-recovering dip designed to seat leads smoothly",
            0.60f, 0.48f, 3.5f, 24.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.45f,  0.25f, M::Smooth },
                { 0.14f, 0.72f,  0.20f, M::Smooth },
                { 0.38f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 1.00f,  0.00f, M::Smooth }
            }));

        // 10. Smooth Pads
        list.push_back(makePreset("Smooth Pads", "Subtle / Mix",
            "Silky sinusoidal breathing motion for ambient pads and strings",
            0.85f, 0.72f, 8.0f, 35.0f, BeatDivision::Div_1_2, {
                { 0.00f, 0.20f,  0.05f, M::Smooth },
                { 0.50f, 1.00f,  0.05f, M::Smooth },
                { 1.00f, 0.20f,  0.00f, M::Smooth }
            }));

        // 11. Fast Release
        list.push_back(makePreset("Fast Release", "EDM / House",
            "Short micro-dip preserving groove energy on stabs and plucks",
            1.0f, 0.95f, 0.8f, 4.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f,  0.55f, M::Smooth },
                { 0.12f, 0.78f,  0.30f, M::Smooth },
                { 0.26f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 1.00f,  0.00f, M::Smooth }
            }));

        // 12. Long Release
        list.push_back(makePreset("Long Release", "EDM / House",
            "Sweeping slow inhale rising right up to the end of the bar",
            1.0f, 0.95f, 2.0f, 28.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f, -0.35f, M::Smooth },
                { 0.22f, 0.08f, -0.30f, M::Smooth },
                { 0.65f, 0.52f,  0.08f, M::Smooth },
                { 0.96f, 1.00f,  0.00f, M::Linear },
                { 1.00f, 0.10f,  0.00f, M::Linear }
            }));

        // 13. Half-Time Pump
        list.push_back(makePreset("Half-Time Pump", "Rhythmic",
            "Wide 1/2-note pulse for dubstep, downtempo, and cinematic drops",
            1.0f, 0.94f, 2.5f, 22.0f, BeatDivision::Div_1_2, {
                { 0.00f, 0.00f, -0.15f, M::Smooth },
                { 0.20f, 0.10f,  0.20f, M::Smooth },
                { 0.55f, 0.95f,  0.05f, M::Smooth },
                { 0.88f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 0.00f,  0.00f, M::Smooth }
            }));

        // 14. Quarter Note Pump
        list.push_back(makePreset("Quarter Note Pump", "EDM / House",
            "Linear triangular pumping envelope on every beat",
            1.0f, 1.00f, 1.0f, 7.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f,  0.00f, M::Linear },
                { 0.50f, 1.00f,  0.00f, M::Linear },
                { 0.96f, 1.00f,  0.00f, M::Linear },
                { 1.00f, 0.00f,  0.00f, M::Linear }
            }));

        // 15. Ghost Kick
        list.push_back(makePreset("Ghost Kick", "Rhythmic",
            "Full duck with an added subtle ghost dip on the upbeat",
            1.0f, 0.90f, 1.2f, 9.0f, BeatDivision::Div_1_2, {
                { 0.00f, 0.00f,  0.25f, M::Smooth },
                { 0.20f, 0.88f,  0.05f, M::Smooth },
                { 0.42f, 1.00f,  0.00f, M::Linear },
                { 0.50f, 0.28f,  0.30f, M::Smooth },
                { 0.66f, 0.95f,  0.00f, M::Smooth },
                { 0.85f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 0.15f,  0.00f, M::Linear }
            }));

        // 16. Sub Bass Control
        list.push_back(makePreset("Sub Bass Control", "Subtle / Mix",
            "Precision transient carve keeping sub energy rock solid",
            1.0f, 1.00f, 0.6f, 5.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f,  0.00f, M::Hold },
                { 0.10f, 0.00f,  0.40f, M::Smooth },
                { 0.24f, 0.98f,  0.00f, M::Smooth },
                { 0.97f, 1.00f,  0.00f, M::Linear },
                { 1.00f, 0.00f,  0.00f, M::Linear }
            }));

        // 17. Rhythmic Gate
        list.push_back(makePreset("Rhythmic Gate", "Rhythmic",
            "Classic 1/16 trance-gate chop pattern with crisp holds",
            1.0f, 1.00f, 0.5f, 3.0f, BeatDivision::Div_1_1, {
                { 0.000f, 1.00f, 0.00f, M::Hold },
                { 0.062f, 0.00f, 0.00f, M::Hold },
                { 0.125f, 1.00f, 0.00f, M::Hold },
                { 0.188f, 0.00f, 0.00f, M::Hold },
                { 0.250f, 0.85f, 0.00f, M::Hold },
                { 0.375f, 0.00f, 0.00f, M::Hold },
                { 0.438f, 1.00f, 0.00f, M::Hold },
                { 0.500f, 0.00f, 0.00f, M::Hold },
                { 0.562f, 1.00f, 0.00f, M::Hold },
                { 0.625f, 0.00f, 0.00f, M::Hold },
                { 0.688f, 1.00f, 0.00f, M::Hold },
                { 0.750f, 1.00f, 0.00f, M::Hold },
                { 0.875f, 0.00f, 0.00f, M::Hold },
                { 0.938f, 1.00f, 0.00f, M::Hold },
                { 1.000f, 1.00f, 0.00f, M::Hold }
            }));

        // 18. Creative Movement
        list.push_back(makePreset("Creative Movement", "Experimental",
            "Multi-peak undulating shimmer adding organic bounce to chords",
            0.88f, 0.82f, 2.0f, 14.0f, BeatDivision::Div_1_1, {
                { 0.00f, 0.20f,  0.30f, M::Smooth },
                { 0.18f, 0.95f, -0.25f, M::Smooth },
                { 0.33f, 0.35f,  0.35f, M::Smooth },
                { 0.52f, 1.00f, -0.30f, M::Smooth },
                { 0.68f, 0.10f,  0.20f, M::Smooth },
                { 0.82f, 0.82f,  0.10f, M::Smooth },
                { 0.92f, 0.48f,  0.25f, M::Smooth },
                { 1.00f, 0.20f,  0.00f, M::Smooth }
            }));

        // 19. Reverse Pump
        list.push_back(makePreset("Reverse Pump", "Experimental",
            "Swelling reverse-cymbal drop ending abruptly on the beat",
            1.0f, 0.98f, 0.8f, 10.0f, BeatDivision::Div_1_4, {
                { 0.00f, 1.00f,  0.30f, M::Smooth },
                { 0.32f, 0.82f,  0.20f, M::Smooth },
                { 0.68f, 0.18f, -0.40f, M::Smooth },
                { 0.94f, 0.00f,  0.00f, M::Linear },
                { 1.00f, 1.00f,  0.00f, M::Linear }
            }));

        // 20. Custom Curve
        list.push_back(makePreset("Custom Curve", "Utility",
            "Clean flat unity starting canvas ready for custom drawing",
            1.0f, 1.00f, 2.0f, 12.0f, BeatDivision::Div_1_4, {
                { 0.00f, 1.00f,  0.00f, M::Smooth },
                { 0.50f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 1.00f,  0.00f, M::Smooth }
            }));

        // 21. Stereo Ping-Pong (Dual L/R with 50% phase offset!)
        list.push_back(makePreset("Stereo Ping-Pong", "Experimental",
            "Alternating L/R rhythmic bounce using Dual L/R phase offset",
            0.95f, 0.92f, 1.5f, 10.0f, BeatDivision::Div_1_2,
            {
                { 0.00f, 0.05f,  0.25f, M::Smooth },
                { 0.24f, 1.00f,  0.00f, M::Smooth },
                { 0.50f, 0.05f,  0.00f, M::Smooth },
                { 0.78f, 0.20f,  0.00f, M::Smooth },
                { 1.00f, 0.05f,  0.00f, M::Smooth }
            },
            StereoMode::DualLR, 0.50f,
            {
                { 0.00f, 0.05f,  0.25f, M::Smooth },
                { 0.24f, 1.00f,  0.00f, M::Smooth },
                { 0.50f, 0.05f,  0.00f, M::Smooth },
                { 0.78f, 0.20f,  0.00f, M::Smooth },
                { 1.00f, 0.05f,  0.00f, M::Smooth }
            }));

        // 22. Mid Focus Duck (Mid/Side mode)
        list.push_back(makePreset("Mid Focus Duck", "Subtle / Mix",
            "Carves center Mid heavily while keeping stereo Sides lush and wide",
            1.0f, 0.95f, 1.2f, 10.0f, BeatDivision::Div_1_4,
            {
                { 0.00f, 0.00f,  0.28f, M::Smooth },
                { 0.20f, 0.20f,  0.20f, M::Smooth },
                { 0.55f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 1.00f,  0.00f, M::Smooth }
            },
            StereoMode::MidSide, 0.0f,
            {
                { 0.00f, 0.72f,  0.20f, M::Smooth },
                { 0.30f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 1.00f,  0.00f, M::Smooth }
            }));

        return list;
    }
} // namespace

const std::vector<PresetData>& getFactoryPresets()
{
    static const std::vector<PresetData> kFactory = buildFactoryPresets();
    return kFactory;
}

} // namespace pulsearc::presets
