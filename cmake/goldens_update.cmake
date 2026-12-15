# The one front end for regenerating golden classes (MG-651, RP-170 P2/P3; ported from scripts/update_goldens.py by
# MG-859). Runs the programs; `mg_repo_check goldens update --step ...` makes every decision and writes every
# golden, snapshot and report.
#
#   cmake -DREASON=TEXT [-DCLASS=mcp,regression,journeys,catalogs,pins] [-DBUILD_DIR=DIR] [-DCONFIG=Release]
#         [-DREPORT=FILE] [-DPYTHON=EXE] [-DROOT=DIR] [-DMCP_SERVER="exe|arg|..."] [-DVERSION=X]
#         [-DREPO_CHECK=mg_repo_check] [-DWORK=DIR]
#         -P cmake/goldens_update.cmake
#   cmake -DCHECK_PINS=ON [-DROOT=DIR] -P cmake/goldens_update.cmake
#
# Classes (default all, in this order): mcp (tests/fixtures/mcp/interop goldens and tools.catalog.txt, written by
# tests/cmake/mcp_stdio_test.cmake in write mode from the built midigenesis_mcp), regression (`regression_tool check`;
# only when it fails `regression_tool repin` writes a new library version with the reason), journeys
# (`round5_journeys_check --write-oracles`), catalogs (C7: the studio catalogs from the built mg_core_tests, midigenesis
# and midigenesis_ws: tests/resources/generated/reference/cli/command-catalog.md, the CLI reference (cli-reference.md), studio-action-audit.json/.md and the generated api block
# of scripts/experiments/studio.py; PYTHON or python on PATH), pins (tests/fixtures/pins-manifest.json). Refusals exit 2 and write
# nothing: missing or empty REASON, an unknown class, a dirty tree, a missing or stale binary. MCP_SERVER replaces the
# command that serves MCP (planted tests); staleness is still judged on the build folder's midigenesis_mcp. The JSON
# diff report (mg.goldens.report/1) goes to REPORT (default out/goldens-report.json under the root). CHECK_PINS checks
# the manifest against the tree (exit 0 OK, 1 problems). Offline: local git and the built programs only.
# Portable: execute_process only; no cmd or powershell.
cmake_minimum_required(VERSION 3.25)

get_filename_component(_gu_src "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT DEFINED ROOT OR ROOT STREQUAL "")
    set(ROOT "${_gu_src}")
endif()
get_filename_component(ROOT "${ROOT}" ABSOLUTE)
if(NOT DEFINED CONFIG OR CONFIG STREQUAL "")
    set(CONFIG Release)
endif()
if(NOT DEFINED BUILD_DIR OR BUILD_DIR STREQUAL "")
    set(_gu_build "${ROOT}/build/windows-msvc")
else()
    get_filename_component(_gu_build "${BUILD_DIR}" ABSOLUTE)
endif()

function(_gu_exit code)
    if(code EQUAL 0)
        return()
    endif()
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.29)
        cmake_language(EXIT ${code})
    endif()
    message(FATAL_ERROR "exit code ${code}")
endfunction()

function(_gu_say text)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "${text}")
endfunction()

if(NOT DEFINED REPO_CHECK OR REPO_CHECK STREQUAL "")
    foreach(_cand "${_gu_src}/build/windows-msvc/${CONFIG}/mg_repo_check.exe" "${_gu_src}/build/windows-msvc/${CONFIG}/mg_repo_check"
                  "${_gu_build}/${CONFIG}/mg_repo_check.exe" "${_gu_build}/${CONFIG}/mg_repo_check")
        if(EXISTS "${_cand}")
            set(REPO_CHECK "${_cand}")
            break()
        endif()
    endforeach()
    if(NOT REPO_CHECK)
        find_program(REPO_CHECK mg_repo_check)
    endif()
    if(NOT REPO_CHECK)
        _gu_say("update_goldens: FAIL mg_repo_check not found; build it (cmake --build --preset windows-msvc-release --target mg_repo_check) or pass -DREPO_CHECK")
        _gu_exit(1)
    endif()
endif()
find_program(_gu_git git)

if(NOT DEFINED WORK OR WORK STREQUAL "")
    foreach(_v TMPDIR TEMP TMP)
        if(DEFINED ENV{${_v}} AND IS_DIRECTORY "$ENV{${_v}}")
            file(TO_CMAKE_PATH "$ENV{${_v}}" WORK)
            break()
        endif()
    endforeach()
    if(NOT WORK)
        set(WORK "${CMAKE_CURRENT_BINARY_DIR}")
    endif()
endif()
file(TO_CMAKE_PATH "${WORK}" WORK)
string(RANDOM LENGTH 10 ALPHABET 0123456789abcdef _gu_tag)
set(_gu_work "${WORK}/mg_goldens_${_gu_tag}")
file(MAKE_DIRECTORY "${_gu_work}")

# Repository file list (git ls-files --cached --others --exclude-standard at the top level, the repo_files rule).
function(_gu_list_files out_var)
    set(${out_var} "" PARENT_SCOPE)
    if(NOT _gu_git)
        return()
    endif()
    execute_process(COMMAND "${_gu_git}" -C "${ROOT}" rev-parse --show-toplevel
        RESULT_VARIABLE rc OUTPUT_VARIABLE top ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT rc EQUAL 0 OR top STREQUAL "")
        return()
    endif()
    get_filename_component(top "${top}" ABSOLUTE)
    get_filename_component(root_real "${ROOT}" REALPATH)
    get_filename_component(top_real "${top}" REALPATH)
    string(TOLOWER "${root_real}" a)
    string(TOLOWER "${top_real}" b)
    if(NOT a STREQUAL b)
        return()
    endif()
    string(RANDOM LENGTH 6 ALPHABET 0123456789abcdef t)
    set(f "${_gu_work}/files-${t}.lst")
    execute_process(COMMAND "${_gu_git}" -C "${ROOT}" -c core.quotepath=off ls-files -z --cached --others --exclude-standard
        OUTPUT_FILE "${f}" RESULT_VARIABLE rc ERROR_QUIET)
    if(rc EQUAL 0)
        set(${out_var} --files "${f}" PARENT_SCOPE)
    endif()
endfunction()

function(_gu_finish code)
    file(REMOVE_RECURSE "${_gu_work}")
    _gu_exit(${code})
endfunction()

if(CHECK_PINS)
    _gu_list_files(files_args)
    execute_process(COMMAND "${REPO_CHECK}" goldens check-pins --root "${ROOT}" ${files_args} RESULT_VARIABLE rc)
    _gu_finish(${rc})
    return()
endif()

# ---- 1. git data
set(_gu_status "${_gu_work}/status.txt")
set(_gu_status_err "${_gu_work}/status.err")
set(_gu_tracked "${_gu_work}/tracked.txt")
set(_gu_status_rc 1)
if(_gu_git)
    execute_process(COMMAND "${_gu_git}" -C "${ROOT}" status --porcelain --untracked-files=all
        OUTPUT_FILE "${_gu_status}" ERROR_FILE "${_gu_status_err}" RESULT_VARIABLE _gu_status_rc)
    execute_process(COMMAND "${_gu_git}" -C "${ROOT}" -c core.quotepath=off ls-files
        OUTPUT_FILE "${_gu_tracked}" ERROR_QUIET RESULT_VARIABLE _gu_rc)
else()
    file(WRITE "${_gu_status_err}" "git not found")
endif()

# ---- 2. preflight (refusals exit 2 and write nothing in the tree)
set(_gu_snap "${_gu_work}/snapshot")
set(_gu_plan "${_gu_work}/plan.txt")
set(_gu_args --root "${ROOT}" --build-dir "${_gu_build}" --config "${CONFIG}" --status "${_gu_status}"
    --status-rc "${_gu_status_rc}" --status-err "${_gu_status_err}" --tracked "${_gu_tracked}" --snapshot "${_gu_snap}"
    --plan "${_gu_plan}")
if(DEFINED CLASS AND NOT CLASS STREQUAL "")
    list(APPEND _gu_args --class "${CLASS}")
endif()
if(DEFINED VERSION AND NOT VERSION STREQUAL "")
    list(APPEND _gu_args --version "${VERSION}")
endif()
if(DEFINED MCP_SERVER AND NOT MCP_SERVER STREQUAL "")
    list(APPEND _gu_args --mcp-server "${MCP_SERVER}")
endif()
# The reason goes last as its own quoted argument: an empty list element would be dropped.
if(DEFINED REASON)
    execute_process(COMMAND "${REPO_CHECK}" goldens update --step preflight ${_gu_args} --reason "${REASON}" RESULT_VARIABLE rc)
else()
    execute_process(COMMAND "${REPO_CHECK}" goldens update --step preflight ${_gu_args} RESULT_VARIABLE rc)
endif()
if(NOT rc EQUAL 0)
    _gu_finish(${rc})
    return()
endif()
file(STRINGS "${_gu_plan}" _gu_plan_lines)
foreach(_l IN LISTS _gu_plan_lines)
    string(FIND "${_l}" "=" _eq)
    string(SUBSTRING "${_l}" 0 ${_eq} _k)
    math(EXPR _s "${_eq} + 1")
    string(SUBSTRING "${_l}" ${_s} -1 _v)
    set(_gu_p_${_k} "${_v}")
endforeach()
string(REPLACE "," ";" _gu_classes "${_gu_p_classes}")
set(_gu_written "${_gu_snap}/written.txt")

# ---- 3. classes, in the given order
foreach(_cls IN LISTS _gu_classes)
    if(_cls STREQUAL "mcp")
        set(_stage "${_gu_work}/mcp")
        file(MAKE_DIRECTORY "${_stage}")
        set(_sessions "${_gu_p_sessions}")
        set(_oversized "${_gu_p_oversized}")
        foreach(_name IN LISTS _sessions)
            set(_extra "")
            if(_name IN_LIST _oversized)
                set(_extra -DMAKE_OVERSIZED=1)
            endif()
            execute_process(COMMAND "${CMAKE_COMMAND}" "-DEXE=${_gu_p_server_exe}"
                    "-DINPUT=${ROOT}/tests/fixtures/mcp/interop/${_name}.in.jsonl" "-DVERSION=${_gu_p_version}"
                    "-DSERVER_ARGS=${_gu_p_server_args}" "-DHEADER_DIR=${ROOT}/include"
                    "-DWRITE_EXPECTED=${_stage}/${_name}.expected.jsonl" "-DWRITE_TOOLS=${_stage}/${_name}.tools" ${_extra}
                    -P "${ROOT}/tests/cmake/mcp_stdio_test.cmake"
                WORKING_DIRECTORY "${_stage}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 1800)
            if(NOT rc EQUAL 0)
                _gu_say("update_goldens: FAIL mcp session ${_name} failed:\n${out}${err}")
                _gu_finish(1)
                return()
            endif()
        endforeach()
        execute_process(COMMAND "${REPO_CHECK}" goldens update --step mcp --root "${ROOT}" --stage "${_stage}"
            --written "${_gu_written}" RESULT_VARIABLE rc)
    elseif(_cls STREQUAL "regression")
        set(_reg "${ROOT}/tests/fixtures/regression")
        execute_process(COMMAND "${_gu_p_tests_exe}" regression_tool check "${ROOT}"
            RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET TIMEOUT 1800)
        if(NOT rc EQUAL 0)
            execute_process(COMMAND "${_gu_p_tests_exe}" regression_tool repin "${ROOT}" --out-dir "${_reg}" --reason "${REASON}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 1800)
            if(NOT rc EQUAL 0)
                _gu_say("update_goldens: FAIL regression_tool repin failed (exit ${rc}):\n${out}${err}")
                _gu_finish(1)
                return()
            endif()
        endif()
        file(GLOB _libs RELATIVE "${ROOT}" "${_reg}/library_v*.txt")
        list(SORT _libs)
        foreach(_f IN LISTS _libs)
            file(APPEND "${_gu_written}" "${_f}\n")
        endforeach()
        set(rc 0)
    elseif(_cls STREQUAL "journeys")
        set(_fx "${ROOT}/tests/fixtures/round5_journeys")
        execute_process(COMMAND "${_gu_p_tests_exe}" round5_journeys_check "${_fx}" --write-oracles "${_fx}/oracles"
            WORKING_DIRECTORY "${ROOT}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 1800)
        if(NOT rc EQUAL 0)
            _gu_say("update_goldens: FAIL round5_journeys_check --write-oracles failed (exit ${rc}):\n${out}${err}")
            _gu_finish(1)
            return()
        endif()
        file(GLOB _orc RELATIVE "${ROOT}" "${_fx}/oracles/*.json")
        list(SORT _orc)
        foreach(_f IN LISTS _orc)
            file(APPEND "${_gu_written}" "${_f}\n")
        endforeach()
    elseif(_cls STREQUAL "catalogs")
        # C7: every studio catalog from the built programs in one go: the command catalog page, the studio action
        # audit, the evidence pack's CLI reference (MG-916) and the Python client's generated api block (studio.py
        # client-api write).
        if(NOT DEFINED PYTHON OR PYTHON STREQUAL "")
            find_program(PYTHON NAMES python3 python)
        endif()
        if(NOT PYTHON)
            _gu_say("update_goldens: FAIL python not found for studio.py client-api write; pass -DPYTHON")
            _gu_finish(1)
            return()
        endif()
        get_filename_component(_ws_dir "${_gu_p_ws_exe}" DIRECTORY)
        set(_steps
            "command catalog|${_gu_p_tests_exe}|r6_studio_catalog_check|docs|${ROOT}/tests/resources/generated/reference/cli/command-catalog.md|--write"
            "cli reference|${_gu_p_tests_exe}|r6_studio_catalog_check|cli_reference|${ROOT}/tests/resources/generated/reference/cli/cli-reference.md|--write"
            "studio action audit|${CMAKE_COMMAND}|-DMG_EXE=${_gu_p_mg_exe}|-DMG_WS_EXE=${_gu_p_ws_exe}|-DRC_EXE=${REPO_CHECK}|-DROOT=${ROOT}|-DWORK=${_gu_work}/audit|-DMODE=write|-P|${ROOT}/tests/cli/studio/audit/studio_action_audit.cmake"
            "client api|${CMAKE_COMMAND}|-E|env|QT_QPA_PLATFORM=offscreen|${PYTHON}|-I|${ROOT}/scripts/experiments/studio.py|client-api|write|--bin|${_ws_dir}")
        # Frozen files are never written (frozen.write_refused, tests/governance/frozen/frozen-paths.tsv).
        include("${CMAKE_CURRENT_LIST_DIR}/frozen_paths.cmake")
        mg_frozen_refuse("${ROOT}" tests/resources/generated/reference/cli/command-catalog.md
                       tests/resources/generated/reference/cli/cli-reference.md
                       tests/resources/generated/reference/cli/studio-action-audit.json
                       tests/resources/generated/reference/cli/studio-action-audit.md scripts/experiments/studio.py)
        foreach(_step IN LISTS _steps)
            string(REPLACE "|" ";" _cmd "${_step}")
            list(POP_FRONT _cmd _what)
            execute_process(COMMAND ${_cmd} WORKING_DIRECTORY "${ROOT}" RESULT_VARIABLE rc OUTPUT_VARIABLE out
                ERROR_VARIABLE err TIMEOUT 1800)
            if(NOT rc EQUAL 0)
                _gu_say("update_goldens: FAIL ${_what} write failed (exit ${rc}):
${out}${err}")
                _gu_finish(1)
                return()
            endif()
        endforeach()
        foreach(_f tests/resources/generated/reference/cli/command-catalog.md tests/resources/generated/reference/cli/cli-reference.md
                   tests/resources/generated/reference/cli/studio-action-audit.json
                   tests/resources/generated/reference/cli/studio-action-audit.md scripts/experiments/studio.py)
            file(APPEND "${_gu_written}" "${_f}
")
        endforeach()
    elseif(_cls STREQUAL "pins")
        _gu_list_files(files_args)
        execute_process(COMMAND "${REPO_CHECK}" goldens update --step pins --root "${ROOT}" ${files_args}
            --written "${_gu_written}" RESULT_VARIABLE rc)
    endif()
    if(NOT rc EQUAL 0)
        _gu_finish(${rc})
        return()
    endif()
endforeach()

# ---- 4. report
set(_gu_rev "")
if(_gu_git)
    execute_process(COMMAND "${_gu_git}" -C "${ROOT}" rev-parse HEAD RESULT_VARIABLE rc OUTPUT_VARIABLE _gu_rev
        ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT rc EQUAL 0)
        set(_gu_rev "")
    endif()
endif()
set(_gu_rep_args "")
if(DEFINED REPORT AND NOT REPORT STREQUAL "")
    set(_gu_rep_args --report "${REPORT}")
endif()
execute_process(COMMAND "${REPO_CHECK}" goldens update --step report --root "${ROOT}" --snapshot "${_gu_snap}"
    --written "${_gu_written}" --reason "${REASON}" --revision "${_gu_rev}" --class "${_gu_p_classes}" ${_gu_rep_args}
    RESULT_VARIABLE rc)
_gu_finish(${rc})
