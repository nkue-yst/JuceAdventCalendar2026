// SPDX-License-Identifier: MIT
// This is a test host, not a DAW. It opens only the explicitly supplied bundle.
#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <iostream>

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3 || (argc == 3 && juce::String(argv[2]) != "--window")) {
        std::cerr << "Usage: PulseHostProbe <Pulse Paddle.vst3> [--window]\n";
        return 2;
    }
    juce::ScopedJuceInitialiser_GUI juceRuntime;
    const juce::File path = juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[1]));
    juce::AudioPluginFormatManager manager;
    manager.addFormat(std::make_unique<juce::VST3PluginFormat>());
    juce::OwnedArray<juce::PluginDescription> plugins;
    manager.getFormat(0)->findAllTypesForFile(plugins, path.getFullPathName());
    if (plugins.size() != 1) {
        std::cerr << "FAIL expected one effect, got " << plugins.size() << '\n';
        return 1;
    }
    std::cout << "PASS VST3 scan: " << plugins[0]->name << '\n';
    constexpr double rate = 48000.0;
    constexpr int size = 256;
    juce::String error;
    std::unique_ptr<juce::AudioPluginInstance> instance = manager.createPluginInstance(*plugins[0], rate, size, error);
    if (instance == nullptr) {
        std::cerr << "FAIL instantiate: " << error << '\n';
        return 1;
    }
    instance->setPlayConfigDetails(2, 2, rate, size);
    instance->prepareToPlay(rate, size);
    juce::AudioBuffer<float> audio(2, size);
    juce::MidiBuffer midi;
    for (int channel = 0; channel < 2; ++channel) {
        for (int i = 0; i < size; ++i) {
            audio.setSample(channel, i, (channel == 0 ? 1.0f : -1.0f) * (i + 1.0f) / 1024.0f);
        }
    }
    juce::AudioBuffer<float> reference;
    reference.makeCopyOf(audio);
    instance->processBlock(audio, midi);
    for (int channel = 0; channel < 2; ++channel) {
        if (std::equal(audio.getReadPointer(channel), audio.getReadPointer(channel) + size,
                       reference.getReadPointer(channel)) == false) {
            std::cerr << "FAIL idle audio changed\n";
            return 1;
        }
    }
    std::cout << "PASS stereo 48000 Hz / 256 samples: dry input bit-identical\n";
    std::unique_ptr<juce::AudioProcessorEditor> editor(instance->createEditorIfNeeded());
    if (editor == nullptr || editor->getWidth() != 704 || editor->getHeight() != 464) {
        std::cerr << "FAIL editor missing or unexpected dimensions\n";
        return 1;
    }
    std::cout << "PASS VST3 editor: " << editor->getWidth() << " x " << editor->getHeight() << '\n';
    if (argc == 3 && juce::String(argv[2]) == "--window") {
        // An optional visible editor for manual play; the probe does not open an audio device.
        struct HostWindow final : juce::DocumentWindow {
            HostWindow() : DocumentWindow("Pulse Host Probe | VST3", juce::Colours::black, closeButton) {}
            void closeButtonPressed() override { juce::MessageManager::getInstance()->stopDispatchLoop(); }
        };
        HostWindow window;
        window.setUsingNativeTitleBar(true);
        window.setContentNonOwned(editor.get(), true);
        window.centreWithSize(editor->getWidth(), editor->getHeight());
        window.setVisible(true);
        juce::MessageManager::getInstance()->runDispatchLoop();
        window.clearContentComponent();
    }
    editor.reset();
    instance->releaseResources();
    return 0;
}
