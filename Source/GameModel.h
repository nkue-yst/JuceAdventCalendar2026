// SPDX-License-Identifier: MIT
#pragma once

namespace pulse {
enum class Phase { ready, playing, missed, cleared };
enum class Event : unsigned { none, hit, miss, clear };

struct Ball {
    double x = 320.0;
    double y = 72.0;
    double vx = 122.0;
    double vy = 145.0;
};

class GameModel {
public:
    static constexpr double width = 640.0;
    static constexpr double height = 300.0;
    static constexpr double radius = 8.0;
    static constexpr double paddleY = 263.0;
    static constexpr double paddleHalfWidth = 43.0;
    static constexpr double stepSeconds = 1.0 / 120.0;
    static constexpr int goal = 8;

    void start();
    void movePaddleTo(double x);
    Event step();

    Phase phase() const { return currentPhase; }
    const Ball& note() const { return ball; }
    double paddleX() const { return paddleCentre; }
    int score() const { return hits; }

private:
    Ball ball;
    double paddleCentre = width / 2.0;
    int hits = 0;
    Phase currentPhase = Phase::ready;
};
} // namespace pulse
