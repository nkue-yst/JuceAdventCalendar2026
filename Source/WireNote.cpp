// SPDX-License-Identifier: MIT
#include "WireNote.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace pulse {
void drawWireNote(juce::Graphics& g, const juce::Point<float> centre, const float size,
                  const float angle, const juce::Colour ink) {
    struct Vertex { float x; float y; float z; };
    static constexpr std::array<Vertex, 8> vertices {{
        {-1,-1,-1}, {1,-1,-1}, {1,1,-1}, {-1,1,-1},
        {-1,-1, 1}, {1,-1, 1}, {1,1, 1}, {-1,1, 1}
    }};
    static constexpr std::array<std::array<int, 2>, 12> edges {{
        {0,1}, {1,2}, {2,3}, {3,0}, {4,5}, {5,6}, {6,7}, {7,4}, {0,4}, {1,5}, {2,6}, {3,7}
    }};
    const float cy = std::cos(angle);
    const float sy = std::sin(angle);
    const float cx = std::cos(0.54f + 0.28f * angle);
    const float sx = std::sin(0.54f + 0.28f * angle);
    std::array<juce::Point<float>, 8> projected {};
    for (size_t i = 0; i < vertices.size(); ++i) {
        const Vertex& v = vertices[i];
        const float x = cy * v.x + sy * v.z;
        const float z1 = -sy * v.x + cy * v.z;
        const float y = cx * v.y - sx * z1;
        const float z = sx * v.y + cx * z1;
        const float scale = 4.0f * size / (5.0f - z);
        projected[i] = centre + juce::Point<float>(x * scale, y * scale);
    }
    g.setColour(ink);
    for (const std::array<int, 2>& edge : edges) {
        g.drawLine({projected[edge[0]], projected[edge[1]]}, std::max(1.5f, size * 0.045f));
    }
}
} // namespace pulse
