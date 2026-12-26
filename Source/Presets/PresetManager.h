#pragma once

#include "PresetData.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace pulsearc::presets
{

/** Manages embedded factory presets and user-created .pulsearc JSON presets on disk. */
class PresetManager
{
public:
    PresetManager();

    /** Override user preset folder (useful for automated unit tests). */
    void setUserPresetDirectory(const juce::File& dir);
    juce::File getUserPresetDirectory() const { return userDir_; }

    void refreshPresets();

    int getNumPresets() const noexcept { return static_cast<int>(allPresets_.size()); }
    int getNumFactoryPresets() const noexcept { return static_cast<int>(getFactoryPresets().size()); }

    const PresetData& getPreset(int index) const;
    const std::vector<PresetData>& getAllPresets() const noexcept { return allPresets_; }
    juce::StringArray getAllPresetNames() const;
    juce::StringArray getCategories() const;

    int findPresetByName(const juce::String& name) const noexcept;

    /** User preset CRUD operations (factory presets are protected from overwrite/delete). */
    bool saveUserPreset(const PresetData& preset, juce::String* errorOut = nullptr);
    bool renameUserPreset(int index, const juce::String& newName, juce::String* errorOut = nullptr);
    bool deleteUserPreset(int index, juce::String* errorOut = nullptr);

    /** Export all factory presets to a target folder as human-readable .pulsearc JSON files. */
    static bool exportFactoryPresetsToDirectory(const juce::File& targetDir, juce::String* errorOut = nullptr);

    static juce::String sanitizeFileName(const juce::String& name);

private:
    juce::File getFileForUserPresetName(const juce::String& name) const;

    juce::File userDir_;
    std::vector<PresetData> allPresets_;
    std::vector<juce::File> presetFiles_; // empty File for factory presets
};

} // namespace pulsearc::presets
