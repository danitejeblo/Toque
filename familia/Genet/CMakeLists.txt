cmake_minimum_required(VERSION 3.22)
project(Genet VERSION 1.2.0)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")

if(NOT JUCE_DIR)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../CMakeLists.txt" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../modules/juce_core")
        set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
    endif()
endif()
add_subdirectory(${JUCE_DIR} JUCE)

if(APPLE)
    set(GENET_FORMATS AU VST3)
else()
    set(GENET_FORMATS VST3)
endif()

juce_add_plugin(Genet
    COMPANY_NAME "ChampinAudio"
    COMPANY_WEBSITE "https://danitejedor.com"
    BUNDLE_ID "com.champinaudio.genet"
    PLUGIN_MANUFACTURER_CODE Chmp
    PLUGIN_CODE Gnet
    FORMATS ${GENET_FORMATS}
    PRODUCT_NAME "Genet"
    DESCRIPTION "Rider de veu"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Dynamics
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(Genet)
juce_add_binary_data(GenetData SOURCES Resources/DMSerifDisplay-Regular.ttf Resources/FiraSans-Regular.ttf Resources/FiraSans-SemiBold.ttf)
target_sources(Genet PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_features(Genet PRIVATE cxx_std_17)
target_compile_definitions(Genet PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Genet
    PRIVATE juce::juce_audio_utils juce::juce_dsp GenetData
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(GENET_TESTS)
    juce_add_console_app(GenetTest PRODUCT_NAME "GenetTest")
    target_sources(GenetTest PRIVATE Test/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(GenetTest PRIVATE Source)
    juce_generate_juce_header(GenetTest)
    target_compile_definitions(GenetTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Genet" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(GenetTest PRIVATE GenetData juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
