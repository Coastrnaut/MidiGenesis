# MG-1184: CTest driver of `mg_repo_check round-wording` on the planted tree tests/governance/r8/round_wording/tree.
#   - the inventory equals round_wording/expected.tsv byte for byte (one planted row of every class and kind);
#   - the summary equals round_wording/expected-summary.txt;
#   - each planted bad allow-list in round_wording/bad/ (and a missing file) stops the command with exit code 2 and
#     its message.
#
#   cmake -DREPO_CHECK=<mg_repo_check> -DLEDGER=<mg_ledger> -DSRC=<repo root> -DMODE=inventory -P round_wording.cmake
# Included from tests/governance/CMakeLists.txt (not script mode), the file registers its CTest entries instead.
cmake_minimum_required(VERSION 3.25)

if(NOT CMAKE_SCRIPT_MODE_FILE)
    add_test(NAME governance.round_wording_inventory COMMAND ${CMAKE_COMMAND}
        "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DLEDGER=$<TARGET_FILE:mg_ledger>" "-DSRC=${PROJECT_SOURCE_DIR}"
        -DMODE=inventory -P "${CMAKE_CURRENT_LIST_FILE}")
    set_tests_properties(governance.round_wording_inventory PROPERTIES LABELS governance TIMEOUT 300
        PASS_REGULAR_EXPRESSION "round wording inventory: OK")
    return()
endif()

set(_dir "${SRC}/tests/governance/r8/round_wording")
set(_tree "${_dir}/tree")
set(_common --root "${_tree}" --allow-list "${_dir}/allow.tsv" --ledger-tool "${LEDGER}")

function(rw_fail msg)
    message(FATAL_ERROR "round wording: ${msg}")
endfunction()

# Runs the tool; sets RW_RC and RW_OUT in the caller.
function(rw_run)
    execute_process(COMMAND "${REPO_CHECK}" round-wording ${ARGN} RESULT_VARIABLE _rc OUTPUT_VARIABLE _out
                    ERROR_VARIABLE _err)
    string(REPLACE "\r\n" "\n" _out "${_out}")
    set(RW_RC "${_rc}" PARENT_SCOPE)
    set(RW_OUT "${_out}${_err}" PARENT_SCOPE)
endfunction()

function(rw_expect_file actual expected_file label)
    file(READ "${expected_file}" _want)
    string(REPLACE "\r\n" "\n" _want "${_want}")
    if(NOT actual STREQUAL _want)
        rw_fail("${label} differs from ${expected_file}\n--- got ---\n${actual}\n--- want ---\n${_want}")
    endif()
endfunction()

if(MODE STREQUAL "inventory")
    rw_run(--inventory ${_common})
    if(NOT RW_RC EQUAL 0)
        rw_fail("inventory exit ${RW_RC}: ${RW_OUT}")
    endif()
    rw_expect_file("${RW_OUT}" "${_dir}/expected.tsv" "inventory")

    rw_run(--summary ${_common})
    if(NOT RW_RC EQUAL 0)
        rw_fail("summary exit ${RW_RC}: ${RW_OUT}")
    endif()
    rw_expect_file("${RW_OUT}" "${_dir}/expected-summary.txt" "summary")

    # bad allow-lists: file name -> expected message part
    set(_bad
        "empty-reason.tsv|: empty reason"
        "unknown-reason.tsv|: unknown reason 'because'"
        "unknown-kind.tsv|: unknown kind 'glob'"
        "duplicate.tsv|: duplicate row file kept/old.md"
        "orphan-name.tsv|name row 'other.md' is not the last part of a file or folder row"
        "missing.tsv|cannot read allow-list")
    foreach(_case IN LISTS _bad)
        string(FIND "${_case}" "|" _bar)
        string(SUBSTRING "${_case}" 0 ${_bar} _file)
        math(EXPR _from "${_bar} + 1")
        string(SUBSTRING "${_case}" ${_from} -1 _msg)
        rw_run(--inventory --root "${_tree}" --allow-list "${_dir}/bad/${_file}" --ledger-tool "${LEDGER}")
        if(NOT RW_RC EQUAL 2)
            rw_fail("bad list ${_file}: exit ${RW_RC}, want 2: ${RW_OUT}")
        endif()
        string(FIND "${RW_OUT}" "${_msg}" _at)
        if(_at EQUAL -1)
            rw_fail("bad list ${_file}: message '${_msg}' missing in: ${RW_OUT}")
        endif()
    endforeach()

    # a bad option exits 2
    rw_run(--inventory --nonsense ${_common})
    if(NOT RW_RC EQUAL 2)
        rw_fail("bad option: exit ${RW_RC}, want 2")
    endif()
    message(STATUS "round wording inventory: OK")
else()
    rw_fail("unknown MODE '${MODE}'")
endif()
