cmake_minimum_required(VERSION 3.22)
project(GhostMix VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE é baixado automaticamente na primeira configuração (precisa de internet
# só no build; o plugin pronto não precisa de nada).
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(GhostMix
    COMPANY_NAME "Ghost User Wav"
    PLUGIN_MANUFACTURER_CODE Ghst
    PLUGIN_CODE Ghmx
    FORMATS VST3
    PRODUCT_NAME "Ghost Mix"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(GhostMix PRIVATE
    Source/PluginProcessor.cpp)

target_include_directories(GhostMix PRIVATE Source)

target_compile_definitions(GhostMix PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(GhostMix PRIVATE
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
