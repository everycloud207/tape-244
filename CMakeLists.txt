cmake_minimum_required(VERSION 3.22)

# Build a universal (Apple Silicon + Intel) binary on macOS
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

project(Cassette4 VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.9
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Cassette4
    COMPANY_NAME "everycloud"
    BUNDLE_ID "com.everycloud.cassette4"
    PLUGIN_MANUFACTURER_CODE Evcl
    PLUGIN_CODE Cs4t
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Cassette 4"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Distortion)

target_sources(Cassette4 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Cassette4 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Cassette4
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Vocal Chain: channel-strip vocal plugin (see VocalChain/)
# ---------------------------------------------------------------------------
add_subdirectory(VocalChain)

# Jones Universe Echo: tape echo + spring reverb plugin (see UniverseEcho/)
add_subdirectory(UniverseEcho)

# ---------------------------------------------------------------------------
# Cassette 4 Studio: standalone 4-track cassette recorder app
# ---------------------------------------------------------------------------
juce_add_gui_app(Cassette4Studio
    PRODUCT_NAME "Cassette 4 Studio"
    COMPANY_NAME "everycloud"
    BUNDLE_ID "com.everycloud.cassette4studio"
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Cassette 4 Studio records from your audio interface inputs.")

target_sources(Cassette4Studio PRIVATE
    App/Main.cpp
    App/MainComponent.cpp
    App/Widgets.cpp
    App/Engine.cpp)

target_compile_definitions(Cassette4Studio PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Cassette4Studio,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:Cassette4Studio,JUCE_VERSION>")

target_link_libraries(Cassette4Studio
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
