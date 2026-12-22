cmake_minimum_required(VERSION 3.22)
project(Veu VERSION 2.0.0)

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
    set(VEU_FORMATS AU VST3)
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
    DESCRIPTION "Cadena de veu completa"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Dynamics
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(Veu)
juce_add_binary_data(VeuData SOURCES
    Resources/DMSerifDisplay-Regular.ttf
    Resources/FiraSans-Regular.ttf
    Resources/FiraSans-SemiBold.ttf)

target_sources(Veu PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_features(Veu PRIVATE cxx_std_17)
target_compile_definitions(Veu PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Veu
    PRIVATE juce::juce_audio_utils juce::juce_dsp VeuData
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(VEU_TESTS)
    juce_add_console_app(VeuTest PRODUCT_NAME "VeuTest")
    target_sources(VeuTest PRIVATE Test/Snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(VeuTest PRIVATE Source)
    juce_generate_juce_header(VeuTest)
    target_compile_definitions(VeuTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Veu" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(VeuTest PRIVATE VeuData juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
