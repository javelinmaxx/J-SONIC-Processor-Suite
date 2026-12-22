cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginVersion.cmake")
project(ZaoDrive VERSION ${J_SONIC_VERSION_ZaoDrive} LANGUAGES C CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginSetup.cmake")
juce_add_plugin(ZaoDrive
    COMPANY_NAME "J-SONIC"
    BUNDLE_ID "audio.jsonic.zaodrive"
    PLUGIN_MANUFACTURER_CODE Chra
    PLUGIN_CODE ZaD1
    FORMATS ${plugin_formats}
    PRODUCT_NAME "Zao Drive"
    DESCRIPTION "Common-emitter and op-amp feedback circuit overdrive"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE NEEDS_WEB_BROWSER FALSE NEEDS_CURL TRUE
    VST3_CATEGORIES Fx Distortion)
target_sources(ZaoDrive PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/SmartHarmonics.cpp Source/PreviewRenderer.cpp)
jsonic_configure_plugin(ZaoDrive juce::juce_dsp)
option(ZAO_DRIVE_BUILD_TESTS "Build Zao Drive tests" ON)
if(ZAO_DRIVE_BUILD_TESTS)
    enable_testing()
    add_executable(ZaoDriveTests Tests/ProcessorTests.cpp)
    target_include_directories(ZaoDriveTests PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_compile_definitions(ZaoDriveTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(ZaoDriveTests PRIVATE ZaoDrive)
    add_test(NAME ZaoDriveProcessor COMMAND ZaoDriveTests)
    add_executable(ZaoDrivePerformanceBench Tests/PerformanceBench.cpp)
    target_include_directories(ZaoDrivePerformanceBench PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_compile_definitions(ZaoDrivePerformanceBench PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(ZaoDrivePerformanceBench PRIVATE ZaoDrive)
    include("${CMAKE_CURRENT_LIST_DIR}/../PluginGpuSmoke.cmake")
    add_plugin_gpu_smoke(ZaoDrive)
endif()
