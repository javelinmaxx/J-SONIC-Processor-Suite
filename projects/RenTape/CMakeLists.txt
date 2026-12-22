cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginVersion.cmake")
project(RenTape VERSION ${J_SONIC_VERSION_RenTape} LANGUAGES C CXX)
set(JUCE_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../.." CACHE PATH "JUCE checkout")
if(NOT TARGET juce::juce_core)
    add_subdirectory("${JUCE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
endif()
set(plugin_formats VST3 Standalone)
if(APPLE)
    list(APPEND plugin_formats AU)
endif()
juce_add_plugin(RenTape
    COMPANY_NAME "J-SONIC"
    BUNDLE_ID "audio.jsonic.rentape"
    PLUGIN_MANUFACTURER_CODE Chra
    PLUGIN_CODE RnTp
    FORMATS ${plugin_formats}
    PRODUCT_NAME "Ren Tape"
    DESCRIPTION "Standalone Ren Tape stage"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE NEEDS_WEB_BROWSER FALSE NEEDS_CURL TRUE
    VST3_CATEGORIES Fx Distortion)
target_sources(RenTape PRIVATE Source/PluginProcessor.cpp ../Shared/StagePluginStyle.cpp)
target_compile_features(RenTape PUBLIC cxx_std_17)
target_compile_definitions(RenTape PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(RenTape PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_opengl
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
option(REN_TAPE_BUILD_TESTS "Build Ren Tape tests" ON)
if(REN_TAPE_BUILD_TESTS)
    enable_testing()
    add_executable(RenTapeTests Tests/ProcessorTests.cpp)
    target_include_directories(RenTapeTests PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_compile_definitions(RenTapeTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(RenTapeTests PRIVATE RenTape)
    target_compile_definitions(RenTapeTests PRIVATE STAGE_PROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME RenTapeProcessor COMMAND RenTapeTests)
    include("${CMAKE_CURRENT_LIST_DIR}/../PluginGpuSmoke.cmake")
    add_plugin_gpu_smoke(RenTape)
endif()
