#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>

namespace pulsearc
{

PulseArcAudioProcessor::PulseArcAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                         .withInput("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts_(*this, nullptr, "PulseArcParams", createParameterLayout())
{
    pMix_           = apvts_.getRawParameterValue(param::mix);
    pDepth_         = apvts_.getRawParameterValue(param::depth);
    pAttack_        = apvts_.getRawParameterValue(param::attack);
    pRelease_       = apvts_.getRawParameterValue(param::release);
    pOutputGain_    = apvts_.getRawParameterValue(param::outputGain);
    pTiming_        = apvts_.getRawParameterValue(param::timing);
    pBpm_           = apvts_.getRawParameterValue(param::bpm);
    pSyncMode_      = apvts_.getRawParameterValue(param::syncMode);
    pDivision_      = apvts_.getRawParameterValue(param::division);
    pPresetIndex_   = apvts_.getRawParameterValue(param::presetIndex);
    pStereoMode_    = apvts_.getRawParameterValue(param::stereoMode);
    pStereoOffset_  = apvts_.getRawParameterValue(param::stereoOffset);
    pScThreshold_   = apvts_.getRawParameterValue(param::scThreshold);
    pScSensitivity_ = apvts_.getRawParameterValue(param::scSensitivity);
    pScHold_        = apvts_.getRawParameterValue(param::scHold);
    pScRelease_     = apvts_.getRawParameterValue(param::scRelease);
    pScFilter_      = apvts_.getRawParameterValue(param::scFilter);
    pScFallback_    = apvts_.getRawParameterValue(param::scFallback);
    pScListen_      = apvts_.getRawParameterValue(param::scListen);
    pScOneShot_     = apvts_.getRawParameterValue(param::scOneShot);
    pLoopLink_      = apvts_.getRawParameterValue(param::loopLink);
    pRetrigger_     = apvts_.getRawParameterValue(param::retrigger);
    pBypass_        = apvts_.getRawParameterValue(param::bypass);
    pSoftClip_      = apvts_.getRawParameterValue(param::softClip);
    pBandEnabled_   = apvts_.getRawParameterValue(param::bandEnabled);
    pBandFreq_      = apvts_.getRawParameterValue(param::bandFreq);

    apvts_.addParameterListener(param::presetIndex, this);

    // Load default factory preset (Classic Sidechain)
    applyPreset(0, false);
    undoHistory_.reset(makeUndoSnapshot());

    if (juce::MessageManager::getInstanceWithoutCreating() != nullptr)
        startTimerHz(20);
}

PulseArcAudioProcessor::~PulseArcAudioProcessor()
{
    stopTimer();
    apvts_.removeParameterListener(param::presetIndex, this);
}

juce::AudioProcessorValueTreeState::ParameterLayout PulseArcAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto pctFmt = [](float v, int) { return juce::String(juce::roundToInt(v * 100.0f)) + " %"; };
    auto signedPctFmt = [](float v, int)
    {
        const int pct = juce::roundToInt(v * 100.0f);
        return (pct > 0 ? "+" : "") + juce::String(pct) + " %";
    };
    auto msFmt = [](float v, int)
    {
        if (v < 10.0f) return juce::String(v, 2) + " ms";
        if (v < 100.0f) return juce::String(v, 1) + " ms";
        return juce::String(juce::roundToInt(v)) + " ms";
    };
    auto dbFmt = [](float v, int)
    {
        return (v > 0.05f ? "+" : "") + juce::String(v, 1) + " dB";
    };

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::mix, 1 }, "Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 1.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(pctFmt)));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::depth, 1 }, "Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.92f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(pctFmt)));

    juce::NormalisableRange<float> attackRange(0.1f, 150.0f, 0.01f);
    attackRange.setSkewForCentre(8.0f);
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::attack, 1 }, "Attack",
        attackRange, 1.5f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(msFmt)));

    juce::NormalisableRange<float> releaseRange(1.0f, 500.0f, 0.05f);
    releaseRange.setSkewForCentre(30.0f);
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::release, 1 }, "Release",
        releaseRange, 10.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(msFmt)));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::outputGain, 1 }, "Output Gain",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.05f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(dbFmt)));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::timing, 1 }, "Timing Shift",
        juce::NormalisableRange<float>(-0.5f, 0.5f, 0.001f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(signedPctFmt)));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::bpm, 1 }, "BPM",
        juce::NormalisableRange<float>(20.0f, 300.0f, 0.1f), 128.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(v, 1) + " BPM"; })));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { param::syncMode, 1 }, "Sync Mode",
        juce::StringArray { "Host Sync", "Free Run", "Audio Trigger", "MIDI Trigger" }, 0));

    juce::StringArray divNames;
    for (const auto& d : kDivisions)
        divNames.add(d.label);
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { param::division, 1 }, "Beat Division",
        divNames, static_cast<int>(BeatDivision::Div_1_4)));

    juce::StringArray factoryNames;
    for (const auto& p : presets::getFactoryPresets())
        factoryNames.add(p.name);
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { param::presetIndex, 1 }, "Curve Preset",
        factoryNames, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { param::stereoMode, 1 }, "Stereo Mode",
        juce::StringArray { "Linked", "Dual L/R", "Mid/Side" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::stereoOffset, 1 }, "Stereo Offset",
        juce::NormalisableRange<float>(-0.5f, 0.5f, 0.001f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(signedPctFmt)));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::scThreshold, 1 }, "Trigger Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f), -18.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(dbFmt)));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::scSensitivity, 1 }, "Trigger Sensitivity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.005f), 0.55f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(pctFmt)));

    juce::NormalisableRange<float> holdRange(1.0f, 500.0f, 0.1f);
    holdRange.setSkewForCentre(50.0f);
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::scHold, 1 }, "Trigger Hold",
        holdRange, 50.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(msFmt)));

    juce::NormalisableRange<float> scRelRange(5.0f, 1000.0f, 0.5f);
    scRelRange.setSkewForCentre(120.0f);
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::scRelease, 1 }, "Trigger Release",
        scRelRange, 120.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(msFmt)));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { param::scFilter, 1 }, "Trigger Filter",
        juce::StringArray { "Full Band", "Low Kick", "High Snap" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { param::scFallback, 1 }, "Internal Fallback", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { param::scListen, 1 }, "Sidechain Listen", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { param::scOneShot, 1 }, "One-Shot Trigger", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { param::loopLink, 1 }, "Loop Endpoints Link", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { param::retrigger, 1 }, "Retrigger", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { param::bypass, 1 }, "Bypass", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { param::softClip, 1 }, "Soft Clip", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { param::bandEnabled, 1 }, "Band Split Enable", false));

    juce::NormalisableRange<float> bandRange(40.0f, 1000.0f, 1.0f);
    bandRange.setSkewForCentre(190.0f);
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { param::bandFreq, 1 }, "Band Split Freq",
        bandRange, 190.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(juce::roundToInt(v)) + " Hz"; })));

    return { params.begin(), params.end() };
}

void PulseArcAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    shaper_.prepare(sampleRate, samplesPerBlock);
    publishBothCurves();
    prevRetriggerHigh_ = false;
}

void PulseArcAudioProcessor::releaseResources()
{
    // Nothing dynamically allocated to release
}

bool PulseArcAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    const auto mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainIn != mainOut)
        return false;

    // Optional external sidechain bus (index 1)
    if (layouts.inputBuses.size() > 1)
    {
        const auto sc = layouts.getChannelSet(true, 1);
        if (!sc.isDisabled()
            && sc != juce::AudioChannelSet::mono()
            && sc != juce::AudioChannelSet::stereo())
            return false;
    }

    return true;
}

bool PulseArcAudioProcessor::isSidechainBusEnabled() const noexcept
{
    if (getBusCount(true) < 2)
        return false;
    const auto* scBus = getBus(true, 1);
    return scBus != nullptr && scBus->isEnabled() && scBus->getNumberOfChannels() > 0;
}

dsp::ShaperParams PulseArcAudioProcessor::readCurrentParams() const noexcept
{
    dsp::ShaperParams sp;
    sp.mix          = pMix_ ? pMix_->load(std::memory_order_relaxed) : 1.0f;
    sp.depth        = pDepth_ ? pDepth_->load(std::memory_order_relaxed) : 1.0f;
    sp.attackMs     = pAttack_ ? pAttack_->load(std::memory_order_relaxed) : 1.5f;
    sp.releaseMs    = pRelease_ ? pRelease_->load(std::memory_order_relaxed) : 10.0f;
    sp.outputGainDb = pOutputGain_ ? pOutputGain_->load(std::memory_order_relaxed) : 0.0f;
    sp.timingOffset = pTiming_ ? pTiming_->load(std::memory_order_relaxed) : 0.0f;
    sp.bpm          = pBpm_ ? pBpm_->load(std::memory_order_relaxed) : 128.0f;
    sp.divisionIdx  = pDivision_ ? static_cast<int>(pDivision_->load(std::memory_order_relaxed)) : 3;
    sp.syncMode     = static_cast<SyncMode>(pSyncMode_ ? static_cast<int>(pSyncMode_->load(std::memory_order_relaxed)) : 0);
    sp.stereoMode   = static_cast<StereoMode>(pStereoMode_ ? static_cast<int>(pStereoMode_->load(std::memory_order_relaxed)) : 0);
    sp.stereoOffset = pStereoOffset_ ? pStereoOffset_->load(std::memory_order_relaxed) : 0.0f;
    sp.scFallback   = pScFallback_ ? (pScFallback_->load(std::memory_order_relaxed) > 0.5f) : true;
    sp.scListen     = pScListen_ ? (pScListen_->load(std::memory_order_relaxed) > 0.5f) : false;
    sp.scOneShot    = pScOneShot_ ? (pScOneShot_->load(std::memory_order_relaxed) > 0.5f) : true;
    sp.bypass       = pBypass_ ? (pBypass_->load(std::memory_order_relaxed) > 0.5f) : false;
    sp.softClip     = pSoftClip_ ? (pSoftClip_->load(std::memory_order_relaxed) > 0.5f) : false;
    sp.bandEnabled  = pBandEnabled_ ? (pBandEnabled_->load(std::memory_order_relaxed) > 0.5f) : false;
    sp.bandFreqHz   = pBandFreq_ ? pBandFreq_->load(std::memory_order_relaxed) : 190.0f;

    sp.sidechain.thresholdDb = pScThreshold_ ? pScThreshold_->load(std::memory_order_relaxed) : -18.0f;
    sp.sidechain.sensitivity = pScSensitivity_ ? pScSensitivity_->load(std::memory_order_relaxed) : 0.55f;
    sp.sidechain.holdMs      = pScHold_ ? pScHold_->load(std::memory_order_relaxed) : 50.0f;
    sp.sidechain.releaseMs   = pScRelease_ ? pScRelease_->load(std::memory_order_relaxed) : 120.0f;
    sp.sidechain.filterMode  = static_cast<SidechainFilterMode>(pScFilter_ ? static_cast<int>(pScFilter_->load(std::memory_order_relaxed)) : 1);
    return sp;
}

void PulseArcAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    auto mainBus = getBusBuffer(buffer, true, 0);
    auto outBus  = getBusBuffer(buffer, false, 0);
    const int numMainCh = std::min(mainBus.getNumChannels(), outBus.getNumChannels());

    // Ensure clear extra outputs if any
    for (int ch = numMainCh; ch < outBus.getNumChannels(); ++ch)
        outBus.clear(ch, 0, numSamples);

    if (numMainCh <= 0)
        return;

    // Copy in-place if bus aliases differ
    if (mainBus.getArrayOfReadPointers()[0] != outBus.getArrayOfWritePointers()[0])
    {
        for (int ch = 0; ch < numMainCh; ++ch)
            outBus.copyFrom(ch, 0, mainBus, ch, 0, numSamples);
    }

    // Gather optional external sidechain bus safely without allocating
    const float* scPtrs[2] = { nullptr, nullptr };
    int numScCh = 0;
    if (getBusCount(true) > 1)
    {
        const auto* scBusInfo = getBus(true, 1);
        if (scBusInfo != nullptr && scBusInfo->isEnabled())
        {
            auto scBuf = getBusBuffer(buffer, true, 1);
            numScCh = std::min(2, scBuf.getNumChannels());
            for (int ch = 0; ch < numScCh; ++ch)
                scPtrs[ch] = scBuf.getReadPointer(ch);
        }
    }

    // Sample-accurate MIDI Note-On trigger detection (zero allocation)
    int midiTriggerOffset = -1;
    for (const auto metadata : midiMessages)
    {
        if (metadata.getMessage().isNoteOn())
        {
            midiTriggerOffset = std::clamp(metadata.samplePosition, 0, numSamples - 1);
            break;
        }
    }

    // Edge-detect automatable retrigger parameter
    const bool retrigHigh = pRetrigger_ && (pRetrigger_->load(std::memory_order_relaxed) > 0.5f);
    if (retrigHigh && !prevRetriggerHigh_)
        shaper_.requestRetrigger();
    prevRetriggerHigh_ = retrigHigh;

    // Track host automation changes to presetIndex safely (deferred to message thread timer)
    if (pPresetIndex_ != nullptr)
    {
        const int autoPreset = static_cast<int>(pPresetIndex_->load(std::memory_order_relaxed));
        if (autoPreset != lastSeenPresetParam_)
        {
            lastSeenPresetParam_ = autoPreset;
            pendingHostPreset_.store(autoPreset, std::memory_order_release);
        }
    }

    // Gather host transport info safely
    dsp::HostTransportInfo transport;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            transport.isValid = true;
            transport.isPlaying = pos->getIsPlaying();
            if (auto b = pos->getBpm())
                transport.bpm = *b;
            if (auto ppq = pos->getPpqPosition())
                transport.ppqPosition = *ppq;
        }
    }

    const dsp::ShaperParams params = readCurrentParams();
    shaper_.process(outBus.getArrayOfWritePointers(),
                    numMainCh,
                    numScCh > 0 ? scPtrs : nullptr,
                    numScCh,
                    numSamples,
                    params,
                    transport,
                    midiTriggerOffset);
}

void PulseArcAudioProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& /*midiMessages*/)
{
    auto mainBus = getBusBuffer(buffer, true, 0);
    auto outBus  = getBusBuffer(buffer, false, 0);
    const int numMainCh = std::min(mainBus.getNumChannels(), outBus.getNumChannels());

    if (numMainCh > 0 && mainBus.getArrayOfReadPointers()[0] != outBus.getArrayOfWritePointers()[0])
    {
        for (int ch = 0; ch < numMainCh; ++ch)
            outBus.copyFrom(ch, 0, mainBus, ch, 0, buffer.getNumSamples());
    }
}

void PulseArcAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (isApplyingPreset_)
        return;

    if (parameterID == param::presetIndex)
    {
        const int idx = juce::roundToInt(newValue);
        if (juce::MessageManager::existsAndIsCurrentThread())
        {
            if (idx != currentPresetIndex_)
                applyPreset(idx, false);
        }
        else
        {
            pendingHostPreset_.store(idx, std::memory_order_release);
        }
    }
}

void PulseArcAudioProcessor::timerCallback()
{
    const int pending = pendingHostPreset_.exchange(-1, std::memory_order_acq_rel);
    if (pending >= 0 && pending < presetManager_.getNumFactoryPresets() && pending != currentPresetIndex_)
    {
        applyPreset(pending, false);
    }
}

void PulseArcAudioProcessor::setParamValueNormalizedOrPlain(const char* paramID, float plainValue)
{
    if (auto* p = apvts_.getParameter(paramID))
    {
        const float norm = p->convertTo0to1(plainValue);
        p->setValueNotifyingHost(norm);
    }
}

void PulseArcAudioProcessor::publishBothCurves() noexcept
{
    shaper_.setCurve(0, curveA_);
    shaper_.setCurve(1, curveB_);
}

CurveUndoSnapshot PulseArcAudioProcessor::makeUndoSnapshot() const
{
    CurveUndoSnapshot snap;
    snap.curveA = curveA_;
    snap.curveB = curveB_;
    snap.stereoMode = pStereoMode_ ? static_cast<int>(pStereoMode_->load(std::memory_order_relaxed)) : 0;
    snap.divisionIdx = pDivision_ ? static_cast<int>(pDivision_->load(std::memory_order_relaxed)) : 3;
    return snap;
}

void PulseArcAudioProcessor::setCurve(int channel, const dsp::CurveData& curve, bool pushUndo, bool markModified)
{
    if (channel == 1)
        curveB_ = curve;
    else
        curveA_ = curve;

    shaper_.setCurve(channel == 1 ? 1 : 0, channel == 1 ? curveB_ : curveA_);

    if (markModified)
        presetModified_ = true;
    if (pushUndo)
        undoHistory_.push(makeUndoSnapshot());

    uiSyncRevision_.fetch_add(1, std::memory_order_relaxed);
}

void PulseArcAudioProcessor::setCurves(const dsp::CurveData& a, const dsp::CurveData& b, bool pushUndo, bool markModified)
{
    curveA_ = a;
    curveB_ = b;
    publishBothCurves();
    if (markModified)
        presetModified_ = true;
    if (pushUndo)
        undoHistory_.push(makeUndoSnapshot());
    uiSyncRevision_.fetch_add(1, std::memory_order_relaxed);
}

void PulseArcAudioProcessor::commitCurveUndoSnapshot()
{
    undoHistory_.push(makeUndoSnapshot());
}

void PulseArcAudioProcessor::copyCurveAToB()
{
    setCurve(1, curveA_, true, true);
}

void PulseArcAudioProcessor::invertCurveB()
{
    dsp::CurveData inv = curveA_;
    inv.flipVertical();
    setCurve(1, inv, true, true);
}

void PulseArcAudioProcessor::applyPreset(int index, bool pushUndo)
{
    const int count = presetManager_.getNumPresets();
    if (count <= 0)
        return;
    const int clamped = std::clamp(index, 0, count - 1);
    applyPresetData(presetManager_.getPreset(clamped), clamped, pushUndo);
}

void PulseArcAudioProcessor::applyPresetData(const presets::PresetData& preset, int index, bool pushUndo)
{
    isApplyingPreset_ = true;

    curveA_ = preset.curveA;
    curveB_ = preset.curveB;
    publishBothCurves();

    setParamValueNormalizedOrPlain(param::mix, preset.mix);
    setParamValueNormalizedOrPlain(param::depth, preset.depth);
    setParamValueNormalizedOrPlain(param::attack, preset.attackMs);
    setParamValueNormalizedOrPlain(param::release, preset.releaseMs);
    setParamValueNormalizedOrPlain(param::outputGain, preset.outputGainDb);
    setParamValueNormalizedOrPlain(param::timing, preset.timingOffset);
    setParamValueNormalizedOrPlain(param::bpm, preset.bpm);
    setParamValueNormalizedOrPlain(param::syncMode, static_cast<float>(preset.syncMode));
    setParamValueNormalizedOrPlain(param::division, static_cast<float>(preset.divisionIdx));
    setParamValueNormalizedOrPlain(param::stereoMode, static_cast<float>(preset.stereoMode));
    setParamValueNormalizedOrPlain(param::stereoOffset, preset.stereoOffset);
    setParamValueNormalizedOrPlain(param::scThreshold, preset.scThreshold);
    setParamValueNormalizedOrPlain(param::scSensitivity, preset.scSensitivity);
    setParamValueNormalizedOrPlain(param::scHold, preset.scHoldMs);
    setParamValueNormalizedOrPlain(param::scRelease, preset.scReleaseMs);
    setParamValueNormalizedOrPlain(param::scFilter, static_cast<float>(preset.scFilter));
    setParamValueNormalizedOrPlain(param::scFallback, preset.scFallback ? 1.0f : 0.0f);
    setParamValueNormalizedOrPlain(param::scOneShot, preset.scOneShot ? 1.0f : 0.0f);
    setParamValueNormalizedOrPlain(param::loopLink, preset.loopLink ? 1.0f : 0.0f);

    if (index >= 0 && index < presetManager_.getNumFactoryPresets())
    {
        setParamValueNormalizedOrPlain(param::presetIndex, static_cast<float>(index));
        lastSeenPresetParam_ = index;
    }

    currentPresetIndex_ = index;
    currentPresetName_ = preset.name;
    presetModified_ = false;
    pendingHostPreset_.store(-1, std::memory_order_relaxed);

    isApplyingPreset_ = false;

    if (pushUndo)
        undoHistory_.push(makeUndoSnapshot());

    uiSyncRevision_.fetch_add(1, std::memory_order_relaxed);
}

presets::PresetData PulseArcAudioProcessor::captureCurrentAsPreset(const juce::String& name, const juce::String& category) const
{
    presets::PresetData p;
    p.name = name;
    p.category = category;
    p.author = "User";
    p.isFactory = false;

    const auto sp = readCurrentParams();
    p.mix           = sp.mix;
    p.depth         = sp.depth;
    p.attackMs      = sp.attackMs;
    p.releaseMs     = sp.releaseMs;
    p.outputGainDb  = sp.outputGainDb;
    p.timingOffset  = sp.timingOffset;
    p.bpm           = sp.bpm;
    p.syncMode      = static_cast<int>(sp.syncMode);
    p.divisionIdx   = sp.divisionIdx;
    p.stereoMode    = static_cast<int>(sp.stereoMode);
    p.stereoOffset  = sp.stereoOffset;
    p.scThreshold   = sp.sidechain.thresholdDb;
    p.scSensitivity = sp.sidechain.sensitivity;
    p.scHoldMs      = sp.sidechain.holdMs;
    p.scReleaseMs   = sp.sidechain.releaseMs;
    p.scFilter      = static_cast<int>(sp.sidechain.filterMode);
    p.scFallback    = sp.scFallback;
    p.scOneShot     = sp.scOneShot;
    p.loopLink      = pLoopLink_ ? (pLoopLink_->load(std::memory_order_relaxed) > 0.5f) : false;

    p.curveA = curveA_;
    p.curveB = curveB_;
    return p;
}

bool PulseArcAudioProcessor::saveCurrentAsUserPreset(const juce::String& name, const juce::String& category, juce::String* errorOut)
{
    presets::PresetData p = captureCurrentAsPreset(name, category);
    if (!presetManager_.saveUserPreset(p, errorOut))
        return false;

    const int found = presetManager_.findPresetByName(p.name);
    if (found >= 0)
    {
        currentPresetIndex_ = found;
        currentPresetName_ = presetManager_.getPreset(found).name;
        presetModified_ = false;
    }
    uiSyncRevision_.fetch_add(1, std::memory_order_relaxed);
    return true;
}

bool PulseArcAudioProcessor::renameUserPreset(int index, const juce::String& newName, juce::String* errorOut)
{
    if (!presetManager_.renameUserPreset(index, newName, errorOut))
        return false;

    if (currentPresetIndex_ == index)
    {
        const int found = presetManager_.findPresetByName(newName);
        if (found >= 0)
        {
            currentPresetIndex_ = found;
            currentPresetName_ = presetManager_.getPreset(found).name;
        }
    }
    uiSyncRevision_.fetch_add(1, std::memory_order_relaxed);
    return true;
}

bool PulseArcAudioProcessor::deleteUserPreset(int index, juce::String* errorOut)
{
    if (!presetManager_.deleteUserPreset(index, errorOut))
        return false;

    if (currentPresetIndex_ >= presetManager_.getNumPresets())
        currentPresetIndex_ = std::max(0, presetManager_.getNumPresets() - 1);
    else if (currentPresetIndex_ == index)
        applyPreset(0, false);

    uiSyncRevision_.fetch_add(1, std::memory_order_relaxed);
    return true;
}

void PulseArcAudioProcessor::performUndo()
{
    if (const auto* snap = undoHistory_.undo())
    {
        curveA_ = snap->curveA;
        curveB_ = snap->curveB;
        publishBothCurves();
        isApplyingPreset_ = true;
        setParamValueNormalizedOrPlain(param::stereoMode, static_cast<float>(snap->stereoMode));
        setParamValueNormalizedOrPlain(param::division, static_cast<float>(snap->divisionIdx));
        isApplyingPreset_ = false;
        presetModified_ = true;
        uiSyncRevision_.fetch_add(1, std::memory_order_relaxed);
    }
}

void PulseArcAudioProcessor::performRedo()
{
    if (const auto* snap = undoHistory_.redo())
    {
        curveA_ = snap->curveA;
        curveB_ = snap->curveB;
        publishBothCurves();
        isApplyingPreset_ = true;
        setParamValueNormalizedOrPlain(param::stereoMode, static_cast<float>(snap->stereoMode));
        setParamValueNormalizedOrPlain(param::division, static_cast<float>(snap->divisionIdx));
        isApplyingPreset_ = false;
        presetModified_ = true;
        uiSyncRevision_.fetch_add(1, std::memory_order_relaxed);
    }
}

int PulseArcAudioProcessor::getNumPrograms()
{
    return std::max(1, presetManager_.getNumPresets());
}

int PulseArcAudioProcessor::getCurrentProgram()
{
    return currentPresetIndex_;
}

void PulseArcAudioProcessor::setCurrentProgram(int index)
{
    applyPreset(index, true);
}

const juce::String PulseArcAudioProcessor::getProgramName(int index)
{
    if (index < 0 || index >= presetManager_.getNumPresets())
        return {};
    return presetManager_.getPreset(index).name;
}

void PulseArcAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    renameUserPreset(index, newName, nullptr);
}

void PulseArcAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto root = std::make_unique<juce::XmlElement>("PulseArcState");
    root->setAttribute("version", 1);
    root->setAttribute("presetIndex", currentPresetIndex_);
    root->setAttribute("presetName", currentPresetName_);
    root->setAttribute("presetModified", presetModified_ ? 1 : 0);

    // UI Preferences
    root->setAttribute("uiScale", static_cast<double>(uiPrefs_.uiScale));
    root->setAttribute("showWaveform", uiPrefs_.showWaveform ? 1 : 0);
    root->setAttribute("showGrid", uiPrefs_.showGrid ? 1 : 0);
    root->setAttribute("snapX", uiPrefs_.snapX ? 1 : 0);
    root->setAttribute("snapY", uiPrefs_.snapY ? 1 : 0);
    root->setAttribute("gridSubdiv", uiPrefs_.gridSubdiv);
    root->setAttribute("activeCurveChannel", uiPrefs_.activeCurveChannel);

    // APVTS Parameters
    const auto state = apvts_.copyState();
    if (auto paramsXml = state.createXml())
        root->addChildElement(paramsXml.release());

    // Custom Curves serialized as JSON
    auto* curvesObj = new juce::DynamicObject();
    curvesObj->setProperty("curveA", curveA_.toVar());
    curvesObj->setProperty("curveB", curveB_.toVar());
    auto* curvesEl = new juce::XmlElement("Curves");
    curvesEl->setAttribute("json", juce::JSON::toString(juce::var(curvesObj), true));
    root->addChildElement(curvesEl);

    copyXmlToBinary(*root, destData);
}

void PulseArcAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> root(getXmlFromBinary(data, sizeInBytes));
    if (root == nullptr || !root->hasTagName("PulseArcState"))
        return;

    isApplyingPreset_ = true;

    if (auto* paramsEl = root->getChildByName(apvts_.state.getType()))
        apvts_.replaceState(juce::ValueTree::fromXml(*paramsEl));

    if (auto* curvesEl = root->getChildByName("Curves"))
    {
        juce::var parsed;
        if (juce::JSON::parse(curvesEl->getStringAttribute("json"), parsed).wasOk())
        {
            if (auto* obj = parsed.getDynamicObject())
            {
                if (obj->hasProperty("curveA"))
                    curveA_ = dsp::CurveData::fromVar(obj->getProperty("curveA"));
                if (obj->hasProperty("curveB"))
                    curveB_ = dsp::CurveData::fromVar(obj->getProperty("curveB"));
                else
                    curveB_ = curveA_;
            }
        }
    }

    currentPresetIndex_ = root->getIntAttribute("presetIndex", 0);
    currentPresetName_  = root->getStringAttribute("presetName", "Custom Curve");
    presetModified_     = root->getIntAttribute("presetModified", 0) != 0;

    uiPrefs_.uiScale            = std::clamp(static_cast<float>(root->getDoubleAttribute("uiScale", 1.0)), 0.75f, 1.5f);
    uiPrefs_.showWaveform       = root->getIntAttribute("showWaveform", 1) != 0;
    uiPrefs_.showGrid           = root->getIntAttribute("showGrid", 1) != 0;
    uiPrefs_.snapX              = root->getIntAttribute("snapX", 1) != 0;
    uiPrefs_.snapY              = root->getIntAttribute("snapY", 0) != 0;
    uiPrefs_.gridSubdiv         = root->getIntAttribute("gridSubdiv", 16);
    uiPrefs_.activeCurveChannel = std::clamp(root->getIntAttribute("activeCurveChannel", 0), 0, 1);

    lastSeenPresetParam_ = pPresetIndex_ ? static_cast<int>(pPresetIndex_->load(std::memory_order_relaxed)) : 0;
    pendingHostPreset_.store(-1, std::memory_order_relaxed);

    publishBothCurves();
    undoHistory_.reset(makeUndoSnapshot());
    isApplyingPreset_ = false;
    uiSyncRevision_.fetch_add(1, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* PulseArcAudioProcessor::createEditor()
{
    return new PulseArcAudioProcessorEditor(*this);
}

} // namespace pulsearc

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new pulsearc::PulseArcAudioProcessor();
}
