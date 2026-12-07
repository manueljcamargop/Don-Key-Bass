cmake_minimum_required(VERSION 3.22)

# ---------------------------------------------------------------------------
# Plataforma (debe ir antes de project())
# ---------------------------------------------------------------------------
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
if(APPLE AND NOT DEFINED CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
endif()

# Windows: runtime estático (/MT), sin redistributables.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(DonKeyBass VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(DKB_BUILD_TESTS "Compilar las pruebas unitarias" ON)

add_subdirectory(libs/JUCE)

# ---------------------------------------------------------------------------
# Plugin VST3: Don-Key Bass (Bajo Eléctrico 5 Cuerdas por Modelado Físico)
# ---------------------------------------------------------------------------
juce_add_plugin(DonKeyBass
    VERSION                     ${PROJECT_VERSION}
    COMPANY_NAME                "Don-Key"
    BUNDLE_ID                   "com.mj.donkeybass"
    PRODUCT_NAME                "Don-Key Bass"
    PLUGIN_MANUFACTURER_CODE    Mjsy
    PLUGIN_CODE                 Dkbs
    FORMATS                     VST3
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Instrument Synth)

set(DKB_DSP_SOURCES
    Source/dsp/BassVoice.cpp
    Source/dsp/Electronics.cpp
    Source/dsp/BassEngine.cpp
    Source/midi/MidiPatternLibrary.cpp)

set(DKB_UI_SOURCES
    Source/ui/BassLookAndFeel.cpp
    Source/ui/BassCanvas.cpp
    Source/PluginEditor.cpp)

set(DKB_PLUGIN_SOURCES
    ${DKB_DSP_SOURCES}
    ${DKB_UI_SOURCES}
    Source/PluginProcessor.cpp)

juce_add_binary_data(DonKeyBassData
    HEADER_NAME DonKeyBassData.h
    NAMESPACE DonKeyBassData
    SOURCES
        Resources/Images/bass_hero.png
        Resources/Images/wood_backdrop.jpg)

set(DKB_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_sources(DonKeyBass PRIVATE ${DKB_PLUGIN_SOURCES})
target_include_directories(DonKeyBass PRIVATE Source)
target_compile_definitions(DonKeyBass PRIVATE ${DKB_DEFINITIONS})

target_link_libraries(DonKeyBass
    PRIVATE
        DonKeyBassData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Pruebas unitarias (DSP + Processor + Afinación + Física de dedo/pickups)
# ---------------------------------------------------------------------------
if(DKB_BUILD_TESTS)
    juce_add_console_app(DonKeyBassTests
        PRODUCT_NAME "DonKeyBassTests")

    target_sources(DonKeyBassTests PRIVATE
        Tests/BassTests.cpp
        ${DKB_DSP_SOURCES}
        ${DKB_UI_SOURCES}
        Source/PluginProcessor.cpp)

    target_include_directories(DonKeyBassTests PRIVATE Source)
    target_compile_definitions(DonKeyBassTests PRIVATE
        ${DKB_DEFINITIONS}
        JUCE_STANDALONE_APPLICATION=1)

    target_link_libraries(DonKeyBassTests
        PRIVATE
            DonKeyBassData
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()
