cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/../PluginVersion.cmake")
project(ANG VERSION ${J_SONIC_VERSION_ANG} LANGUAGES C CXX)
set(JUCE_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../.." CACHE PATH "JUCE checkout")
if(NOT TARGET juce::juce_core)
    add_subdirectory("${JUCE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
endif()
set(plugin_formats VST3 Standalone)
if(APPLE)
    list(APPEND plugin_formats AU)
endif()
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
target_compile_features(ANG PUBLIC cxx_std_17)
target_compile_definitions(ANG PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ANG PRIVATE ANGModel juce::juce_audio_utils juce::juce_dsp juce::juce_opengl
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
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
