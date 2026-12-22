cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginVersion.cmake")
project(ShunDeEsser VERSION ${J_SONIC_VERSION_ShunDeEsser} LANGUAGES C CXX)

include("${CMAKE_CURRENT_LIST_DIR}/../PluginSetup.cmake")
juce_add_plugin(ShunDeEsser
    COMPANY_NAME "J-SONIC"
    BUNDLE_ID "audio.jsonic.shundeesser"
    PLUGIN_MANUFACTURER_CODE Chra
    PLUGIN_CODE ShDe
    FORMATS ${plugin_formats}
    PRODUCT_NAME "Shun De-Esser"
    DESCRIPTION "Wideband, Split-band, Brilliant, and Smooth spectral de-esser"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL TRUE
    VST3_CATEGORIES Fx Dynamics)
target_sources(ShunDeEsser PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
jsonic_configure_plugin(ShunDeEsser juce::juce_dsp)

option(SHUN_DE_ESSER_BUILD_TESTS "Build Shun De-Esser processor tests" ON)
if(SHUN_DE_ESSER_BUILD_TESTS)
    enable_testing()
    add_executable(ShunDeEsserTests Tests/ProcessorTests.cpp)
    target_include_directories(ShunDeEsserTests PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_compile_definitions(ShunDeEsserTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(ShunDeEsserTests PRIVATE ShunDeEsser)
    add_test(NAME ShunDeEsserProcessor COMMAND ShunDeEsserTests)
    include("${CMAKE_CURRENT_LIST_DIR}/../PluginGpuSmoke.cmake")
    add_plugin_gpu_smoke(ShunDeEsser)
endif()
