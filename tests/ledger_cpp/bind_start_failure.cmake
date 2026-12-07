# `mg_ledger bind` when a Spec Kit step fails to start (CTest governance.r6_ledger_cpp_bind_start_failure; lead chore
# 2026-12-06). Two agents saw bind exit "127": under load the Python child failed to initialise (Windows status
# 0xC0000142, STATUS_DLL_INIT_FAILED) and bind returned that raw status, which Git Bash shows as 127. The interpreter is
# a stand-in program (MG_PYTHON = mg_start_failure_standin) that returns the start-failure status before handing over
# to the real Python:
#   transient   fails once, then runs: bind retries and binds (exit 0, spec.md written)
#   persistent  always fails: bind exits 3 with a message naming the step and the status, writes no spec file
# The status 0xC0000142 exists only on Windows; elsewhere the script reports the cases as skipped and passes.
# cmake -P; CMake only (portable rule, owner 2026-12-04).
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> -DPYTHON=<python for Spec Kit> -DSTANDIN=<mg_start_failure_standin>
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER REPO SCRATCH PYTHON STANDIN)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "bind_start_failure.cmake: -D${_v}= is required")
    endif()
endforeach()
if(NOT CMAKE_HOST_WIN32)
    # MG-992: windows_only (tests/windows_only.cmake); never print the pass line off Windows.
    message(STATUS "SKIPPED (windows_only): the start-failure status is Windows-only")
    return()
endif()
get_filename_component(MG_LEDGER "${MG_LEDGER}" ABSOLUTE)
file(TO_NATIVE_PATH "${PYTHON}" _py_native)
file(TO_NATIVE_PATH "${STANDIN}" _standin_native)
file(REMOVE_RECURSE "${SCRATCH}")
file(GLOB _spk_py "${REPO}/.specify/scripts/python/*.py")
set(_failures 0)

function(_mg_fail msg)
    message(STATUS "FAIL ${msg}")
    math(EXPR n "${_failures} + 1")
    set(_failures ${n} PARENT_SCOPE)
endfunction()

# A scratch root with Spec Kit's scripts and templates and a ledger holding one feature, MG-950.
function(_mg_root root)
    file(MAKE_DIRECTORY "${root}/.autonomy" "${root}/.specify/scripts/python")
    file(COPY ${_spk_py} DESTINATION "${root}/.specify/scripts/python")
    file(COPY "${REPO}/.specify/templates" "${REPO}/.specify/memory" DESTINATION "${root}/.specify")
    foreach(f init-options.json integration.json)
        if(EXISTS "${REPO}/.specify/${f}")
            file(COPY_FILE "${REPO}/.specify/${f}" "${root}/.specify/${f}")
        endif()
    endforeach()
    file(WRITE "${root}/.autonomy/ledger.json" "{\n  \"current\": \"MG-950\",\n  \"features\": [{\"id\": \"MG-950\", \
\"name\": \"Start failure case\", \"slug\": \"mg-950-start-failure\", \"spec_path\": \"specs/950-mg-950-start-failure\", \
\"state\": \"pending\", \"started_utc\": null}]\n}\n")
endfunction()

# The stand-in interpreter is mg_start_failure_standin (tests/ledger_cpp/start_failure_standin.cpp, chore C9): while
# <dir>/fails-left holds a count above zero it lowers the count and exits with the start-failure status; otherwise it
# runs the real Python with the same arguments.
function(_mg_fake dir fails)
    file(WRITE "${dir}/fails-left" "${fails}")
endfunction()

function(_mg_case name fails expected_rc)
    set(root "${SCRATCH}/${name}/root")
    set(tool "${SCRATCH}/${name}/tool")
    file(MAKE_DIRECTORY "${tool}")
    _mg_root("${root}")
    _mg_fake("${tool}" ${fails})
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=MG_LEDGER_PATH --unset=MG_PLAN_PATH
            --unset=SPECIFY_FEATURE "MG_PYTHON=${_standin_native}" "MG_STANDIN_COUNTER=${tool}/fails-left"
            "MG_STANDIN_PYTHON=${_py_native}" MG_LEDGER_NOW=2026-12-06T00:00:00+00:00
            "${MG_LEDGER}" --root "${root}" bind MG-950
        WORKING_DIRECTORY "${root}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    if(NOT rc STREQUAL "${expected_rc}")
        _mg_fail("${name}: exit ${rc}, expected ${expected_rc}\n${out}${err}")
    endif()
    set(spec "${root}/specs/950-mg-950-start-failure/spec.md")
    if(expected_rc STREQUAL "0")
        if(NOT EXISTS "${spec}")
            _mg_fail("${name}: no spec.md after a retried start")
        endif()
        if(NOT out MATCHES "bound specs/950-mg-950-start-failure")
            _mg_fail("${name}: stdout lacks the bound line:\n${out}")
        endif()
    else()
        if(EXISTS "${spec}")
            _mg_fail("${name}: spec.md written although no step ran")
        endif()
        if(NOT err MATCHES "create_new_feature\\.py did not run \\(status 0xC0000142 after 3 starts")
            _mg_fail("${name}: stderr lacks the start-failure message:\n${err}")
        endif()
    endif()
    file(READ "${tool}/fails-left" left)
    message(STATUS "${name}: exit ${rc}, start failures left ${left}")
    set(_failures ${_failures} PARENT_SCOPE)
endfunction()

_mg_case(transient 1 0)
_mg_case(persistent 99 3)

if(_failures GREATER 0)
    message(FATAL_ERROR "bind_start_failure.cmake: ${_failures} failure(s)")
endif()
message(STATUS "bind_start_failure.cmake: all cases ok")
