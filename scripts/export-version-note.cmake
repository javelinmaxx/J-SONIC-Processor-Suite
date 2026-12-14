cmake_minimum_required(VERSION 3.22)

if(NOT RELEASE_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$" OR NOT IS_ABSOLUTE "${NOTE_PATH}")
    message(FATAL_ERROR "Expected RELEASE_VERSION in major.minor.patch format and an absolute NOTE_PATH.")
endif()

set(repo_root "${CMAKE_CURRENT_LIST_DIR}/..")
set(authored_note "${repo_root}/release-notes/${RELEASE_VERSION}.md")
if(EXISTS "${authored_note}")
    configure_file("${authored_note}" "${NOTE_PATH}" COPYONLY)
else()
    # Record build provenance even when this version has no authored notes yet.
    execute_process(COMMAND git -C "${repo_root}" rev-parse HEAD
        OUTPUT_VARIABLE source_revision OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    set(note "# J-Sonic Suite ${RELEASE_VERSION}\n\nSee the repository's commit history for changes in this version.\n")
    if(source_revision MATCHES "^[a-f0-9]+$")
        string(APPEND note "\nSource revision: `${source_revision}`.\n")
    endif()
    file(CONFIGURE OUTPUT "${NOTE_PATH}" CONTENT "${note}" @ONLY)
endif()
