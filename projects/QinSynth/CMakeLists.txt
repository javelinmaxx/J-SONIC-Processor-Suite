cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginVersion.cmake")
project(QinSynth VERSION ${J_SONIC_VERSION_QinSynth} LANGUAGES C CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginSetup.cmake")
juce_add_plugin(QinSynth
    COMPANY_NAME "J-SONIC"
    BUNDLE_ID "audio.jsonic.qinsynth"
    PLUGIN_MANUFACTURER_CODE Chra
    PLUGIN_CODE QnS1
    FORMATS ${plugin_formats}
    PRODUCT_NAME "Qin Synth"
    DESCRIPTION "Adjustable-polyphony virtual-analog instrument with Zao drive and MIDI-steered Lan delay-reverb"
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE NEEDS_WEB_BROWSER FALSE NEEDS_CURL TRUE
    VST3_CATEGORIES Instrument Synth)
target_sources(QinSynth PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/PresetManager.cpp
    ../Shared/DSP/ReverbEngine.cpp ../Shared/StagePluginStyle.cpp)
jsonic_configure_plugin(QinSynth juce::juce_dsp)
option(QIN_SYNTH_BUILD_TESTS "Build Qin Synth tests" ON)
if(QIN_SYNTH_BUILD_TESTS)
    enable_testing()
    add_executable(QinSynthTests Tests/ProcessorTests.cpp)
    target_include_directories(QinSynthTests PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_compile_definitions(QinSynthTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(QinSynthTests PRIVATE QinSynth)
    add_test(NAME QinSynthProcessor COMMAND QinSynthTests)
    add_executable(QinSynthPerformanceBench Tests/PerformanceBench.cpp)
    target_include_directories(QinSynthPerformanceBench PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_compile_definitions(QinSynthPerformanceBench PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(QinSynthPerformanceBench PRIVATE QinSynth)
endif()
