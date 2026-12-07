# MG-988 governance.r7_cmake_scripts_portable: the agent, slot and gate scripts follow the host rule
# (cmake/host_platform.cmake). On this host (Windows for the run of record) a simulated POSIX host (test-only input
# MG_SIMULATE_HOST=posix) must make msvc_env.cmake a pass-through, the gate's `commands` listing name only linux-gcc
# presets and agent_slot.cmake report linux-gcc and no exe suffix; the real host must keep today's Windows commands
# (exact lines) when it is Windows; an invalid simulated host is refused; build_token runs commands directly off
# Windows; a Windows-only gate step is refused off Windows. Usage:
#   cmake -DROOT=<repo> -DWORK=<dir> -P tests/governance/r7/cmake_scripts_portable_test.cmake
cmake_minimum_required(VERSION 3.25)
if(NOT DEFINED ROOT OR NOT DEFINED WORK)
    message(FATAL_ERROR "usage: -DROOT=<repo> -DWORK=<dir>")
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_n 0)
set(_bad 0)
# _result(<ok var> <message>): counts one check.
macro(_result ok msg)
    math(EXPR _n "${_n} + 1")
    if(${ok})
        message("ok   ${msg}")
    else()
        math(EXPR _bad "${_bad} + 1")
        message("FAIL ${msg}")
    endif()
endmacro()
function(_run out_rc out_text)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${ROOT}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    string(REPLACE "\r" "" t "${o}${e}")
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_text} "${t}" PARENT_SCOPE)
endfunction()

# 1-3: msvc_env off Windows is a pass-through
_run(rc txt "${CMAKE_COMMAND}" -DMG_SIMULATE_HOST=posix -P "${ROOT}/cmake/msvc_env.cmake" -- "${CMAKE_COMMAND}" -E echo r7-pass-through)
set(ok OFF)
if(rc EQUAL 0 AND txt MATCHES "r7-pass-through")
    set(ok ON)
endif()
_result(ok "msvc_env posix: command runs, exit 0")
set(ok ON)
if(txt MATCHES "vswhere|vcvars")
    set(ok OFF)
endif()
_result(ok "msvc_env posix: no developer-environment lookup")
_run(rc txt "${CMAKE_COMMAND}" -DMG_SIMULATE_HOST=posix -P "${ROOT}/cmake/msvc_env.cmake" -- "${CMAKE_COMMAND}" -E false)
set(ok OFF)
if(NOT rc EQUAL 0)
    set(ok ON)
endif()
_result(ok "msvc_env posix: failing command keeps a non-zero exit code")

# 4-5: gate commands by host
set(_steps "configure,build-release,test-release,core-configure,core-build-release,core-test-release,build-debug,test-debug,core-build,core-test,install,ledger")
_run(rc txt "${CMAKE_COMMAND}" -DMG_SIMULATE_HOST=posix -DGATE_ACTION=commands "-DGATE_STEPS=${_steps}" "-DGATE_REPO=${ROOT}"
     -P "${ROOT}/cmake/gate.cmake")
string(REGEX MATCHALL "--preset [^ \n]+" _presets "${txt}")
list(LENGTH _presets _np)
set(ok OFF)
if(rc EQUAL 0 AND _np EQUAL 11 AND NOT txt MATCHES "windows-msvc")
    set(ok ON)
    foreach(p IN LISTS _presets)
        if(NOT p MATCHES "^--preset linux-gcc")
            set(ok OFF)
        endif()
    endforeach()
endif()
_result(ok "gate posix: 11 linux-gcc presets, no windows-msvc")
if(CMAKE_HOST_WIN32)
    _run(rc txt "${CMAKE_COMMAND}" -DGATE_ACTION=commands "-DGATE_REPO=${ROOT}" -P "${ROOT}/cmake/gate.cmake")
    string(REGEX REPLACE "-j [0-9]+" "-j N" txt "${txt}")
    set(_want "configure: cmake --preset windows-msvc
build-release: cmake --build --preset windows-msvc-release -j N
test-release: ctest --preset windows-msvc-release --repeat until-pass:2
core-configure: cmake --preset windows-msvc-core
core-build-release: cmake --build --preset windows-msvc-core-release -j N
core-test-release: ctest --preset windows-msvc-core-release --repeat until-pass:2
")
    set(ok OFF)
    if(rc EQUAL 0 AND txt STREQUAL _want)
        set(ok ON)
    else()
        message("got:\n${txt}")
    endif()
    _result(ok "gate windows host: default step commands unchanged")
else()
    set(ok ON)
    _result(ok "gate windows host: not a Windows host (skipped)")
endif()

# 6-7: agent_slot host rule
_run(rc txt "${CMAKE_COMMAND}" -DMG_SIMULATE_HOST=posix -DACTION=host -P "${ROOT}/cmake/agent_slot.cmake")
set(ok OFF)
if(rc EQUAL 0 AND txt MATCHES "windows=OFF preset=linux-gcc exe=\n")
    set(ok ON)
endif()
_result(ok "agent_slot posix: linux-gcc, no exe suffix")
_run(rc txt "${CMAKE_COMMAND}" -DMG_SIMULATE_HOST=windows -DACTION=host -P "${ROOT}/cmake/agent_slot.cmake")
set(ok OFF)
if(rc EQUAL 0 AND txt MATCHES "windows=ON preset=windows-msvc exe=[.]exe")
    set(ok ON)
endif()
_result(ok "agent_slot windows: windows-msvc, .exe")

# 8: invalid simulated host refused
_run(rc txt "${CMAKE_COMMAND}" -DMG_SIMULATE_HOST=beos -P "${ROOT}/cmake/msvc_env.cmake" -- "${CMAKE_COMMAND}" -E true)
set(ok OFF)
if(NOT rc EQUAL 0 AND txt MATCHES "must be windows or posix")
    set(ok ON)
endif()
_result(ok "invalid MG_SIMULATE_HOST refused")

# 9: a Windows-only gate step is refused off Windows with a stated reason
_run(rc txt "${CMAKE_COMMAND}" -DMG_SIMULATE_HOST=posix -DGATE_ACTION=commands -DGATE_STEPS=zip-check "-DGATE_REPO=${ROOT}"
     -P "${ROOT}/cmake/gate.cmake")
set(ok OFF)
if(NOT rc EQUAL 0 AND txt MATCHES "step zip-check checks the win64")
    set(ok ON)
endif()
_result(ok "gate posix: zip-check refused with its reason")

# 10-11: build_token off Windows runs the command directly (no job runner) and keeps its exit code
_run(rc txt "${CMAKE_COMMAND}" -DMG_SIMULATE_HOST=posix "-DTOKEN_DIR=${WORK}/tokens" -DMODE=try
     -P "${ROOT}/cmake/build_token.cmake" -- "${CMAKE_COMMAND}" -E echo r7-token-ran)
set(ok OFF)
if(rc EQUAL 0 AND txt MATCHES "r7-token-ran" AND txt MATCHES "no job runner on this host")
    set(ok ON)
endif()
_result(ok "build_token posix: command runs directly with a stated reason, exit 0")
_run(rc txt "${CMAKE_COMMAND}" -DMG_SIMULATE_HOST=posix "-DTOKEN_DIR=${WORK}/tokens" -DMODE=try
     -P "${ROOT}/cmake/build_token.cmake" -- "${CMAKE_COMMAND}" -E false)
set(ok OFF)
if(NOT rc EQUAL 0 AND NOT rc EQUAL 2)
    set(ok ON)
endif()
_result(ok "build_token posix: failing command keeps a non-zero exit code")

if(_bad GREATER 0)
    message(FATAL_ERROR "r7_cmake_scripts_portable: ${_bad} of ${_n} checks failed")
endif()
message("r7_cmake_scripts_portable: OK (${_n} checks)")
