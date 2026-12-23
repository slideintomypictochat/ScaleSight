cmake_minimum_required(VERSION 3.22)
# Windows: link the MSVC runtime statically (/MT), so the plugin doesn't need MSVCP140/VCRUNTIME140
# installed (e.g. in a Wine prefix). Must be set before any target is created.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
# Version = release tag (v1.1.0). Bump this before publishing a release: the release workflow
# checks that the tag matches, and the in-plugin updater compares it with the latest release.
project(ScaleSight VERSION 1.3.1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(SCALESIGHT_BUILD_PLUGIN "Build the JUCE plugin (downloads JUCE)" ON)
option(SCALESIGHT_BUILD_TESTS  "Build the unit tests (downloads Catch2)" ON)

# ---- Music-theory core: plain C++, no JUCE --------------------------------
add_subdirectory(core)

# ---- Unit tests ------------------------------------------------------------
if(SCALESIGHT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ---- The plugin ------------------------------------------------------------
if(NOT SCALESIGHT_BUILD_PLUGIN)
    return()
endif()

# By default CMake downloads JUCE 9.0.7 from GitHub the first time you build.
# If you already have JUCE on disk, pass -DJUCE_DIR=path/to/JUCE instead.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.7
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(SCALESIGHT_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SCALESIGHT_FORMATS AU)
endif()

juce_add_plugin(ScaleSight
    PRODUCT_NAME                "ScaleSight"
    COMPANY_NAME                "Malachi"
    BUNDLE_ID                   com.malachi.scalesight
    # Keep these two codes unchanged: the DAW identifies the plugin by them.
    PLUGIN_MANUFACTURER_CODE    Mlch
    PLUGIN_CODE                 ScSi
    FORMATS                     ${SCALESIGHT_FORMATS}
    # Registered as an instrument so FL Studio puts it in the Channel Rack and the
    # Patcher feeds it MIDI. Audio passes straight through; it makes no sound of its own.
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES             Instrument Tools
    NEEDS_CURL                  TRUE      # Linux only: networking for the updater
    COPY_PLUGIN_AFTER_BUILD     FALSE)

target_sources(ScaleSight PRIVATE
    Source/Analysis.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Updater.cpp
    Source/components/ChordDisplay.cpp
    Source/components/ChordIdeas.cpp
    Source/components/ControlBar.cpp
    Source/components/KeyboardView.cpp
    Source/components/MovesBar.cpp
    Source/components/ScaleModes.cpp
    Source/components/ChordBand.cpp
    Source/components/RecentChords.cpp
    Source/components/ScaleFinderPanel.cpp
    Source/components/SettingsPanel.cpp)

target_include_directories(ScaleSight PRIVATE Source)

target_compile_definitions(ScaleSight PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=1                       # Linux only; Windows uses its own networking
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(ScaleSight
    PRIVATE
        scalesight_core
        juce::juce_audio_utils
        juce::juce_cryptography
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
