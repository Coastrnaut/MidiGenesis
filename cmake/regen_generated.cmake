# Regenerate the checked-in generated files in one go (build engineer 2026-12-07, lead decision: agents no longer
# regenerate these on their group branches; the lead regenerates them once on main after each merge, in one commit).
#
#   cmake [-DBUILD_DIR=<dir>] [-DCONFIG=Release] [-DPYTHON=<exe>] [-DBUILD=ON|OFF] -P cmake/regen_generated.cmake
#   cmake -DACTION=check-labels [-DBUILD_DIR=<dir>] [-DCONFIG=Release] -P cmake/regen_generated.cmake
#
# Files written in place (all from the built programs; offline, no provider):
#   tests/resources/generated/reference/cli/command-catalog.md               mg_core_tests r6_studio_catalog_check docs ... --write
#   tests/resources/generated/reference/cli/studio-action-audit.json, .md     tests/cli/studio/audit/studio_action_audit.cmake MODE=write
#   scripts/experiments/studio.py (generated api block)      studio.py client-api write --bin <dir of midigenesis_ws>
#   tests/cli/studio/parity/parity-map.json, tests/resources/generated/reference/cli/parity-report.md mg_core_tests r6_cli_parity_check map <root> --write
#   tests/resources/generated/reference/cli/cli-reference.md   mg_core_tests r6_studio_catalog_check cli_reference ... --write (MG-964)
#   tests/resources/generated/reference/interfaces/interface-index.json   tests/governance/interface_index/interface_index.cmake MODE=write (MG-3694; last: it reads the audit and parity map)
# The first three are the `catalogs` class of cmake/goldens_update.cmake, run here without its clean-tree refusal so a
# partial run can simply be repeated. tests/fixtures/pins-manifest.json is NOT regenerated here: a new pin needs its
# class and reason from the feature's author, and governance.r6_pin_manifest guards determinism values, so it keeps
# running on branches.
#
# Staleness checks of exactly these files carry the CTest label `generated-staleness` (the list below); agents run
# `ctest ... -LE generated-staleness` on group branches, and the gate runs every check on main unchanged.
# ACTION=check-labels compares the labelled tests of a configured build with that list (governance.generated_staleness_labels).
#
# BUILD_DIR defaults to build/windows-msvc-ninja when it exists, else build/windows-msvc. BUILD=ON (default) first
# builds the programs the generators need (`cmake --build <dir> --config <CONFIG> --target ...`); BUILD=OFF uses them
# as they are. Portable rule: standard CMake only (execute_process); no shell.
cmake_minimum_required(VERSION 3.25)

set(MG_GENERATED_STALENESS_TESTS
    governance.r6_studio_catalog_docs
    governance.r6_studio_action_audit
    governance.r6_studio_client_catalog
    governance.r6_cli_parity
    governance.r6_cli_reference_complete
    governance.r6_studio_cli_reference
    governance.interface_index)

get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT DEFINED CONFIG OR CONFIG STREQUAL "")
    set(CONFIG Release)
endif()
if(NOT DEFINED ACTION OR ACTION STREQUAL "")
    set(ACTION regen)
endif()
if(NOT DEFINED BUILD_DIR OR BUILD_DIR STREQUAL "")
    if(EXISTS "${ROOT}/build/windows-msvc-ninja/CMakeCache.txt")
        set(BUILD_DIR "${ROOT}/build/windows-msvc-ninja")
    else()
        set(BUILD_DIR "${ROOT}/build/windows-msvc")
    endif()
endif()
get_filename_component(BUILD_DIR "${BUILD_DIR}" ABSOLUTE)
if(NOT EXISTS "${BUILD_DIR}/CMakeCache.txt")
    message(FATAL_ERROR "regen_generated: ${BUILD_DIR} is not a configured build folder; pass -DBUILD_DIR")
endif()

if(ACTION STREQUAL "check-labels")
    execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${BUILD_DIR}" -C "${CONFIG}" -N -L "^generated-staleness$"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "regen_generated: ctest -N failed (${rc}): ${out}${err}")
    endif()
    string(REGEX MATCHALL "Test +#[0-9]+: [^\n]+" lines "${out}")
    set(found "")
    foreach(l IN LISTS lines)
        string(REGEX REPLACE "Test +#[0-9]+: " "" n "${l}")
        string(STRIP "${n}" n)
        list(APPEND found "${n}")
    endforeach()
    list(SORT found)
    set(want ${MG_GENERATED_STALENESS_TESTS})
    list(SORT want)
    if(NOT found STREQUAL want)
        message(FATAL_ERROR "regen_generated: labelled tests differ from the list\n  labelled: ${found}\n  list:     ${want}")
    endif()
    list(LENGTH want n)
    message("generated-staleness labels: OK (${n} tests)")
    return()
elseif(NOT ACTION STREQUAL "regen")
    message(FATAL_ERROR "regen_generated: ACTION must be regen or check-labels, got '${ACTION}'")
endif()

if(NOT DEFINED PYTHON OR PYTHON STREQUAL "")
    find_program(PYTHON NAMES python3 python)
endif()
if(NOT PYTHON)
    message(FATAL_ERROR "regen_generated: python not found (studio.py and evidence.py writers); pass -DPYTHON")
endif()

if(NOT DEFINED BUILD OR BUILD)
    message(STATUS "regen_generated: building the generator programs in ${BUILD_DIR} (${CONFIG})")
    execute_process(COMMAND "${CMAKE_COMMAND}" --build "${BUILD_DIR}" --config "${CONFIG}"
                            --target mg_core_tests midigenesis midigenesis_ws mg_repo_check
                    RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "regen_generated: build failed (${rc})")
    endif()
endif()

function(_rg_exe var name)
    foreach(c "${BUILD_DIR}/${CONFIG}/${name}.exe" "${BUILD_DIR}/${CONFIG}/${name}" "${BUILD_DIR}/${name}.exe"
              "${BUILD_DIR}/${name}")
        if(EXISTS "${c}")
            set(${var} "${c}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
    message(FATAL_ERROR "regen_generated: ${name} not built in ${BUILD_DIR} (${CONFIG})")
endfunction()
_rg_exe(TESTS_EXE mg_core_tests)
_rg_exe(MG_EXE midigenesis)
_rg_exe(WS_EXE midigenesis_ws)
_rg_exe(RC_EXE mg_repo_check)
get_filename_component(WS_DIR "${WS_EXE}" DIRECTORY)
set(WORK "${BUILD_DIR}/regen_generated")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

set(_steps
    "command catalog|${TESTS_EXE}|r6_studio_catalog_check|docs|${ROOT}/tests/resources/generated/reference/cli/command-catalog.md|--write"
    "studio action audit|${CMAKE_COMMAND}|-DMG_EXE=${MG_EXE}|-DMG_WS_EXE=${WS_EXE}|-DRC_EXE=${RC_EXE}|-DROOT=${ROOT}|-DWORK=${WORK}/audit|-DMODE=write|-P|${ROOT}/tests/cli/studio/audit/studio_action_audit.cmake"
    "studio.py client api|${CMAKE_COMMAND}|-E|env|QT_QPA_PLATFORM=offscreen|${PYTHON}|-I|${ROOT}/scripts/experiments/studio.py|client-api|write|--bin|${WS_DIR}"
    "parity map and report|${TESTS_EXE}|r6_cli_parity_check|map|${ROOT}|--write"
    "CLI reference|${TESTS_EXE}|r6_studio_catalog_check|cli_reference|${ROOT}/tests/resources/generated/reference/cli/cli-reference.md|--write"
    "interface index|${CMAKE_COMMAND}|-DRUNNER=${TESTS_EXE}|-DRC_EXE=${RC_EXE}|-DROOT=${ROOT}|-DWORK=${WORK}/interfaces|-DMODE=write|-P|${ROOT}/tests/governance/interface_index/interface_index.cmake")
# Frozen files are never written (stable refusal frozen.write_refused, tests/governance/frozen/frozen-paths.tsv).
include("${CMAKE_CURRENT_LIST_DIR}/frozen_paths.cmake")
mg_frozen_refuse("${ROOT}" tests/resources/generated/reference/cli/command-catalog.md
               tests/resources/generated/reference/cli/studio-action-audit.json
               tests/resources/generated/reference/cli/studio-action-audit.md scripts/experiments/studio.py
               tests/cli/studio/parity/parity-map.json tests/resources/generated/reference/cli/parity-report.md
               tests/resources/generated/reference/cli/cli-reference.md
               tests/resources/generated/reference/interfaces/interface-index.json)
foreach(_step IN LISTS _steps)
    string(REPLACE "|" ";" _cmd "${_step}")
    list(POP_FRONT _cmd _what)
    execute_process(COMMAND ${_cmd} WORKING_DIRECTORY "${ROOT}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err
                    TIMEOUT 1800)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "regen_generated: ${_what} failed (exit ${rc}):\n${out}${err}")
    endif()
    message(STATUS "regen_generated: ${_what} written")
endforeach()
message("regen_generated: OK (6 generators; commit the changed files in one commit)")
