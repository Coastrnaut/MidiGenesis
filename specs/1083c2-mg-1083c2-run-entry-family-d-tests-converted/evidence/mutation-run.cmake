# MG-1083c2 evidence runner (pattern of specs/1083c1-mg-1083c1-op-family-d-tests-converted/evidence/mutation-run.cmake):
# copies of the evidence.r7_oracle_runner export (never the export itself), one unmutated copy `base` and one copy per
# mutation with one literal of its scripts/experiments/run_experiment.py replaced; then the old Python harnesses
# (tests/r6/r7/run_entry_check.py, run_rendering_check.py, test_runner_context.py) and the new
# `mg_core_tests r7_run_harness` run every case against each copy (MG_R7_ORACLE_RUNNER pointed at it). A case agrees
# when old and new give the same verdict (pass/fail). The FAIL ids of the new side and the failed-check counts of both
# sides are logged per case. Planted and development inputs only; no holdout path.
#   cmake -DROOT=<repo> -DBIN=<Release folder> -DPYTHON=<python> [-DGIT=<git>] -DORACLE=<build>/evidence/r7-oracle/runner
#         -DWORK=<scratch> -DLOG=<log file> [-DONLY=<tree,tree...>] -P mutation-run.cmake
# Run with the Python harnesses still present (before the removal commit). The second run (-DONLY=m_cluster_gate,
# m_analysis_reason, evidence/mutation-log-2.txt) reaches RE-012 and RE-013, which m_cluster and m_analysis_error left
# passing (the oracle still refused the cluster fault; "analysis_errorX" still holds "analysis_error").
cmake_minimum_required(VERSION 3.25)
if(NOT GIT)  # a path with spaces does not pass through cmd /c intact: found here instead
    find_program(GIT git REQUIRED)
endif()
foreach(_v ROOT BIN PYTHON GIT ORACLE WORK LOG)
    if(NOT ${_v})
        message(FATAL_ERROR "mutation-run: pass -D${_v}=")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(mutant_copy name from to)
    file(COPY "${ORACLE}/" DESTINATION "${WORK}/${name}" PATTERN "__pycache__" EXCLUDE)
    set(_f "${WORK}/${name}/scripts/experiments/run_experiment.py")
    if(NOT "${from}" STREQUAL "")
        file(READ "${_f}" _t)
        string(FIND "${_t}" "${from}" _at)
        if(_at EQUAL -1)
            message(FATAL_ERROR "mutant ${name}: '${from}' not found in run_experiment.py")
        endif()
        string(REPLACE "${from}" "${to}" _t "${_t}")
        file(WRITE "${_f}" "${_t}")
    endif()
endfunction()

set(_trees base m_outcome_line m_render m_wording_guard m_exit_refused m_analysis_error m_home m_context_attr
    m_cluster m_hash_mismatch m_indent m_traceback m_note m_cluster_gate m_analysis_reason)
if(ONLY)
    string(REPLACE "," ";" _trees "${ONLY}")
endif()
function(mutant name from to)
    if(name IN_LIST _trees)
        mutant_copy("${name}" "${from}" "${to}")
    endif()
endfunction()
mutant(base "" "")
mutant(m_outcome_line "print(f\"outcome: {res['outcome']}{reason}\")" "print(f\"outcomeX: {res['outcome']}{reason}\")")
mutant(m_render "\"The runner refused the analysis; no estimate" "\"The runnerX refused the analysis; no estimate")
mutant(m_wording_guard "wording guard: result.md line {v['line']}" "wording guardX: result.md line {v['line']}")
mutant(m_exit_refused "EXIT_OK, EXIT_USAGE, EXIT_IO, EXIT_VALIDATION, EXIT_REFUSED = 0, 2, 3, 5, 7"
       "EXIT_OK, EXIT_USAGE, EXIT_IO, EXIT_VALIDATION, EXIT_REFUSED = 0, 2, 3, 5, 8")
mutant(m_analysis_error "\"reason\": f\"analysis_error: {type(ex).__name__}\"" "\"reason\": f\"analysis_errorX: {type(ex).__name__}\"")
mutant(m_home "return \"~/\" + p.relative_to(home).as_posix()" "return str(p)")
mutant(m_context_attr "self.seq = self.calls = self.exclusions = 0\n"
       "self.seq = self.calls = self.exclusions = 0\n        self.planted_attr = 1\n")
mutant(m_cluster "elif min(counts) < k:" "elif False:")
mutant(m_hash_mismatch "raise RecordedRefusal(\"recorded.hash_mismatch\")" "raise RecordedRefusal(\"recorded.hash_mismatchX\")")
mutant(m_indent "path.write_bytes((json.dumps(doc, indent=2, sort_keys=True, allow_nan=False)"
       "path.write_bytes((json.dumps(doc, indent=3, sort_keys=True, allow_nan=False)")
mutant(m_traceback "    sys.exit(main(sys.argv[1:]))"
       "    try:\n        sys.exit(main(sys.argv[1:]))\n    except ValueError:\n        sys.exit(9)")
mutant(m_cluster_gate "if self.method_gate != \"checked\" or not counts:" "if True:")
mutant(m_analysis_reason "\"reason\": f\"analysis_error: {type(ex).__name__}\"" "\"reason\": f\"analysis_failure: {type(ex).__name__}\"")
mutant(m_note "[f\"- {n}\" for n in self.ctx.notes]" "[f\"* {n}\" for n in self.ctx.notes]")

set(_log "")
set(_bad 0)
set(_dev "${BIN}")
function(run_case tree kase)
    set(_o "${WORK}/${tree}")
    set(_standin "")
    if(kase STREQUAL "run_entry")
        set(_py run_entry_check.py)
        set(_pass "r7_run_entry: OK")
        set(_standin --standin "${BIN}/mg_evidence_standin_cli.exe")
    elseif(kase STREQUAL "run_rendering")
        set(_py run_rendering_check.py)
        set(_pass "r7_run_rendering: OK")
    else()
        set(_py test_runner_context.py)
        set(_pass "r7_runner_context: OK")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env "MG_R7_ORACLE_RUNNER=${_o}" QT_QPA_PLATFORM=offscreen
                            "${PYTHON}" -I "${ROOT}/tests/r6/r7/${_py}" --mg-evidence "${BIN}/mg_evidence.exe"
                            --dev-bin "${_dev}" ${_standin}
                    RESULT_VARIABLE _ro OUTPUT_VARIABLE _oo ERROR_VARIABLE _eo TIMEOUT 1800)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env "MG_R7_ORACLE_RUNNER=${_o}" QT_QPA_PLATFORM=offscreen
                            "${BIN}/mg_core_tests.exe" r7_run_harness --case ${kase} --mg-evidence "${BIN}/mg_evidence.exe"
                            --dev-bin "${_dev}" ${_standin} --repo "${ROOT}" --python "${PYTHON}" --git "${GIT}"
                    RESULT_VARIABLE _rn OUTPUT_VARIABLE _on ERROR_VARIABLE _en TIMEOUT 1800)
    set(_op fail)
    if(_ro EQUAL 0 AND _oo MATCHES "${_pass}")
        set(_op pass)
    endif()
    set(_np fail)
    if(_rn EQUAL 0 AND _on MATCHES "${_pass}")
        set(_np pass)
    endif()
    string(REGEX MATCHALL "FAIL R[ECR]-[0-9]+" _ids "${_on}")
    list(REMOVE_DUPLICATES _ids)
    string(REPLACE "FAIL " "" _ids "${_ids}")
    string(REGEX MATCHALL "(^|\n)FAIL: " _of "${_oo}")
    list(LENGTH _of _ofn)
    string(REGEX MATCHALL "(^|\n)FAIL R[ECR]-" _nf "${_on}")
    list(LENGTH _nf _nfn)
    set(_agree no)
    if(_op STREQUAL _np)
        set(_agree yes)
    else()
        math(EXPR _b "${_bad} + 1")
        set(_bad ${_b} PARENT_SCOPE)
    endif()
    set(_log "${_log}case ${tree} ${kase} old=${_op}(${_ofn} failed) new=${_np}(${_nfn} failed) agree=${_agree} new_fail_ids=${_ids}\n" PARENT_SCOPE)
endfunction()

foreach(_tree ${_trees})
    foreach(_case run_entry run_rendering runner_context)
        run_case(${_tree} ${_case})
    endforeach()
endforeach()
if(_bad EQUAL 0)
    set(_log "${_log}mutation run: OK\n")
else()
    set(_log "${_log}mutation run: FAIL (${_bad} cases disagree)\n")
endif()
file(WRITE "${LOG}" "${_log}")
message(STATUS "${_log}")
