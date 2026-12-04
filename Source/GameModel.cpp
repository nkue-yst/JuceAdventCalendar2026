// SPDX-License-Identifier: MIT
#include "GameModel.h"
#include <algorithm>
#include <cmath>

namespace pulse {
void GameModel::start() {
    ball = {};
    hits = 0;
    currentPhase = Phase::playing;
}

void GameModel::movePaddleTo(const double x) {
    paddleCentre = std::clamp(x, paddleHalfWidth, width - paddleHalfWidth);
}

Event GameModel::step() {
    if (currentPhase != Phase::playing) {
        return Event::none;
    }

    const double previousY = ball.y;
    ball.x += ball.vx * stepSeconds;
    ball.y += ball.vy * stepSeconds;

    if (ball.x < radius || ball.x > width - radius) {
        ball.x = std::clamp(ball.x, radius, width - radius);
        ball.vx = -ball.vx;
    }

    if (ball.y < radius) {
        ball.y = radius;
        ball.vy = std::abs(ball.vy);
    }

    // Test crossing the paddle top, not just occupying a thin rectangle.
    const double contactY = paddleY - radius;
    if (ball.vy > 0.0 && previousY <= contactY && ball.y >= contactY
        && std::abs(ball.x - paddleCentre) <= paddleHalfWidth + radius) {
        ball.y = contactY;
        ++hits;
        if (hits == goal) {
            currentPhase = Phase::cleared;
            return Event::clear;
        }

        const double offset = std::clamp((ball.x - paddleCentre) / paddleHalfWidth, -1.0, 1.0);
        const double angle = 0.95 * offset;
        const double speed = 193.0 + 12.0 * hits;
        ball.vx = speed * std::sin(angle);
        ball.vy = -speed * std::cos(angle);
        return Event::hit;
    }

    if (ball.y - radius > height) {
        currentPhase = Phase::missed;
        return Event::miss;
    }

    return Event::none;
}
} // namespace pulse
