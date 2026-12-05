# MG-639 build timing runner as a CMake script (MG-864, R6-288): measures configure, clean, no-op and incremental
# build times and the ctest time of one preset in a fresh binary folder.
#
#   cmake -DPRESET=<windows-msvc|windows-msvc-core> -DBINARY_DIR=<new dir> -DLABEL=<name> -DOUT_DIR=<dir>
#         [-DSTEPS=configure,clean-build,...] [-DJOBS=8] [-DSOURCE_ROOT=<checkout>] [-DCONFIG=Release|Debug]
#         [-DTARGET=<target>] [-DCONFIGURE_ARGS=<a;b>] [-DTEST_TOUCH_FILE=..] [-DCORE_TOUCH_FILE=..]
#         [-DHEADER_TOUCH_FILE=..] [-DSTEP_TIMEOUT=14400] -P cmake/build_timing.cmake
#
# Every step is timed with a wall clock; nothing is estimated. Results go to <OUT_DIR>/<LABEL>.json and one log per
# step (<LABEL>-<step>.log, standard output and error together). SOURCE_ROOT measures another checkout (e.g. a clone
# at an earlier revision). The binary folder must be new or already belong to this runner: never the preset's own
# build tree. The incremental steps update the modification time of one file each (content unchanged).
#
# Not measured any more (they need operating-system APIs): the host CPU load and the number of concurrent compiler
# processes during a step. The runner sets no process priority; the programs inherit the caller's priority (start
# the runner itself at below-normal priority to keep a running gate responsive).
# Exit: 0 all steps ok; 1 a step failed (the report is still written); 2 refused before any step.
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/perf_runner_common.cmake")
set(NAME build_timing)

foreach(v PRESET BINARY_DIR LABEL OUT_DIR)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        pr_refuse(${NAME} "${v} is required (see the header of cmake/build_timing.cmake)")
    endif()
endforeach()
if(NOT PRESET MATCHES "^(windows-msvc|windows-msvc-core)$")
    pr_refuse(${NAME} "unknown preset ${PRESET} (windows-msvc or windows-msvc-core)")
endif()
if(NOT DEFINED CONFIG OR CONFIG STREQUAL "")
    set(CONFIG Release)
endif()
if(NOT CONFIG MATCHES "^(Release|Debug)$")
    pr_refuse(${NAME} "unknown configuration ${CONFIG} (Release or Debug)")
endif()
if(NOT DEFINED STEPS OR STEPS STREQUAL "")
    set(STEPS "configure,clean-build,noop-build,touch-test,touch-core,touch-ast,ctest-list,ctest")
endif()
if(NOT DEFINED JOBS OR NOT JOBS MATCHES "^[0-9]+$")
    set(JOBS 8)
endif()
if(NOT DEFINED STEP_TIMEOUT OR NOT STEP_TIMEOUT MATCHES "^[0-9]+$")
    set(STEP_TIMEOUT 14400)
endif()
if(NOT DEFINED TEST_TOUCH_FILE OR TEST_TOUCH_FILE STREQUAL "")
    set(TEST_TOUCH_FILE "tests/core_standalone/main.cpp")
endif()
if(NOT DEFINED CORE_TOUCH_FILE OR CORE_TOUCH_FILE STREQUAL "")
    set(CORE_TOUCH_FILE "src/core/random.cpp")
endif()
if(NOT DEFINED HEADER_TOUCH_FILE OR HEADER_TOUCH_FILE STREQUAL "")
    set(HEADER_TOUCH_FILE "include/midigenesis/mgl/ast.h")
endif()
set(ROOT "${PR_REPO_ROOT}")
if(DEFINED SOURCE_ROOT AND NOT SOURCE_ROOT STREQUAL "")
    set(ROOT "${SOURCE_ROOT}")
    pr_abs(ROOT "${PR_REPO_ROOT}")
endif()
if(NOT IS_DIRECTORY "${ROOT}")
    pr_refuse(${NAME} "source root not found: ${ROOT}")
endif()
pr_abs(BINARY_DIR "${ROOT}")
pr_abs(OUT_DIR "${ROOT}")
string(REGEX REPLACE "/+$" "" BINARY_DIR "${BINARY_DIR}")
foreach(own build/windows-msvc build/windows-msvc-core build/windows-msvc-vs2022 build/windows-msvc-core-vs2022)
    if(BINARY_DIR STREQUAL "${ROOT}/${own}")
        pr_refuse(${NAME} "refusing the preset's own build tree ${own}")
    endif()
endforeach()

string(REPLACE "," ";" STEP_LIST "${STEPS}")
set(_steps "")
foreach(s IN LISTS STEP_LIST)
    string(STRIP "${s}" s)
    if(s STREQUAL "")
        continue()
    endif()
    if(NOT s MATCHES "^(configure|clean-build|noop-build|touch-test|touch-core|touch-ast|ctest-list|ctest)$")
        pr_refuse(${NAME} "unknown step ${s}")
    endif()
    list(APPEND _steps "${s}")
endforeach()
set(STEP_LIST "${_steps}")
if("configure" IN_LIST STEP_LIST AND EXISTS "${BINARY_DIR}/CMakeCache.txt")
    pr_refuse(${NAME} "${BINARY_DIR} is not fresh: the configure step measures a new tree")
endif()
foreach(pair "touch-test=TEST_TOUCH_FILE" "touch-core=CORE_TOUCH_FILE" "touch-ast=HEADER_TOUCH_FILE")
    string(REPLACE "=" ";" pair "${pair}")
    list(GET pair 0 step)
    list(GET pair 1 var)
    if(step IN_LIST STEP_LIST AND NOT EXISTS "${ROOT}/${${var}}")
        pr_refuse(${NAME} "touch file not found: ${${var}}")
    endif()
endforeach()
file(MAKE_DIRECTORY "${OUT_DIR}")

set(BUILD_ARGS --build "${BINARY_DIR}" --config "${CONFIG}" -j "${JOBS}")
if(NOT "${TARGET}" STREQUAL "")
    list(APPEND BUILD_ARGS --target "${TARGET}")
endif()
set(CTEST_FILTER "")
if(PRESET STREQUAL "windows-msvc-core")
    set(CTEST_FILTER -E "^(governance|docs)\\.")
endif()

set(STEP_JSON "")
set(FAILED 0)
# run_step(<name> <exe> <args>...): times one program, appends its JSON entry, sets LAST_RC.
function(run_step name exe)
    set(log "${OUT_DIR}/${LABEL}-${name}.log")
    pr_utc(started "%Y-%m-%dT%H:%M:%SZ")
    pr_now_us(t0)
    execute_process(COMMAND "${exe}" ${ARGN} WORKING_DIRECTORY "${ROOT}" OUTPUT_FILE "${log}" ERROR_FILE "${log}"
        RESULT_VARIABLE rc TIMEOUT ${STEP_TIMEOUT})
    pr_now_us(t1)
    pr_seconds(secs ${t0} ${t1} 1)
    list(JOIN ARGN " " args_text)
    pr_json_string(command_json "${exe} ${args_text}")
    if("${rc}" MATCHES "^-?[0-9]+$")
        set(rc_json "${rc}")
    else()
        pr_json_string(rc_json "${rc}")
    endif()
    get_filename_component(log_name "${log}" NAME)
    pr_json_string(log_json "${log_name}")
    set(entry "{\"step\": \"${name}\", \"command\": ${command_json}, \"exit_code\": ${rc_json}, \"started_utc\": \"${started}\", \"seconds\": ${secs}, \"log\": ${log_json}}")
    if(STEP_JSON STREQUAL "")
        set(STEP_JSON "${entry}" PARENT_SCOPE)
    else()
        set(STEP_JSON "${STEP_JSON},
    ${entry}" PARENT_SCOPE)
    endif()
    set(LAST_RC "${rc}" PARENT_SCOPE)
    if(NOT "${rc}" STREQUAL "0")
        math(EXPR f "${FAILED} + 1")
        set(FAILED ${f} PARENT_SCOPE)
    endif()
    pr_say("${name} exit=${rc} ${secs} s")
endfunction()

foreach(s IN LISTS STEP_LIST)
    if(s STREQUAL "configure")
        run_step(configure "${CMAKE_COMMAND}" --preset "${PRESET}" -B "${BINARY_DIR}" ${CONFIGURE_ARGS})
    elseif(s STREQUAL "clean-build" OR s STREQUAL "noop-build")
        run_step(${s} "${CMAKE_COMMAND}" ${BUILD_ARGS})
    elseif(s MATCHES "^touch-")
        if(s STREQUAL "touch-test")
            set(f "${TEST_TOUCH_FILE}")
        elseif(s STREQUAL "touch-core")
            set(f "${CORE_TOUCH_FILE}")
        else()
            set(f "${HEADER_TOUCH_FILE}")
        endif()
        file(TOUCH_NOCREATE "${ROOT}/${f}")
        run_step(${s} "${CMAKE_COMMAND}" ${BUILD_ARGS})
    elseif(s STREQUAL "ctest-list")
        run_step(ctest-list "${CMAKE_CTEST_COMMAND}" --test-dir "${BINARY_DIR}" -C "${CONFIG}" -N ${CTEST_FILTER})
    elseif(s STREQUAL "ctest")
        run_step(ctest "${CMAKE_CTEST_COMMAND}" --test-dir "${BINARY_DIR}" -C "${CONFIG}" -j "${JOBS}" --timeout 600
            --output-on-failure --no-tests=error ${CTEST_FILTER})
    endif()
    if(NOT "${LAST_RC}" STREQUAL "0" AND s MATCHES "^(configure|clean-build)$")
        pr_say("stopping: ${s} failed (exit ${LAST_RC})")
        break()
    endif()
endforeach()

# Visual Studio solution counts (null when the generator writes no .slnx).
set(projects null)
set(autogen null)
file(GLOB slnx LIST_DIRECTORIES false "${BINARY_DIR}/*.slnx")
if(slnx)
    list(GET slnx 0 sln)
    file(READ "${sln}" text)
    string(REGEX MATCHALL "Path=\"[^\"]+\\.vcxproj\"" all "${text}")
    list(LENGTH all projects)
    string(REGEX MATCHALL "Path=\"[^\"]+_autogen(_timestamp_deps)?\\.vcxproj\"" ag "${text}")
    list(LENGTH ag autogen)
endif()
set(cache_status "")
if(EXISTS "${BINARY_DIR}/CMakeCache.txt")
    file(STRINGS "${BINARY_DIR}/CMakeCache.txt" m REGEX "^MG_COMPILER_CACHE_STATUS:[A-Z]+=")
    if(m)
        list(GET m 0 l)
        string(REGEX REPLACE "^MG_COMPILER_CACHE_STATUS:[A-Z]+=" "" cache_status "${l}")
    endif()
endif()
pr_git(revision "${ROOT}" rev-parse HEAD)
set(dirty_json null)
if(NOT revision STREQUAL "")
    pr_git(dirty "${ROOT}" status --porcelain --untracked-files=no)
    if(dirty STREQUAL "")
        set(dirty_json false)
    else()
        set(dirty_json true)
    endif()
endif()
pr_logical_processors(lp)
list(JOIN CONFIGURE_ARGS " " cargs)

pr_json_string(j_label "${LABEL}")
pr_json_string(j_target "${TARGET}")
pr_json_string(j_cargs "${cargs}")
pr_json_value(j_rev "${revision}")
pr_json_string(j_bin "${BINARY_DIR}")
pr_json_value(j_cache "${cache_status}")
set(steps_text "${STEP_JSON}")
set(report "{
  \"label\": ${j_label},
  \"preset\": \"${PRESET}\",
  \"configuration\": \"${CONFIG}\",
  \"target\": ${j_target},
  \"configure_args\": ${j_cargs},
  \"jobs\": ${JOBS},
  \"priority\": \"inherited\",
  \"source_revision\": ${j_rev},
  \"source_dirty\": ${dirty_json},
  \"binary_dir\": ${j_bin},
  \"logical_processors\": ${lp},
  \"vs_projects\": ${projects},
  \"autogen_projects\": ${autogen},
  \"compiler_cache_status\": ${j_cache},
  \"steps\": [
    ${steps_text}
  ]
}
")
string(JSON _check ERROR_VARIABLE jerr TYPE "${report}" steps)
if(jerr)
    pr_say("${NAME}: internal error, report is not valid JSON: ${jerr}")
    pr_exit(1)
endif()
file(WRITE "${OUT_DIR}/${LABEL}.json" "${report}")
pr_say("wrote ${OUT_DIR}/${LABEL}.json (projects=${projects} autogen=${autogen})")
if(FAILED GREATER 0)
    pr_exit(1)
endif()
pr_exit(0)
