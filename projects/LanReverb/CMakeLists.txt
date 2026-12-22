cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginVersion.cmake")
project(LanReverb VERSION ${J_SONIC_VERSION_LanReverb} LANGUAGES C CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginSetup.cmake")
juce_add_plugin(LanReverb
    COMPANY_NAME "J-SONIC"
    BUNDLE_ID "audio.jsonic.lanreverb"
    PLUGIN_MANUFACTURER_CODE Chra
    PLUGIN_CODE LnR1
    FORMATS ${plugin_formats}
    PRODUCT_NAME "Lan Reverb"
    DESCRIPTION "Adaptive stereo reverb and delay with resonance control"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE NEEDS_WEB_BROWSER FALSE NEEDS_CURL TRUE
    VST3_CATEGORIES Fx Reverb Delay)
target_sources(LanReverb PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp ../Shared/DSP/ReverbEngine.cpp ../Shared/StagePluginStyle.cpp)
jsonic_configure_plugin(LanReverb juce::juce_dsp)
option(LAN_REVERB_BUILD_TESTS "Build Lan Reverb tests" ON)
if(LAN_REVERB_BUILD_TESTS)
    enable_testing()
    add_executable(LanReverbTests Tests/ProcessorTests.cpp)
    target_include_directories(LanReverbTests PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_compile_definitions(LanReverbTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(LanReverbTests PRIVATE LanReverb)
    target_compile_definitions(LanReverbTests PRIVATE STAGE_PROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME LanReverbProcessor COMMAND LanReverbTests)
    include("${CMAKE_CURRENT_LIST_DIR}/../PluginGpuSmoke.cmake")
    add_plugin_gpu_smoke(LanReverb)
endif()
