cmake_minimum_required(VERSION 3.22)
project(whiskerwave VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.16-security GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)
FetchContent_Declare(cat_ui GIT_REPOSITORY https://github.com/SpeakingColors/cat-ui GIT_TAG db24eb3bc01fc5bd084f98a309008e0fb469088a)
FetchContent_MakeAvailable(cat_ui)

juce_add_plugin(Whiskerwave
    COMPANY_NAME "Studio 87"
    PLUGIN_MANUFACTURER_CODE Spco
    PLUGIN_CODE Whwv
    FORMATS VST3 Standalone
    PRODUCT_NAME "WhiskerWave"
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT TRUE)

# the 41 wavetables (data/ww_tables.bin, made by tools/export_tables.js) are compiled into the plugin
juce_add_binary_data(WhiskerBinary NAMESPACE WhiskerBinary HEADER_NAME WhiskerBinary.h SOURCES data/ww_tables.bin data/ww-samples.bin data/presets.json data/fxui.json data/demos.json data/rolllib.json data/uiextra.json data/logo.svg
    data/fonts/barlow_condensed_400.ttf data/fonts/barlow_condensed_600.ttf data/fonts/barlow_condensed_700.ttf data/fonts/jetbrains_mono_400.ttf data/fonts/jetbrains_mono_600.ttf)
set_target_properties(WhiskerBinary PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(Whiskerwave PRIVATE src/PluginProcessor.cpp src/PluginEditor.cpp src/melody_gen.cpp)
target_include_directories(Whiskerwave PRIVATE src)
target_compile_definitions(Whiskerwave PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_USE_MP3AUDIOFORMAT=1)
target_link_libraries(Whiskerwave PRIVATE WhiskerBinary cat_ui juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
