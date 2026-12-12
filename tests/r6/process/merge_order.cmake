# MG-840 (R6-264) CTest governance.r6_merge_order: golden-touching branches merge after all others, input order kept
# per group (MG-652, R6-250, RP-167 P4). Runs every case of the former Python harness tests/r6/process/test_merge_order.py
# on `mg_ledger premerge order` instead of scripts/premerge_check.py: six planted branches (golden fixture, golden file
# name, `.expected.` name, a generated file and two plain ones) in input order and reversed, options before the branch
# list, and an unknown branch (exit 2). Each case also compares exit code and normalized stdout with its fixture under
# tests/r6/process/expected/merge_order/ (MG-873: recorded after the last differential run against the retired Python
# script; -DRECORD=ON rewrites them). cmake -P; CMake only (portable rule, owner 2026-12-04).
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> [-DRECORD=ON]
#   Writes <SCRATCH>/parity.md.
cmake_minimum_required(VERSION 3.28)
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}")
include("${CMAKE_CURRENT_LIST_DIR}/planted.cmake")

set(R "${SCRATCH}/repo")
planted_repo("${R}")
planted_write("${R}" src/a.txt "a\n")
planted_write("${R}" tests/fixtures/mcp/interop/legacy.expected.jsonl "{}\n")
planted_commit("${R}" _o base)
set(_plan
    "feat/golden-fixture=tests/fixtures/mcp/interop/legacy.expected.jsonl"
    "feat/plain-1=src/b.txt"
    "feat/expected=tests/cli/out.expected.txt"
    "feat/plain-2=docs/x.md"
    "feat/golden-name=tests/oracles/song_golden.json"
    "feat/inventory=tests/resources/generated/engineering/rounds/round3/ux/inventory.md")
set(_order "")
foreach(_e IN LISTS _plan)
    string(REPLACE "=" ";" _e "${_e}")
    list(GET _e 0 _b)
    list(GET _e 1 _p)
    planted_git("${R}" _o checkout -q -b "${_b}" main)
    planted_write("${R}" "${_p}" "${_b}\n")
    planted_commit("${R}" _o "${_b}")
    list(APPEND _order "${_b}")
endforeach()
planted_git("${R}" _o checkout -q main)

# names of the order lines ("<n> <branch> ...")
function(_names out text)
    string(REGEX MATCHALL "[0-9]+ [^ \n]+" m "${text}")
    set(n "")
    foreach(x IN LISTS m)
        string(REGEX REPLACE "^[0-9]+ " "" x "${x}")
        list(APPEND n "${x}")
    endforeach()
    set(${out} "${n}" PARENT_SCOPE)
endfunction()

function(_expect_names name got want)
    if(got STREQUAL want)
        message(STATUS "CASE ${name}: ok (${got})")
    else()
        planted_fail("${name}" " order '${got}' (want '${want}')")
    endif()
endfunction()

# test_golden_branches_last_input_order_kept
planted_case(golden_last_input_order RC 0 CWD "${R}"
    TEXTS "4 feat/golden-fixture golden: tests/fixtures/mcp/interop/legacy.expected.jsonl"
          "3 feat/inventory regenerate: tests/resources/generated/engineering/rounds/round3/ux/inventory.md"
    ARGS order ${_order} --repo "${R}")
_names(_got "${PLANTED_OUT}")
_expect_names(golden_last_input_order_names "${_got}"
    "feat/plain-1;feat/plain-2;feat/inventory;feat/golden-fixture;feat/expected;feat/golden-name")
string(REGEX MATCHALL "[^\n]+" _lines "${PLANTED_OUT}")
list(SUBLIST _lines 0 3 _first3)
foreach(_l IN LISTS _first3)
    if(_l MATCHES "golden:")
        planted_fail(golden_last_no_golden_in_first_three " '${_l}' names golden files")
    endif()
endforeach()

# test_every_golden_after_every_other_for_any_input_order
set(_rev ${_order})
list(REVERSE _rev)
planted_case(golden_last_reversed_input RC 0 CWD "${R}" ARGS order ${_rev} --repo "${R}")
_names(_got "${PLANTED_OUT}")
_expect_names(golden_last_reversed_names "${_got}"
    "feat/inventory;feat/plain-2;feat/plain-1;feat/golden-name;feat/expected;feat/golden-fixture")

# options before the branch list (argparse accepts both placements)
planted_case(options_before_branches RC 0 CWD "${R}" TEXTS "1 feat/plain-1" ARGS order --repo "${R}" --base main feat/plain-1 feat/golden-name)

# test_unknown_branch_is_usage_error
planted_case(unknown_branch RC 2 CWD "${R}" ARGS order feat/plain-1 feat/nope --repo "${R}")
# no branch at all is an argparse usage error
planted_case(no_branch RC 2 CWD "${R}" ARGS order --repo "${R}")

planted_report(merge_order.cmake)
