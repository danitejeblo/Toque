cmake_minimum_required(VERSION 3.22)
project(Bacalla VERSION 1.0.0)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
if(NOT JUCE_DIR)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../CMakeLists.txt" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../modules/juce_core")
        set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
    endif()
endif()
add_subdirectory(${JUCE_DIR} JUCE)

if(APPLE)
    set(BACALLA_FORMATS AU VST3)
else()
    set(BACALLA_FORMATS VST3)
endif()

if(NOT BACALLA_TESTS_ONLY)
juce_add_plugin(Bacalla
    COMPANY_NAME "ChampinAudio"
    COMPANY_WEBSITE "https://danitejedor.com"
    BUNDLE_ID "com.champinaudio.bacalla"
    PLUGIN_MANUFACTURER_CODE Chmp
    PLUGIN_CODE Bacl
    FORMATS ${BACALLA_FORMATS}
    PRODUCT_NAME "Bacalla"
    PLUGIN_NAME "Bacallà"
    DESCRIPTION "Sinte de la Ruta del Bakalao"
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(BacallaData SOURCES
    Resources/DMSerifDisplay-Regular.ttf Resources/DMSerifDisplay-Italic.ttf
    Resources/FiraSans-Regular.ttf Resources/FiraSans-SemiBold.ttf)
juce_generate_juce_header(Bacalla)
target_sources(Bacalla PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_features(Bacalla PRIVATE cxx_std_17)
target_compile_definitions(Bacalla PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Bacalla PRIVATE BacallaData juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
else()
juce_add_binary_data(BacallaData SOURCES
    Resources/DMSerifDisplay-Regular.ttf Resources/DMSerifDisplay-Italic.ttf
    Resources/FiraSans-Regular.ttf Resources/FiraSans-SemiBold.ttf)
endif()

if(BACALLA_TESTS)
    juce_add_console_app(BacallaTest PRODUCT_NAME "BacallaTest")
    target_sources(BacallaTest PRIVATE Test/Snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(BacallaTest PRIVATE Source)
    juce_generate_juce_header(BacallaTest)
    target_compile_features(BacallaTest PRIVATE cxx_std_17)
    target_compile_definitions(BacallaTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Bacalla" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(BacallaTest PRIVATE BacallaData juce::juce_audio_processors juce::juce_gui_basics juce::juce_dsp juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()
