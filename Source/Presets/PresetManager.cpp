#include "PresetManager.h"

namespace pulsearc::presets
{

PresetManager::PresetManager()
{
    userDir_ = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("AetherDSP")
                   .getChildFile("PulseArc")
                   .getChildFile("Presets");
    refreshPresets();
}

void PresetManager::setUserPresetDirectory(const juce::File& dir)
{
    userDir_ = dir;
    refreshPresets();
}

juce::String PresetManager::sanitizeFileName(const juce::String& name)
{
    juce::String clean = name.trim();
    clean = juce::File::createLegalFileName(clean);
    clean = clean.replaceCharacters(" ", "_");
    if (clean.isEmpty())
        clean = "User_Preset";
    return clean;
}

juce::File PresetManager::getFileForUserPresetName(const juce::String& name) const
{
    return userDir_.getChildFile(sanitizeFileName(name) + ".pulsearc");
}

void PresetManager::refreshPresets()
{
    allPresets_.clear();
    presetFiles_.clear();

    const auto& factory = getFactoryPresets();
    for (const auto& p : factory)
    {
        allPresets_.push_back(p);
        presetFiles_.emplace_back();
    }

    if (userDir_.isDirectory())
    {
        juce::Array<juce::File> files;
        userDir_.findChildFiles(files, juce::File::findFiles, false, "*.pulsearc");
        files.sort();

        for (const auto& f : files)
        {
            PresetData loaded;
            if (PresetData::fromJsonString(f.loadFileAsString(), loaded))
            {
                loaded.isFactory = false;
                if (loaded.name.isEmpty())
                    loaded.name = f.getFileNameWithoutExtension().replaceCharacter('_', ' ');
                if (loaded.category.isEmpty())
                    loaded.category = "User";
                allPresets_.push_back(std::move(loaded));
                presetFiles_.push_back(f);
            }
        }
    }
}

const PresetData& PresetManager::getPreset(int index) const
{
    if (allPresets_.empty())
        return getFactoryPresets().front();
    const int clamped = std::clamp(index, 0, static_cast<int>(allPresets_.size()) - 1);
    return allPresets_[static_cast<size_t>(clamped)];
}

juce::StringArray PresetManager::getAllPresetNames() const
{
    juce::StringArray names;
    for (const auto& p : allPresets_)
        names.add(p.name);
    return names;
}

juce::StringArray PresetManager::getCategories() const
{
    juce::StringArray cats;
    cats.add("All");
    for (const auto& p : allPresets_)
    {
        if (!cats.contains(p.category))
            cats.add(p.category);
    }
    if (!cats.contains("User"))
        cats.add("User");
    return cats;
}

int PresetManager::findPresetByName(const juce::String& name) const noexcept
{
    for (size_t i = 0; i < allPresets_.size(); ++i)
    {
        if (allPresets_[i].name.equalsIgnoreCase(name))
            return static_cast<int>(i);
    }
    return -1;
}

bool PresetManager::saveUserPreset(const PresetData& preset, juce::String* errorOut)
{
    if (preset.name.trim().isEmpty())
    {
        if (errorOut) *errorOut = "Preset name cannot be empty.";
        return false;
    }

    if (!userDir_.createDirectory())
    {
        if (errorOut) *errorOut = "Could not create user preset directory: " + userDir_.getFullPathName();
        return false;
    }

    PresetData copy = preset;
    copy.name = preset.name.trim();
    copy.isFactory = false;
    if (copy.category.isEmpty() || copy.category == "Factory")
        copy.category = "User";
    if (copy.author.isEmpty() || copy.author == "AetherDSP")
        copy.author = "User";

    const juce::File target = getFileForUserPresetName(copy.name);
    if (!target.replaceWithText(copy.toJsonString()))
    {
        if (errorOut) *errorOut = "Failed to write preset file: " + target.getFullPathName();
        return false;
    }

    refreshPresets();
    return true;
}

bool PresetManager::renameUserPreset(int index, const juce::String& newName, juce::String* errorOut)
{
    if (index < getNumFactoryPresets() || index >= getNumPresets())
    {
        if (errorOut) *errorOut = "Factory presets cannot be renamed.";
        return false;
    }

    const juce::String trimmed = newName.trim();
    if (trimmed.isEmpty())
    {
        if (errorOut) *errorOut = "New preset name cannot be empty.";
        return false;
    }

    const juce::File oldFile = presetFiles_[static_cast<size_t>(index)];
    PresetData updated = allPresets_[static_cast<size_t>(index)];
    updated.name = trimmed;
    updated.isFactory = false;

    const juce::File newFile = getFileForUserPresetName(trimmed);
    if (newFile != oldFile && newFile.existsAsFile())
    {
        if (errorOut) *errorOut = "A user preset with that name already exists.";
        return false;
    }

    if (!newFile.replaceWithText(updated.toJsonString()))
    {
        if (errorOut) *errorOut = "Failed to write renamed preset file.";
        return false;
    }

    if (oldFile.existsAsFile() && oldFile != newFile)
        oldFile.deleteFile();

    refreshPresets();
    return true;
}

bool PresetManager::deleteUserPreset(int index, juce::String* errorOut)
{
    if (index < getNumFactoryPresets() || index >= getNumPresets())
    {
        if (errorOut) *errorOut = "Factory presets cannot be deleted.";
        return false;
    }

    const juce::File file = presetFiles_[static_cast<size_t>(index)];
    if (file.existsAsFile() && !file.deleteFile())
    {
        if (errorOut) *errorOut = "Could not delete preset file.";
        return false;
    }

    refreshPresets();
    return true;
}

bool PresetManager::exportFactoryPresetsToDirectory(const juce::File& targetDir, juce::String* errorOut)
{
    if (!targetDir.createDirectory())
    {
        if (errorOut) *errorOut = "Failed to create export directory: " + targetDir.getFullPathName();
        return false;
    }

    const auto& factory = getFactoryPresets();
    for (size_t i = 0; i < factory.size(); ++i)
    {
        const juce::String numPrefix = juce::String(static_cast<int>(i + 1)).paddedLeft('0', 2);
        const juce::String fname = numPrefix + "_" + sanitizeFileName(factory[i].name) + ".pulsearc";
        const juce::File outFile = targetDir.getChildFile(fname);
        if (!outFile.replaceWithText(factory[i].toJsonString()))
        {
            if (errorOut) *errorOut = "Failed writing " + outFile.getFullPathName();
            return false;
        }
    }
    return true;
}

} // namespace pulsearc::presets
