cmake_minimum_required(VERSION 3.15)
project(PotemkinOkrainHaasV3 VERSION 3.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 7.0.12
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(PotemkinOkrainHaasV3
    COMPANY_NAME "PotemkinOkrainAudio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE PtOk
    PLUGIN_CODE PkH3
    FORMATS VST3
    PRODUCT_NAME "Potemkin Okrain Haas v3"
)

target_sources(PotemkinOkrainHaasV3 PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp
)

target_compile_definitions(PotemkinOkrainHaasV3 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(PotemkinOkrainHaasV3 PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
)
