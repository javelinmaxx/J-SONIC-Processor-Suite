cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginVersion.cmake")
project(RenTape VERSION ${J_SONIC_VERSION_RenTape} LANGUAGES C CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginSetup.cmake")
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
jsonic_configure_plugin(RenTape)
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
