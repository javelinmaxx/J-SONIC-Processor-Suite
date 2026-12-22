cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/PluginVersion.cmake")
project(JSonicSuite VERSION ${J_SONIC_PACKAGE_VERSION} LANGUAGES C CXX)

# A partial checkout must never silently produce an incomplete suite.
get_cmake_property(suite_variables VARIABLES)
foreach(variable IN LISTS suite_variables)
    if(variable MATCHES "^J_SONIC_VERSION_(.+)$")
        if(NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/${CMAKE_MATCH_1}/CMakeLists.txt")
            message(FATAL_ERROR "Missing ${CMAKE_MATCH_1}. Run git submodule update --init --recursive from the suite root.")
        endif()
    endif()
endforeach()

set(JUCE_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/.." CACHE PATH "JUCE checkout")
add_subdirectory("${JUCE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/JUCE")

option(J_SONIC_STANDALONE "Include standalone applications" OFF)
option(J_SONIC_SHARE_MODULES "Reuse common JUCE objects across suite plugins" ON)
if(J_SONIC_SHARE_MODULES)
    include(SharedModules.cmake)
endif()

add_custom_target(JSonicPlugins)
set(bundle_manifest "")
file(GLOB project_files CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*/CMakeLists.txt")
foreach(project_file IN LISTS project_files)
    get_filename_component(plugin_dir "${project_file}" DIRECTORY)
    get_filename_component(plugin_name "${plugin_dir}" NAME)

    # The independent projects still enable their tests by default.
    file(STRINGS "${project_file}" test_options
        REGEX "^[ \t]*option[ \t]*\\([ \t]*[A-Za-z_][A-Za-z0-9_]*BUILD_TESTS[ \t]")
    foreach(test_option IN LISTS test_options)
        string(REGEX REPLACE "^[ \t]*option[ \t]*\\([ \t]*([A-Za-z_][A-Za-z0-9_]*)[ \t].*$" "\\1"
            option_name "${test_option}")
        set("${option_name}" OFF)
    endforeach()

    add_subdirectory("${plugin_dir}" "${plugin_name}")
    get_property(plugin_targets DIRECTORY "${plugin_dir}" PROPERTY BUILDSYSTEM_TARGETS)
    foreach(target IN LISTS plugin_targets)
        if(target MATCHES "_(VST3|AU)$")
            get_target_property(bundle "${target}" JUCE_PLUGIN_ARTEFACT_FILE)
            if(NOT bundle)
                message(FATAL_ERROR "JUCE did not declare a bundle path for ${target}")
            endif()
            add_dependencies(JSonicPlugins "${target}")
            string(APPEND bundle_manifest "${bundle}\n")
        endif()
    endforeach()
endforeach()

if(bundle_manifest STREQUAL "")
    message(FATAL_ERROR "No JUCE plugin bundles found")
endif()
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/bundles-$<CONFIG>.txt"
    CONTENT "${bundle_manifest}")
