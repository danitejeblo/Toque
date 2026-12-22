cmake_minimum_required(VERSION 3.22)
project(Volta VERSION 1.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()

# JUCE: carpeta local ./JUCE, -DJUCE_DIR=..., o descàrrega automàtica
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(VOLTA_FORMATS VST3 Standalone)
if(APPLE)
    set(VOLTA_FORMATS AU VST3 Standalone)
endif()

juce_add_plugin(Volta
    COMPANY_NAME "ChampinAudio"
    BUNDLE_ID "cat.danitejedor.volta"
    PLUGIN_MANUFACTURER_CODE Dtej
    PLUGIN_CODE Volt
    FORMATS ${VOLTA_FORMATS}
    PRODUCT_NAME "Volta"
    DESCRIPTION "Cambres d'eco dels Paisos Catalans"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Reverb
    COPY_PLUGIN_AFTER_BUILD ${APPLE})

juce_generate_juce_header(Volta)

juce_add_binary_data(VoltaData SOURCES
    Resources/DMSerifDisplay-Regular.ttf
    Resources/DMSerifDisplay-Italic.ttf
    Resources/FiraSans-Regular.ttf
    Resources/FiraSans-SemiBold.ttf)

set(VOLTA_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_sources(Volta PRIVATE ${VOLTA_SOURCES})

set(VOLTA_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_compile_definitions(Volta PUBLIC ${VOLTA_DEFS})
if(MSVC)
    target_compile_options(Volta PRIVATE /utf-8)
endif()

target_link_libraries(Volta PRIVATE
    VoltaData juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ── proves fora de línia (no s'instal·len)
option(VOLTA_TESTS "Compila les proves" OFF)
if(VOLTA_TESTS)
    juce_add_console_app(VoltaTest PRODUCT_NAME "VoltaTest")
    juce_generate_juce_header(VoltaTest)
    target_sources(VoltaTest PRIVATE Tests/TestMain.cpp ${VOLTA_SOURCES})
    target_compile_definitions(VoltaTest PRIVATE ${VOLTA_DEFS} JucePlugin_Name="Volta" JucePlugin_IsSynth=0
        JucePlugin_WantsMidiInput=0 JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0)
    target_link_libraries(VoltaTest PRIVATE VoltaData juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
