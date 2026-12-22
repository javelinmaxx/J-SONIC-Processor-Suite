cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginVersion.cmake")
project(ANG VERSION ${J_SONIC_VERSION_ANG} LANGUAGES C CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginSetup.cmake")
juce_add_binary_data(ANGModel NAMESPACE angModel SOURCES Model/tiny.bin Model/CREPE-LICENSE.txt Model/torchcrepe-LICENSE.txt)
juce_add_plugin(ANG
    COMPANY_NAME "J-SONIC"
    BUNDLE_ID "audio.jsonic.ang"
    PLUGIN_MANUFACTURER_CODE Chra
    PLUGIN_CODE Ang1
    FORMATS ${plugin_formats}
    PRODUCT_NAME "ANG Vocal Tuner"
    DESCRIPTION "Real-time vocal tuning"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE NEEDS_WEB_BROWSER FALSE NEEDS_CURL TRUE
    VST3_CATEGORIES Fx PitchShift)
target_sources(ANG PRIVATE ../Shared/DSP/PhaseEngine.cpp Source/Engine.cpp Source/Tracker.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp ../Shared/StagePluginStyle.cpp)
jsonic_configure_plugin(ANG ANGModel juce::juce_dsp)
option(ANG_BUILD_TESTS "Build ANG tests" ON)
if(ANG_BUILD_TESTS)
    enable_testing()
    add_executable(ANGTests Tests/ProcessorTests.cpp)
    target_include_directories(ANGTests PRIVATE "${JUCE_SOURCE_DIR}/modules")
    target_compile_definitions(ANGTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(ANGTests PRIVATE ANG)
    target_compile_definitions(ANGTests PRIVATE STAGE_PROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME ANGProcessor COMMAND ANGTests)
    include("${CMAKE_CURRENT_LIST_DIR}/../PluginGpuSmoke.cmake")
    add_plugin_gpu_smoke(ANG)
endif()
