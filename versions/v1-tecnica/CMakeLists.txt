# Versión anterior de Toque, como plugin independiente ("Toque Tecnica")
juce_add_plugin(ToqueTecnica
    VERSION 1.0.0
    COMPANY_NAME "ChampinAudio"
    COMPANY_WEBSITE "https://danitejedor.com"
    BUNDLE_ID "com.champinaudio.toquetecnica"
    PLUGIN_MANUFACTURER_CODE Chmp
    PLUGIN_CODE Toq1
    FORMATS ${TOQUE_FORMATS}
    PRODUCT_NAME "Toque Tecnica"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx Dynamics EQ
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(ToqueTecnica PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(ToqueTecnica PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
if(MSVC)
    target_compile_options(ToqueTecnica PRIVATE /utf-8)
endif()
target_link_libraries(ToqueTecnica
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
