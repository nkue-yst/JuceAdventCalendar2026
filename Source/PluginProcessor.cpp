// SPDX-License-Identifier: MIT
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

PulseProcessor::PulseProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)) {}

bool PulseProcessor::isBusesLayoutSupported(const BusesLayout& layout) const {
    const juce::AudioChannelSet output = layout.getMainOutputChannelSet();
    return (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo())
           && output == layout.getMainInputChannelSet();
}

void PulseProcessor::postTone(const pulse::Event event) noexcept {
    if (event != pulse::Event::none) {
        pending.store(event, std::memory_order_relaxed);
    }
}

void PulseProcessor::prepareToPlay(const double sampleRate, int) {
    rate = std::max(1.0, sampleRate);
    pending.store(pulse::Event::none, std::memory_order_relaxed);
    remaining = 0;
}

void PulseProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const pulse::Event event = pending.exchange(pulse::Event::none, std::memory_order_relaxed);
    if (event != pulse::Event::none) {
        const double hz = event == pulse::Event::clear ? 880.0 : (event == pulse::Event::miss ? 165.0 : 660.0);
        const double seconds = event == pulse::Event::clear ? 0.18 : (event == pulse::Event::miss ? 0.13 : 0.075);
        length = std::max(1, static_cast<int>(rate * seconds));
        remaining = length;
        phase = 0.0;
        increment = juce::MathConstants<double>::twoPi * hz / rate;
    }

    // Equal input/output layouts: existing samples are the dry input, never cleared here.
    for (int i = 0; i < buffer.getNumSamples() && remaining > 0; ++i) {
        const double attack = std::min(1.0, (length - remaining) / (rate * 0.003));
        const double tail = static_cast<double>(remaining) / length;
        const float cue = static_cast<float>(0.05 * attack * tail * tail * std::sin(phase));
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel) {
            buffer.addSample(channel, i, cue);
        }
        phase += increment;
        --remaining;
    }
}

juce::AudioProcessorEditor* PulseProcessor::createEditor() { return new PulseEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PulseProcessor(); }
