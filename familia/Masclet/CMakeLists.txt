cmake_minimum_required(VERSION 3.22)
project(Masclet VERSION 0.5.2)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "")
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
endif()

# JUCE: la carpeta de dalt (~/JUCE) si és JUCE, o -DJUCE_DIR=...
if(NOT JUCE_DIR)
    set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
endif()
add_subdirectory(${JUCE_DIR} JUCE)

if(APPLE)
    set(MASCLET_FORMATS AU VST3)
else()
    set(MASCLET_FORMATS VST3)
endif()

# Codi Mclt: «Masc» ja és de Mascletà
juce_add_plugin(Masclet
    COMPANY_NAME "ChampinAudio"
    COMPANY_WEBSITE "https://danitejedor.com"
    BUNDLE_ID "com.champinaudio.masclet"
    PLUGIN_MANUFACTURER_CODE Chmp
    PLUGIN_CODE Mclt
    FORMATS ${MASCLET_FORMATS}
    PRODUCT_NAME "Masclet"
    DESCRIPTION "Bateria electronica"
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Drum
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_generate_juce_header(Masclet)
target_sources(Masclet PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_features(Masclet PRIVATE cxx_std_17)
target_compile_definitions(Masclet PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Masclet PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

if(MASCLET_TESTS)
    juce_add_console_app(MascletTest PRODUCT_NAME "MascletTest")
    target_sources(MascletTest PRIVATE Test/TestMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    juce_generate_juce_header(MascletTest)
    target_compile_features(MascletTest PRIVATE cxx_std_17)
    target_compile_definitions(MascletTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Masclet" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(MascletTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
