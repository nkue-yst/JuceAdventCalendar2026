// SPDX-License-Identifier: MIT
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace pulse
{
// 盤面と同じ座標系で、ラリー中に変化しない風景を一度だけ描く。
juce::Image CreateScenery();
}
