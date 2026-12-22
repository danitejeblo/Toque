cmake_minimum_required(VERSION 3.22)
project(Fusta VERSION 3.0.0)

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
    set(FUSTA_FORMATS AU VST3)
else()
    set(FUSTA_FORMATS VST3)
endif()

juce_add_plugin(Fusta
    COMPANY_NAME "ChampinAudio"
    COMPANY_WEBSITE "https://danitejedor.com"
    BUNDLE_ID "com.champinaudio.fusta"
    PLUGIN_MANUFACTURER_CODE Chmp
    PLUGIN_CODE Fsta
    FORMATS ${FUSTA_FORMATS}
    PRODUCT_NAME "Fusta"
    DESCRIPTION "Rescat de guitarres acustiques"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Restoration
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(Fusta)

juce_add_binary_data(FustaData SOURCES
    Resources/YoungSerif-Regular.ttf
    Resources/FiraSans-Regular.ttf
    Resources/FiraSans-SemiBold.ttf)

target_sources(Fusta PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_features(Fusta PRIVATE cxx_std_17)
target_compile_definitions(Fusta PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Fusta
    PRIVATE juce::juce_audio_utils juce::juce_dsp FustaData
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(FUSTA_TESTS)
    juce_add_console_app(FustaTest PRODUCT_NAME "FustaTest")
    target_sources(FustaTest PRIVATE Test/Snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(FustaTest PRIVATE Source)
    juce_generate_juce_header(FustaTest)
    target_compile_definitions(FustaTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Fusta" JucePlugin_VersionString="3.0.0" JucePlugin_Manufacturer="ChampinAudio" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(FustaTest PRIVATE FustaData juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()
