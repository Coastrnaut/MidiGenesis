# MG-1184: CTest driver of `mg_repo_check round-wording` on the planted tree tests/governance/repo_structure/round_wording/tree.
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
    # MG-1185: the no-growth check on planted trees, then on the real tree against the committed ratchet
    # (docs/lab/history-words/engineering-ratchet.tsv; base revision from MG_ROUND_RATCHET_BASE, else HEAD).
    add_test(NAME governance.no_round_wording_planted COMMAND ${CMAKE_COMMAND}
        "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DLEDGER=$<TARGET_FILE:mg_ledger>" "-DSRC=${PROJECT_SOURCE_DIR}"
        "-DWORK=${CMAKE_BINARY_DIR}/governance/no_round_wording_planted" -DMODE=planted -P "${CMAKE_CURRENT_LIST_FILE}")
    set_tests_properties(governance.no_round_wording_planted PROPERTIES LABELS governance TIMEOUT 300
        PASS_REGULAR_EXPRESSION "no round wording planted: OK")
    add_test(NAME governance.no_round_wording COMMAND "$<TARGET_FILE:mg_repo_check>" round-wording --check
        --root "${PROJECT_SOURCE_DIR}" --ledger-tool "$<TARGET_FILE:mg_ledger>")
    set_tests_properties(governance.no_round_wording PROPERTIES LABELS governance TIMEOUT 300
        PASS_REGULAR_EXPRESSION "round wording: OK")
    return()
endif()

set(_dir "${SRC}/tests/governance/repo_structure/round_wording")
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
        "manifest-folder.tsv|: manifest-path value must be one exact file path"
        "manifest-glob.tsv|: manifest-path value must be one exact file path"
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
elseif(MODE STREQUAL "planted")
    set(_cdir "${SRC}/tests/governance/repo_structure/round_wording_check")
    set(_ctree "${_cdir}/tree")
    file(REMOVE_RECURSE "${WORK}")
    file(MAKE_DIRECTORY "${WORK}")
    set(_n 0)
    # Writes RATCHET text to a file outside the tree (so the base rule is skipped), runs --check, expects RC and every
    # following message part (a part starting with "!" must be absent).
    function(rw_case label ratchet rc)
        math(EXPR _k "${_n} + 1")
        set(_n ${_k} PARENT_SCOPE)
        set(_file "${WORK}/ratchet-${_k}.tsv")
        file(WRITE "${_file}" "${ratchet}")
        rw_run(--check --root "${_ctree}" --allow-list "${_cdir}/allow.tsv" --ledger-tool "${LEDGER}"
               --ratchet "${_file}")
        if(NOT RW_RC EQUAL rc)
            rw_fail("${label}: exit ${RW_RC}, want ${rc}: ${RW_OUT}")
        endif()
        foreach(_m IN LISTS ARGN)
            if(_m MATCHES "^!")
                string(SUBSTRING "${_m}" 1 -1 _m)
                string(FIND "${RW_OUT}" "${_m}" _at)
                if(NOT _at EQUAL -1)
                    rw_fail("${label}: unexpected '${_m}' in: ${RW_OUT}")
                endif()
            else()
                string(FIND "${RW_OUT}" "${_m}" _at)
                if(_at EQUAL -1)
                    rw_fail("${label}: '${_m}' missing in: ${RW_OUT}")
                endif()
            endif()
        endforeach()
    endfunction()
    set(_ok "docs/lab\t1\t0\nlive\t1\t0\n")
    # US1: the live round9 fails (allowed 0) and names file, line and word; the allow-listed copy and the
    # round-trip line are not counted (area live has exactly 1 live line)
    rw_case("round9 fails" "docs/lab\t1\t0\ntests\t5\t0\n" 1 "live lines=1 allowed=0" "live/notes.md:2: round9"
            "!kept/notes.md" "!live/trip.md")
    rw_case("live area at its value passes" "${_ok}tests\t5\t0\n" 0 "round wording: OK" "!ratchet can be lowered")
    # US2: 5 live lines in tests: allowed 4 fails, 5 passes, 6 passes with the hint
    rw_case("over the ratchet fails" "${_ok}tests\t4\t0\n" 1 "tests lines=5 allowed=4" "tests/five.md:5: round")
    rw_case("lower count passes with hint" "${_ok}tests\t6\t0\n" 0 "ratchet can be lowered: tests 6 -> 5")
    # US3: docs/lab is an area; the docs/lab/kept/ copy is kept by its research-style folder row
    rw_case("docs/lab area counts" "live\t1\t0\ntests\t5\t0\n" 1 "docs/lab lines=1 allowed=0"
            "docs/lab/notes/x.md:1: round" "!docs/lab/kept/y.md")
    # bad ratchet files exit 2
    rw_case("duplicate area" "tests\t5\t0\ntests\t5\t0\n" 2 "duplicate area tests")
    rw_case("negative value" "tests\t-1\t0\n" 2 "bad ratchet row")
    rw_case("non-integer value" "tests\tfive\t0\n" 2 "bad ratchet row")

    # base rule and --lower-ratchet on a committed copy of the tree (its own git repository)
    set(_copy "${WORK}/copy")
    file(COPY "${_ctree}/" DESTINATION "${_copy}")
    find_program(_git git REQUIRED)
    foreach(_args "init;-q" "add;-A" "-c;user.name=planted;-c;user.email=planted@example.invalid;commit;-q;-m;planted")
        execute_process(COMMAND "${_git}" ${_args} WORKING_DIRECTORY "${_copy}" RESULT_VARIABLE _rc OUTPUT_QUIET
                        ERROR_VARIABLE _e)
        if(NOT _rc EQUAL 0)
            rw_fail("git ${_args} in the copy failed: ${_e}")
        endif()
    endforeach()
    set(_cr "${_copy}/docs/lab/history-words/engineering-ratchet.tsv")
    set(_copyargs --root "${_copy}" --allow-list "${_cdir}/allow.tsv" --ledger-tool "${LEDGER}")
    rw_run(--check ${_copyargs} --base HEAD)
    if(NOT RW_RC EQUAL 0)
        rw_fail("committed copy: exit ${RW_RC}: ${RW_OUT}")
    endif()
    file(WRITE "${_cr}" "docs/lab\t1\t0\nlive\t1\t0\ntests\t6\t0\n")
    rw_run(--check ${_copyargs} --base HEAD)
    string(FIND "${RW_OUT}" "ratchet values only go down: tests 5 -> 6" _at)
    if(NOT RW_RC EQUAL 1 OR _at EQUAL -1)
        rw_fail("raised value: exit ${RW_RC}, want 1 and the refusal: ${RW_OUT}")
    endif()
    file(WRITE "${_cr}" "docs/lab\t1\t0\nlive\t1\t0\nnew-area\t2\t0\ntests\t5\t0\n")
    rw_run(--check ${_copyargs} --base HEAD)
    string(FIND "${RW_OUT}" "ratchet values only go down: new-area 0 -> 2" _at)
    if(NOT RW_RC EQUAL 1 OR _at EQUAL -1)
        rw_fail("added non-zero row: exit ${RW_RC}, want 1 and the refusal: ${RW_OUT}")
    endif()
    # --lower-ratchet round trip: a value above the count is lowered, never raised; a second check has no hint
    file(WRITE "${_cr}" "docs/lab\t1\t0\nlive\t3\t0\ntests\t4\t0\n")
    rw_run(--lower-ratchet ${_copyargs})
    file(READ "${_cr}" _after)
    if(NOT RW_RC EQUAL 0 OR NOT _after STREQUAL "docs/lab\t1\t0\nlive\t1\t0\ntests\t4\t0\n")
        rw_fail("lower-ratchet: exit ${RW_RC}, file now:\n${_after}")
    endif()
    file(WRITE "${_cr}" "docs/lab\t1\t0\nlive\t3\t0\ntests\t5\t0\n")
    rw_run(--lower-ratchet ${_copyargs})
    rw_run(--check ${_copyargs} --base HEAD)
    string(FIND "${RW_OUT}" "ratchet can be lowered" _at)
    if(NOT RW_RC EQUAL 0 OR NOT _at EQUAL -1)
        rw_fail("after lower-ratchet: exit ${RW_RC}: ${RW_OUT}")
    endif()
    message(STATUS "no round wording planted: OK")
else()
    rw_fail("unknown MODE '${MODE}'")
endif()
