// SPDX-License-Identifier: MIT
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>
#include <iostream>

int renderPulseProof(const char* outputDirectory) {
    juce::ScopedJuceInitialiser_GUI juceRuntime;
    const juce::File folder = juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(outputDirectory));
    if (folder.createDirectory().failed() == true) {
        std::cerr << "Cannot create snapshot directory\n";
        return 1;
    }
    PulseProcessor processor;
    processor.prepareToPlay(48000.0, 256);
    PulseEditor editor(processor);
    int failures = 0;
    const auto check = [&failures](const bool ok, const char* message) {
        std::cout << (ok ? "PASS " : "FAIL ") << message << '\n';
        if (ok == false) {
            ++failures;
        }
    };
    const auto capture = [&](const char* filename) {
        const juce::Image picture = editor.createComponentSnapshot(editor.getLocalBounds(), true, 1.0f, juce::SoftwareImageType {});
        juce::MemoryOutputStream stream;
        juce::PNGImageFormat png;
        const bool encoded = png.writeImageToStream(picture, stream);
        const bool written = folder.getChildFile(filename).replaceWithData(stream.getData(), stream.getDataSize());
        check(encoded && written && picture.getWidth() == 704 && picture.getHeight() == 464, filename);
    };
    const auto mouse = [&](const float x, const float y, const bool down) {
        const juce::Point<float> at(x, y);
        const juce::Time now = juce::Time::getCurrentTime();
        const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), at, {}, 0, 0, 0, 0, 0,
                                     &editor, &editor, now, at, now, 1, false);
        if (down == true) {
            editor.mouseDown(event);
        } else {
            editor.mouseMove(event);
        }
    };
    const auto checkAudio = [&](const char* message, const double expectedHz) {
        juce::AudioBuffer<float> audio(2, 256);
        juce::MidiBuffer midi;
        float peak = 0.0f;
        float previous = 0.0f;
        int crossings = 0;
        int first = 0;
        int last = 0;
        bool stereoEqual = true;
        for (int block = 0; block < 40; ++block) {
            audio.clear();
            processor.processBlock(audio, midi);
            for (int i = 0; i < 256; ++i) {
                const float sample = audio.getSample(0, i);
                peak = std::max(peak, std::abs(sample));
                stereoEqual = stereoEqual && sample == audio.getSample(1, i);
                if (block < 5 && previous <= 0.0f && sample > 0.0f) {
                    const int at = block * 256 + i;
                    if (crossings == 0) {
                        first = at;
                    }
                    last = at;
                    ++crossings;
                }
                previous = sample;
            }
        }
        const double measuredHz = last > first ? (crossings - 1) * 48000.0 / (last - first) : 0.0;
        const bool frequencyOk = std::abs(measuredHz - expectedHz) < 2.0;
        const bool levelOk = expectedHz == 0.0 ? peak == 0.0f : (peak > 0.00001f && peak <= 0.051f);
        check(stereoEqual && frequencyOk && levelOk && audio.getMagnitude(0, 0, 256) == 0.0f, message);
    };
    capture("ready-2d.png");
    mouse(640, 54, true);
    capture("ready-3d.png");
    mouse(560, 54, true);
    checkAudio("idle produces silence on silent input", 0.0);
    mouse(487, 273, true); // park the paddle just left of the first contact
    juce::Timer::callAfterDelay(750, [&] { capture("rally-2d.png"); });
    juce::Timer::callAfterDelay(950, [&] { mouse(640, 54, true); });
    juce::Timer::callAfterDelay(1650, [&] {
        capture("rally-3d.png");
        checkAudio("real game collision produces a 660 Hz decaying stereo tone", 660.0);
        mouse(39, 220, false); // the next return misses
    });
    juce::Timer::callAfterDelay(5400, [&] {
        capture("missed.png");
        checkAudio("miss produces a 165 Hz decaying stereo tone", 165.0);
        check(editor.getDescription().startsWith("Missed."), "miss screen reports the result");

        // ホームへ戻り、通常のクリックで次のラリーを開始する。
        mouse(312, 274, true);
        check(editor.getDescription().startsWith("Ready."), "home returns to the start screen");
        const pulse::Ball serve;
        const double steps = std::ceil((pulse::GameModel::paddleY - pulse::GameModel::radius - serve.y)
                                       / (serve.vy * pulse::GameModel::stepSeconds));
        const double contact = serve.x + serve.vx * pulse::GameModel::stepSeconds * steps;
        mouse(32.0f + static_cast<float>(contact), 315.0f, true);
        check(editor.getDescription().startsWith("Playing."), "start screen accepts a new round");
    });
    juce::Timer::callAfterDelay(24000, [&] {
        check(editor.getDescription().startsWith("Cleared."), "eight catches show the clear screen");
        capture("cleared.png");
        checkAudio("clear produces an 880 Hz decaying stereo tone", 880.0);
        mouse(312, 274, true);
        check(editor.getDescription().startsWith("Ready."), "clear screen returns home");
        editor.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey));
        check(editor.getDescription().startsWith("Playing."), "space starts another round");
        juce::MessageManager::getInstance()->stopDispatchLoop();
    });
    juce::MessageManager::getInstance()->runDispatchLoop();
    processor.releaseResources();
    return failures == 0 ? 0 : 1;
}
