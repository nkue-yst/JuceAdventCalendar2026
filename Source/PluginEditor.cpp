// SPDX-License-Identifier: MIT
#include "PluginEditor.h"
#include "Scenery.h"
#include "WireNote.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace
{
using Point = juce::Point<float>;
using Rect = juce::Rectangle<float>;

const Rect arena(32.0f, 94.0f, 640.0f, 300.0f);
const Rect flatButton(531.0f, 30.0f, 69.0f, 44.0f);
const Rect wireButton(600.0f, 30.0f, 72.0f, 44.0f);
const Rect kHomeButton(253.0f, 158.0f, 54.0f, 44.0f);
const Rect kRetryButton(315.0f, 158.0f, 72.0f, 44.0f);
const juce::Colour kCase(0xff151427);
const juce::Colour kRail(0xff423452);
const juce::Colour kIvory(0xffffefc9);
const juce::Colour kPeach(0xffff9268);
const juce::Colour kPink(0xfffe6292);
const juce::Colour kNote(0xffefff93);
const juce::Colour aqua(0xff6af5e1);

Point positionOf(const pulse::Ball& ball)
{
    return {static_cast<float>(ball.x), static_cast<float>(ball.y)};
}

void Disc(juce::Graphics& g, Point centre, float radius, juce::Colour colour)
{
    g.setColour(colour);
    g.fillEllipse(centre.x - radius, centre.y - radius, 2.0f * radius, 2.0f * radius);
}

void Line(juce::Graphics& g, Point a, Point b, float width)
{
    g.drawLine(juce::Line<float>(a, b), width);
}

void Diamond(juce::Graphics& g, Point centre, float size, bool lit)
{
    juce::Path gem;
    gem.addQuadrilateral(centre.x, centre.y - size, centre.x + size, centre.y,
                         centre.x, centre.y + size, centre.x - size, centre.y);
    if (lit) {
        g.setColour(kPeach);
        g.fillPath(gem);
        Disc(g, centre, 2.5f, kIvory);
    }
    else {
        g.setColour(juce::Colour(0xff79657e));
        g.strokePath(gem, juce::PathStrokeType(1.5f));
    }
}

void DrawPlay(juce::Graphics& g, Point centre)
{
    // 円盤の同心円と再生記号で、最初に押す場所を示す。
    Disc(g, centre.translated(0, 4), 35.0f, kCase.withAlpha(0.55f));
    Disc(g, centre, 39.0f, kCase.withAlpha(0.85f));
    g.setColour(kPeach);
    g.drawEllipse(centre.x - 36, centre.y - 36, 72, 72, 1.5f);
    Disc(g, centre, 29.5f, kPeach);
    juce::Path play;
    play.addTriangle(centre.x - 7, centre.y - 13, centre.x - 7, centre.y + 13, centre.x + 15, centre.y);
    g.setColour(kCase);
    g.fillPath(play);
}

void DrawResult(juce::Graphics& g, bool cleared)
{
    const Point c(320.0f, 119.0f);
    const juce::Colour colour = cleared ? kNote : kPink;
    Disc(g, c, 27, kCase.withAlpha(0.92f));
    g.setColour(colour);
    g.drawEllipse(c.x - 25, c.y - 25, 50, 50, 1.6f);
    if (cleared) {
        // カップの両側に持ち手、下側に脚を添える。
        g.drawEllipse(c.x - 16, c.y - 9, 12, 12, 2.5f);
        g.drawEllipse(c.x + 4, c.y - 9, 12, 12, 2.5f);
        g.fillRoundedRectangle(c.x - 10, c.y - 12, 20, 19, 6);
        g.fillRect(c.x - 1.5f, c.y + 5, 3.0f, 9.0f);
        g.fillRoundedRectangle(c.x - 8, c.y + 12, 16, 3, 1.5f);
    }
    else {
        Line(g, c.translated(-8, -8), c.translated(8, 8), 4);
        Line(g, c.translated(-8, 8), c.translated(8, -8), 4);
    }

    // 結果からは左のホームで開始画面へ、右の矢印ですぐに再挑戦できる。
    g.setColour(kCase);
    g.fillRoundedRectangle(kHomeButton, 18);
    g.setColour(kIvory);
    const Point home = kHomeButton.getCentre();
    Line(g, home.translated(-11, 0), home.translated(0, -10), 2.6f);
    Line(g, home.translated(0, -10), home.translated(11, 0), 2.6f);
    g.drawRect(Rect(home.x - 7, home.y - 1, 14, 10), 2.1f);

    g.setColour(kPeach);
    g.fillRoundedRectangle(kRetryButton, 20);
    const Point retry = kRetryButton.getCentre();
    juce::Path arrow;
    arrow.addCentredArc(retry.x, retry.y, 9.0f, 9.0f, 0.0f, -1.45f, 3.95f, true);
    g.setColour(kCase);
    g.strokePath(arrow, juce::PathStrokeType(2.8f));
    juce::Path tip;
    tip.addTriangle(retry.x - 12, retry.y - 7, retry.x - 5, retry.y - 3, retry.x - 12, retry.y + 2);
    g.fillPath(tip);
}

void DrawHeader(juce::Graphics& g, bool wire)
{
    // 斜めの溝を持つレコードを、筐体のワンポイントにする。
    const Point logo(62, 51);
    Disc(g, logo, 23, kPeach);
    g.setColour(kCase);
    for (int i = 0; i < 3; ++i) {
        Line(g, logo.translated(-28, static_cast<float>(i * 6) + 3),
             logo.translated(-2, static_cast<float>(i * 6) - 5), 2.5f);
    }
    Disc(g, logo, 7, kCase);
    Disc(g, logo, 2.2f, kIvory);
    for (int i = 0; i < 3; ++i) {
        g.setColour(kRail.withAlpha(0.82f - 0.18f * i));
        Line(g, {97.0f, 45.0f + 5 * i}, {492.0f - 16 * i, 45.0f + 5 * i}, 1);
    }

    g.setColour(kRail);
    g.fillRoundedRectangle(flatButton.getUnion(wireButton), 22.0f);
    g.setColour(kCase);
    g.fillRoundedRectangle(flatButton.getUnion(wireButton).reduced(1.2f), 20.0f);
    g.setColour(kPeach);
    g.fillRoundedRectangle((wire ? wireButton : flatButton).reduced(3), 18);
    const juce::Colour discInk = wire ? kIvory : kCase;
    Disc(g, flatButton.getCentre(), 8.5f, discInk);
    Disc(g, flatButton.getCentre().translated(-2.5f, -2.5f), 1.8f, wire ? kCase : kPeach);
    pulse::drawWireNote(g, wireButton.getCentre(), 8.5f, 0.65f, wire ? kCase : kIvory);
}
}

PulseEditor::PulseEditor(PulseProcessor& owner) : AudioProcessorEditor(&owner), sound(owner) {
    scenery_ = pulse::CreateScenery();
    setTitle("Pulse Paddle");
    UpdateAccessibleStatus();
    setSize(704, 464);
    setWantsKeyboardFocus(true);
    trail.fill(positionOf(game.note()));
    previousMs = juce::Time::getMillisecondCounterHiRes();
    startTimerHz(60);
}

void PulseEditor::timerCallback() {
    const double currentMs = juce::Time::getMillisecondCounterHiRes();
    const double elapsed = std::clamp((currentMs - previousMs) / 1000.0, 0.0, 0.1);
    previousMs = currentMs;
    clockSeconds += elapsed;
    accumulator += elapsed;
    while (accumulator >= pulse::GameModel::stepSeconds) {
        accumulator -= pulse::GameModel::stepSeconds;
        if (game.phase() != pulse::Phase::playing) {
            continue;
        }

        if (hasKeyboardFocus(true) == true) {
            const int right = juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::rightKey) ? 1 : 0;
            const int left = juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::leftKey) ? 1 : 0;
            game.movePaddleTo(game.paddleX() + (right - left) * 440.0 * pulse::GameModel::stepSeconds);
        }

        const pulse::Event event = game.step();
        if (event == pulse::Event::hit || event == pulse::Event::clear) {
            hit_position_ = positionOf(game.note());
            last_hit_time_ = clockSeconds;
        }
        if (event != pulse::Event::none) {
            sound.postTone(event);
            UpdateAccessibleStatus();
        }

        if (++trailTick % 3 == 0) {
            std::move_backward(trail.begin(), trail.end() - 1, trail.end());
            trail.front() = positionOf(game.note());
        }
    }
    repaint();
}

void PulseEditor::beginRound() {
    if (game.phase() != pulse::Phase::playing) {
        game.start();
        UpdateAccessibleStatus();
        last_hit_time_ = -1.0;
        trail.fill(positionOf(game.note()));
        trailTick = 0;
        accumulator = 0.0;
        previousMs = juce::Time::getMillisecondCounterHiRes();
    }
}

void PulseEditor::moveMouse(const juce::Point<float> position) {
    if (arena.contains(position) == true) {
        game.movePaddleTo(position.x - arena.getX());
    }
}

void PulseEditor::mouseMove(const juce::MouseEvent& event) { moveMouse(event.position); }
void PulseEditor::mouseDrag(const juce::MouseEvent& event) { moveMouse(event.position); }

void PulseEditor::mouseDown(const juce::MouseEvent& event) {
    grabKeyboardFocus();
    if (flatButton.contains(event.position) == true || wireButton.contains(event.position) == true) {
        wire = wireButton.contains(event.position);
        repaint();
        return;
    }

    // 結果画面のホームは待機状態へ戻し、それ以外の盤面クリックは開始・再挑戦に使う。
    const pulse::Phase phase = game.phase();
    if ((phase == pulse::Phase::missed || phase == pulse::Phase::cleared)
        && kHomeButton.contains(event.position - arena.getPosition())) {
        game = {};
        UpdateAccessibleStatus();
        last_hit_time_ = -1.0;
        repaint();
        return;
    }

    if (arena.contains(event.position) == true) {
        moveMouse(event.position);
        beginRound();
    }
}

bool PulseEditor::keyPressed(const juce::KeyPress& key) {
    if (key.getKeyCode() == juce::KeyPress::spaceKey) {
        beginRound();
        return true;
    }
    return key.getKeyCode() == juce::KeyPress::leftKey || key.getKeyCode() == juce::KeyPress::rightKey;
}

void PulseEditor::UpdateAccessibleStatus()
{
    // アイコンだけで遊べる画面にも、読み上げ用の操作案内と結果を持たせる。
    const juce::String score = juce::String(game.score()) + " of " + juce::String(pulse::GameModel::goal);
    switch (game.phase()) {
        case pulse::Phase::ready:
            setDescription("Ready. Click or press Space to start. Move with the mouse or arrow keys.");
            break;
        case pulse::Phase::playing:
            setDescription("Playing. " + score);
            break;
        case pulse::Phase::missed:
            setDescription("Missed. " + score + ". Click or press Space to retry.");
            break;
        case pulse::Phase::cleared:
            setDescription("Cleared. " + score + ". Click or press Space to play again.");
            break;
    }
}

void PulseEditor::paint(juce::Graphics& g)
{
    g.fillAll(kCase);
    DrawHeader(g, wire);

    // 枠と得点ランプをプレイ領域の外に置き、音符の軌道を空ける。
    g.setColour(kRail);
    g.fillRoundedRectangle(arena.expanded(3.0f), 13.0f);
    paintArena(g);
    const float lampSpacing = 31.0f;
    const float firstX = getWidth() * 0.5f - (pulse::GameModel::goal - 1) * lampSpacing * 0.5f;
    g.setColour(kRail);
    Line(g, {33, 430}, {firstX - 24, 430}, 1);
    Line(g, {getWidth() - firstX + 24, 430}, {671, 430}, 1);
    for (int i = 0; i < pulse::GameModel::goal; ++i) {
        Diamond(g, {firstX + i * lampSpacing, 430}, 8, i < game.score());
    }
}

void PulseEditor::paintArena(juce::Graphics& g)
{
    juce::Graphics::ScopedSaveState saved(g);
    g.addTransform(juce::AffineTransform::translation(arena.getX(), arena.getY()));
    juce::Path edge;
    edge.addRoundedRectangle(arena.withPosition(0.0f, 0.0f), 10.0f);
    g.reduceClipRegion(edge);
    g.drawImageAt(scenery_, 0, 0);

    // 接触面を明るく、裏面を暗くしてパドルの上端を読み取りやすくする。
    const float paddleX = static_cast<float>(game.paddleX());
    const float paddleY = static_cast<float>(pulse::GameModel::paddleY);
    const float half = static_cast<float>(pulse::GameModel::paddleHalfWidth);
    g.setColour(aqua.withAlpha(0.14f));
    g.fillRoundedRectangle(paddleX - half - 4, paddleY - 3, 2 * half + 8, 16, 8);
    g.setColour(juce::Colour(0xff145975));
    g.fillRoundedRectangle(paddleX - half, paddleY + 3, 2 * half, 9, 4);
    g.setColour(aqua);
    g.fillRoundedRectangle(paddleX - half, paddleY, 2 * half, 8, 4);
    g.setColour(kIvory);
    g.fillRoundedRectangle(paddleX - half + 6, paddleY + 1, 2 * half - 12, 1.5f, 0.75f);

    // 返球点から短い光を放ち、どの位置で跳ね返ったかを見せる。
    const float age = static_cast<float>(clockSeconds - last_hit_time_);
    if (age < 0.32f) {
        const float progress = age / 0.32f;
        const float radius = 8.0f + 28.0f * progress;
        g.setColour(kNote.withAlpha(1.0f - progress));
        for (int i = 0; i < 5; ++i) {
            const float angle = -2.7f + i * 0.56f;
            const Point direction(std::cos(angle), std::sin(angle));
            Line(g, hit_position_ + direction * radius, hit_position_ + direction * (radius + 6), 2.2f);
        }
    }

    if (game.phase() == pulse::Phase::playing) {
        for (std::size_t i = trail.size(); i-- > 0;) {
            const float weight = 1.0f - static_cast<float>(i) / static_cast<float>(trail.size());
            Disc(g, trail[i], 1.7f + 3.4f * weight, kNote.withAlpha(0.10f + 0.42f * weight));
        }
        const Point pos = positionOf(game.note());
        Disc(g, pos, 15.0f, kNote.withAlpha(0.14f));
        if (wire) {
            pulse::drawWireNote(g, pos, 9.0f, static_cast<float>(clockSeconds * 1.8), kNote);
        }
        else {
            Disc(g, pos, static_cast<float>(pulse::GameModel::radius), kNote);
            Disc(g, pos.translated(-2.5f, -3.0f), 2.5f, kIvory);
        }
        return;
    }

    if (game.phase() == pulse::Phase::ready) {
        DrawPlay(g, {320, 145});
        g.setColour(aqua.withAlpha(0.85f));
        for (const float side : {-1.0f, 1.0f}) {
            const Point tip(paddleX + side * (half + 16), paddleY + 4);
            Line(g, tip, tip.translated(-side * 5.0f, -4), 1.8f);
            Line(g, tip, tip.translated(-side * 5.0f, 4), 1.8f);
        }
    }
    else {
        DrawResult(g, game.phase() == pulse::Phase::cleared);
    }
}
