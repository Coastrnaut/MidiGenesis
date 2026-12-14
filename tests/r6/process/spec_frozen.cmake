# MG-840 (R6-264) CTest governance.r6_spec_frozen_at_gate: a gated spec stays byte-identical; amendments go into files
# named in the ledger notes (MG-652, plan item 250, RP-167 P5). Runs every case of the former Python harness
# tests/r6/process/test_spec_frozen.py on `mg_ledger premerge frozen` instead of scripts/premerge_check.py: untouched
# spec, spec/tasks edits and new files (FROZEN-DRIFT), referenced and unreferenced amendments, a badly named amendment,
# pass without revision (NO-REVISION), the the Paper v2 plan default range and --all, the lint path (`mg_ledger lint` reports the
# same FROZEN-DRIFT through the shared frozen-findings code) and the repository's own the Paper v2 plan specs. Each premerge case
# on a scratch repository also compares exit code and normalized stdout with its fixture under
# tests/r6/process/expected/spec_frozen/ (MG-873: recorded after the last differential run against the retired Python
# script; -DRECORD=ON rewrites them). cmake -P; CMake only (portable rule, owner 2026-12-04).
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> [-DRECORD=ON]
#   Writes <SCRATCH>/parity.md.
cmake_minimum_required(VERSION 3.28)
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}")
include("${CMAKE_CURRENT_LIST_DIR}/planted.cmake")

# setUp: gated_repo("MG-700")
macro(_setup name)
    set(R "${SCRATCH}/${name}")
    planted_gated_repo("${R}" MG-700 SP REV)
endmacro()
# notes(): rewrite the ledger with these notes on the MG-700 record
macro(_notes notes)
    planted_feature(_f MG-700 "${SP}" REV "${REV}" NOTES "${notes}")
    planted_ledger("${R}" "${_f}")
endmacro()

_setup(untouched)
planted_case(untouched_gated_spec RC 0 CWD "${R}" ARGS frozen --repo "${R}" --from 1)

_setup(edit)
planted_write("${R}" "${SP}/spec.md" "# MG-700\n\n- **FR-001**: changed after the gate.\n")
planted_commit("${R}" _o edit)
planted_case(edit_of_gated_spec RC 1 CWD "${R}" TEXTS "FROZEN-DRIFT MG-700 ${SP}/spec.md" ARGS frozen --repo "${R}" --from 1)
planted_case(edit_of_gated_spec_rev_before RC 0 CWD "${R}" ARGS frozen --repo "${R}" --from 1 --rev HEAD~1)

_setup(tasks)
planted_write("${R}" "${SP}/tasks.md" "- [x] T001 done\n- [x] T002 later\n")
planted_write("${R}" "${SP}/notes.md" "x\n")
planted_commit("${R}" _o edit)
planted_case(edit_of_tasks_or_new_file RC 1 CWD "${R}"
    TEXTS "FROZEN-DRIFT MG-700 ${SP}/tasks.md" "FROZEN-DRIFT MG-700 ${SP}/notes.md" ARGS frozen --repo "${R}" --from 1)

_setup(amend_ok)
planted_write("${R}" "${SP}/amendments/001.md" "# Amendment 001\n\nowner addendum\n")
_notes("[\"amendment specs/700-mg-700-planted/amendments/001.md: owner addendum 2026-12-04\"]")
planted_commit("${R}" _o amend)
planted_case(referenced_amendment RC 0 CWD "${R}" ARGS frozen --repo "${R}" --from 1)

_setup(amend_unref)
planted_write("${R}" "${SP}/amendments/001.md" "# Amendment 001\n")
planted_commit("${R}" _o amend)
planted_case(unreferenced_amendment RC 1 CWD "${R}" TEXTS "AMENDMENT-UNREFERENCED MG-700 ${SP}/amendments/001.md"
    ARGS frozen --repo "${R}" --from 1)

_setup(amend_bad)
planted_write("${R}" "${SP}/amendments/1.md" "x\n")
_notes("[\"amendments/1.md\"]")
planted_commit("${R}" _o amend)
planted_case(badly_named_amendment RC 1 CWD "${R}" TEXTS "FROZEN-DRIFT MG-700" ARGS frozen --repo "${R}" --from 1)

_setup(norev)
planted_feature(_f MG-700 "${SP}")
planted_ledger("${R}" "${_f}")
planted_commit("${R}" _o ledger)
planted_case(pass_without_revision RC 1 CWD "${R}" TEXTS "NO-REVISION MG-700" ARGS frozen --repo "${R}" --from 1)

# a the album plan feature: historical drift is informational by default
set(R "${SCRATCH}/range")
planted_gated_repo("${R}" MG-600 SP REV)
planted_write("${R}" "${SP}/spec.md" "changed\n")
planted_commit("${R}" _o edit)
planted_case(default_range_is_round6 RC 0 CWD "${R}" TEXTS "MG-644+ pass features" ARGS frozen --repo "${R}")
planted_case(all_reports_round5_drift RC 1 CWD "${R}" TEXTS "FROZEN-DRIFT MG-600" "(all pass features" ARGS frozen --repo "${R}" --all)
planted_case(ledger_file_option RC 1 CWD "${R}" TEXTS "FROZEN-DRIFT MG-600"
    ARGS frozen --repo "${R}" --all --ledger "${R}/.autonomy/ledger.json")

# test_lint_reports_frozen_drift: `mg_ledger lint` runs the same frozen findings (rev HEAD, from 644) on its root.
# The retired ledger.py lint had no repository option (its root was the script's checkout), so only mg_ledger ran here.
_setup(lint)
planted_write("${R}" "${SP}/spec.md" "changed\n")
planted_commit("${R}" _o edit)
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=MG_LEDGER_PATH --unset=MG_PLAN_PATH --unset=MG_ID_MAP_PATH
        "${MG_LEDGER}" --root "${R}" lint --before "${R}/.autonomy/ledger.json"
    WORKING_DIRECTORY "${R}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err TIMEOUT 120)
string(REPLACE "\r\n" "\n" _out "${_out}")
string(REGEX MATCHALL "(^|\n)[A-Z-]+ MG-[0-9]+ " _codes "${_out}")
string(REGEX REPLACE "(^|\n)([A-Z-]+) MG-[0-9]+ " "\\2" _codes "${_codes}")
if(_rc EQUAL 1 AND _codes STREQUAL "FROZEN-DRIFT")
    message(STATUS "CASE lint_reports_frozen_drift: ok (exit 1, codes ${_codes})")
else()
    planted_fail(lint_reports_frozen_drift " exit ${_rc} codes '${_codes}' (want 1, FROZEN-DRIFT)\n${_out}${_err}")
endif()
_planted_defects(_n "${_out}")
planted_row(lint_reports_frozen_drift 1 "${_rc}" "${_n}" "no (mg_ledger lint: exit and codes)")

# test_repository_round6_specs_frozen
planted_case(repository_round6_specs_frozen RC 0 ARGS frozen --ledger "${REPO}/.autonomy/ledger.json")

planted_report(spec_frozen.cmake)
