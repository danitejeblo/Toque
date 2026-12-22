cmake_minimum_required(VERSION 3.22)

# Mac: binario universal (Apple Silicon + Intel). Debe ir ANTES de project()
if(APPLE)
  if(NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
  endif()
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
endif()

project(MasterCheck VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: usa una copia local si existe (../JUCE o -DJUCE_DIR=...), si no la descarga
if(NOT JUCE_DIR AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE/CMakeLists.txt")
  set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE")
endif()
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
  set(MC_FORMATS AU VST3 Standalone)
else()
  set(MC_FORMATS VST3 Standalone)
endif()

juce_add_plugin(MasterCheck
  COMPANY_NAME "ChampinAudio"
  BUNDLE_ID "com.danitejedor.mastercheck"
  PLUGIN_MANUFACTURER_CODE Dtej
  PLUGIN_CODE Mchk
  FORMATS ${MC_FORMATS}
  PRODUCT_NAME "Master Check"
  DESCRIPTION "Analizador de master: LUFS, true peak, balance tonal, mono"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  AU_MAIN_TYPE kAudioUnitType_Effect
  VST3_CATEGORIES Analyzer
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(MasterCheck)
target_sources(MasterCheck PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(MasterCheck PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(MasterCheck PRIVATE
  juce::juce_audio_utils juce::juce_audio_formats juce::juce_gui_extra
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# Herramienta de pruebas: render de la interfaz a PNG (solo Linux, para desarrollo)
option(MC_BUILD_SNAPSHOT "Build snapshot test tool" OFF)
if(MC_BUILD_SNAPSHOT)
  juce_add_console_app(McSnapshot PRODUCT_NAME "McSnapshot")
  juce_generate_juce_header(McSnapshot)
  target_sources(McSnapshot PRIVATE tests/snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(McSnapshot PRIVATE Source)
  target_compile_definitions(McSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(McSnapshot PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_gui_extra juce::juce_recommended_config_flags)
endif()
