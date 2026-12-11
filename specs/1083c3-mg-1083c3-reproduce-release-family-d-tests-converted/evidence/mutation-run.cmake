# MG-1083c3 evidence runner (pattern of the c1 and c2 runners): copies of the evidence.r7_oracle_runner export (never
# the export itself), one unmutated copy `base` and one copy per mutation with one literal of its
# scripts/experiments/evidence.py replaced (the old evidence.py that tests/r6/runner/oracle_evidence.py launches when
# MG_R7_ORACLE_RUNNER names the copy). The old Python checks (tests/r6/r7/reproduce_check.py [--tracks],
# release_check.py) and the new `mg_core_tests r7_repro_harness` run every case against each copy. A case agrees when old
# and new give the same verdict (pass/fail). The FAIL ids of the new side and the failed-check counts of both sides are
# logged per case. Planted and development inputs only; never the sealed evaluation folder.
#   cmake -DROOT=<repo> -DBIN=<Release folder> -DPYTHON=<python> -DQTBIN=<Qt bin> -DORACLE=<build>/evidence/r7-oracle/runner
#         -DWORK=<scratch> -DLOG=<log file> [-DONLY=<tree,tree...>] [-DCASES=<case,case...>] -P mutation-run.cmake
# Run with the Python checks still present (before the removal commit).
cmake_minimum_required(VERSION 3.25)
foreach(_v ROOT BIN PYTHON QTBIN ORACLE WORK LOG)
    if(NOT ${_v})
        message(FATAL_ERROR "mutation-run: pass -D${_v}=")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

set(_trees base m_outcome_word m_exit_validation m_exit_io m_build_missing m_files_count m_claim_header
    m_release_step m_check_outcome m_readme_record m_assembled m_run_name m_wrong_build m_timing_class
    m_hash_mismatch m_claim_mismatch)
if(ONLY)
    string(REPLACE "," ";" _trees "${ONLY}")
endif()
set(_cases reproduce tracks release)
if(CASES)
    string(REPLACE "," ";" _cases "${CASES}")
endif()

function(mutant name from to)
    if(NOT name IN_LIST _trees)
        return()
    endif()
    file(COPY "${ORACLE}/" DESTINATION "${WORK}/${name}" PATTERN "__pycache__" EXCLUDE)
    set(_f "${WORK}/${name}/scripts/experiments/evidence.py")
    if(NOT "${from}" STREQUAL "")
        file(READ "${_f}" _t)
        string(FIND "${_t}" "${from}" _at)
        if(_at EQUAL -1)
            message(FATAL_ERROR "mutant ${name}: '${from}' not found in evidence.py")
        endif()
        string(REPLACE "${from}" "${to}" _t "${_t}")
        file(WRITE "${_f}" "${_t}")
    endif()
endfunction()
mutant(base "" "")
mutant(m_outcome_word "outcome = \"differs\" if cmp.diffs else \"reproduced\""
       "outcome = \"differsX\" if cmp.diffs else \"reproduced\"")
mutant(m_exit_validation "EXIT_OK, EXIT_USAGE, EXIT_IO, EXIT_VALIDATION = 0, 2, 3, 5"
       "EXIT_OK, EXIT_USAGE, EXIT_IO, EXIT_VALIDATION = 0, 2, 3, 6")
mutant(m_exit_io "EXIT_OK, EXIT_USAGE, EXIT_IO, EXIT_VALIDATION = 0, 2, 3, 5"
       "EXIT_OK, EXIT_USAGE, EXIT_IO, EXIT_VALIDATION = 0, 2, 4, 5")
mutant(m_build_missing "f\"build folder {build.name} missing\"" "f\"build folderX {build.name} missing\"")
mutant(m_files_count "        compared[\"files\"] += 1\n        cmp.text(rel"
       "        compared[\"files\"] += 2\n        cmp.text(rel")
mutant(m_claim_header "lines = [\"# Round 6 claim table\"" "lines = [\"# Round 6 claim tableX\"")
mutant(m_release_step "step_(\"cli-reference\", cli_reference_main" "step_(\"cli-referenceX\", cli_reference_main")
mutant(m_check_outcome "\"outcome\": \"defects\" if defects else \"verified\", \"defects\": defects"
       "\"outcome\": \"defects\" if defects else \"verifiedX\", \"defects\": defects")
mutant(m_readme_record "f\"- Of record: {'yes'" "f\"- Of recordX: {'yes'")
mutant(m_assembled "m[\"outcome\"] = \"assembled_with_findings\" if findings else \"assembled\""
       "m[\"outcome\"] = \"assembled_with_findings\" if findings else \"assembledX\"")
# second set (mutation-log-2.txt): the wrong-build report, the timing class and two release check defect codes
mutant(m_wrong_build "outcome=\"wrong_build\", first_difference=None" "outcome=\"wrong_buildX\", first_difference=None")
mutant(m_timing_class "\"class\": \"timing\" if timing else \"exact\"" "\"class\": \"timingX\" if timing else \"exact\"")
mutant(m_hash_mismatch "bad(\"hash_mismatch\", f\"{name} changed or missing since assembly\")"
       "bad(\"hash_mismatchX\", f\"{name} changed or missing since assembly\")")
mutant(m_claim_mismatch "bad(\"claim_status_mismatch\", f\"{r['id']}:" "bad(\"claim_status_mismatchX\", f\"{r['id']}:")
# control: the output folder name is blanked by both sides, so this mutant must pass both
mutant(m_run_name "outcome=outcome, run=out.name," "outcome=outcome, run=out.name + \"-x\",")

set(_log "")
set(_bad 0)
function(run_case tree kase)
    set(_o "${WORK}/${tree}")
    set(_flag "")
    set(_py reproduce_check.py)
    if(kase STREQUAL "reproduce")
        set(_pass "r7_reproduce: OK")
    elseif(kase STREQUAL "tracks")
        set(_flag --tracks)
        set(_pass "r7_reproduce_tracks: OK")
    else()
        set(_py release_check.py)
        set(_pass "r7_release: OK")
    endif()
    set(_env "${CMAKE_COMMAND}" -E env --modify "PATH=path_list_prepend:${QTBIN}" "MG_R7_ORACLE_RUNNER=${_o}"
        QT_QPA_PLATFORM=offscreen MIDIGENESIS_TEST_SYSTEM_PREFS=neutral PYTHONDONTWRITEBYTECODE=1
        "MG_EVIDENCE=${BIN}/mg_evidence.exe")
    execute_process(COMMAND ${_env} "${PYTHON}" -I "${ROOT}/tests/r6/r7/${_py}" ${_flag}
                            --evidence "${BIN}/mg_evidence.exe" --midigenesis "${BIN}/midigenesis.exe"
                            --studio-core "${BIN}/midigenesis_studio_core.exe"
                    RESULT_VARIABLE _ro OUTPUT_VARIABLE _oo ERROR_VARIABLE _eo TIMEOUT 1800)
    execute_process(COMMAND ${_env} "${BIN}/mg_core_tests.exe" r7_repro_harness --case ${kase}
                            --mg-evidence "${BIN}/mg_evidence.exe" --midigenesis "${BIN}/midigenesis.exe"
                            --studio-core "${BIN}/midigenesis_studio_core.exe" --python "${PYTHON}" --source "${ROOT}"
                    RESULT_VARIABLE _rn OUTPUT_VARIABLE _on ERROR_VARIABLE _en TIMEOUT 1800)
    set(_op fail)
    if(_ro EQUAL 0 AND _oo MATCHES "${_pass}")
        set(_op pass)
    endif()
    set(_np fail)
    if(_rn EQUAL 0 AND _on MATCHES "${_pass}")
        set(_np pass)
    endif()
    string(REGEX MATCHALL "FAIL R[PTLX]-[0-9S]+" _ids "${_on}")
    list(REMOVE_DUPLICATES _ids)
    string(REPLACE "FAIL " "" _ids "${_ids}")
    string(REGEX MATCH "\\(([0-9]+) of ([0-9]+) checks\\)" _m "${_oo}")
    set(_ofn 0)
    if(_m)
        set(_ofn "${CMAKE_MATCH_1}")
    endif()
    string(REGEX MATCH "\\(([0-9]+) of ([0-9]+) checks\\)" _m "${_on}")
    set(_nfn 0)
    if(_m)
        set(_nfn "${CMAKE_MATCH_1}")
    endif()
    string(REGEX MATCH "OK \\(([0-9]+) checks\\)" _m "${_oo}")
    set(_ocount "")
    if(_m)
        set(_ocount " checks=${CMAKE_MATCH_1}")
    endif()
    string(REGEX MATCH "OK \\(([0-9]+) checks\\)" _m "${_on}")
    set(_ncount "")
    if(_m)
        set(_ncount " checks=${CMAKE_MATCH_1}")
    endif()
    set(_agree no)
    if(_op STREQUAL _np)
        set(_agree yes)
    else()
        math(EXPR _b "${_bad} + 1")
        set(_bad ${_b} PARENT_SCOPE)
    endif()
    file(APPEND "${LOG}.detail" "==== ${tree} ${kase}\n-- old (exit ${_ro})\n${_oo}${_eo}\n-- new (exit ${_rn})\n${_on}${_en}\n")
    set(_log "${_log}case ${tree} ${kase} old=${_op}(${_ofn} failed${_ocount}) new=${_np}(${_nfn} failed${_ncount}) agree=${_agree} new_fail_ids=${_ids}\n" PARENT_SCOPE)
endfunction()

file(WRITE "${LOG}.detail" "")
foreach(_tree ${_trees})
    foreach(_case ${_cases})
        run_case(${_tree} ${_case})
        file(WRITE "${LOG}" "${_log}")
    endforeach()
endforeach()
file(WRITE "${LOG}" "${_log}disagreements=${_bad}\n")
file(REMOVE_RECURSE "${WORK}")
message("mutation-run: disagreements=${_bad}")
