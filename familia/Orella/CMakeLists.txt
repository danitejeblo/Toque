cmake_minimum_required(VERSION 3.22)
project(Orella VERSION 1.1.0)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
if(NOT JUCE_DIR)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../CMakeLists.txt" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../modules/juce_core")
        set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
    endif()
endif()
add_subdirectory(${JUCE_DIR} JUCE)

if(APPLE)
    set(ORELLA_FORMATS AU VST3)
else()
    set(ORELLA_FORMATS VST3)
endif()

juce_add_plugin(Orella
    COMPANY_NAME "ChampinAudio"
    COMPANY_WEBSITE "https://danitejedor.com"
    BUNDLE_ID "com.champinaudio.orella"
    PLUGIN_MANUFACTURER_CODE Chmp
    PLUGIN_CODE Orel
    FORMATS ${ORELLA_FORMATS}
    PRODUCT_NAME "Orella"
    DESCRIPTION "Correccio d'auriculars"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(OrellaData SOURCES
    Resources/DMSerifDisplay-Regular.ttf Resources/DMSerifDisplay-Italic.ttf
    Resources/FiraSans-Regular.ttf Resources/FiraSans-SemiBold.ttf)
juce_generate_juce_header(Orella)
target_sources(Orella PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_features(Orella PRIVATE cxx_std_17)
target_compile_definitions(Orella PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Orella PRIVATE OrellaData juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

if(ORELLA_TESTS)
    juce_add_console_app(OrellaTest PRODUCT_NAME "OrellaTest")
    target_sources(OrellaTest PRIVATE Test/Snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(OrellaTest PRIVATE Source)
    juce_generate_juce_header(OrellaTest)
    target_compile_definitions(OrellaTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Orella" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(OrellaTest PRIVATE OrellaData juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
