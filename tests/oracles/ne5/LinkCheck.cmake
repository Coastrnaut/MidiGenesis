# ne5.link_check (MG-1148, FR-002, SC-001), CMake script mode:
#   cmake -DCHECK=<IndependenceCheck.cmake> -DROOT=<source root> -DPLANTED=<link_planted dir> -DWORK=<dir>
#         -P LinkCheck.cmake
# Configures the three planted projects (LANGUAGES NONE) into fresh WORK/<name> folders: clean must configure,
# link_core must fail naming mg_core, include_product must fail naming the product include directory.
# Judged by exit code (FATAL_ERROR on any miss). Standard CMake only.
cmake_minimum_required(VERSION 3.25)
foreach(v CHECK ROOT PLANTED WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "LinkCheck.cmake: -D${v}= is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(configure_planted name out_rc out_text)
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${PLANTED}/${name}" -B "${WORK}/${name}"
        "-DNE5_CHECK=${CHECK}" "-DNE5_ROOT=${ROOT}"
        RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 60)
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_text} "${o}${e}" PARENT_SCOPE)
endfunction()

set(failures "")
set(detected 0)
configure_planted(clean rc text)
message("--- clean ---\n${text}")
if(NOT rc STREQUAL "0")
    list(APPEND failures "clean planted project did not configure (exit ${rc})")
endif()
configure_planted(link_core rc text)
message("--- link_core ---\n${text}")
if(NOT rc STREQUAL "0" AND text MATCHES "ne5 independence: mg_oracle_ne5_planted: links product library mg_core")
    math(EXPR detected "${detected} + 1")
else()
    list(APPEND failures "link_core: mg_core link not refused (exit ${rc})")
endif()
configure_planted(include_product rc text)
message("--- include_product ---\n${text}")
if(NOT rc STREQUAL "0" AND text MATCHES "ne5 independence: mg_oracle_ne5_planted: product include directory")
    math(EXPR detected "${detected} + 1")
else()
    list(APPEND failures "include_product: product include directory not refused (exit ${rc})")
endif()
if(failures)
    string(REPLACE ";" "\n  " f "${failures}")
    message(FATAL_ERROR "ne5 link check failed:\n  ${f}")
endif()
message("ne5 link check: ${detected}/2 planted detected, clean ok")
