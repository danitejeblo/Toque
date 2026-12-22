cmake_minimum_required(VERSION 3.22)
project(Toque VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: usa -DJUCE_DIR=/ruta/a/JUCE si ya lo tienes; si no, se descarga solo.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(TOQUE_FORMATS VST3 AU)
else()
    set(TOQUE_FORMATS VST3)
endif()

juce_add_plugin(Toque
    COMPANY_NAME "ChampinAudio"
    COMPANY_WEBSITE "https://danitejedor.com"
    BUNDLE_ID "com.champinaudio.toque"
    PLUGIN_MANUFACTURER_CODE Chmp
    PLUGIN_CODE Toqu
    FORMATS ${TOQUE_FORMATS}
    PRODUCT_NAME "Toque"
    DESCRIPTION "Canal flamenco para guitarra"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx Dynamics Reverb
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_generate_juce_header(Toque)

target_sources(Toque PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Toque PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if(MSVC)
    target_compile_options(Toque PRIVATE /utf-8)
endif()

target_link_libraries(Toque
    PRIVATE
        juce::juce_audio_processors
        juce::juce_audio_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Versiones anteriores (para comparar)
if(NOT TOQUE_TESTS AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/versions/v1-tecnica)
    add_subdirectory(versions/v1-tecnica)
    add_subdirectory(versions/v1.1-rueda)
endif()

if(TOQUE_TESTS)
    juce_add_console_app(ToqueTest PRODUCT_NAME "ToqueTest")
    target_sources(ToqueTest PRIVATE Test/Snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(ToqueTest PRIVATE Source)
    juce_generate_juce_header(ToqueTest)
    target_compile_definitions(ToqueTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Toque" JucePlugin_VersionString="2.0.0" JucePlugin_Manufacturer="ChampinAudio")
    target_link_libraries(ToqueTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
