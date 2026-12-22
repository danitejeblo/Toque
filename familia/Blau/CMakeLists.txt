cmake_minimum_required(VERSION 3.22)
project(Blau VERSION 1.0.0)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "")
if(NOT JUCE_DIR)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../CMakeLists.txt" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../modules/juce_core")
        set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
    endif()
endif()
add_subdirectory(${JUCE_DIR} JUCE)

if(APPLE)
    set(BLAU_FORMATS AU VST3)
else()
    set(BLAU_FORMATS VST3)
endif()

juce_add_plugin(Blau
    COMPANY_NAME "ChampinAudio"
    COMPANY_WEBSITE "https://danitejedor.com"
    BUNDLE_ID "com.champinaudio.blau"
    PLUGIN_MANUFACTURER_CODE Chmp
    PLUGIN_CODE Blau
    FORMATS ${BLAU_FORMATS}
    PRODUCT_NAME "Blau"
    DESCRIPTION "Guitarra jazz"
    VST3_CATEGORIES Fx Distortion
    AU_MAIN_TYPE kAudioUnitType_Effect
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(BlauData SOURCES
    Resources/DMSerifDisplay-Regular.ttf Resources/FiraSans-Regular.ttf Resources/FiraSans-SemiBold.ttf)
juce_generate_juce_header(Blau)
target_sources(Blau PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_features(Blau PRIVATE cxx_std_17)
target_compile_definitions(Blau PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Blau PRIVATE BlauData juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# Proves: el DSP sol (sense JUCE) i el plugin sencer dins d'una aplicació de consola
if(BLAU_TESTS)
    add_executable(BlauDspTest Test/DspTest.cpp)
    target_include_directories(BlauDspTest PRIVATE Source)
    target_compile_definitions(BlauDspTest PRIVATE BLAU_NO_JUCE=1)
    target_compile_features(BlauDspTest PRIVATE cxx_std_17)

    juce_add_console_app(BlauTest PRODUCT_NAME "BlauTest")
    target_sources(BlauTest PRIVATE Test/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(BlauTest PRIVATE Source)
    juce_generate_juce_header(BlauTest)
    target_compile_definitions(BlauTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Blau" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(BlauTest PRIVATE BlauData juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
