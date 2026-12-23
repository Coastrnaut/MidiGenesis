# MG-988 governance.r7_cmake_scripts_portable: the agent, slot and gate scripts follow the host rule
# (cmake/host_platform.cmake). On this host (Windows for the run of record) a simulated POSIX host (test-only input
# MG_SIMULATE_HOST=posix) must make msvc_env.cmake a pass-through, the gate's `commands` listing name only linux-gcc
# presets and agent_slot.cmake report linux-gcc and no exe suffix; the real host must keep today's Windows commands
# (exact lines) when it is Windows; an invalid simulated host is refused; build_token runs commands directly off
# Windows; a Windows-only gate step is refused off Windows; chore C38: the gate's windows-msvc-ninja family resolves to the
# Ninja presets inside msvc_env while the default family is unchanged. Usage:
#   cmake -DROOT=<repo> -DWORK=<dir> -P tests/governance/portability/cmake_scripts_portable_test.cmake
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
    set(_want "configure: cmake --preset windows-msvc -DMIDIGENESIS_SCCACHE_SHARED=OFF
build-release: cmake --build --preset windows-msvc-release -j N
test-governance: ctest --preset windows-msvc-product --repeat until-pass:2 -j N -R ^governance\\.
test-product: ctest --preset windows-msvc-product --repeat until-pass:2 -j N
")
    set(ok OFF)
    if(rc EQUAL 0 AND txt STREQUAL _want)
        set(ok ON)
    else()
        message("got:\n${txt}")
    endif()
    _result(ok "gate windows host: default step commands (the fast gate, owner decision 96, with the early test-governance step)")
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
# An argument with a semicolon arrives whole through both wrappers, one inside the other, as agents call them. Split, it
# would be printed as "-DTARGETS=a b".
execute_process(COMMAND "${CMAKE_COMMAND}" -DMG_SIMULATE_HOST=posix -P "${ROOT}/cmake/msvc_env.cmake" --
                        "${CMAKE_COMMAND}" -DMG_SIMULATE_HOST=posix "-DTOKEN_DIR=${WORK}/tokens" -DMODE=try
                        -P "${ROOT}/cmake/build_token.cmake" -- "${CMAKE_COMMAND}" -E echo "-DTARGETS=a;b" end
                WORKING_DIRECTORY "${ROOT}" RESULT_VARIABLE rc OUTPUT_VARIABLE txt ERROR_VARIABLE _err)
set(ok OFF)
if(rc EQUAL 0 AND txt MATCHES "-DTARGETS=a;b end")
    set(ok ON)
endif()
_result(ok "msvc_env and build_token: an argument with a semicolon arrives whole")

# 12-15: chore C38, the gate's Ninja family. -DGATE_PRESET_FAMILY=windows-msvc-ninja resolves the default steps (four
# since the fail-fast test-governance step of 2026-12-20, three since owner decision 96, six before) to
# the Ninja presets, each wrapped in cmake/msvc_env.cmake (the developer environment); install and cpack stay on the
# Visual Studio family; an explicit windows-msvc family lists exactly the default commands (no wrapper); the Ninja core
# presets the gate calls exist in CMakePresets.json. Host independent (msvc_env is a pass-through off Windows).
_run(rc txt "${CMAKE_COMMAND}" -DGATE_ACTION=commands -DGATE_PRESET_FAMILY=windows-msvc-ninja "-DGATE_REPO=${ROOT}"
     -P "${ROOT}/cmake/gate.cmake")
string(REGEX REPLACE "-j [0-9]+" "-j N" txt "${txt}")
set(_want "configure: cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja -DMIDIGENESIS_SCCACHE_SHARED=OFF
build-release: cmake -P cmake/msvc_env.cmake -- cmake --build --preset windows-msvc-ninja-release -j N
test-governance: cmake -P cmake/msvc_env.cmake -- ctest --preset windows-msvc-ninja-product --repeat until-pass:2 -j N -R ^governance\\.
test-product: cmake -P cmake/msvc_env.cmake -- ctest --preset windows-msvc-ninja-product --repeat until-pass:2 -j N
")
set(ok OFF)
if(rc EQUAL 0 AND txt STREQUAL _want)
    set(ok ON)
else()
    message("got:\n${txt}")
endif()
_result(ok "gate ninja family: Ninja presets, every step inside msvc_env")
_run(rc txt "${CMAKE_COMMAND}" -DGATE_ACTION=commands -DGATE_PRESET_FAMILY=windows-msvc-ninja -DGATE_STEPS=install,cpack
     "-DGATE_REPO=${ROOT}" -P "${ROOT}/cmake/gate.cmake")
set(ok OFF)
if(rc EQUAL 0 AND txt STREQUAL "install: cmake --build --preset windows-msvc-install
cpack: cpack --config build/windows-msvc/CPackConfig.cmake -C Release
")
    set(ok ON)
else()
    message("got:\n${txt}")
endif()
_result(ok "gate ninja family: install and cpack stay on the Visual Studio family, no wrapper")
_run(rc a "${CMAKE_COMMAND}" -DGATE_ACTION=commands -DMG_SIMULATE_HOST=windows "-DGATE_REPO=${ROOT}" -P "${ROOT}/cmake/gate.cmake")
_run(rc2 b "${CMAKE_COMMAND}" -DGATE_ACTION=commands -DMG_SIMULATE_HOST=windows -DGATE_PRESET_FAMILY=windows-msvc
     "-DGATE_REPO=${ROOT}" -P "${ROOT}/cmake/gate.cmake")
set(ok OFF)
if(rc EQUAL 0 AND rc2 EQUAL 0 AND a STREQUAL b AND a MATCHES "^configure: cmake --preset windows-msvc -DMIDIGENESIS_SCCACHE_SHARED=OFF\n" AND NOT a MATCHES "msvc_env|ninja")
    set(ok ON)
else()
    message("default:\n${a}\nexplicit windows-msvc:\n${b}")
endif()
_result(ok "gate default family (Windows host): unchanged, no msvc_env, no ninja; same as an explicit windows-msvc")
file(READ "${ROOT}/CMakePresets.json" _pj)
set(ok ON)
set(_found "")
foreach(_arr configurePresets buildPresets testPresets)
    string(JSON _len LENGTH "${_pj}" ${_arr})
    math(EXPR _last "${_len} - 1")
    foreach(_i RANGE ${_last})
        string(JSON _nm GET "${_pj}" ${_arr} ${_i} name)
        if(_nm MATCHES "^windows-msvc-ninja-core")
            list(APPEND _found "${_arr}:${_nm}")
            if(_arr STREQUAL "configurePresets")
                string(JSON _inh ERROR_VARIABLE _e1 GET "${_pj}" ${_arr} ${_i} inherits)
                string(JSON _qt ERROR_VARIABLE _e2 GET "${_pj}" ${_arr} ${_i} cacheVariables MIDIGENESIS_BUILD_QT)
                string(JSON _bd ERROR_VARIABLE _e3 GET "${_pj}" ${_arr} ${_i} binaryDir)
                if(NOT _inh STREQUAL "windows-msvc-ninja" OR NOT _qt STREQUAL "OFF" OR NOT _bd STREQUAL "\${sourceDir}/build/windows-msvc-ninja-core")
                    set(ok OFF)
                    message("configure preset ${_nm}: inherits '${_inh}', Qt '${_qt}', binaryDir '${_bd}'")
                endif()
            else()
                string(JSON _cp GET "${_pj}" ${_arr} ${_i} configurePreset)
                if(NOT _cp STREQUAL "windows-msvc-ninja-core")
                    set(ok OFF)
                    message("${_arr} ${_nm} points at '${_cp}'")
                endif()
            endif()
        endif()
    endforeach()
endforeach()
foreach(_need "configurePresets:windows-msvc-ninja-core" "buildPresets:windows-msvc-ninja-core-release"
              "testPresets:windows-msvc-ninja-core-release")
    if(NOT _need IN_LIST _found)
        set(ok OFF)
        message("missing preset ${_need}")
    endif()
endforeach()
_result(ok "CMakePresets: windows-msvc-ninja-core (no Qt, own binaryDir) with its build and test presets")

if(_bad GREATER 0)
    message(FATAL_ERROR "r7_cmake_scripts_portable: ${_bad} of ${_n} checks failed")
endif()
message("r7_cmake_scripts_portable: OK (${_n} checks)")
