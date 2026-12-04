// SPDX-License-Identifier: MIT
#pragma once
#include "GameModel.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

class PulseProcessor final : public juce::AudioProcessor {
public:
    PulseProcessor();
    void postTone(pulse::Event event) noexcept;
    void prepareToPlay(double sampleRate, int maximumBlockSize) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Pulse Paddle"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.18; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& data) override { data.reset(); }
    void setStateInformation(const void*, int) override {}

private:
    // Single-slot mailbox: a more recent cue replaces any unconsumed cue.
    std::atomic<pulse::Event> pending { pulse::Event::none };
    static_assert(std::atomic<pulse::Event>::is_always_lock_free);
    double rate = 48000.0;
    double phase = 0.0;
    double increment = 0.0;
    int length = 0;
    int remaining = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PulseProcessor)
};
