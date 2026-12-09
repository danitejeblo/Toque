cmake_minimum_required(VERSION 3.22)
project(Traca VERSION 0.1.0)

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
    set(TRACA_FORMATS AU VST3)
else()
    set(TRACA_FORMATS VST3)
endif()

juce_add_plugin(Traca
    COMPANY_NAME "ChampinAudio"
    COMPANY_WEBSITE "https://danitejedor.com"
    BUNDLE_ID "com.champinaudio.traca"
    PLUGIN_MANUFACTURER_CODE Chmp
    PLUGIN_CODE Trca
    FORMATS ${TRACA_FORMATS}
    PRODUCT_NAME "Traca"
    DESCRIPTION "Sinte de frases"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD FALSE)

set(TRACA_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_sources(Traca PRIVATE ${TRACA_SOURCES})

set(TRACA_DEFS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_compile_definitions(Traca PUBLIC ${TRACA_DEFS})

if(MSVC)
    target_compile_options(Traca PRIVATE /utf-8)
endif()

target_link_libraries(Traca
    PRIVATE
        juce::juce_audio_processors
        juce::juce_audio_basics
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Prueba sin interfaz: renderiza frases a WAV (sólo para desarrollo)
option(TRACA_TESTS "Compilar prueba de render" OFF)
if(TRACA_TESTS)
    juce_add_console_app(TracaTest PRODUCT_NAME "TracaTest")
    target_sources(TracaTest PRIVATE tests/RenderTest.cpp ${TRACA_SOURCES})
    target_compile_definitions(TracaTest PRIVATE ${TRACA_DEFS} JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(TracaTest PRIVATE
        juce::juce_audio_processors juce::juce_audio_basics juce::juce_audio_formats juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_recommended_config_flags)
endif()
