#pragma once

#include "DSP/CurveData.h"
#include "DSP/VolumeShaper.h"
#include "ParameterIDs.h"
#include "Presets/PresetManager.h"
#include "Undo/UndoHistory.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

namespace pulsearc
{

struct UiPreferences
{
    float uiScale      = 1.0f;  // 0.75, 1.0, 1.25, 1.5
    bool  showWaveform = true;
    bool  showGrid     = true;
    bool  snapX        = true;
    bool  snapY        = false;
    int   gridSubdiv   = 16;    // 4, 8, 16, 32
    int   activeCurveChannel = 0; // 0 = A (Linked/L/Mid), 1 = B (R/Side)
};

class PulseArcAudioProcessor final : public juce::AudioProcessor,
                                     private juce::AudioProcessorValueTreeState::Listener,
                                     private juce::Timer
{
public:
    PulseArcAudioProcessor();
    ~PulseArcAudioProcessor() override;

    //==============================================================================
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==============================================================================
    const juce::String getName() const override { return "PulseArc"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    //==============================================================================
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts_; }
    const juce::AudioProcessorValueTreeState& getAPVTS() const noexcept { return apvts_; }

    dsp::VolumeShaper& getVolumeShaper() noexcept { return shaper_; }
    const dsp::VolumeShaper& getVolumeShaper() const noexcept { return shaper_; }

    presets::PresetManager& getPresetManager() noexcept { return presetManager_; }
    const presets::PresetManager& getPresetManager() const noexcept { return presetManager_; }

    // Message-thread Curve & Preset API
    const dsp::CurveData& getCurve(int channel) const noexcept { return (channel == 1) ? curveB_ : curveA_; }
    void setCurve(int channel, const dsp::CurveData& curve, bool pushUndo = true, bool markModified = true);
    void setCurves(const dsp::CurveData& a, const dsp::CurveData& b, bool pushUndo = true, bool markModified = true);
    void commitCurveUndoSnapshot();
    void copyCurveAToB();
    void invertCurveB();

    void applyPreset(int index, bool pushUndo = true);
    void applyPresetData(const presets::PresetData& preset, int index, bool pushUndo = true);
    presets::PresetData captureCurrentAsPreset(const juce::String& name, const juce::String& category = "User") const;
    bool saveCurrentAsUserPreset(const juce::String& name, const juce::String& category, juce::String* errorOut = nullptr);
    bool renameUserPreset(int index, const juce::String& newName, juce::String* errorOut = nullptr);
    bool deleteUserPreset(int index, juce::String* errorOut = nullptr);

    int getCurrentPresetIndex() const noexcept { return currentPresetIndex_; }
    juce::String getCurrentPresetName() const { return currentPresetName_; }
    bool isPresetModified() const noexcept { return presetModified_; }

    // Undo / Redo API
    bool canUndo() const noexcept { return undoHistory_.canUndo(); }
    bool canRedo() const noexcept { return undoHistory_.canRedo(); }
    void performUndo();
    void performRedo();

    // Manual retrigger (callable from UI)
    void triggerManualRetrigger() noexcept { shaper_.requestRetrigger(); }

    // UI Preferences persisted with project state
    UiPreferences& getUiPreferences() noexcept { return uiPrefs_; }
    const UiPreferences& getUiPreferences() const noexcept { return uiPrefs_; }

    // Lightweight change counter so Editor repaints/syncs curve without polling deep state
    uint64_t getUiSyncRevision() const noexcept { return uiSyncRevision_.load(std::memory_order_relaxed); }

    bool isSidechainBusEnabled() const noexcept;

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void timerCallback() override;
    void setParamValueNormalizedOrPlain(const char* paramID, float plainValue);
    dsp::ShaperParams readCurrentParams() const noexcept;
    void publishBothCurves() noexcept;
    CurveUndoSnapshot makeUndoSnapshot() const;

    juce::AudioProcessorValueTreeState apvts_;
    dsp::VolumeShaper shaper_;
    presets::PresetManager presetManager_;
    UndoHistory undoHistory_;

    dsp::CurveData curveA_;
    dsp::CurveData curveB_;

    int currentPresetIndex_ = 0;
    juce::String currentPresetName_ = "Classic Sidechain";
    bool presetModified_ = false;
    bool isApplyingPreset_ = false;
    bool prevRetriggerHigh_ = false;

    std::atomic<int> pendingHostPreset_ { -1 };
    std::atomic<uint64_t> uiSyncRevision_ { 1 };
    UiPreferences uiPrefs_;

    // Cached atomic raw parameter pointers (zero lookup cost in processBlock!)
    std::atomic<float>* pMix_           = nullptr;
    std::atomic<float>* pDepth_         = nullptr;
    std::atomic<float>* pAttack_        = nullptr;
    std::atomic<float>* pRelease_       = nullptr;
    std::atomic<float>* pOutputGain_    = nullptr;
    std::atomic<float>* pTiming_        = nullptr;
    std::atomic<float>* pBpm_           = nullptr;
    std::atomic<float>* pSyncMode_      = nullptr;
    std::atomic<float>* pDivision_      = nullptr;
    std::atomic<float>* pPresetIndex_   = nullptr;
    std::atomic<float>* pStereoMode_    = nullptr;
    std::atomic<float>* pStereoOffset_  = nullptr;
    std::atomic<float>* pScThreshold_   = nullptr;
    std::atomic<float>* pScSensitivity_ = nullptr;
    std::atomic<float>* pScHold_        = nullptr;
    std::atomic<float>* pScRelease_     = nullptr;
    std::atomic<float>* pScFilter_      = nullptr;
    std::atomic<float>* pScFallback_    = nullptr;
    std::atomic<float>* pScListen_      = nullptr;
    std::atomic<float>* pScOneShot_     = nullptr;
    std::atomic<float>* pLoopLink_      = nullptr;
    std::atomic<float>* pRetrigger_     = nullptr;
    std::atomic<float>* pBypass_        = nullptr;
    std::atomic<float>* pSoftClip_      = nullptr;
    std::atomic<float>* pBandEnabled_   = nullptr;
    std::atomic<float>* pBandFreq_      = nullptr;

    int lastSeenPresetParam_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PulseArcAudioProcessor)
};

} // namespace pulsearc
