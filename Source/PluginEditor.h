// SPDX-License-Identifier: MIT
#pragma once
#include "PluginProcessor.h"
#include <array>

class PulseEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit PulseEditor(PulseProcessor& owner);
    void paint(juce::Graphics&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseDown(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;

private:
    void timerCallback() override;
    void moveMouse(juce::Point<float> position);
    void beginRound();
    void paintArena(juce::Graphics&);
    void UpdateAccessibleStatus();
    juce::Image scenery_;
    juce::Point<float> hit_position_;
    double last_hit_time_ = -1.0;
    PulseProcessor& sound;
    pulse::GameModel game;
    double previousMs = 0.0;
    double accumulator = 0.0;
    double clockSeconds = 0.0;
    bool wire = false;
    std::array<juce::Point<float>, 7> trail {};
    unsigned trailTick = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PulseEditor)
};
