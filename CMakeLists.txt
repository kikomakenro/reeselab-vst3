cmake_minimum_required(VERSION 3.22)
project(ReeseLab VERSION 2.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

if(APPLE)
    set(REESELAB_FORMATS VST3 AU)
else()
    set(REESELAB_FORMATS VST3)
endif()

juce_add_plugin(ReeseLab
    COMPANY_NAME "Kiko Makenro"
    BUNDLE_ID "com.kikomakenro.reeselab"
    PLUGIN_MANUFACTURER_CODE Kmkr
    PLUGIN_CODE Rsl2
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS ${REESELAB_FORMATS}
    PRODUCT_NAME "ReeseLab"
)

target_sources(ReeseLab
    PRIVATE
        Source/ReeseDSP.h
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
)

target_compile_definitions(ReeseLab
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_compile_options(ReeseLab
    PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/utf-8>
)

target_link_libraries(ReeseLab
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
