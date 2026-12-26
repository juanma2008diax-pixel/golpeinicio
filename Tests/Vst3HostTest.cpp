#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_events/juce_events.h>

#include <cmath>
#include <iostream>

namespace
{
int gPassed = 0;
int gFailed = 0;

void check(bool cond, const std::string& name, const std::string& detail = "")
{
    if (cond) ++gPassed;
    else
    {
        ++gFailed;
        std::cerr << "[FAIL] " << name;
        if (!detail.empty()) std::cerr << " -> " << detail;
        std::cerr << "\n";
    }
}
} // namespace

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    if (argc < 2)
    {
        std::cerr << "Usage: PulseArcVst3HostTest <path-to-PulseArc.vst3>\n";
        return 2;
    }

    const juce::String pluginPath = juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]).getFullPathName();
    std::cout << "Loading VST3 binary: " << pluginPath.toStdString() << "\n";

    juce::AudioPluginFormatManager formatManager;
    formatManager.addFormat(std::make_unique<juce::VST3PluginFormat>());

    juce::OwnedArray<juce::PluginDescription> types;
    for (int i = 0; i < formatManager.getNumFormats(); ++i)
    {
        auto* fmt = formatManager.getFormat(i);
        if (fmt->getName() == "VST3")
            fmt->findAllTypesForFile(types, pluginPath);
    }

    check(!types.isEmpty(), "VST3 plugin discovered by JUCE VST3PluginFormat");
    if (types.isEmpty())
        return 1;

    const auto& desc = *types[0];
    std::cout << "[INFO] Name=" << desc.name.toStdString()
              << " Manufacturer=" << desc.manufacturerName.toStdString()
              << " Version=" << desc.version.toStdString()
              << " Category=" << desc.category.toStdString()
              << " NumIn=" << desc.numInputChannels
              << " NumOut=" << desc.numOutputChannels << "\n";

    check(desc.name == "PulseArc", "VST3 name is PulseArc");
    check(desc.manufacturerName == "AetherDSP", "VST3 manufacturer is AetherDSP");

    juce::String loadErr;
    auto instance = formatManager.createPluginInstance(desc, 48000.0, 512, loadErr);
    check(instance != nullptr, "VST3 instance created successfully", loadErr.toStdString());
    if (instance == nullptr)
        return 1;

    std::cout << "[INFO] Input buses=" << instance->getBusCount(true)
              << " Output buses=" << instance->getBusCount(false)
              << " Parameters=" << instance->getParameters().size()
              << " Programs=" << instance->getNumPrograms() << "\n";

    check(instance->getBusCount(true) == 2, "VST3 exposes Main Input + Auxiliary Sidechain Input bus");
    check(instance->getBusCount(false) == 1, "VST3 exposes Main Output bus");
    check(instance->getParameters().size() >= 20, "VST3 exposes >= 20 automatable parameters");
    check(instance->getNumPrograms() >= 20, "VST3 exposes >= 20 preset programs");

    // Process stereo audio through actual VST3 binary
    instance->prepareToPlay(48000.0, 512);
    const int chCount = std::max(instance->getTotalNumInputChannels(), instance->getTotalNumOutputChannels());
    juce::AudioBuffer<float> buf(chCount, 512);
    juce::MidiBuffer midi;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < 512; ++i)
            buf.setSample(ch, i, 0.7f);

    float minSample = 1.0f;
    bool allFinite = true;
    for (int blk = 0; blk < 20; ++blk)
    {
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 512; ++i)
                buf.setSample(ch, i, 0.7f);
        instance->processBlock(buf, midi);
        for (int i = 0; i < 512; ++i)
        {
            const float s = buf.getSample(0, i);
            if (!std::isfinite(s)) allFinite = false;
            minSample = std::min(minSample, std::abs(s));
        }
    }
    check(allFinite, "VST3 stereo audio output is finite");
    check(minSample < 0.25f, "VST3 actually modulates/ducks audio gain", "minSample=" + std::to_string(minSample));

    // Test parameter automation & VST3 state save/restore
    auto* mixParam = instance->getParameters()[0];
    mixParam->setValueNotifyingHost(0.42f);
    juce::MemoryBlock state;
    instance->getStateInformation(state);
    check(state.getSize() > 50, "VST3 getStateInformation produced valid blob");

    mixParam->setValueNotifyingHost(0.95f);
    instance->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    check(std::abs(mixParam->getValue() - 0.42f) < 0.02f, "VST3 setStateInformation restored parameter");

    // Verify program switching
    instance->setCurrentProgram(18); // Reverse Pump
    check(instance->getCurrentProgram() == 18, "VST3 setCurrentProgram switches preset");

    // VST3 spec requires deactivating processing (releaseResources) before changing bus layouts
    instance->releaseResources();

    // Enable sidechain bus properly via setBusesLayout (matching DAW Aux In negotiation)
    auto scLayout = instance->getBusesLayout();
    scLayout.inputBuses.set(1, juce::AudioChannelSet::stereo());
    const bool layoutOk = instance->setBusesLayout(scLayout);
    std::cout << "[INFO] Auxiliary sidechain bus setBusesLayout(Stereo) returned: "
              << (layoutOk ? "true" : "false")
              << " (inCh=" << instance->getTotalNumInputChannels() << ")\n";
    check(layoutOk && instance->getTotalNumInputChannels() == 4,
          "VST3 enables stereo auxiliary sidechain input bus (4 total input channels)");

    // Test Mono main layout too (with SC disabled)
    juce::AudioProcessor::BusesLayout monoLayout;
    monoLayout.inputBuses.add(juce::AudioChannelSet::mono());
    monoLayout.inputBuses.add(juce::AudioChannelSet::disabled());
    monoLayout.outputBuses.add(juce::AudioChannelSet::mono());
    const bool monoOk = instance->setBusesLayout(monoLayout);
    check(monoOk, "VST3 supports mono main bus layout");
    if (monoOk)
    {
        instance->prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> monoBuf(1, 512);
        for (int i = 0; i < 512; ++i) monoBuf.setSample(0, i, 0.5f);
        instance->processBlock(monoBuf, midi);
        check(std::isfinite(monoBuf.getSample(0, 100)), "VST3 processes mono audio cleanly");
        instance->releaseResources();
    }

    // Switch back to stereo main + stereo sidechain and process a kick burst
    instance->setBusesLayout(scLayout);
    instance->prepareToPlay(48000.0, 512);
    juce::AudioBuffer<float> scTestBuf(std::max(4, instance->getTotalNumInputChannels()), 512);
    scTestBuf.clear();
    for (int i = 0; i < 512; ++i)
    {
        scTestBuf.setSample(0, i, 0.6f);
        scTestBuf.setSample(1, i, 0.6f);
        if (scTestBuf.getNumChannels() >= 4)
        {
            const float kick = 0.85f * std::sin(2.0f * 3.1415926f * 65.0f * static_cast<float>(i) / 48000.0f);
            scTestBuf.setSample(2, i, kick);
            scTestBuf.setSample(3, i, kick);
        }
    }
    instance->processBlock(scTestBuf, midi);
    check(std::isfinite(scTestBuf.getSample(0, 100)), "VST3 processes with sidechain bus active without crash/NaN");

    // Test creating and destroying the VST3 Editor
    if (auto* ed = instance->createEditorAndMakeActive())
    {
        check(ed->getWidth() >= 680 && ed->getHeight() >= 440, "VST3 editor has valid studio dimensions");
        delete ed;
    }
    else
    {
        check(false, "VST3 editor creation failed");
    }

    instance->releaseResources();
    instance.reset();

    std::cout << "========================================\n";
    std::cout << "VST3 Host Validation Passed: " << gPassed << " | Failed: " << gFailed << "\n";
    std::cout << "========================================\n";
    return (gFailed == 0) ? 0 : 1;
}
