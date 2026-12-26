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
        out.syncMode      = std::clamp(readI(param::syncMode, 0), 0, 3);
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
        list.reserve(24);

        // =========================================================================
        // BANCO 1 (Slots 1-16): 16 curvas clásicas fieles estilo Kickstart 2 (2x8)
        // Interpolaciones C1 suaves (Smooth / S-curve / exponenciales) sin clics.
        // =========================================================================

        // 1. Nice & Tight (Default iconico: bajada rapida suave y recuperacion continua en S)
        list.push_back(makePreset("Nice & Tight", "Classic 4x4",
            "Corte limpio, rapida subida en S y cola plana para pegada moderna",
            1.0f, 1.00f, 1.2f, 8.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.14f, -0.25f, M::Smooth },
                { 0.09f, 0.00f,  0.00f, M::Smooth },
                { 0.44f, 1.00f,  0.00f, M::Smooth },
                { 0.94f, 1.00f, -0.15f, M::Smooth },
                { 1.00f, 0.14f,  0.00f, M::Smooth }
            }));

        // 2. Classic 4x4 (Bombeo estandar de house)
        list.push_back(makePreset("Classic 4x4", "Classic 4x4",
            "Bombeo estandar cuatro-por-cuatro con recuperacion equilibrada",
            1.0f, 0.96f, 1.5f, 10.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.02f,  0.00f, M::Smooth },
                { 0.08f, 0.00f, -0.05f, M::Smooth },
                { 0.58f, 1.00f,  0.00f, M::Smooth },
                { 0.94f, 1.00f, -0.15f, M::Smooth },
                { 1.00f, 0.02f,  0.00f, M::Smooth }
            }));

        // 3. Free & Basic (Ducking natural y redondo)
        list.push_back(makePreset("Free & Basic", "Classic 4x4",
            "Curva musical abierta ideal para bajos, acordes y synths house",
            1.0f, 0.92f, 2.0f, 12.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.08f, -0.10f, M::Smooth },
                { 0.12f, 0.00f,  0.08f, M::Smooth },
                { 0.48f, 0.98f,  0.05f, M::Smooth },
                { 0.92f, 1.00f, -0.10f, M::Smooth },
                { 1.00f, 0.08f,  0.00f, M::Smooth }
            }));

        // 4. Sub Bass (Espacio amplio y profundo para el sub/kick)
        list.push_back(makePreset("Sub Bass", "Sub / Low End",
            "Bajada profunda y sostenida para liberar todo el subgrave al kick",
            1.0f, 1.00f, 1.0f, 10.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f,  0.00f, M::Smooth },
                { 0.24f, 0.00f, -0.30f, M::Smooth },
                { 0.58f, 1.00f,  0.00f, M::Smooth },
                { 0.95f, 1.00f, -0.20f, M::Smooth },
                { 1.00f, 0.00f,  0.00f, M::Smooth }
            }));

        // 5. Sharp Drop (Ataque inmediato y recuperacion tardia)
        list.push_back(makePreset("Sharp Drop", "Classic 4x4",
            "Caida inmediata y sostenida con entrada pronunciada en el offbeat",
            1.0f, 1.00f, 0.8f, 7.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f,  0.00f, M::Smooth },
                { 0.42f, 0.00f, -0.45f, M::Smooth },
                { 0.66f, 1.00f,  0.00f, M::Smooth },
                { 0.96f, 1.00f, -0.25f, M::Smooth },
                { 1.00f, 0.00f,  0.00f, M::Smooth }
            }));

        // 6. Deep Pump (Exponencial profunda continua)
        list.push_back(makePreset("Deep Pump", "Classic 4x4",
            "Curva exponencial profunda con subida sedosa hacia el final del beat",
            1.0f, 1.00f, 1.2f, 14.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f, -0.10f, M::Smooth },
                { 0.28f, 0.02f, -0.46f, M::Smooth },
                { 0.90f, 1.00f, -0.12f, M::Smooth },
                { 0.95f, 0.98f, -0.20f, M::Smooth },
                { 1.00f, 0.00f,  0.00f, M::Smooth }
            }));

        // 7. Gentle Duck (Sutil para mezcla)
        list.push_back(makePreset("Gentle Duck", "Subtle / Mix",
            "Atenuacion transparente para pegar kick y bajo sin bombeo agresivo",
            0.78f, 0.60f, 3.5f, 18.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.34f,  0.05f, M::Smooth },
                { 0.14f, 0.32f,  0.14f, M::Smooth },
                { 0.50f, 1.00f,  0.00f, M::Smooth },
                { 0.93f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 0.34f,  0.00f, M::Smooth }
            }));

        // 8. Punch (S-curve musical continua con pegada)
        list.push_back(makePreset("Punch", "Classic 4x4",
            "Curva en S con pegada elastica perfecta para EDM, house y pop",
            1.0f, 0.98f, 1.0f, 9.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.05f, -0.20f, M::Smooth },
                { 0.16f, 0.00f, -0.05f, M::Smooth },
                { 0.60f, 1.00f,  0.00f, M::Smooth },
                { 0.94f, 1.00f, -0.15f, M::Smooth },
                { 1.00f, 0.05f,  0.00f, M::Smooth }
            }));

        // 9. Tight (Micro-duck ultra rapido)
        list.push_back(makePreset("Tight", "Sub / Low End",
            "Hueco corto y preciso que deja respirar el transitorio del kick",
            1.0f, 1.00f, 0.8f, 5.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f,  0.00f, M::Smooth },
                { 0.07f, 0.00f,  0.28f, M::Smooth },
                { 0.24f, 1.00f,  0.00f, M::Smooth },
                { 0.95f, 1.00f, -0.15f, M::Smooth },
                { 1.00f, 0.00f,  0.00f, M::Smooth }
            }));

        // 10. Pumping (Festival / Big Room continuo)
        list.push_back(makePreset("Pumping", "Classic 4x4",
            "Bombeo en S profundo y energico para leads, supersaws y pads",
            1.0f, 1.00f, 1.0f, 10.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f,  0.00f, M::Smooth },
                { 0.28f, 0.00f, -0.15f, M::Smooth },
                { 0.78f, 1.00f,  0.00f, M::Smooth },
                { 0.95f, 1.00f, -0.20f, M::Smooth },
                { 1.00f, 0.00f,  0.00f, M::Smooth }
            }));

        // 11. Steep (Cola limpia y entrada empinada)
        list.push_back(makePreset("Steep", "Classic 4x4",
            "Corte extendido tipo puerta suave con subida empinada musical",
            1.0f, 1.00f, 0.7f, 6.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f,  0.00f, M::Smooth },
                { 0.50f, 0.00f, -0.58f, M::Smooth },
                { 0.64f, 0.98f,  0.12f, M::Smooth },
                { 0.96f, 1.00f, -0.20f, M::Smooth },
                { 1.00f, 0.00f,  0.00f, M::Smooth }
            }));

        // 12. Long Duck (Ducking prolongado 1/2)
        list.push_back(makePreset("Long Duck", "Groove & Long",
            "Ducking prolongado de medio tiempo para atmosferas y drops lentos",
            1.0f, 0.96f, 2.2f, 22.0f, BeatDivision::Div_1_2, {
                { 0.00f, 0.00f,  0.00f, M::Smooth },
                { 0.18f, 0.04f, -0.40f, M::Smooth },
                { 0.66f, 0.62f,  0.22f, M::Smooth },
                { 0.92f, 1.00f, -0.15f, M::Smooth },
                { 1.00f, 0.00f,  0.00f, M::Smooth }
            }));

        // 13. Half-Time Pump (Medio tiempo amplio)
        list.push_back(makePreset("Half-Time Pump", "Groove & Long",
            "Pulso amplio 1/2 para dubstep, future bass y breaks modernos",
            1.0f, 0.95f, 2.0f, 18.0f, BeatDivision::Div_1_2, {
                { 0.00f, 0.02f, -0.10f, M::Smooth },
                { 0.22f, 0.08f,  0.18f, M::Smooth },
                { 0.58f, 0.96f,  0.08f, M::Smooth },
                { 0.90f, 1.00f, -0.14f, M::Smooth },
                { 1.00f, 0.02f,  0.00f, M::Smooth }
            }));

        // 14. Reverse (Ramp Up / Crescendo)
        list.push_back(makePreset("Reverse", "Groove & Long",
            "Crescendo tipo reverse cymbal que corta suave justo antes del beat",
            1.0f, 0.98f, 1.0f, 9.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.06f, -0.55f, M::Smooth },
                { 0.55f, 0.26f, -0.25f, M::Smooth },
                { 0.88f, 1.00f,  0.00f, M::Smooth },
                { 0.95f, 0.94f, -0.25f, M::Smooth },
                { 1.00f, 0.06f,  0.00f, M::Smooth }
            }));

        // 15. Double Pump (2-step / sincopa)
        list.push_back(makePreset("Double Pump", "Urban & Groove",
            "Doble bombeo sincopado estilo 2-step, UK garage y trap melodico",
            1.0f, 0.92f, 1.2f, 8.0f, BeatDivision::Div_1_2, {
                { 0.00f, 0.04f,  0.22f, M::Smooth },
                { 0.20f, 0.98f,  0.00f, M::Smooth },
                { 0.34f, 0.94f, -0.18f, M::Smooth },
                { 0.44f, 0.08f,  0.25f, M::Smooth },
                { 0.66f, 0.98f,  0.00f, M::Smooth },
                { 0.92f, 1.00f, -0.15f, M::Smooth },
                { 1.00f, 0.04f,  0.00f, M::Smooth }
            }));

        // 16. Reggaeton Bounce (Dembow urbano)
        list.push_back(makePreset("Reggaeton Bounce", "Urban & Groove",
            "Patron dembow alineado al snare urbano para acordes, pads y bajos",
            0.94f, 0.90f, 1.4f, 10.0f, BeatDivision::Div_1_2, {
                { 0.00f, 0.02f,  0.25f, M::Smooth },
                { 0.16f, 0.92f,  0.08f, M::Smooth },
                { 0.32f, 1.00f, -0.18f, M::Smooth },
                { 0.375f, 0.18f, 0.28f, M::Smooth },
                { 0.50f, 0.04f,  0.24f, M::Smooth },
                { 0.68f, 0.98f,  0.00f, M::Smooth },
                { 0.84f, 0.42f,  0.22f, M::Smooth },
                { 0.95f, 0.96f, -0.12f, M::Smooth },
                { 1.00f, 0.02f,  0.00f, M::Smooth }
            }));

        // =========================================================================
        // BANCO 2 (Slots 17-24): Extra urbano, mezcla, estéreo y utilidades
        // =========================================================================

        // 17. Trap Bounce
        list.push_back(makePreset("Trap Bounce", "Urban & Groove",
            "Movimiento sincopado de corcheas para 808s y melodias oscuras",
            0.90f, 0.86f, 1.6f, 11.0f, BeatDivision::Div_1_2, {
                { 0.00f, 0.05f, -0.20f, M::Smooth },
                { 0.18f, 0.96f,  0.00f, M::Smooth },
                { 0.34f, 0.98f,  0.00f, M::Smooth },
                { 0.40f, 0.12f,  0.24f, M::Smooth },
                { 0.58f, 1.00f,  0.00f, M::Smooth },
                { 0.76f, 0.36f,  0.18f, M::Smooth },
                { 0.92f, 1.00f, -0.12f, M::Smooth },
                { 1.00f, 0.05f,  0.00f, M::Smooth }
            }));

        // 18. Vocal Duck
        list.push_back(makePreset("Vocal Duck", "Subtle / Mix",
            "Dip suave y rapido para sentar voces y leads sin perder presencia",
            0.62f, 0.50f, 3.0f, 20.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.48f,  0.22f, M::Smooth },
                { 0.14f, 0.70f,  0.18f, M::Smooth },
                { 0.40f, 1.00f,  0.00f, M::Smooth },
                { 0.93f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 0.48f,  0.00f, M::Smooth }
            }));

        // 19. Smooth Pads
        list.push_back(makePreset("Smooth Pads", "Subtle / Mix",
            "Respiracion sinusoidal sedosa para pads, cuerdas y ambientes",
            0.85f, 0.75f, 6.0f, 28.0f, BeatDivision::Div_1_2, {
                { 0.00f, 0.18f,  0.05f, M::Smooth },
                { 0.50f, 1.00f,  0.05f, M::Smooth },
                { 1.00f, 0.18f,  0.00f, M::Smooth }
            }));

        // 20. Fast Release
        list.push_back(makePreset("Fast Release", "Classic 4x4",
            "Duck muy breve que conserva toda la energia en plucks y stabs",
            1.0f, 0.96f, 0.8f, 4.5f, BeatDivision::Div_1_4, {
                { 0.00f, 0.00f,  0.50f, M::Smooth },
                { 0.12f, 0.82f,  0.26f, M::Smooth },
                { 0.28f, 1.00f,  0.00f, M::Smooth },
                { 0.95f, 1.00f, -0.15f, M::Smooth },
                { 1.00f, 0.00f,  0.00f, M::Smooth }
            }));

        // 21. Long Release
        list.push_back(makePreset("Long Release", "Groove & Long",
            "Inhalacion lenta y progresiva que llega al pico justo al final",
            1.0f, 0.96f, 2.0f, 26.0f, BeatDivision::Div_1_4, {
                { 0.00f, 0.02f, -0.32f, M::Smooth },
                { 0.22f, 0.08f, -0.28f, M::Smooth },
                { 0.66f, 0.56f,  0.12f, M::Smooth },
                { 0.94f, 1.00f, -0.18f, M::Smooth },
                { 1.00f, 0.02f,  0.00f, M::Smooth }
            }));

        // 22. Ghost Kick
        list.push_back(makePreset("Ghost Kick", "Urban & Groove",
            "Bombeo principal con golpe fantasma suave en el contratiempo",
            1.0f, 0.92f, 1.2f, 9.0f, BeatDivision::Div_1_2, {
                { 0.00f, 0.00f,  0.25f, M::Smooth },
                { 0.22f, 0.92f,  0.05f, M::Smooth },
                { 0.42f, 1.00f,  0.00f, M::Smooth },
                { 0.50f, 0.26f,  0.30f, M::Smooth },
                { 0.68f, 0.98f,  0.00f, M::Smooth },
                { 0.92f, 1.00f, -0.15f, M::Smooth },
                { 1.00f, 0.00f,  0.00f, M::Smooth }
            }));

        // 23. Stereo Ping-Pong (Dual L/R)
        list.push_back(makePreset("Stereo Ping-Pong", "Stereo & FX",
            "Alternancia ritmica L/R con desfase de fase del 50%",
            0.95f, 0.92f, 1.4f, 10.0f, BeatDivision::Div_1_2,
            {
                { 0.00f, 0.05f,  0.25f, M::Smooth },
                { 0.24f, 1.00f,  0.00f, M::Smooth },
                { 0.50f, 0.05f,  0.00f, M::Smooth },
                { 0.78f, 0.22f,  0.00f, M::Smooth },
                { 1.00f, 0.05f,  0.00f, M::Smooth }
            },
            StereoMode::DualLR, 0.50f,
            {
                { 0.00f, 0.05f,  0.25f, M::Smooth },
                { 0.24f, 1.00f,  0.00f, M::Smooth },
                { 0.50f, 0.05f,  0.00f, M::Smooth },
                { 0.78f, 0.22f,  0.00f, M::Smooth },
                { 1.00f, 0.05f,  0.00f, M::Smooth }
            }));

        // 24. Mid Focus Duck (Mid/Side)
        list.push_back(makePreset("Mid Focus Duck", "Stereo & FX",
            "Esculpe el centro (Mid) manteniendo los lados (Side) abiertos",
            1.0f, 0.96f, 1.2f, 10.0f, BeatDivision::Div_1_4,
            {
                { 0.00f, 0.00f,  0.28f, M::Smooth },
                { 0.20f, 0.18f,  0.20f, M::Smooth },
                { 0.56f, 1.00f,  0.00f, M::Smooth },
                { 0.94f, 1.00f, -0.15f, M::Smooth },
                { 1.00f, 0.00f,  0.00f, M::Smooth }
            },
            StereoMode::MidSide, 0.0f,
            {
                { 0.00f, 0.74f,  0.18f, M::Smooth },
                { 0.30f, 1.00f,  0.00f, M::Smooth },
                { 1.00f, 0.74f,  0.00f, M::Smooth }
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
