# Chore C39 (lead, 2026-12-07) CTest governance.r6_ledger_repath: `mg_ledger repath` records an allowed path
# substitution for an archive folder move, the frozen-spec checks accept a gated spec file whose only change is that
# substitution, and the experiment registration is never touched (owner: "dont touch the experiment regrestration").
# Every case runs on private planted scratch repositories (planted.cmake), never on the real ledger:
#   path_only_edit_passes, path_edit_plus_word_fails, repath_frozen_json_refused, repath_pinned_file_refused,
#   repath_deviation_log_refused, two_substitutions_pass, no_repins_unchanged, plus the STALE side of `premerge check`,
#   a registration file inside a spec folder that never matches through a repin, ledger byte-stability (roundtrip, and
#   no write on a refusal), the short form (one pair paper/lit covers docs/lab/paper/lit and paper/lit, never
#   paper/literature), the refusal of a NEW already present in a gated spec file (and its name boundary), and
#   `mg_ledger registration-unchanged` (pass, and planted failing cases).
# cmake -P; CMake only (portable rule, owner 2026-12-04). The driver fails (FATAL_ERROR) on any failed case and prints
# OK only when every case passed.
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir>
cmake_minimum_required(VERSION 3.28)
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}")
include("${CMAKE_CURRENT_LIST_DIR}/planted.cmake")

set(OLD1 "docs/lab/paper/lit")
set(NEW1 "docs/lab/archive/paper-lit")
set(OLD2 "docs/lab/paper/notes")
set(NEW2 "docs/lab/archive/paper-notes")
set(GATED "# MG-700\n\n- **FR-001**: planted, see ${OLD1}/a.md and ${OLD1}/b.md.\n- **FR-002**: notes in ${OLD2}/n.md.\n")
set(MOVED1 "# MG-700\n\n- **FR-001**: planted, see ${NEW1}/a.md and ${NEW1}/b.md.\n- **FR-002**: notes in ${OLD2}/n.md.\n")
set(MOVED2 "# MG-700\n\n- **FR-001**: planted, see ${NEW1}/a.md and ${NEW1}/b.md.\n- **FR-002**: notes in ${NEW2}/n.md.\n")
set(WORD "# MG-700\n\n- **FR-001**: changed, see ${NEW1}/a.md and ${NEW1}/b.md.\n- **FR-002**: notes in ${OLD2}/n.md.\n")

# mg_ledger <args> in <dir> (ledger environment overrides removed); sets RC and OUT in the caller
function(_ledger dir)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=MG_LEDGER_PATH --unset=MG_PLAN_PATH
            --unset=MG_ID_MAP_PATH "${MG_LEDGER}" ${ARGN}
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    string(REPLACE "\r\n" "\n" out "${out}${err}")
    set(RC "${rc}" PARENT_SCOPE)
    set(OUT "${out}" PARENT_SCOPE)
endfunction()

# expect exit <want> and every TEXTS entry in the output, no NOTEXTS entry
function(_expect name want)
    cmake_parse_arguments(E "" "" "TEXTS;NOTEXTS" ${ARGN})
    set(why "")
    if(NOT RC STREQUAL "${want}")
        string(APPEND why " exit ${RC} (want ${want})")
    endif()
    foreach(t IN LISTS E_TEXTS)
        string(FIND "${OUT}" "${t}" pos)
        if(pos EQUAL -1)
            string(APPEND why " text '${t}' missing")
        endif()
    endforeach()
    foreach(t IN LISTS E_NOTEXTS)
        string(FIND "${OUT}" "${t}" pos)
        if(NOT pos EQUAL -1)
            string(APPEND why " text '${t}' present")
        endif()
    endforeach()
    if(why STREQUAL "")
        message(STATUS "CASE ${name}: ok (exit ${RC})")
        planted_row("${name}" "${want}" "${RC}" 0 "no (repath driver)")
    else()
        planted_fail("${name}" "${why}\n${OUT}")
        planted_row("${name}" "${want}" "${RC}" 0 "no (repath driver)")
    endif()
endfunction()

# A gated repository: MG-700's spec cites two folders that move; the experiment registration is planted beside it
# (scripts/experiments/frozen.json pins docs/rules/claim.md by a "path" value, not by the built-in list).
macro(_setup name)
    set(R "${SCRATCH}/${name}")
    planted_repo("${R}")
    planted_spec("${R}" MG-700 SP)
    if(DEFINED GATED_TEXT)
        planted_write("${R}" "${SP}/spec.md" "${GATED_TEXT}")
    else()
        planted_write("${R}" "${SP}/spec.md" "${GATED}")
    endif()
    planted_write("${R}" "${SP}/contracts/frozen.json" "{\"see\": \"${OLD1}/a.md\"}\n")
    planted_write("${R}" "scripts/experiments/frozen.json"
        "{\"claim_table_rules\": {\"path\": \"docs/rules/claim.md\", \"sha256\": \"00\"}, \"entries\": {}}\n")
    planted_write("${R}" "docs/rules/claim.md" "rules\n")
    planted_write("${R}" "docs/lab/paper/v2/deviation-log.md" "| Date | Entry |\n|---|---|\n| 2026-12-05 | E04 |\n")
    planted_commit("${R}" REV feature)
    planted_feature(_f MG-700 "${SP}" REV "${REV}")
    planted_ledger("${R}" "${_f}")
    planted_commit("${R}" BASE "ledger: record")
endmacro()

macro(_repath from to)
    _ledger("${R}" --root "${R}" repath --from "${from}" --to "${to}" --note "owner 2026-12-07: paper archive folders move")
endmacro()

macro(_frozen)
    _ledger("${R}" premerge frozen --repo "${R}" --from 1)
endmacro()

# 1. a path-only edit passes (FROZEN-DRIFT side and STALE side), and the ledger write is byte-stable
_setup(path_only)
planted_write("${R}" "${SP}/spec.md" "${MOVED1}")
_repath("${OLD1}" "${NEW1}")
_expect(repath_recorded 0 TEXTS "repath recorded: ${OLD1} -> ${NEW1}")
_ledger("${R}" --root "${R}" roundtrip "${R}/.autonomy/ledger.json" "${SCRATCH}/roundtrip.json")
file(SHA256 "${R}/.autonomy/ledger.json" _a)
file(SHA256 "${SCRATCH}/roundtrip.json" _b)
if(RC EQUAL 0 AND _a STREQUAL _b)
    set(RC 0)
else()
    set(RC 1)
endif()
_expect(ledger_roundtrip_byte_stable 0)
planted_commit("${R}" _o "move ${OLD1}")
_frozen()
_expect(path_only_edit_passes 0 NOTEXTS "FROZEN-DRIFT")
_ledger("${R}" premerge check --repo "${R}" --branch HEAD --base "${BASE}")
_expect(path_only_edit_not_stale 0 NOTEXTS "STALE")
_ledger("${R}" --root "${R}" lint --before "${R}/.autonomy/ledger.json" --from 1)
_expect(path_only_edit_lint 0 NOTEXTS "FROZEN-DRIFT")
_repath("${OLD1}" "${NEW1}")
_expect(repath_repeat_is_unchanged 0 TEXTS "already recorded")

# 2. a path edit plus one changed word fails
_setup(word)
planted_write("${R}" "${SP}/spec.md" "${WORD}")
_repath("${OLD1}" "${NEW1}")
planted_commit("${R}" _o "move plus word")
_frozen()
_expect(path_edit_plus_word_fails 1 TEXTS "FROZEN-DRIFT MG-700 ${SP}/spec.md")
_ledger("${R}" premerge check --repo "${R}" --branch HEAD --base "${BASE}")
_expect(path_edit_plus_word_stale 1 TEXTS "STALE MG-700 ${SP}/spec.md")

# 3.-5. refusals: frozen.json, a file frozen.json pins, the deviation-log registration; the ledger is not written
_setup(refuse)
file(SHA256 "${R}/.autonomy/ledger.json" _before)
_repath("scripts/experiments" "scripts/archive/experiments")
_expect(repath_frozen_json_refused 1 TEXTS "REFUSED repath --from" "scripts/experiments/frozen.json")
_repath("${OLD1}" "docs/x/frozen.json")
_expect(repath_frozen_json_target_refused 1 TEXTS "REFUSED repath --to" "frozen.json")
_repath("docs/rules" "docs/archive/rules")
_expect(repath_pinned_file_refused 1 TEXTS "REFUSED repath --from" "docs/rules/claim.md")
_repath("docs/lab/paper/v2" "docs/lab/archive/v2")
_expect(repath_deviation_log_refused 1 TEXTS "REFUSED repath --from" "deviation-log")
_repath("docs/lab/paper/v2/deviation-log.md" "docs/lab/archive/deviation-log.md")
_expect(repath_deviation_log_file_refused 1 TEXTS "REFUSED repath" "deviation-log")
file(SHA256 "${R}/.autonomy/ledger.json" _after)
if(_before STREQUAL _after)
    set(RC 0)
else()
    set(RC 1)
endif()
_expect(refusal_leaves_ledger_unchanged 0)

# 6. two substitutions in one file pass
_setup(two)
planted_write("${R}" "${SP}/spec.md" "${MOVED2}")
_repath("${OLD1}" "${NEW1}")
_repath("${OLD2}" "${NEW2}")
planted_commit("${R}" _o "move both")
_frozen()
_expect(two_substitutions_pass 0 NOTEXTS "FROZEN-DRIFT")

# 7. with no repins recorded, the behaviour is unchanged
_setup(none)
planted_write("${R}" "${SP}/spec.md" "${MOVED1}")
planted_commit("${R}" _o "move without repath")
_frozen()
_expect(no_repins_unchanged 1 TEXTS "FROZEN-DRIFT MG-700 ${SP}/spec.md")

# short form: one substring pair covers docs/lab/paper/lit/... and paper/lit/...; paper/literature is not a match
set(GATED_TEXT "# MG-700\n\nsee docs/lab/paper/lit/a.md, paper/lit/b.md and paper/lit\nkeep paper/literature/c.md\n")
_setup(short)
unset(GATED_TEXT)
set(_lit "paper/evidence/literature")
planted_write("${R}" "${SP}/spec.md"
    "# MG-700\n\nsee docs/lab/${_lit}/a.md, ${_lit}/b.md and ${_lit}\nkeep paper/literature/c.md\n")
_repath("paper/lit" "paper/evidence/literature")
_expect(short_form_repath_recorded 0 TEXTS "repath recorded")
planted_commit("${R}" _o "short form move")
_frozen()
_expect(short_form_both_prefixes_pass 0 NOTEXTS "FROZEN-DRIFT")
planted_write("${R}" "${SP}/spec.md"
    "# MG-700\n\nsee docs/lab/${_lit}/a.md, ${_lit}/b.md and ${_lit}\nkeep ${_lit}erature/c.md\n")
planted_commit("${R}" _o "over-eager move of paper/literature")
_frozen()
_expect(name_boundary_not_matched 1 TEXTS "FROZEN-DRIFT MG-700 ${SP}/spec.md")

# NEW already in a gated spec file: the reversal would be ambiguous, so repath refuses
set(GATED_TEXT "# MG-700\n\nsee ${OLD1}/a.md and the older ${NEW1}/z.md\n")
_setup(ambiguous)
unset(GATED_TEXT)
file(SHA256 "${R}/.autonomy/ledger.json" _before)
_repath("${OLD1}" "${NEW1}")
_expect(repath_new_in_gated_spec_refused 1 TEXTS "REFUSED repath --to" "already occurs in the gated spec file")
file(SHA256 "${R}/.autonomy/ledger.json" _after)
if(_before STREQUAL _after)
    set(RC 0)
else()
    set(RC 1)
endif()
_expect(ambiguous_refusal_leaves_ledger_unchanged 0)
# a longer name that only starts with NEW does not count (boundary rule)
set(GATED_TEXT "# MG-700\n\nsee ${OLD1}/a.md and ${NEW1}-old/z.md\n")
_setup(ambiguous_boundary)
unset(GATED_TEXT)
_repath("${OLD1}" "${NEW1}")
_expect(repath_new_prefix_of_longer_name_allowed 0 TEXTS "repath recorded")

# a registration file inside a spec folder never matches through a repin
_setup(regfile)
planted_write("${R}" "${SP}/contracts/frozen.json" "{\"see\": \"${NEW1}/a.md\"}\n")
_repath("${OLD1}" "${NEW1}")
planted_commit("${R}" _o "move in a frozen.json")
_frozen()
_expect(registration_file_never_repath_matched 1 TEXTS "FROZEN-DRIFT MG-700 ${SP}/contracts/frozen.json")

# registration-unchanged: passes on an untouched registration, fails on each planted change
_setup(reg)
_ledger("${R}" --root "${R}" registration-unchanged --base "${REV}")
_expect(registration_unchanged_passes 0 TEXTS "OK registration unchanged")
planted_write("${R}" "docs/lab/paper/v2/deviation-log.md" "| Date | Entry |\n|---|---|\n| 2026-12-05 | E05 |\n")
planted_commit("${R}" _o "edit a registration row")
_ledger("${R}" --root "${R}" registration-unchanged --base "${REV}")
_expect(registration_deviation_row_changed_fails 1 TEXTS "REGISTRATION-CHANGED docs/lab/paper/v2/deviation-log.md")
_setup(reg2)
planted_write("${R}" "docs/rules/claim.md" "rules v2\n")
planted_commit("${R}" _o "edit a pinned file")
_ledger("${R}" --root "${R}" registration-unchanged --base "${REV}")
_expect(registration_pinned_file_changed_fails 1 TEXTS "REGISTRATION-CHANGED docs/rules/claim.md")
_setup(reg3)
planted_remove("${R}" "scripts/experiments/frozen.json")
planted_commit("${R}" _o "move frozen.json away")
_ledger("${R}" --root "${R}" registration-unchanged --base "${REV}")
_expect(registration_frozen_json_removed_fails 1 TEXTS "REGISTRATION-CHANGED scripts/experiments/frozen.json (removed")

planted_report(repath.cmake)
message("OK governance.r6_ledger_repath: every case passed")
