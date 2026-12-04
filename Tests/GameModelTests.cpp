// SPDX-License-Identifier: MIT
#include "GameModel.h"
#include <cmath>
#include <iostream>

int main() {
    using namespace pulse;
    int failures = 0;
    const auto check = [&failures](const bool passed, const char* label) {
        std::cout << (passed ? "PASS " : "FAIL ") << label << '\n';
        if (passed == false) {
            ++failures;
        }
    };
    GameModel game;
    check(game.phase() == Phase::ready && game.step() == Event::none, "idle until started");
    game.movePaddleTo(-100.0);
    check(game.paddleX() == GameModel::paddleHalfWidth, "left clamp");
    game.movePaddleTo(1000.0);
    check(game.paddleX() == GameModel::width - GameModel::paddleHalfWidth, "right clamp");
    game.start();
    game.movePaddleTo(0.0);
    Event result = Event::none;
    for (int i = 0; i < 400 && result == Event::none; ++i) {
        result = game.step();
    }
    check(result == Event::miss && game.phase() == Phase::missed, "uncovered paddle loses the round");
    const double frozenY = game.note().y;
    check(game.step() == Event::none && game.note().y == frozenY, "missed round stays frozen");

    game.start();
    int bounces = 0;
    bool sawWall = false;
    bool sawCeiling = false;
    for (int i = 0; i < 20000 && game.phase() == Phase::playing; ++i) {
        // Offset the pad so the ball also exercises the ceiling and side walls.
        game.movePaddleTo(game.note().x - 22.0);
        const double oldVx = game.note().vx;
        const double oldVy = game.note().vy;
        result = game.step();
        if (result == Event::hit) {
            ++bounces;
        }
        if (result == Event::none && oldVx * game.note().vx < 0.0) {
            sawWall = true;
        }
        if (oldVy < 0.0 && game.note().vy > 0.0) {
            sawCeiling = true;
        }
    }
    check(sawWall && sawCeiling, "reflects off side and ceiling");
    check(bounces == GameModel::goal - 1, "one hit event per non-final catch");
    check(result == Event::clear && game.score() == GameModel::goal && game.phase() == Phase::cleared, "eighth catch clears");
    check(game.step() == Event::none, "clear is reported once");
    game.start();
    check(game.phase() == Phase::playing && game.score() == 0 && game.note().y == Ball{}.y, "retry resets the note and score");
    return failures == 0 ? 0 : 1;
}
