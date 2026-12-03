cmake_minimum_required(VERSION 3.22)
project(Veu VERSION 1.0.0)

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
    set(VEU_FORMATS VST3 AU)
else()
    set(VEU_FORMATS VST3)
endif()

juce_add_plugin(Veu
    COMPANY_NAME "ChampinAudio"
    COMPANY_WEBSITE "https://danitejedor.com"
    BUNDLE_ID "com.champinaudio.veu"
    PLUGIN_MANUFACTURER_CODE Chmp
    PLUGIN_CODE VeuC
    FORMATS ${VEU_FORMATS}
    PRODUCT_NAME "Veu"
    DESCRIPTION "Cadena de voz completa"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx Dynamics EQ Reverb
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Veu PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Veu PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if(MSVC)
    target_compile_options(Veu PRIVATE /utf-8)
endif()

target_link_libraries(Veu
    PRIVATE
        juce::juce_audio_processors
        juce::juce_audio_basics
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Banco de pruebas offline (sólo para desarrollo)
option(VEU_TESTS "Compilar pruebas offline" OFF)
if(VEU_TESTS)
    juce_add_console_app(VeuTest PRODUCT_NAME "VeuTest")
    target_sources(VeuTest PRIVATE tests/VeuTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(VeuTest PRIVATE Source)
    target_compile_definitions(VeuTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Veu")
    target_link_libraries(VeuTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_audio_utils
        PUBLIC juce::juce_recommended_config_flags)
endif()
if(VEU_TESTS)
    juce_add_console_app(VeuDbg PRODUCT_NAME "VeuDbg")
    target_sources(VeuDbg PRIVATE tests/Dbg.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(VeuDbg PRIVATE Source)
    target_compile_definitions(VeuDbg PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(VeuDbg PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
endif()
if(VEU_TESTS)
    juce_add_gui_app(VeuShot PRODUCT_NAME "VeuShot")
    target_sources(VeuShot PRIVATE tests/Shot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(VeuShot PRIVATE Source)
    target_compile_definitions(VeuShot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(VeuShot PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
endif()
