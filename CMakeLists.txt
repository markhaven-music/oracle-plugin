cmake_minimum_required(VERSION 3.22)
# before project(): universal binary for Apple Silicon and Intel Macs
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
project(ORACLE VERSION 1.0.0)

# JUCE lives outside the repo (the Mac's disk is small): pass -DJUCE_DIR=/path/to/JUCE, or it is fetched.
set(JUCE_DIR "" CACHE PATH "Path to a JUCE 8 checkout")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()


set(COPY_AFTER_BUILD FALSE)
if(APPLE)
    set(COPY_AFTER_BUILD TRUE)
endif()

set(FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND FORMATS AU)
endif()

juce_add_plugin(ORACLE
    COMPANY_NAME "Grind Studio"
    COMPANY_WEBSITE "https://thegrind.studio"
    BUNDLE_ID com.grindstudio.oracle
    PLUGIN_MANUFACTURER_CODE Grnd
    PLUGIN_CODE Orcl
    PRODUCT_NAME "ORACLE"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${COPY_AFTER_BUILD}
    VST3_CATEGORIES Instrument Tools
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    HARDENED_RUNTIME_ENABLED TRUE
    FORMATS ${FORMATS})

target_sources(ORACLE PRIVATE
    Source/BeatLibrary.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_features(ORACLE PRIVATE cxx_std_17)

target_compile_definitions(ORACLE PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(ORACLE
    PRIVATE juce::juce_audio_utils juce::juce_audio_formats
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# dev check (not shipped): renders the window off screen to PNGs
option(ORACLE_SNAPSHOT "Build the oracle_snapshot dev tool" OFF)
if(ORACLE_SNAPSHOT)
    juce_add_console_app(oracle_snapshot PRODUCT_NAME "oracle_snapshot")
    target_sources(oracle_snapshot PRIVATE Tools/Snapshot.cpp Source/BeatLibrary.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_features(oracle_snapshot PRIVATE cxx_std_17)
    target_compile_definitions(oracle_snapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_MP3AUDIOFORMAT=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(oracle_snapshot PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()
