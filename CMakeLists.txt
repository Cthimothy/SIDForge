cmake_minimum_required(VERSION 3.22)

project(SIDForge VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_subdirectory(external/JUCE)
add_subdirectory(external/clap-juce-extensions EXCLUDE_FROM_ALL)

# ---------------------------------------------------------------------------
# reSID (Dag Lem's cycle-accurate MOS 6581/8580 emulator, GPL v2+)
# ---------------------------------------------------------------------------
set(RESID_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/reSID/src)
add_library(resid STATIC
    ${RESID_DIR}/sid.cc
    ${RESID_DIR}/voice.cc
    ${RESID_DIR}/wave.cc
    ${RESID_DIR}/envelope.cc
    ${RESID_DIR}/filter.cc
    ${RESID_DIR}/extfilt.cc
    ${RESID_DIR}/pot.cc
    ${RESID_DIR}/version.cc)
target_include_directories(resid PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/resid_config
    ${RESID_DIR})
target_compile_definitions(resid PRIVATE VERSION="1.0" _USE_MATH_DEFINES)
if (MSVC)
    target_compile_options(resid PRIVATE /W0 /O2 /fp:fast)
endif()

# ---------------------------------------------------------------------------
# The plugin: Standalone app + VST3 (+ CLAP below)
# ---------------------------------------------------------------------------
juce_add_plugin(SIDForge
    COMPANY_NAME "SIDForge"
    PRODUCT_NAME "SIDForge"
    PLUGIN_NAME "SIDForge"
    PLUGIN_MANUFACTURER_CODE Sdfg
    PLUGIN_CODE Sid6
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS Standalone VST3)

target_sources(SIDForge PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/SidEngine.cpp
    src/Parameters.cpp
    src/Presets.cpp)

target_compile_definitions(SIDForge PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(SIDForge
    PRIVATE
        resid
        juce::juce_audio_utils
        juce::juce_audio_processors
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

clap_juce_extensions_plugin(TARGET SIDForge
    CLAP_ID "com.sidforge.sidforge"
    CLAP_FEATURES instrument synthesizer "chiptune" mono stereo)

# ---------------------------------------------------------------------------
# Offline render test (renders every preset to WAV, checks levels)
# ---------------------------------------------------------------------------
juce_add_console_app(SIDForgeRender PRODUCT_NAME "SIDForgeRender")
target_sources(SIDForgeRender PRIVATE
    tools/RenderTest.cpp
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/SidEngine.cpp
    src/Parameters.cpp
    src/Presets.cpp)
target_compile_definitions(SIDForgeRender PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(SIDForgeRender PRIVATE
    resid
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_recommended_config_flags)

# Loads the built VST3 binary like a DAW would and checks it makes sound
juce_add_console_app(SIDForgeHostTest PRODUCT_NAME "SIDForgeHostTest")
target_sources(SIDForgeHostTest PRIVATE tools/HostTest.cpp)
target_compile_definitions(SIDForgeHostTest PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1)
target_link_libraries(SIDForgeHostTest PRIVATE
    juce::juce_audio_processors juce::juce_recommended_config_flags)
