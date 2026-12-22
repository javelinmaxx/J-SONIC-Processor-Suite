cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginVersion.cmake")
project(XuanPhase VERSION ${J_SONIC_VERSION_XuanPhase} LANGUAGES C CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginSetup.cmake")
juce_add_plugin(XuanPhase
    COMPANY_NAME "J-SONIC"
    BUNDLE_ID "audio.jsonic.xuanphase"
    PLUGIN_MANUFACTURER_CODE Chra
    PLUGIN_CODE XnP1
    FORMATS ${plugin_formats}
    PRODUCT_NAME "Xuan Phase"
    DESCRIPTION "Spectral transient phase rotator"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE NEEDS_WEB_BROWSER FALSE NEEDS_CURL TRUE
    VST3_CATEGORIES Fx Tools)
target_sources(XuanPhase PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp ../Shared/DSP/PhaseEngine.cpp Source/PhaseMeter.cpp ../Shared/StagePluginStyle.cpp)
jsonic_configure_plugin(XuanPhase juce::juce_dsp)
option(XUAN_PHASE_BUILD_TESTS "Build Xuan Phase tests" ON)
if(XUAN_PHASE_BUILD_TESTS)
    enable_testing()
    add_executable(XuanPhaseTests Tests/ProcessorTests.cpp)
    target_include_directories(XuanPhaseTests PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_compile_definitions(XuanPhaseTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(XuanPhaseTests PRIVATE XuanPhase)
    target_compile_definitions(XuanPhaseTests PRIVATE STAGE_PROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME XuanPhaseProcessor COMMAND XuanPhaseTests)
    include("${CMAKE_CURRENT_LIST_DIR}/../PluginGpuSmoke.cmake")
    add_plugin_gpu_smoke(XuanPhase)
endif()
