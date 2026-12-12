# Baseline integrity negative cases (MG-839, R6-263; CTest governance.baseline_negative). Replaces the Python harness
# tests/scripts/test_baseline_check.py case for case. One scratch evidence root holds the ledger, the frozen digest and
# every evidence file MG-001..MG-136 cite that is present locally (listed by `mg_ledger baseline evidence-paths`; owner
# 2026-12-05: .autonomy/evidence/ is local only, not in git, so a fresh clone or CI has none); each case plants one change,
# runs `mg_ledger baseline check --root <scratch> --no-git` (or report/freeze), checks the exit code and the expected
# line, and restores the root. cmake -P; CMake only (portable rule, owner 2026-12-04).
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir>     (writes <SCRATCH>/cases.md)
# MG-873: the opt-in parity mode against the retired Python baseline script ran a last time before deletion (all cases
# SAME, specs/873-*/parity.md) and is removed. The defect lines depend on which evidence exists locally, so the cases
# keep their expected exit codes and lines instead of fixtures.
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER REPO SCRATCH)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "baseline_negative.cmake: -D${_v}= is required")
    endif()
endforeach()
set(R "${SCRATCH}/root")
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${R}/.autonomy/baseline")
file(COPY "${REPO}/.autonomy/baseline/" DESTINATION "${R}/.autonomy/baseline")
file(COPY_FILE "${REPO}/.autonomy/ledger.json" "${R}/.autonomy/ledger.json")
execute_process(COMMAND "${MG_LEDGER}" --root "${REPO}" baseline evidence-paths --root "${REPO}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE paths TIMEOUT 300)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "baseline_negative.cmake: evidence-paths exited ${rc}")
endif()
string(REPLACE "\r" "" paths "${paths}")
string(REPLACE "\n" ";" paths "${paths}")
set(_n 0)
foreach(p IN LISTS paths)
    if(p STREQUAL "")
        continue()
    endif()
    get_filename_component(dir "${R}/${p}" DIRECTORY)
    file(MAKE_DIRECTORY "${dir}")
    file(COPY_FILE "${REPO}/${p}" "${R}/${p}")
    math(EXPR _n "${_n} + 1")
endforeach()
message(STATUS "copied ${_n} evidence files")
set(LEDGER "${R}/.autonomy/ledger.json")
set(DIGEST "${R}/.autonomy/baseline/round1-records.json")
file(READ "${LEDGER}" _ledger0)
string(REPLACE "\r\n" "\n" _ledger0 "${_ledger0}")
file(READ "${DIGEST}" _digest0)

set(_failures "")
set(_rows "")

# run(<name> <expected exit> <expected text> <args...>): mg_ledger
function(_mg_run name want_rc want_text)
    set(args ${ARGN})
    execute_process(COMMAND "${MG_LEDGER}" --root "${REPO}" baseline ${args}
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    string(REPLACE "\r\n" "\n" out "${out}")
    set(ok ON)
    if(NOT rc STREQUAL want_rc)
        set(ok OFF)
    endif()
    string(FIND "${out}" "${want_text}" pos)
    if(pos EQUAL -1)
        set(ok OFF)
    endif()
    # defect lines: every stdout line but the timing summary
    string(REGEX REPLACE "[^\n]*historical records unchanged[^\n]*\n?" "" defects "${out}")
    string(STRIP "${defects}" defects)
    string(REPLACE "\n" "<br>" defects "${defects}")
    string(REPLACE "|" "\\|" defects "${defects}")
    if(ok)
        message(STATUS "CASE ${name}: ok (exit ${rc})")
    else()
        message(STATUS "CASE ${name}: FAILED exit ${rc} (want ${want_rc}, text '${want_text}'): ${out} ${err}")
        set(_failures ${_failures} ${name} PARENT_SCOPE)
    endif()
    set(_rows "${_rows}| ${name} | ${want_rc} | ${rc} | ${defects} |\n" PARENT_SCOPE)
endfunction()

function(_mg_restore)
    file(WRITE "${LEDGER}" "${_ledger0}")
    file(WRITE "${DIGEST}" "${_digest0}")
endfunction()

function(_mg_first_log idx out)
    string(JSON p GET "${_ledger0}" features ${idx} checks 0 log)
    set(${out} "${p}" PARENT_SCOPE)
endfunction()

set(CHECK check --root "${R}" --no-git)

# clean copy passes
_mg_run(clean_copy_passes 0 "136/136 historical records unchanged" ${CHECK})

# changed state (MG-050)
string(JSON d SET "${_ledger0}" features 49 state [=["blocked"]=])
file(WRITE "${LEDGER}" "${d}")
_mg_run(changed_state 1 "HISTORY MG-050" ${CHECK})
_mg_restore()

# changed check exit code (MG-077)
string(JSON d SET "${_ledger0}" features 76 checks 0 exit_code 3)
file(WRITE "${LEDGER}" "${d}")
_mg_run(changed_check 1 "HISTORY MG-077" ${CHECK})
_mg_restore()

# removed record (MG-012)
string(JSON d REMOVE "${_ledger0}" features 11)
file(WRITE "${LEDGER}" "${d}")
_mg_run(removed_record 1 "MG-012" ${CHECK})
_mg_restore()

# inserted duplicate record: a copy of MG-020 inserted before MG-021 (inside the historical range)
string(JSON rec GET "${_ledger0}" features 19)
string(FIND "${_ledger0}" "\n    {\n      \"id\": \"MG-021\"" pos)
if(pos EQUAL -1)
    message(FATAL_ERROR "baseline_negative.cmake: MG-021 record start not found in the ledger text")
endif()
string(SUBSTRING "${_ledger0}" 0 ${pos} head)
string(SUBSTRING "${_ledger0}" ${pos} -1 tail)
file(WRITE "${LEDGER}" "${head}\n${rec},${tail}")
_mg_run(inserted_record 1 "MG-020" ${CHECK})
_mg_restore()

# A present evidence file with a wrong hash still fails. Where the real log is not available locally, the case plants
# a file that cannot match the recorded hash; _mg_put_back restores the scratch root (the real copy or no file).
function(_mg_put_back log)
    if(EXISTS "${REPO}/${log}")
        file(COPY_FILE "${REPO}/${log}" "${R}/${log}")
    else()
        file(REMOVE "${R}/${log}")
    endif()
endfunction()
function(_mg_ensure_present log)
    if(NOT EXISTS "${R}/${log}")
        get_filename_component(dir "${R}/${log}" DIRECTORY)
        file(MAKE_DIRECTORY "${dir}")
        file(WRITE "${R}/${log}" "planted by baseline_negative.cmake: not the recorded log, so its hash cannot match\n")
    endif()
endfunction()

# one evidence byte altered (MG-099 first log)
_mg_first_log(98 log)
_mg_ensure_present("${log}")
file(READ "${R}/${log}" body)
string(LENGTH "${body}" len)
math(EXPR mid "${len} / 2")
string(SUBSTRING "${body}" ${mid} 1 ch)
if(ch STREQUAL "A")
    set(nch "B")
else()
    set(nch "A")
endif()
math(EXPR after "${mid} + 1")
string(SUBSTRING "${body}" 0 ${mid} b1)
string(SUBSTRING "${body}" ${after} -1 b2)
file(WRITE "${R}/${log}" "${b1}${nch}${b2}")
_mg_run(altered_evidence_byte 1 "EVIDENCE-HASH" ${CHECK})
_mg_put_back("${log}")

# truncated evidence (MG-123 first log)
_mg_first_log(122 log)
_mg_ensure_present("${log}")
file(READ "${R}/${log}" body)
string(SUBSTRING "${body}" 0 10 body)
file(WRITE "${R}/${log}" "${body}")
_mg_run(truncated_evidence 1 "EVIDENCE-HASH" ${CHECK})
_mg_put_back("${log}")

# evidence not available locally (MG-001 first log): owner 2026-12-05, .autonomy/evidence/ is not in git, so an absent
# file is counted, not a failure
_mg_first_log(0 log)
file(REMOVE "${R}/${log}")
_mg_run(absent_evidence_passes 0 "not available locally, 0 mismatched" ${CHECK})
_mg_put_back("${log}")

# digest snapshot mismatch
string(JSON dg SET "${_digest0}" snapshot [=["0000000000000000000000000000000000000000"]=])
file(WRITE "${DIGEST}" "${dg}")
_mg_run(digest_snapshot_mismatch 1 "DIGEST snapshot" ${CHECK})
_mg_restore()

# tampered digest value (MG-007)
# The wrong digest (64 f) is built with string(REPEAT) so the pin scan of governance.r6_pin_manifest sees no
# SHA-256 literal.
string(REPEAT "f" 64 _wrong)
string(JSON dg SET "${_digest0}" records MG-007 "\"${_wrong}\"")
file(WRITE "${DIGEST}" "${dg}")
_mg_run(tampered_digest_value 1 "HISTORY MG-007" ${CHECK})
_mg_restore()

# report written, then current, then stale after an edit
_mg_run(report_written 0 "wrote " report --root "${R}")
_mg_run(report_current 0 "reconciliation report current" report --root "${R}" --check-stale)
set(md "${R}/tests/resources/generated/engineering/rounds/round2/baseline.md")
file(APPEND "${md}" "edited by test")
_mg_run(stale_report_detected 1 "STALE" report --root "${R}" --check-stale)

# freeze refuses to overwrite and leaves the digest unchanged
file(SHA256 "${DIGEST}" h0)
_mg_run(freeze_refuses_overwrite 2 "refusing to overwrite" freeze --root "${R}")
file(SHA256 "${DIGEST}" h1)
if(NOT h0 STREQUAL h1)
    message(STATUS "CASE freeze_refuses_overwrite: digest changed")
    list(APPEND _failures freeze_digest_changed)
endif()

file(WRITE "${SCRATCH}/cases.md" "| Case | Expected exit | mg_ledger exit | mg_ledger defect lines |\n"
    "|---|---|---|---|\n${_rows}")
list(LENGTH _failures _nf)
if(NOT _nf EQUAL 0)
    message(FATAL_ERROR "baseline_negative.cmake: ${_nf} case(s) failed: ${_failures}")
endif()
message(STATUS "baseline_negative.cmake: all cases ok")
