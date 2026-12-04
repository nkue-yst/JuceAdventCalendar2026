// SPDX-License-Identifier: MIT
#include "Scenery.h"
#include "GameModel.h"

#include <array>

namespace
{
using Point = juce::Point<float>;
using Colour = juce::Colour;

void FillPolygon(juce::Graphics& g, std::initializer_list<Point> corners, Colour colour)
{
    juce::Path path;
    path.startNewSubPath(*corners.begin());
    for (const Point* it = corners.begin() + 1; it != corners.end(); ++it) {
        path.lineTo(*it);
    }
    path.closeSubPath();
    g.setColour(colour);
    g.fillPath(path);
}

void DrawSun(juce::Graphics& g)
{
    // 日の下半分に空の色がのぞくよう、円の内側だけに横縞を描く。
    juce::Graphics::ScopedSaveState saved(g);
    juce::Path disc;
    disc.addEllipse(104.0f, 43.0f, 124.0f, 124.0f);
    g.reduceClipRegion(disc);

    juce::ColourGradient sunset(Colour(0xffffcf79), 0.0f, 43.0f, Colour(0xffff426f), 0.0f, 167.0f, false);
    sunset.addColour(0.48, Colour(0xffff9267));
    g.setGradientFill(sunset);
    g.fillRect(104, 43, 124, 62);
    int y = 106;
    for (int band = 0; y < 167; ++band) {
        const int thickness = juce::jmax(3, 8 - band);
        g.fillRect(104, y, 124, thickness);
        y += thickness + 2 + band;
    }
}
}

juce::Image pulse::CreateScenery()
{
    const int width = static_cast<int>(GameModel::width);
    const int height = static_cast<int>(GameModel::height);
    juce::Image scene(juce::Image::RGB, width, height, false, juce::SoftwareImageType{});
    juce::Graphics g(scene);

    // 星は小さく、空の明るさは地平線に集めて、手前の音符に視線を残す。
    juce::ColourGradient sky(Colour(0xff13132f), 300.0f, 0.0f, Colour(0xffa64268), 220.0f, 206.0f, false);
    sky.addColour(0.44, Colour(0xff342052));
    sky.addColour(0.75, Colour(0xff69315f));
    g.setGradientFill(sky);
    g.fillAll();
    juce::Random stars(20261205);
    for (int i = 0; i < 62; ++i) {
        const float x = stars.nextFloat() * width;
        const float y = stars.nextFloat() * 132.0f;
        const float radius = i % 9 == 0 ? 1.3f : 0.65f;
        g.setColour(Colour(0xffeacddb).withAlpha(0.3f + 0.36f * stars.nextFloat()));
        g.fillEllipse(x, y, 2.0f * radius, 2.0f * radius);
    }
    DrawSun(g);

    // 稜線のシルエットを重ねて奥行きを出す。手前の斜面だけに明るい面を入れる。
    FillPolygon(g, {{0,142},{42,120},{72,137},{108,111},{173,155},{234,118},{273,132},
                    {326,99},{367,131},{416,120},{458,148},{515,111},{550,135},{603,103},
                    {640,117},{640,211},{0,211}}, Colour(0xff593358));
    FillPolygon(g, {{0,128},{57,151},{91,158},{120,178},{161,167},{204,187},{252,165},
                    {283,181},{329,152},{350,159},{400,114},{429,139},{468,100},{484,114},
                    {510,95},{556,143},{580,133},{640,159},{640,210},{0,210}}, Colour(0xff39264b));
    FillPolygon(g, {{400,114},{429,139},{408,134},{383,146}}, Colour(0xff684362));
    FillPolygon(g, {{468,100},{484,114},{456,129}}, Colour(0xff714664));
    FillPolygon(g, {{510,95},{556,143},{528,125},{510,115},{483,135}}, Colour(0xff754762));
    FillPolygon(g, {{0,150},{36,163},{74,175},{115,188},{174,181},{220,194},{278,176},
                    {323,190},{354,174},{390,181},{448,146},{488,170},{532,151},{574,172},
                    {615,149},{640,158},{640,212},{0,212}}, Colour(0xff28203e));

    // 床の線を消失点へ集め、ボールが弾む水平面と遠景を分ける。
    constexpr float horizon = 204.0f;
    juce::ColourGradient floor(Colour(0xff402347), 0, horizon, Colour(0xff15182e), 0, height, false);
    floor.addColour(0.5, Colour(0xff231b38));
    g.setGradientFill(floor);
    g.fillRect(0, static_cast<int>(horizon), width, height - static_cast<int>(horizon));
    g.setColour(Colour(0xff774267).withAlpha(0.55f));
    for (int x = -1600; x <= 2200; x += 100) {
        g.drawLine(355.0f + (x - 355.0f) * 0.035f, horizon, static_cast<float>(x), static_cast<float>(height), 0.8f);
    }
    constexpr std::array<int, 7> rows{205, 208, 214, 224, 240, 263, 294};
    for (const int y : rows) {
        g.drawHorizontalLine(y, 0, static_cast<float>(width));
    }
    g.setColour(Colour(0xffe88d9b).withAlpha(0.56f));
    g.drawHorizontalLine(static_cast<int>(horizon), 0, static_cast<float>(width));
    return scene;
}
