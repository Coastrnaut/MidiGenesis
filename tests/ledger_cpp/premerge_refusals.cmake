# ledger_cpp.premerge_refusals (MG-652, plan item 250): `mg_ledger premerge` and `mg_ledger lint` refuse what they promise to
# refuse, on one small planted repository and on planted ledgers; the real repository is neither read nor written. The lead
# relies on these answers before a branch joins, so a check that lets one of these through loses recorded work unseen:
#   a gated spec edited on the branch (STALE), an open checklist item (UNTICKED), a gated spec changed after its gate
#   (FROZEN-DRIFT), a feature taken back without a reason (REOPEN-NO-REASON), another attempt without a gate run
#   (ATTEMPT-NO-GATE), a feature begun without a start time (NO-START).
# Every refusal has its counterpart that must pass. The larger case sets are in tests/r6/process (by hand).
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir>
cmake_minimum_required(VERSION 3.28)
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}")
include("${CMAKE_CURRENT_LIST_DIR}/../r6/process/planted.cmake")

# _want(<name> <exit code> <text in stdout> <mg_ledger arguments...>)
function(_want name want_rc want_text)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=MG_PLAN_PATH --unset=MG_ID_MAP_PATH "MG_LEDGER_PATH=${AFTER}"
                            "${MG_LEDGER}" ${ARGN}
        WORKING_DIRECTORY "${R}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
    string(FIND "${out}" "${want_text}" at)
    if(rc STREQUAL want_rc AND NOT at EQUAL -1)
        message(STATUS "CASE ${name}: ok (exit ${rc})")
    else()
        planted_fail("${name}" " exit ${rc} (want ${want_rc}), wanted text '${want_text}'\n${out}${err}")
    endif()
    _planted_defects(n "${out}")
    planted_row("${name}" "${want_rc}" "${rc}" "${n}" "no (exit and text)")
endfunction()

# ---- before a join: the branch against main -------------------------------------------------------------------------
set(R "${SCRATCH}/repo")
set(AFTER "${R}/.autonomy/ledger.json")
planted_gated_repo("${R}" MG-700 SP REV)
planted_git("${R}" _o checkout -q -b feat/mg-701-x)
planted_write("${R}" src/b.txt "b\n")
planted_spec("${R}" MG-701 SP2)
planted_commit("${R}" _o "feature with every item ticked")
_want(clean_branch_passes 0 "premerge_check check: OK" premerge check --repo "${R}" --branch HEAD --base main)
_want(untouched_spec_is_frozen 0 "OK" premerge frozen --repo "${R}" --from 1)

planted_write("${R}" "${SP2}/checklists/requirements.md" "- [x] CHK001 ok\n- [ ] CHK002 open\n")
planted_commit("${R}" _o "an item is open again")
_want(open_item_refused 1 "UNTICKED MG-701 ${SP2}/checklists/requirements.md (1 open item(s))"
    premerge check --repo "${R}" --branch HEAD --base main)

planted_write("${R}" "${SP}/spec.md" "# MG-700\n\n- **FR-001**: edited after the gate.\n")
planted_commit("${R}" _o "edit of a gated spec")
_want(edited_gated_spec_refused 1 "STALE MG-700 ${SP}/spec.md" premerge check --repo "${R}" --branch HEAD --base main)
_want(edited_gated_spec_not_frozen 1 "FROZEN-DRIFT MG-700 ${SP}/spec.md" premerge frozen --repo "${R}" --from 1)

# ---- after a ledger change: the ledger against the one before -------------------------------------------------------
# _lint(<name> <exit code> <text> <feature before> <feature after>)
function(_lint name want_rc want_text before after)
    set(AFTER "${SCRATCH}/${name}-after.json")
    file(WRITE "${SCRATCH}/${name}-before.json" "{\"features\": [${before}]}")
    file(WRITE "${AFTER}" "{\"features\": [${after}]}")
    _want("${name}" "${want_rc}" "${want_text}" --root "${R}" lint --before "${SCRATCH}/${name}-before.json" --no-frozen)
endfunction()

planted_feature(_pass MG-500 specs/500-mg-500-planted REV "${REV}")
planted_feature(_back MG-500 specs/500-mg-500-planted STATE pending)
planted_feature(_why MG-500 specs/500-mg-500-planted STATE pending NOTES "[\"taken back: the gate read the wrong file\"]")
_lint(taken_back_without_reason 1 "REOPEN-NO-REASON MG-500" "${_pass}" "${_back}")
_lint(taken_back_with_reason 0 "ledger lint: OK" "${_pass}" "${_why}")

string(REPLACE "\"attempts\": 1" "\"attempts\": 2" _again "${_pass}")
_lint(attempt_without_gate_run 1 "ATTEMPT-NO-GATE MG-500" "${_pass}" "${_again}")

planted_feature(_new MG-660 specs/660-mg-660-planted STATE pending)
planted_feature(_begun MG-660 specs/660-mg-660-planted STATE in_progress)
string(REPLACE "\"started_utc\": null" "\"started_utc\": \"2026-12-04T00:00:00+00:00\"" _timed "${_begun}")
_lint(begun_without_start_time 1 "NO-START MG-660" "${_new}" "${_begun}")
_lint(begun_with_start_time 0 "ledger lint: OK" "${_new}" "${_timed}")

planted_report(premerge_refusals.cmake)
