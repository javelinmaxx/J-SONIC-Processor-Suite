cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginVersion.cmake")
project(KuoStereo VERSION ${J_SONIC_VERSION_KuoStereo} LANGUAGES C CXX)

include("${CMAKE_CURRENT_LIST_DIR}/../PluginSetup.cmake")
juce_add_plugin(KuoStereo
    COMPANY_NAME "J-SONIC"
    BUNDLE_ID "audio.jsonic.kuostereo"
    PLUGIN_MANUFACTURER_CODE Chra
    PLUGIN_CODE KSt1
    FORMATS ${plugin_formats}
    PRODUCT_NAME "Kuo Stereo"
    DESCRIPTION "Adaptive Haas and transient-aware velvet stereo widener"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL TRUE
    VST3_CATEGORIES Fx Spatial)
target_sources(KuoStereo PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
jsonic_configure_plugin(KuoStereo juce::juce_dsp)

option(KUO_STEREO_BUILD_TESTS "Build Kuo Stereo tests" ON)
if(KUO_STEREO_BUILD_TESTS)
    enable_testing()
    add_executable(KuoStereoTests Tests/ProcessorTests.cpp)
    target_include_directories(KuoStereoTests PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_compile_definitions(KuoStereoTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(KuoStereoTests PRIVATE KuoStereo)
    add_test(NAME KuoStereoProcessor COMMAND KuoStereoTests)

    add_executable(KuoStereoFeatureMeasurements Measurements/FeatureMeasurements.cpp)
    target_include_directories(KuoStereoFeatureMeasurements PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_link_libraries(KuoStereoFeatureMeasurements PRIVATE KuoStereo)
    include("${CMAKE_CURRENT_LIST_DIR}/../PluginGpuSmoke.cmake")
    add_plugin_gpu_smoke(KuoStereo)
endif()
