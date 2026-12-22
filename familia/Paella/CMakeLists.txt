cmake_minimum_required(VERSION 3.22)
project(Paella VERSION 1.0.1)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "")
if(NOT JUCE_DIR)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../CMakeLists.txt" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../modules/juce_core")
        set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
    endif()
endif()
add_subdirectory(${JUCE_DIR} JUCE)

if(APPLE)
    set(PAELLA_FORMATS AU VST3)
else()
    set(PAELLA_FORMATS VST3)
endif()

juce_add_plugin(Paella
    COMPANY_NAME "ChampinAudio"
    COMPANY_WEBSITE "https://danitejedor.com"
    BUNDLE_ID "com.champinaudio.paella"
    PLUGIN_MANUFACTURER_CODE Chmp
    PLUGIN_CODE Pael
    FORMATS ${PAELLA_FORMATS}
    PRODUCT_NAME "Paella"
    DESCRIPTION "El master final"
    VST3_CATEGORIES Fx Mastering Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(PaellaData SOURCES
    Resources/DMSerifDisplay-Regular.ttf Resources/DMSerifDisplay-Italic.ttf
    Resources/FiraSans-Regular.ttf Resources/FiraSans-SemiBold.ttf)
juce_generate_juce_header(Paella)
target_sources(Paella PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_features(Paella PRIVATE cxx_std_17)
target_compile_definitions(Paella PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Paella PRIVATE PaellaData juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# Proves: el DSP sol (sense JUCE) i el plugin sencer dins d'una aplicació de consola
if(PAELLA_TESTS)
    add_executable(PaellaDspTest Test/DspTest.cpp)
    target_include_directories(PaellaDspTest PRIVATE Source)
    target_compile_features(PaellaDspTest PRIVATE cxx_std_17)

    juce_add_console_app(PaellaTest PRODUCT_NAME "PaellaTest")
    target_sources(PaellaTest PRIVATE Test/Snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(PaellaTest PRIVATE Source)
    juce_generate_juce_header(PaellaTest)
    target_compile_definitions(PaellaTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Paella" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(PaellaTest PRIVATE PaellaData juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
