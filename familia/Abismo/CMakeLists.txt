cmake_minimum_required(VERSION 3.22)

project(Abismo VERSION 1.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# Si ya tienes JUCE descargado:  cmake -B build -G Xcode -DJUCE_PATH=/ruta/a/JUCE
set(JUCE_PATH "" CACHE PATH "Ruta local a JUCE (opcional)")

if(JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

if(NOT DEFINED ABISMO_FORMATS)
    set(ABISMO_FORMATS AU VST3 Standalone)
endif()

juce_add_plugin(Abismo
    COMPANY_NAME             "ChampinAudio"
    BUNDLE_ID                com.danitejedor.abismo
    PLUGIN_MANUFACTURER_CODE Dtej
    PLUGIN_CODE              Absm
    FORMATS                  ${ABISMO_FORMATS}
    PRODUCT_NAME             "Abisme"   # es deia Abismo fins a la 1.0; els codis no canvien
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE             kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD  TRUE)
juce_generate_juce_header(Abismo)

target_sources(Abismo PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Abismo PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Abismo
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
