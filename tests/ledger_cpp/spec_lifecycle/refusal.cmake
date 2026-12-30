# ledger_cpp.spec_delete_refused (MG-1086, owner rule 2026-12-09, steer.md 11.10 Q5/Q6): spec-lifecycle apply
# refuses with exit 3 `SPEC_DELETE_UNAUTHORIZED` before any Git write unless a committed authorization record names the
# exact plan. Disposable repository: no record, an untracked, modified, outside, wrong-digest, wrong-feature,
# incomplete or wrong-schema record all refuse and leave refs, HEAD, index, status and objects unchanged. Real tree:
# apply against SOURCE_ROOT (this repository, which holds no authorization record) with a plan naming a folder that does
# not exist refuses the same way, and HEAD, `status --porcelain -- specs .autonomy` and the index are unchanged.
# The gate runs it without SOURCE_ROOT: then the part on the real tree is left out and the repository is not touched.
#   -DMG_LEDGER=<mg_ledger> -DSCRATCH=<dir> [-DSOURCE_ROOT=<repository>]
cmake_minimum_required(VERSION 3.28)
set(DRIVER refusal.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/common.cmake")

set(F "specs/821-mg-821-refusal")
_sh_ledger(L MG-821 "${F}")
_sl_folder(FOLDER "${F}")
set(R "${SCRATCH}/repo")
set(CIT "${SCRATCH}/citations.json")
set(PLAN "${SCRATCH}/plan.json")
_sh_init("${R}" LEDGER "${L}")
_sh_commit("${R}" "spec kit folder" ${FOLDER})
_sh_run("${R}" map --out "${CIT}")
_sl_run("${R}" plan --citations "${CIT}" --feature MG-821 --out "${PLAN}")
_sh_check("plan made" rc EQUAL 0)

# _rf_refused(case reason args...): apply must exit 3 with the reason and leave the repository unchanged
macro(_rf_refused case reason)
    _sl_run("${R}" apply --plan "${PLAN}" --citations "${CIT}" ${ARGN})
    _sh_check("${case}: exit 3" rc EQUAL 3)
    _sh_has("${case}: refused" "SPEC_DELETE_UNAUTHORIZED ")
    _sh_has("${case}: reason" "${reason}")
    _sh_lacks("${case}: nothing staged" "files staged for deletion")
    _sh_check("${case}: spec folder still present" EXISTS "${R}/${F}/spec.md")
endmacro()

_rf_refused(no_record "no authorization record given")

set(A "${R}/.autonomy/spec-retirement")
_sl_auth("${A}/untracked.json" "${PLAN}" "MG-821")
_rf_refused(untracked "record .autonomy/spec-retirement/untracked.json is not tracked" --authorization "${A}/untracked.json")
file(REMOVE "${A}/untracked.json")

_sl_auth("${A}/modified.json" "${PLAN}" "MG-821")
_sh_commit("${R}" "record (fixture)")
file(APPEND "${A}/modified.json" " ")
_rf_refused(modified "record .autonomy/spec-retirement/modified.json has local changes" --authorization "${A}/modified.json")
_sh_git("${R}" checkout -q -- .autonomy/spec-retirement/modified.json)

_sl_auth("${SCRATCH}/outside.json" "${PLAN}" "MG-821")
_rf_refused(outside "is not inside the repository" --authorization "${SCRATCH}/outside.json")

# wrong digest: the record names another plan
file(WRITE "${SCRATCH}/other.plan.json" "other plan\n")
_sl_auth("${A}/digest.json" "${SCRATCH}/other.plan.json" "MG-821")
_sl_auth("${A}/features.json" "${PLAN}" "MG-821;MG-999")
_sl_auth("${A}/empty.json" "${PLAN}" "MG-821")
file(READ "${A}/empty.json" _j)
string(REPLACE "\"wave\": \"fixture-wave-1\"" "\"wave\": \"\"" _j "${_j}")
file(WRITE "${A}/empty.json" "${_j}")
_sl_auth("${A}/schema.json" "${PLAN}" "MG-821")
file(READ "${A}/schema.json" _j)
string(REPLACE "mg.r8.spec_retirement_authorization/1" "mg.r8.spec_retirement_authorization/0" _j "${_j}")
file(WRITE "${A}/schema.json" "${_j}")
_sh_commit("${R}" "records (fixture)")
_rf_refused(digest "record plan_sha256 does not name this plan" --authorization "${A}/digest.json")
_rf_refused(features "record features do not equal the plan's features" --authorization "${A}/features.json")
_rf_refused(empty_field "record field wave is missing or empty" --authorization "${A}/empty.json")
_rf_refused(schema "record schema is not mg.r8.spec_retirement_authorization/1" --authorization "${A}/schema.json")

# positive control in the same repository: the committed, complete record naming this plan is accepted
_sl_exec("${R}" apply --plan "${PLAN}" --citations "${CIT}" --authorization "${A}/modified.json")
_sh_check("valid record: accepted (exit 0)" rc EQUAL 0)
_sh_has("valid record: staged" "spec lifecycle apply: 5 files staged for deletion (not committed)")

if(NOT DEFINED SOURCE_ROOT OR SOURCE_ROOT STREQUAL "")
    _sh_finish()
    return()
endif()

# --- this repository's real tree: refused, unchanged ----------------------------------------------------------------
function(_rf_real_state out)
    set(s "")
    foreach(_args "rev-parse;HEAD" "status;--porcelain;--untracked-files=all;--;specs;.autonomy"
                  "rev-parse;--path-format=absolute;--git-path;index")
        execute_process(COMMAND "${GIT}" -C "${SOURCE_ROOT}" ${_args} RESULT_VARIABLE r OUTPUT_VARIABLE o
            OUTPUT_STRIP_TRAILING_WHITESPACE)
        string(APPEND s "${_args}: rc=${r} ${o}\n")
        if(_args MATCHES "git-path" AND r EQUAL 0 AND EXISTS "${o}")
            file(SHA256 "${o}" _idx)
            string(APPEND s "index sha256 ${_idx}\n")
        endif()
    endforeach()
    set(${out} "${s}" PARENT_SCOPE)
endfunction()
execute_process(COMMAND "${GIT}" -C "${SOURCE_ROOT}" rev-parse HEAD RESULT_VARIABLE _rr OUTPUT_VARIABLE _real_head
    OUTPUT_STRIP_TRAILING_WHITESPACE)
_sh_check("real tree: is a Git repository" _rr EQUAL 0)
set(RP "${SCRATCH}/real.plan.json")
file(WRITE "${RP}" "{\n  \"schema\": \"mg.r8.spec_deletion_plan/1\",\n  \"head\": \"${_real_head}\",\n  \"features\": [\"MG-0000\"],\n  \"files\": [{\"id\": \"MG-0000\", \"path\": \"specs/0000-mg-0000-never-exists/spec.md\", \"sha256\": \"0000000000000000000000000000000000000000000000000000000000000000\"}]\n}\n")
file(WRITE "${SCRATCH}/real.citations.json" "{\n  \"schema\": \"mg.r8.spec_citations/1\",\n  \"revision\": \"${_real_head}\",\n  \"citations\": []\n}\n")
_sl_auth("${SCRATCH}/real.auth.json" "${RP}" "MG-0000")
foreach(_case no_record outside_record)
    if(_case STREQUAL "no_record")
        set(_auth "")
    else()
        set(_auth --authorization "${SCRATCH}/real.auth.json")
    endif()
    _rf_real_state(_before)
    _sl_exec("${SOURCE_ROOT}" apply --plan "${RP}" --citations "${SCRATCH}/real.citations.json" ${_auth})
    _rf_real_state(_after)
    message(STATUS "real tree ${_case}: exit ${rc}: ${out}")
    _sh_check("real tree ${_case}: exit 3" rc EQUAL 3)
    _sh_has("real tree ${_case}: refused" "SPEC_DELETE_UNAUTHORIZED")
    set(_same OFF)
    if(_before STREQUAL _after)
        set(_same ON)
    endif()
    _sh_check("real tree ${_case}: HEAD, specs/.autonomy status and index unchanged" _same)
endforeach()

_sh_finish()
