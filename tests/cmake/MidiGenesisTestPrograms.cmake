# MG-4879: every test program is guarded when a person starts it by hand, and the build knows its programs.
#
# Included once by tests/CMakeLists.txt. At the end of the configure step (every target exists then) it visits all folders of the build:
#   - each program defined under tests/ gets the start-up object tests/support/live_call_start.cpp, except the three runners,
#     which apply the same rule themselves (mg_headless.h), and mg_real_run, the client of the approved paid runs;
#   - all programs are written to <build>/test-programs/<config>.txt, one line each: kind|name|file|left-out
#       kind      test (under tests/), paid (mg_real_run), product (under src/, tools/ or plugins/) or unknown
#       left-out  1 when the default build leaves the program out
# core.test_program_guard (tests/governance/no_live_calls/test_program_guard.cmake) checks that list.
include_guard(GLOBAL)

add_library(mg_test_start_guard OBJECT "${CMAKE_CURRENT_LIST_DIR}/../support/live_call_start.cpp")
set_target_properties(mg_test_start_guard PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
mg_apply_flags(mg_test_start_guard)

# The function below runs in the top folder, where the variables of tests/ are not set.
set_property(GLOBAL PROPERTY MG_TEST_RUNNER_NAMES ${MG_TEST_RUNNERS})

# All programs defined in <dir> and below.
function(_mg_programs_below dir out_var)
    set(found "")
    get_property(targets DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
    foreach(t IN LISTS targets)
        get_target_property(type ${t} TYPE)
        if(type STREQUAL "EXECUTABLE")
            list(APPEND found ${t})
        endif()
    endforeach()
    get_property(subs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
    foreach(sub IN LISTS subs)
        _mg_programs_below("${sub}" below)
        list(APPEND found ${below})
    endforeach()
    set(${out_var} "${found}" PARENT_SCOPE)
endfunction()

function(_mg_guard_test_programs)
    _mg_programs_below("${CMAKE_SOURCE_DIR}" programs)
    get_property(runners GLOBAL PROPERTY MG_TEST_RUNNER_NAMES)
    get_property(guard_runtime TARGET mg_test_start_guard PROPERTY MSVC_RUNTIME_LIBRARY)  # empty when unset
    set(lines "")
    foreach(t IN LISTS programs)
        get_target_property(dir ${t} SOURCE_DIR)
        file(RELATIVE_PATH where "${CMAKE_SOURCE_DIR}" "${dir}")
        if(t STREQUAL "mg_real_run")
            set(kind paid)
        elseif(where MATCHES "^tests(/|$)")
            set(kind test)
            if(NOT t IN_LIST runners)
                # A program with another C++ runtime (mg_package_standin: static) compiles the guard itself; the object would
                # make it need the runtime DLLs.
                get_property(runtime TARGET ${t} PROPERTY MSVC_RUNTIME_LIBRARY)
                if("${runtime}" STREQUAL "${guard_runtime}")
                    target_sources(${t} PRIVATE $<TARGET_OBJECTS:mg_test_start_guard>)
                else()
                    target_sources(${t} PRIVATE "${CMAKE_SOURCE_DIR}/tests/support/live_call_start.cpp")
                endif()
            endif()
        elseif(where MATCHES "^(src|tools)(/|$)" OR t STREQUAL "sample_extension")
            set(kind product)
        else()
            set(kind unknown)
        endif()
        get_target_property(left_out ${t} EXCLUDE_FROM_ALL)
        if(left_out)
            set(left_out 1)
        else()
            set(left_out 0)
        endif()
        string(APPEND lines "${kind}|${t}|$<TARGET_FILE:${t}>|${left_out}\n")
    endforeach()
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/test-programs/$<CONFIG>.txt" CONTENT "${lines}")
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL _mg_guard_test_programs)

add_test(NAME core.test_program_guard COMMAND ${CMAKE_COMMAND} "-DLIST=${CMAKE_BINARY_DIR}/test-programs/$<CONFIG>.txt"
         "-DRUNNER=$<TARGET_FILE:mg_core_tests>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/test_program_guard"
         -P "${PROJECT_SOURCE_DIR}/tests/governance/no_live_calls/test_program_guard.cmake")
set_tests_properties(core.test_program_guard PROPERTIES TIMEOUT 600)
if(MG_QT_BIN_DIR)
    set_tests_properties(core.test_program_guard PROPERTIES ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${MG_QT_BIN_DIR}")
endif()
