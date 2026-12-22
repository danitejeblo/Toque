cmake_minimum_required(VERSION 3.22)
project(Traca VERSION 2.0.0)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
endif()

# JUCE: usa ~/JUCE/JUCE si existeix, si no el descarrega
if(NOT JUCE_DIR)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../modules/juce_core" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../CMakeLists.txt")
        set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
    elseif(EXISTS "$ENV{HOME}/JUCE/JUCE/CMakeLists.txt")
        set(JUCE_DIR "$ENV{HOME}/JUCE/JUCE")
    elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE/CMakeLists.txt")
        set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE")
    endif()
endif()
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG master GIT_SHALLOW TRUE)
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
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(Traca)
juce_add_binary_data(TracaData SOURCES
    Resources/DMSerifDisplay-Regular.ttf
    Resources/FiraSans-Regular.ttf
    Resources/FiraSans-SemiBold.ttf)

target_sources(Traca PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_features(Traca PRIVATE cxx_std_17)
target_compile_definitions(Traca PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Traca
    PRIVATE juce::juce_audio_utils juce::juce_dsp TracaData
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(TRACA_TESTS)
    juce_add_console_app(TracaTest PRODUCT_NAME "TracaTest")
    target_sources(TracaTest PRIVATE Test/TestMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(TracaTest PRIVATE Source)
    juce_generate_juce_header(TracaTest)
    target_compile_definitions(TracaTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Traca" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(TracaTest PRIVATE TracaData juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
