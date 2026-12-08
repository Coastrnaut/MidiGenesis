# Chore C48-2: the runtime pin set of the running math runtime, for cmake -P test scripts (tests/support/runtime_pins.h is
# the C++ side). A set (tests/fixtures/runtime-pins/<label>/, runtime.json "math_runtimes") may hold
# goldens/<repository-relative path> for an expected file whose values come from the C runtime (sin, cos, erfc, pow);
# on a listed runtime the test reads that file instead, recorded on that runtime. core.r7_stats_runtime_pins checks that
# every decision in it equals the Windows file at the same path. The Windows files are never written here.
#   include(<root>/tests/fixtures/runtime-pins/runtime_pins.cmake)
#   mg_runtime_golden(<mg_core_tests or empty> <repository-relative path> <out var>)   absolute path to read
#   mg_runtime_record(<set folder or empty> <repository-relative path> <text>)           write a recorded golden
get_filename_component(MG_RUNTIME_PINS_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)

# The set folder listing the runtime that `<core_tests> r7_stats_check math_runtime` prints, or "".
function(mg_runtime_pin_set core_tests out_var)
    set(_found "")
    if(core_tests)
        execute_process(COMMAND "${core_tests}" r7_stats_check math_runtime OUTPUT_VARIABLE _rt RESULT_VARIABLE _rc OUTPUT_STRIP_TRAILING_WHITESPACE)
        file(GLOB _rjs "${MG_RUNTIME_PINS_ROOT}/tests/fixtures/runtime-pins/*/runtime.json")
        foreach(_rj IN LISTS _rjs)
            file(READ "${_rj}" _t)
            string(JSON _n ERROR_VARIABLE _e LENGTH "${_t}" math_runtimes)
            if(_e OR NOT _rc EQUAL 0 OR _n EQUAL 0)
                continue()
            endif()
            math(EXPR _last "${_n} - 1")
            foreach(_i RANGE 0 ${_last})
                string(JSON _r GET "${_t}" math_runtimes ${_i})
                if(_r STREQUAL _rt)
                    get_filename_component(_found "${_rj}" DIRECTORY)
                endif()
            endforeach()
        endforeach()
    endif()
    set(${out_var} "${_found}" PARENT_SCOPE)
endfunction()

function(mg_runtime_golden core_tests rel out_var)
    mg_runtime_pin_set("${core_tests}" _set)
    if(_set AND EXISTS "${_set}/goldens/${rel}")
        get_filename_component(_label "${_set}" NAME)
        message(STATUS "runtime pin set ${_label} (chore C48-2): ${rel}")
        set(${out_var} "${_set}/goldens/${rel}" PARENT_SCOPE)
    else()
        set(${out_var} "${MG_RUNTIME_PINS_ROOT}/${rel}" PARENT_SCOPE)
    endif()
endfunction()

function(mg_runtime_record set rel text)
    if(set)
        file(WRITE "${set}/goldens/${rel}" "${text}")
        message(STATUS "recorded ${set}/goldens/${rel}")
    endif()
endfunction()
