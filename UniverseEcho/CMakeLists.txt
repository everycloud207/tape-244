# Jones Universe Echo: three-head tape echo + spring reverb, modelled on the classic 1974 unit.
# Built from the repo root CMakeLists (JUCE is fetched there).

juce_add_plugin(UniverseEcho
    COMPANY_NAME "everycloud"
    BUNDLE_ID "com.everycloud.universeecho"
    PLUGIN_MANUFACTURER_CODE Evcl
    PLUGIN_CODE Jue2
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Jones Universe Echo"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Delay Reverb)

target_sources(UniverseEcho PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)
target_include_directories(UniverseEcho PRIVATE Source)
target_compile_definitions(UniverseEcho PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(UniverseEcho
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Developer tool (renders presets, draws the UI): -DUNIVERSEECHO_TOOLS=ON
option(UNIVERSEECHO_TOOLS "Build the Universe Echo test/render tool" OFF)
if(UNIVERSEECHO_TOOLS)
    juce_add_console_app(UniverseEchoTool PRODUCT_NAME "UniverseEchoTool")
    target_sources(UniverseEchoTool PRIVATE Tests/Tool.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(UniverseEchoTool PRIVATE Source)
    target_compile_definitions(UniverseEchoTool PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(UniverseEchoTool PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
