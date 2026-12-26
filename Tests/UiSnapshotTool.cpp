#include "../Source/PluginEditor.h"
#include "../Source/PluginProcessor.h"

#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>

#include <cmath>
#include <iostream>

namespace
{
void saveComponentPng(juce::Component& comp, const juce::File& file)
{
    const auto img = comp.createComponentSnapshot(comp.getLocalBounds(), true, 1.0f);
    file.getParentDirectory().createDirectory();
    if (file.existsAsFile())
        file.deleteFile();
    juce::FileOutputStream stream(file);
    juce::PNGImageFormat png;
    if (!png.writeImageToStream(img, stream))
        std::cerr << "Failed writing PNG: " << file.getFullPathName().toStdString() << "\n";
    else
        std::cout << "Saved snapshot: " << file.getFullPathName().toStdString()
                  << " (" << img.getWidth() << "x" << img.getHeight() << ")\n";
}

void feedDemoAudio(pulsearc::PulseArcAudioProcessor& proc)
{
    proc.prepareToPlay(48000.0, 256);
    juce::AudioBuffer<float> buf(2, 256);
    juce::MidiBuffer midi;
    double phase = 0.0;
    for (int blk = 0; blk < 90; ++blk)
    {
        for (int i = 0; i < 256; ++i)
        {
            // Rich harmonic saw-like bass/pad waveform so scope displays clearly!
            const float s = 0.55f * std::sin(static_cast<float>(phase))
                          + 0.25f * std::sin(static_cast<float>(phase * 2.0))
                          + 0.12f * std::sin(static_cast<float>(phase * 3.0));
            buf.setSample(0, i, s);
            buf.setSample(1, i, s * 0.92f);
            phase += 0.014;
        }
        proc.processBlock(buf, midi);
    }
}
} // namespace

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    juce::File outDir = (argc > 1)
        ? juce::File::getCurrentWorkingDirectory().getChildFile(argv[1])
        : juce::File::getCurrentWorkingDirectory().getChildFile("TestOutput/ui");

    pulsearc::PulseArcAudioProcessor proc;
    feedDemoAudio(proc);

    std::unique_ptr<juce::AudioProcessorEditor> baseEditor(proc.createEditor());
    auto* editor = dynamic_cast<pulsearc::PulseArcAudioProcessorEditor*>(baseEditor.get());
    if (editor == nullptr)
    {
        std::cerr << "Editor cast failed!\n";
        return 1;
    }

    // 1. Default Classic Sidechain view with live waveform scope & playhead
    editor->refreshFromProcessor();
    saveComponentPng(*editor, outDir.getChildFile("01_main_classic_sidechain.png"));

    // 2. Dual L/R / Mid-Side view with purple secondary ghost curve active
    proc.applyPreset(21, true); // Mid Focus Duck (Mid/Side)
    proc.getUiPreferences().activeCurveChannel = 1; // Side channel active (purple!)
    feedDemoAudio(proc);
    editor->refreshFromProcessor();
    saveComponentPng(*editor, outDir.getChildFile("02_mid_side_purple_mode.png"));

    // 3. Preset Browser Overlay open
    proc.applyPreset(5, true); // Reggaeton Bounce
    editor->refreshFromProcessor();
    editor->getPresetBrowser().open(false);
    saveComponentPng(*editor, outDir.getChildFile("03_preset_browser.png"));
    editor->getPresetBrowser().setVisible(false);

    // 4. Settings Panel open
    editor->getSettingsPanel().open();
    saveComponentPng(*editor, outDir.getChildFile("04_settings_panel.png"));
    editor->getSettingsPanel().setVisible(false);

    return 0;
}
