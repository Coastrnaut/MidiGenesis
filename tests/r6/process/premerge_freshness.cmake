# MG-840 (R6-264) CTest governance.r6_premerge_freshness: the pre-merge check refuses stale gated evidence and open
# checklist items (MG-652, R6-250, RP-167 P1). Runs every case of the former Python harness
# tests/r6/process/test_premerge_freshness.py on `mg_ledger premerge check` instead of scripts/premerge_check.py:
#   - historical replay of the MG-202 spec edited after its gate (skipped when the commits are not in the clone),
#   - the repository branch against HEAD under 10 s, an unknown revision (exit 2),
#   - every Planted case on scratch repositories (planted.cmake) and the unreadable ledger (exit 2),
#   - the slot hook: cmake/agent_slot.cmake copied into a scratch repository with
#     PREMERGE_COMMAND=<mg_ledger>;premerge refuses `check` and `release` on a stale slot (branch kept) and passes and
#     detaches after `git revert` (the portable replacement of the former agent_slot.ps1 case).
# With -DPYTHON= each case also runs scripts/premerge_check.py on the same repository (exit code and stdout with the
# elapsed seconds masked must be equal; the slot hook compares exit codes with the Python hook command).
# cmake -P; CMake only (portable rule, owner 2026-12-04).
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> [-DPYTHON=<python>]
#   Writes <SCRATCH>/parity.md.
cmake_minimum_required(VERSION 3.28)
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}")
include("${CMAKE_CURRENT_LIST_DIR}/planted.cmake")

# ------------------------------------------------------------------------------------------------- HistoricalReplay
execute_process(COMMAND "${PLANTED_GIT}" cat-file -e "d119dc5bfe^{commit}" WORKING_DIRECTORY "${REPO}"
                RESULT_VARIABLE have OUTPUT_QUIET ERROR_QUIET)
if(have EQUAL 0)
    planted_case(replay_edited_gated_spec RC 1 FAST
        TEXTS "STALE MG-202 specs/202-mg-202-composition-state/spec.md"
        ARGS check --branch "d119dc5bfe^" --base "8c9fb5a5^")
else()
    message(STATUS "CASE replay_edited_gated_spec: skipped (replay commits not in this clone, shallow history)")
    planted_row(replay_edited_gated_spec 1 skipped skipped - - skipped)
endif()
planted_case(repository_head_fast RC "0|1" FAST ARGS check --branch HEAD --base HEAD)
planted_case(repository_slot_hook_args RC "0|1" FAST ARGS check --repo "${REPO}" --branch HEAD --base HEAD --feature MG-840)
planted_case(unknown_revision RC 2 ARGS check --branch no-such-ref-mg652)

# ---------------------------------------------------------------------------------------------------------- Planted
# setUp: gated_repo("MG-700") and a feature branch feat/mg-701-x
macro(_setup name)
    set(R "${SCRATCH}/${name}")
    planted_gated_repo("${R}" MG-700 SP REV)
    planted_git("${R}" _o checkout -q -b feat/mg-701-x)
endmacro()
set(_chk check --branch HEAD --base main)

_setup(clean)
planted_write("${R}" src/b.txt "b\n")
planted_spec("${R}" MG-701 SP2)
planted_commit("${R}" _o feat)
planted_case(clean_branch_passes_fast RC 0 FAST CWD "${R}" TEXTS "premerge_check check: OK"
    ARGS check --repo "${R}" --branch HEAD --base main --feature MG-701)

_setup(stale)
planted_write("${R}" "${SP}/spec.md" "# MG-700\n\n- **FR-001**: edited after the gate.\n")
planted_commit("${R}" _o edit)
planted_case(edited_gated_spec_is_stale RC 1 CWD "${R}" TEXTS "STALE MG-700 ${SP}/spec.md"
    ARGS check --repo "${R}" --branch HEAD --base main)
planted_case(edited_gated_spec_json RC 1 CWD "${R}" TEXTS "\"code\": \"STALE\"" "\"ok\": false"
    ARGS check --repo "${R}" --branch HEAD --base main --json)

_setup(stale2)
planted_write("${R}" "${SP}/checklists/build.md" "- [x] CHK001 new\n")
planted_remove("${R}" "${SP}/plan.md")
planted_commit("${R}" _o edit)
planted_case(edited_checklist_and_removed_plan RC 1 CWD "${R}"
    TEXTS "STALE MG-700 ${SP}/checklists/build.md" "STALE MG-700 ${SP}/plan.md"
    ARGS check --repo "${R}" --branch HEAD --base main)

_setup(untick)
planted_spec("${R}" MG-701 SP2 "- [x] CHK001 ok\n- [ ] CHK002 open\n  - [ ] CHK003 nested open\n")
planted_commit("${R}" _o feat)
planted_case(unticked_checklist_item RC 1 CWD "${R}"
    TEXTS "UNTICKED MG-701 ${SP2}/checklists/requirements.md (2 open item(s))"
    ARGS check --repo "${R}" --branch HEAD --base main)

# the slot release step runs after the merge: the diff is empty, --feature still finds open items
_setup(merged)
planted_spec("${R}" MG-701 SP2 "- [ ] CHK001 open\n")
planted_commit("${R}" _o feat)
planted_git("${R}" _o checkout -q main)
planted_git("${R}" _o merge -q --no-ff -m merge feat/mg-701-x)
planted_feature(_f0 MG-700 "${SP}" REV "${REV}")
planted_feature(_f1 MG-701 "${SP2}" STATE in_progress)
planted_ledger("${R}" "${_f0}, ${_f1}")
planted_commit("${R}" _o ledger)
planted_case(unticked_after_merge_without_feature RC 0 CWD "${R}" ARGS check --repo "${R}" --branch HEAD --base main)
planted_case(unticked_after_merge_named_feature RC 1 CWD "${R}" TEXTS "UNTICKED MG-701"
    ARGS check --repo "${R}" --branch HEAD --base main --feature MG-701)

# a Round 6 pass feature is always in scope (not in any branch diff: base == branch)
set(R "${SCRATCH}/round6")
planted_gated_repo("${R}" MG-650 SP REV)
planted_write("${R}" "${SP}/spec.md" "edited\n")
planted_commit("${R}" _o "edit on main")
planted_case(round6_pass_feature_in_scope RC 1 CWD "${R}" TEXTS "STALE MG-650"
    ARGS check --repo "${R}" --branch HEAD --base HEAD)
planted_case(round6_scope_from_900 RC 0 CWD "${R}" ARGS check --repo "${R}" --branch HEAD --base HEAD --from 900)
planted_case(round6_scope_all RC 1 CWD "${R}" TEXTS "STALE MG-650"
    ARGS check --repo "${R}" --branch HEAD --base HEAD --from 900 --all)

# main gains a newly gated feature after the branch was cut; the branch never had its spec directory
_setup(predate)
planted_write("${R}" src/b.txt "b\n")
planted_commit("${R}" _o "feat work")
planted_git("${R}" _o checkout -q main)
planted_spec("${R}" MG-702 SP2)
planted_commit("${R}" REV2 "MG-702 merged")
planted_feature(_f0 MG-700 "${SP}" REV "${REV}")
planted_feature(_f2 MG-702 "${SP2}" REV "${REV2}")
planted_ledger("${R}" "${_f0}, ${_f2}")
planted_commit("${R}" _o "ledger: MG-702 pass")
planted_git("${R}" _o checkout -q feat/mg-701-x)
planted_case(branch_predating_merged_feature RC 0 CWD "${R}" ARGS check --repo "${R}" --branch HEAD --base main --from 644)
# but a branch that edits that spec after merging main is refused
planted_git("${R}" _o merge -q --no-edit main)
planted_write("${R}" "${SP2}/spec.md" "edited\n")
planted_commit("${R}" _o edit)
planted_case(edit_after_merging_main_is_stale RC 1 CWD "${R}" TEXTS "STALE MG-702 ${SP2}/spec.md"
    ARGS check --repo "${R}" --branch HEAD --base main)

_setup(wording)
planted_write("${R}" "${SP}/spec.md" "# MG-700\n\n- **FR-001**: planted, reworded.\n")
planted_commit("${R}" _o wording)
planted_git("${R}" _blob rev-parse "HEAD:${SP}/spec.md")
planted_git("${R}" _plan rev-parse "HEAD:${SP}/plan.md")
planted_git("${R}" _o checkout -q main)
planted_feature(_f0 MG-700 "${SP}" REV "${REV}"
    EXTRA ", \"wording_note\": {\"note\": \"wording\", \"source_revision\": \"${REV}\", \"blobs\": {\"spec.md\": \"${_blob}\", \"plan.md\": \"${_plan}\"}}")
planted_ledger("${R}" "${_f0}")
planted_commit("${R}" _o "ledger: wording note")
planted_git("${R}" _o checkout -q feat/mg-701-x)
planted_case(wording_note_accepted RC 0 CWD "${R}" ARGS check --repo "${R}" --branch HEAD --base main)
# the same edit without the note is stale (the note is what makes it pass)
planted_case(wording_note_ledger_ref_without_note RC 1 CWD "${R}" TEXTS "STALE MG-700 ${SP}/spec.md"
    ARGS check --repo "${R}" --branch HEAD --base main --ledger-ref "main~1")

_setup(noledger)
planted_case(unreadable_ledger RC 2 CWD "${R}" ARGS check --repo "${R}" --branch HEAD --base main --ledger "${R}/missing.json")
planted_case(bad_feature_id RC 2 CWD "${R}" ARGS check --repo "${R}" --branch HEAD --base main --feature MG-x)

# ------------------------------------------------------------------------------------------------------ SlotRelease
# The slot hook of cmake/agent_slot.cmake (MG-842) with PREMERGE_COMMAND=<mg_ledger>;premerge: the script appends
# `check --repo <slot> --branch HEAD --base main --feature MG-701`. A stale slot is refused by check and release (the
# branch stays); after `git revert` check passes and release detaches the slot.
set(R "${SCRATCH}/slot")
planted_gated_repo("${R}" MG-700 SP REV)
file(MAKE_DIRECTORY "${R}/cmake")
file(COPY_FILE "${REPO}/cmake/agent_slot.cmake" "${R}/cmake/agent_slot.cmake")
planted_write("${R}" .gitignore ".claude/\n")
planted_commit("${R}" _o scripts)
set(SLOT "${R}/.claude/worktrees/slot-1")
planted_git("${R}" _o worktree add -q -b feat/mg-701-x "${SLOT}" main)
planted_write("${SLOT}" "${SP}/spec.md" "edited\n")
planted_git("${SLOT}" _o commit -qam edit)

function(_slot name action want)
    set(cmds "${MG_LEDGER};premerge")
    set(tools mg_ledger)
    if(PLANTED_PY)
        list(APPEND tools python)
    endif()
    set(rcs "")
    set(why "")
    foreach(tool IN LISTS tools)
        if(tool STREQUAL "python")
            set(pm "${PYTHON};-I;${REPO}/scripts/premerge_check.py")
        else()
            set(pm "${MG_LEDGER};premerge")
        endif()
        execute_process(COMMAND "${CMAKE_COMMAND}" -DSLOT=1 -DACTION=${action} -DNO_CONFIGURE=ON "-DPREMERGE_COMMAND=${pm}"
                        -P "${R}/cmake/agent_slot.cmake"
                        WORKING_DIRECTORY "${R}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
        string(REPLACE "\r\n" "\n" out "${out}")
        if(want STREQUAL "0")
            if(NOT rc EQUAL 0)
                string(APPEND why " ${tool}: exit ${rc} (want 0)")
            endif()
        elseif(rc EQUAL 0)
            string(APPEND why " ${tool}: exit 0 (want nonzero)")
        endif()
        foreach(t IN LISTS ARGN)
            string(FIND "${out}" "${t}" pos)
            if(pos EQUAL -1)
                string(APPEND why " ${tool}: text '${t}' missing")
            endif()
        endforeach()
        list(APPEND rcs "${rc}")
        if(tool STREQUAL "mg_ledger")
            set(mout "${out}${err}")
            _planted_defects(nc "${out}")
        else()
            _planted_defects(np "${out}")
        endif()
        if(NOT why STREQUAL "")
            string(APPEND why "\n${out}${err}")
        endif()
    endforeach()
    list(GET rcs 0 rc)
    set(pyrc "-")
    set(verdict "-")
    if(NOT DEFINED np)
        set(np "-")
    endif()
    if(PLANTED_PY)
        list(GET rcs 1 pyrc)
        set(verdict SAME)
        if((rc EQUAL 0) AND NOT (pyrc EQUAL 0) OR (pyrc EQUAL 0) AND NOT (rc EQUAL 0))
            set(verdict DIFF)
            string(APPEND why " mg_ledger hook exit ${rc}, python hook exit ${pyrc}")
        endif()
    endif()
    if(why STREQUAL "")
        message(STATUS "CASE ${name}: ok (exit ${rc})")
    else()
        planted_fail("${name}" "${why}")
    endif()
    if(want STREQUAL "0")
        set(w 0)
    else()
        set(w "nonzero")
    endif()
    planted_row("${name}" "${w}" "${rc}" "${pyrc}" "${nc}" "${np}" "${verdict}")
endfunction()

function(_slot_branch name want)
    planted_git("${SLOT}" head rev-parse --abbrev-ref HEAD)
    if(head STREQUAL want)
        message(STATUS "CASE ${name}: ok (slot on ${head})")
        planted_row("${name}" "${want}" "${head}" - - - -)
    else()
        planted_fail("${name}" " slot on '${head}' (want '${want}')")
        planted_row("${name}" "${want}" "${head}" - - - FAILED)
    endif()
endfunction()

_slot(slot_check_refuses_stale check 1 "STALE MG-700")
_slot(slot_release_refused release 1 "STALE MG-700")
_slot_branch(slot_release_keeps_branch feat/mg-701-x)
planted_git("${SLOT}" _o revert --no-edit HEAD)
_slot(slot_check_passes_after_revert check 0 "premerge_check check: OK")
# release runs only with mg_ledger here (the first release detaches the slot); then the branch state is checked
set(PLANTED_PY_SAVE ${PLANTED_PY})
set(PLANTED_PY OFF)
_slot(slot_release_detaches release 0 "premerge_check check: OK" "released (detached at main)")
set(PLANTED_PY ${PLANTED_PY_SAVE})
_slot_branch(slot_detached_after_release HEAD)
execute_process(COMMAND "${PLANTED_GIT}" worktree prune WORKING_DIRECTORY "${R}" OUTPUT_QUIET ERROR_QUIET)

planted_report(premerge_freshness.cmake)
