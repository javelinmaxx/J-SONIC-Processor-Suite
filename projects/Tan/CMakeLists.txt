cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginVersion.cmake")
project(Tan VERSION ${J_SONIC_VERSION_Tan} LANGUAGES C CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginSetup.cmake")
juce_add_plugin(Tan
    COMPANY_NAME "J-SONIC"
    BUNDLE_ID "audio.jsonic.tan"
    PLUGIN_MANUFACTURER_CODE Chra
    PLUGIN_CODE Tan1
    FORMATS ${plugin_formats}
    PRODUCT_NAME "Tan Transient Shaper"
    DESCRIPTION "Spectral transient shaping"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE NEEDS_WEB_BROWSER FALSE NEEDS_CURL TRUE
    VST3_CATEGORIES Fx Dynamics)
target_sources(Tan PRIVATE Source/PluginProcessor.cpp ../Shared/StagePluginStyle.cpp)
jsonic_configure_plugin(Tan juce::juce_dsp)
option(TAN_BUILD_TESTS "Build Tan tests" ON)
if(TAN_BUILD_TESTS)
    enable_testing()
    add_executable(TanTests Tests/ProcessorTests.cpp)
    target_include_directories(TanTests PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_compile_definitions(TanTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(TanTests PRIVATE Tan)
    target_compile_definitions(TanTests PRIVATE STAGE_PROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME TanProcessor COMMAND TanTests)
    include("${CMAKE_CURRENT_LIST_DIR}/../PluginGpuSmoke.cmake")
    add_plugin_gpu_smoke(Tan)
endif()
