cmake_minimum_required(VERSION 3.22)
project(Mascleta VERSION 1.0.0)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
endif()

# JUCE: la carpeta de dalt (~/JUCE) si és JUCE, -DJUCE_DIR=..., o descàrrega
if(NOT JUCE_DIR)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../modules/juce_core" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../CMakeLists.txt")
        set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
    endif()
endif()
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.6 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(MASCLETA_FORMATS AU VST3)
else()
    set(MASCLETA_FORMATS VST3)
endif()

juce_add_plugin(Mascleta
    COMPANY_NAME "ChampinAudio"
    COMPANY_WEBSITE "https://danitejedor.com"
    BUNDLE_ID "com.champinaudio.mascleta"
    PLUGIN_MANUFACTURER_CODE Chmp
    PLUGIN_CODE Masc
    FORMATS ${MASCLETA_FORMATS}
    PRODUCT_NAME "Mascleta"
    DESCRIPTION "Efectes al tempo"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Delay
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(Mascleta)
juce_add_binary_data(MascletaData SOURCES
    Resources/DMSerifDisplay-Regular.ttf
    Resources/FiraSans-Regular.ttf
    Resources/FiraSans-SemiBold.ttf)

target_sources(Mascleta PRIVATE Source/PluginProcessor.cpp)
target_compile_features(Mascleta PRIVATE cxx_std_17)
target_compile_definitions(Mascleta PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Mascleta
    PRIVATE juce::juce_audio_utils juce::juce_dsp MascletaData
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
