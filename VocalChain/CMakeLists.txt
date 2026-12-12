# Vocal Chain: Preamp > EQ > FET > Opto > De-esser > Tape Echo > Plate, in one plugin.
# Built from the repo root CMakeLists (JUCE is fetched there).

juce_add_plugin(VocalChain
    COMPANY_NAME "everycloud"
    BUNDLE_ID "com.everycloud.vocalchain"
    PLUGIN_MANUFACTURER_CODE Evcl
    PLUGIN_CODE Vchn
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Vocal Chain"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Dynamics Reverb)

target_sources(VocalChain PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(VocalChain PRIVATE Source)

target_compile_definitions(VocalChain PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(VocalChain
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Developer tool: renders test audio through the presets and snapshots the editor.
# cmake -B build -DVOCALCHAIN_TOOLS=ON && cmake --build build --target VocalChainTool
option(VOCALCHAIN_TOOLS "Build the Vocal Chain test/render tool" OFF)
if(VOCALCHAIN_TOOLS)
    juce_add_console_app(VocalChainTool PRODUCT_NAME "VocalChainTool")
    target_sources(VocalChainTool PRIVATE
        Tests/Tool.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_include_directories(VocalChainTool PRIVATE Source)
    target_compile_definitions(VocalChainTool PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(VocalChainTool PRIVATE
        juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
