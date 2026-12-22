# JUCE exposes its translation units as INTERFACE_SOURCES. Compile only the
# identity-independent subset once. Keep module usage requirements on every
# consumer, including the platform frameworks and module availability flags.
add_library(JSonicCommon OBJECT)
set_target_properties(JSonicCommon PROPERTIES
    POSITION_INDEPENDENT_CODE ON CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON JSONIC_COMMON_BUILD TRUE)
target_compile_features(JSonicCommon PRIVATE cxx_std_17)
target_compile_definitions(JSonicCommon PRIVATE JUCE_WEB_BROWSER=0 JUCE_SHARED_CODE=1
    JUCE_VST3_CAN_REPLACE_VST2=0 JucePlugin_Build_Standalone=$<BOOL:${J_SONIC_STANDALONE}>
    JUCE_STANDALONE_APPLICATION=JucePlugin_Build_Standalone)
target_link_libraries(JSonicCommon PRIVATE juce::juce_opengl juce::juce_audio_basics
    juce::juce_gui_extra juce::juce_recommended_config_flags)
if(TARGET juce::pkgconfig_JUCE_CURL_LINUX_DEPS)
    target_link_libraries(JSonicCommon PRIVATE juce::pkgconfig_JUCE_CURL_LINUX_DEPS)
    target_compile_definitions(JSonicCommon PRIVATE JUCE_USE_CURL=1 JUCE_OPENGL_ES=0)
endif()

foreach(module IN ITEMS juce_core juce_events juce_data_structures juce_audio_basics
                        juce_graphics juce_gui_basics juce_gui_extra juce_opengl)
    get_target_property(sources ${module} INTERFACE_SOURCES)
    set(filtered_sources "")
    foreach(source IN LISTS sources)
        # The first GUI unit uses JucePlugin_Name for accessibility.
        if(module STREQUAL "juce_gui_basics" AND NOT source MATCHES "juce_gui_basics_[2-5]\\.(cpp|mm)$")
            set(skip JSONIC_COMMON_BUILD)
        else()
            set(skip JSONIC_USE_COMMON)
        endif()
        list(APPEND filtered_sources "$<$<NOT:$<BOOL:$<TARGET_PROPERTY:${skip}>>>:${source}>")
    endforeach()
    set_property(TARGET ${module} PROPERTY INTERFACE_SOURCES "${filtered_sources}")
endforeach()
