# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.22)
project(PulsePaddle VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options("$<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/utf-8>")

include(CTest)
add_library(PulseGame STATIC Source/GameModel.cpp)
target_include_directories(PulseGame PUBLIC Source)
set_target_properties(PulseGame PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(BUILD_TESTING)
    add_executable(PulseGameTests Tests/GameModelTests.cpp)
    target_link_libraries(PulseGameTests PRIVATE PulseGame)
    add_test(NAME game-rules COMMAND PulseGameTests)
endif()
option(PULSE_MODEL_ONLY "Build only the dependency-free game and its tests" OFF)
if(PULSE_MODEL_ONLY)
    return()
endif()

include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
# JUCE 9.0.6: immutable commit and SHA-256 of the upstream source archive.
FetchContent_Declare(JUCE
    URL https://codeload.github.com/juce-framework/JUCE/tar.gz/654bdbc7a9db0dae90849b44abe91f339e9f0768
    URL_HASH SHA256=152ac7a137bf738454ee49309ae969d0ae3abdeef7ebf1fb0c479c1f9ccc39b9)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(PulsePaddle
    COMPANY_NAME "Pulse Paddle"
    BUNDLE_ID "org.pulsepaddle.game"
    PLUGIN_MANUFACTURER_CODE Plse
    PLUGIN_CODE Ppdl
    FORMATS Standalone VST3
    PRODUCT_NAME "Pulse Paddle"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE
    VST3_CATEGORIES Fx Tools)
target_sources(PulsePaddle PRIVATE Source/PluginEditor.cpp Source/PluginProcessor.cpp Source/WireNote.cpp Source/Scenery.cpp)
target_compile_definitions(PulsePaddle PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(PulsePaddle PRIVATE PulseGame juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)

option(PULSE_BUILD_HOST_PROBE "Build an optional test host for the actual VST3 bundle" OFF)
if(PULSE_BUILD_HOST_PROBE)
    juce_add_console_app(PulseHostProbe PRODUCT_NAME "Pulse Host Probe")
    target_sources(PulseHostProbe PRIVATE Tests/HostProbe.cpp)
    target_compile_definitions(PulseHostProbe PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(PulseHostProbe PRIVATE juce::juce_audio_processors)
endif()

option(PULSE_BUILD_EDITOR_PROBE "Build a render/audio probe against the same editor as the products" OFF)
if(PULSE_BUILD_EDITOR_PROBE)
    # Keep the probe's JUCE configuration identical to the plug-in. The CLI entry point itself
    # needs no second copy of the JUCE modules; normal builds omit both test source files.
    target_sources(PulsePaddle PRIVATE Tests/EditorProof.cpp)
    add_executable(PulseEditorProbe Tests/EditorProofMain.cpp)
    target_link_libraries(PulseEditorProbe PRIVATE PulsePaddle)
endif()
