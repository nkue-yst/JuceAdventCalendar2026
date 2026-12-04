// SPDX-License-Identifier: MIT
#pragma once
#include <juce_graphics/juce_graphics.h>

namespace pulse {
void drawWireNote(juce::Graphics& g, juce::Point<float> centre, float size, float angle, juce::Colour ink);
}
