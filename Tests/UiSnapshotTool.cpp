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

void feedKickDemoAudio(pulsearc::PulseArcAudioProcessor& proc)
{
    proc.prepareToPlay(48000.0, 256);
    juce::AudioBuffer<float> buf(2, 256);
    juce::MidiBuffer midi;
    double phase = 0.0;
    constexpr int totalBlocks = 96; // ~0.51s at 48kHz (~1 beat at 120 BPM)
    for (int blk = 0; blk < totalBlocks; ++blk)
    {
        for (int i = 0; i < 256; ++i)
        {
            const int sampleIdx = blk * 256 + i;
            const double t = std::fmod(static_cast<double>(sampleIdx) / 48000.0, 0.46875); // ~128 BPM
            const float env = static_cast<float>(std::exp(-t * 14.0));
            const float freq = 48.0f + 135.0f * static_cast<float>(std::exp(-t * 32.0));
            phase += (2.0 * 3.1415926535 * static_cast<double>(freq)) / 48000.0;
            const float s = 0.88f * env * std::sin(static_cast<float>(phase));
            buf.setSample(0, i, s);
            buf.setSample(1, i, s);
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
        : juce::File::getCurrentWorkingDirectory().getChildFile("TestOutput/ui_v2");

    pulsearc::PulseArcAudioProcessor proc;

    // Set AUDIO mode so END badge shows, keeping clean kick waveform behind Nice & Tight curve
    proc.applyPreset(0, false); // Nice & Tight
    proc.getAPVTS().getParameter(pulsearc::param::syncMode)->setValueNotifyingHost(
        proc.getAPVTS().getParameter(pulsearc::param::syncMode)->convertTo0to1(static_cast<float>(pulsearc::SyncMode::AudioTrigger)));
    feedKickDemoAudio(proc);

    std::unique_ptr<juce::AudioProcessorEditor> baseEditor(proc.createEditor());
    auto* editor = dynamic_cast<pulsearc::PulseArcAudioProcessorEditor*>(baseEditor.get());
    if (editor == nullptr)
    {
        std::cerr << "Editor cast failed!\n";
        return 1;
    }

    // 1. Minimalist main UI (AUDIO mode, Nice & Tight, END badge, kick waveform)
    editor->refreshFromProcessor();
    saveComponentPng(*editor, outDir.getChildFile("01_main_audio_yellow.png"));

    // 2. SYNC mode with BAND Split active (< 190 Hz) and Reggaeton Bounce selected (slot 16)
    proc.applyPreset(15, true); // Reggaeton Bounce
    proc.getAPVTS().getParameter(pulsearc::param::syncMode)->setValueNotifyingHost(0.0f); // Host Sync
    proc.getAPVTS().getParameter(pulsearc::param::bandEnabled)->setValueNotifyingHost(1.0f);
    feedKickDemoAudio(proc);
    editor->refreshFromProcessor();
    saveComponentPng(*editor, outDir.getChildFile("02_main_sync_band_on.png"));

    // 3. Advanced Settings menu drawer open
    proc.applyPreset(0, false);
    editor->refreshFromProcessor();
    editor->getSettingsPanel().open();
    saveComponentPng(*editor, outDir.getChildFile("03_advanced_settings.png"));
    editor->getSettingsPanel().setVisible(false);

    // 4. Full Preset Browser overlay
    editor->getPresetBrowser().open(false);
    saveComponentPng(*editor, outDir.getChildFile("04_preset_browser.png"));
    editor->getPresetBrowser().setVisible(false);

    return 0;
}
