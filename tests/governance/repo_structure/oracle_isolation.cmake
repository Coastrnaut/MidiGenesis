# governance.r8_oracle_isolation (MG-1004, R8F03-AC05, shared execution with R8F33-AC01; distinct assertion kept):
# a negative configure. A disposable project (tests/governance/repo_structure/oracle_project) is configured with the repository's
# oracle registration helper; cmake/OracleIndependence.cmake must refuse each contaminated planted target (product
# link, product include folder, shared product utility header) naming it, accept the clean target, and keep the
# repository's real oracle list clean. A missing real list fails (never a pass).
#   -DREPO=<repository> -DWORK=<scratch dir> -DREAL=<build>/oracles/oracles.targets -DGEN=<generator>
#   [-DMAKE=<make program>] [-DCXX=<C++ compiler>]
cmake_minimum_required(VERSION 3.28)
foreach(v REPO WORK REAL GEN)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "oracle_isolation.cmake: -D${v} is required")
    endif()
endforeach()
set(CHECK "${REPO}/cmake/OracleIndependence.cmake")
# A tool path recorded in the build tree may not exist where the tests run (CI test shards run on another runner
# image than the build job, with another Visual Studio): take the same program name from PATH instead.
foreach(_tool_var CXX MAKE)
    if(${_tool_var} AND NOT EXISTS "${${_tool_var}}")
        get_filename_component(_tool_name "${${_tool_var}}" NAME)
        find_program(_tool_path NAMES "${_tool_name}" NO_CACHE)
        if(_tool_path)
            message("-- oracle isolation: ${_tool_var} ${${_tool_var}} does not exist here; using ${_tool_path} from PATH")
            set(${_tool_var} "${_tool_path}")
        endif()
        unset(_tool_path)
    endif()
endforeach()
set(failures "")

# fresh disposable build folder under the build tree on every run
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(cfg_args -S "${REPO}/tests/governance/repo_structure/oracle_project" -B "${WORK}/build" -G "${GEN}" "-DMG_REPO=${REPO}")
if(MAKE)
    list(APPEND cfg_args "-DCMAKE_MAKE_PROGRAM=${MAKE}")
endif()
if(CXX)
    list(APPEND cfg_args "-DCMAKE_CXX_COMPILER=${CXX}")
endif()
# The disposable configure compiles CMake's compiler checks, so with MSVC it needs the developer environment (rc.exe,
# the SDK libraries) that the Ninja build was configured in. ctest run outside it (no VSCMD_ARG_TGT_ARCH) gets it from
# cmake/msvc_env.cmake, as the agent and gate wrappers do; elsewhere msvc_env.cmake is a pass-through.
set(dev_env "")
if(CMAKE_HOST_WIN32 AND CXX MATCHES "[/\\\\]cl\\.exe$" AND NOT DEFINED ENV{VSCMD_ARG_TGT_ARCH})
    set(dev_env "${CMAKE_COMMAND}" -P "${REPO}/cmake/msvc_env.cmake" --)
    message("-- oracle isolation: ${CXX} outside a developer environment; configuring through cmake/msvc_env.cmake")
endif()
execute_process(COMMAND ${dev_env} "${CMAKE_COMMAND}" ${cfg_args}
    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 600)
file(WRITE "${WORK}/configure.log" "${o}${e}")
if(NOT rc EQUAL 0)
    message("${o}${e}")
    message(FATAL_ERROR "oracle isolation: the disposable configure failed (exit ${rc}); log ${WORK}/configure.log")
endif()
message("-- ok   disposable project configured in ${WORK}/build")

function(run_check list out_rc out_text)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DLIST=${list}" "-DROOT=${REPO}" -P "${CHECK}"
        RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
    string(REPLACE "\r\n" "\n" t "${o}${e}")
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_text} "${t}" PARENT_SCOPE)
endfunction()

# planted list: three contaminated targets, each refused by name
run_check("${WORK}/build/oracles/planted.targets" rc text)
file(WRITE "${WORK}/planted-result.txt" "${text}")
message("--- planted list ---\n${text}")
set(refused 0)
foreach(pair "planted_link|links product library mg_core" "planted_include|uses product include directory"
             "planted_utility|includes product header src/core/critical_constants.h")
    string(REPLACE "|" ";" p "${pair}")
    list(GET p 0 t)
    list(GET p 1 why)
    string(FIND "${text}" "oracle independence: ${t}: " pos_t)
    string(FIND "${text}" "${why}" pos_w)
    if(rc EQUAL 0 OR pos_t EQUAL -1 OR pos_w EQUAL -1)
        list(APPEND failures "${t} was not refused for '${why}'")
        message("-- FAIL ${t} refused (${why})")
    else()
        math(EXPR refused "${refused} + 1")
        message("-- ok   ${t} refused (${why})")
    endif()
endforeach()

# clean list: accepted (the guard is not a blanket refusal)
run_check("${WORK}/build/oracles/clean.targets" rc text)
message("--- clean list ---\n${text}")
set(clean 0)
if(rc EQUAL 0 AND text MATCHES "oracle independence: 1 targets, 0 defects")
    set(clean 1)
    message("-- ok   clean_oracle accepted")
else()
    list(APPEND failures "clean_oracle was not accepted (exit ${rc})")
    message("-- FAIL clean_oracle accepted")
endif()

# the repository's real oracle list stays clean
set(real_ok FALSE)
if(NOT EXISTS "${REAL}")
    list(APPEND failures "the real oracle list ${REAL} is missing (oracles not configured); never a pass")
    message("-- FAIL real oracle list present")
else()
    run_check("${REAL}" rc text)
    if(rc EQUAL 0 AND text MATCHES "oracle independence: [1-9][0-9]* targets, 0 defects")
        set(real_ok TRUE)
        message("-- ok   real oracle list clean")
    else()
        list(APPEND failures "the real oracle list is not clean (exit ${rc})")
        message("${text}\n-- FAIL real oracle list clean")
    endif()
endif()

if(failures)
    string(REPLACE ";" "\n  " f "${failures}")
    message(FATAL_ERROR "oracle isolation: FAILED\n  ${f}")
endif()
message("oracle isolation: OK (${refused}/3 contaminated refused, ${clean}/1 clean accepted, real list clean)")
