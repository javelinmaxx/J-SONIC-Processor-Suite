cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginVersion.cmake")
project(KuoVelvet VERSION ${J_SONIC_VERSION_KuoVelvet} LANGUAGES C CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginSetup.cmake")
juce_add_plugin(KuoVelvet
    COMPANY_NAME "J-SONIC"
    BUNDLE_ID "audio.jsonic.kuovelvet"
    PLUGIN_MANUFACTURER_CODE Chra
    PLUGIN_CODE KvT1
    FORMATS ${plugin_formats}
    PRODUCT_NAME "Kuo Velvet"
    DESCRIPTION "Standalone Kuo Velvet stage"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE NEEDS_WEB_BROWSER FALSE NEEDS_CURL TRUE
    VST3_CATEGORIES Fx Spatial)
target_sources(KuoVelvet PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp ../Shared/StagePluginStyle.cpp)
jsonic_configure_plugin(KuoVelvet)
option(KUO_VELVET_BUILD_TESTS "Build Kuo Velvet tests" ON)
if(KUO_VELVET_BUILD_TESTS)
    enable_testing()
    add_executable(KuoVelvetTests Tests/ProcessorTests.cpp)
    target_include_directories(KuoVelvetTests PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_compile_definitions(KuoVelvetTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(KuoVelvetTests PRIVATE KuoVelvet)
    target_compile_definitions(KuoVelvetTests PRIVATE STAGE_PROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME KuoVelvetProcessor COMMAND KuoVelvetTests)
    include("${CMAKE_CURRENT_LIST_DIR}/../PluginGpuSmoke.cmake")
    add_plugin_gpu_smoke(KuoVelvet)
endif()
