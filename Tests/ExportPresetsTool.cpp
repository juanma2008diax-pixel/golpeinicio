#include "../Source/Presets/PresetManager.h"

#include <iostream>

int main(int argc, char* argv[])
{
    juce::File outDir = (argc > 1)
        ? juce::File::getCurrentWorkingDirectory().getChildFile(argv[1])
        : juce::File::getCurrentWorkingDirectory().getChildFile("Presets/Factory");

    juce::String err;
    if (!pulsearc::presets::PresetManager::exportFactoryPresetsToDirectory(outDir, &err))
    {
        std::cerr << "Export failed: " << err.toStdString() << "\n";
        return 1;
    }

    std::cout << "Exported " << pulsearc::presets::getFactoryPresets().size()
              << " factory presets to " << outDir.getFullPathName().toStdString() << "\n";
    return 0;
}
