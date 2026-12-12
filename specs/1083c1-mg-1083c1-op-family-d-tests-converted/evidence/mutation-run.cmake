# MG-1083c1 evidence runner (pattern of specs/1083b-mg-1083b-runner-family-d-tests-converted/evidence/mutation-run.cmake):
# copies of the evidence.r7_oracle_runner export (never the export itself), one unmutated copy `base` and one copy per
# mutation with one literal of its studio.py replaced; then the old tests/r6/r7/op_check.py and the new
# `mg_core_tests r7_op_harness` run every case against each copy (MG_R7_ORACLE_RUNNER pointed at it), each side in
# its own work folder. A case agrees when old and new give the same verdict (pass/fail). The FAIL ids of the new side
# are logged per case. Planted and development inputs only; no holdout path.
#   cmake -DROOT=<repo> -DBIN=<Release folder> -DPYTHON=<python> -DORACLE=<build>/evidence/r7-oracle/runner
#         -DWORK=<scratch> -DLOG=<log file> -P mutation-run.cmake
# Run with op_check.py still present (before the removal commit). -DONLY=<tree,tree...> runs only those trees (the
# second run added m_plan_json, m_session_json and m_blob for the session-file ids; evidence/mutation-log-2.txt).
cmake_minimum_required(VERSION 3.25)
foreach(_v ROOT BIN PYTHON ORACLE WORK LOG)
    if(NOT ${_v})
        message(FATAL_ERROR "mutation-run: pass -D${_v}=")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# mutant(<name> <from> <to>): an export copy whose scripts/experiments/studio.py has one literal replaced
function(mutant_copy name from to)
    file(COPY "${ORACLE}/" DESTINATION "${WORK}/${name}" PATTERN "__pycache__" EXCLUDE)
    set(_f "${WORK}/${name}/scripts/experiments/studio.py")
    if(NOT "${from}" STREQUAL "")
        file(READ "${_f}" _t)
        string(FIND "${_t}" "${from}" _at)
        if(_at EQUAL -1)
            message(FATAL_ERROR "mutant ${name}: '${from}' not found in studio.py")
        endif()
        string(REPLACE "${from}" "${to}" _t "${_t}")
        file(WRITE "${_f}" "${_t}")
    endif()
endfunction()

set(_trees base m_verified m_chain_broken m_replayed m_provider m_unverified m_secret m_scaffold m_lint m_plan_json
    m_session_json m_blob)
if(ONLY)
    string(REPLACE "," ";" _trees "${ONLY}")
endif()
function(mutant name from to)  # a function, not a macro: its arguments are not re-parsed (escapes stay literal)
    if(name IN_LIST _trees)
        mutant_copy("${name}" "${from}" "${to}")
    endif()
endfunction()
mutant(base "" "")
mutant(m_verified "return {\"outcome\": \"verified\", \"step\": None, \"records\": len(lines), \"head\": prev}"
       "return {\"outcome\": \"verifiedX\", \"step\": None, \"records\": len(lines), \"head\": prev}")
mutant(m_chain_broken "return {\"outcome\": \"chain_broken\", \"step\": step, \"reason\": reason}"
       "return {\"outcome\": \"chain_brokenX\", \"step\": step, \"reason\": reason}")
mutant(m_replayed "outcome = \"replayed\" if first is None else \"replay_mismatch\""
       "outcome = \"replayedX\" if first is None else \"replay_mismatch\"")
mutant(m_provider "field=\"provider\", code=\"op.replay.provider_refused\"" "field=\"providerX\", code=\"op.replay.provider_refused\"")
mutant(m_unverified "raise OpError(\"refused\", \"op.replay.unverified\"" "raise OpError(\"refused\", \"op.replay.unverifiedX\"")
mutant(m_secret "\"an argument looks like a credential\"" "\"an argument looks like a credentialX\"")
mutant(m_scaffold "Fill every field, then run `op freeze`." "Fill every field, then run `op freeze`!")
mutant(m_lint "yield \"hash-order\", n.lineno" "yield \"hash-orderX\", n.lineno")
mutant(m_plan_json "(s.dir / \"plan.json\").write_bytes(canonical(plan))" "(s.dir / \"plan.json\").write_bytes(canonical(plan) + b\"\\n\")")
mutant(m_session_json "json.dumps(local, indent=2, sort_keys=True)" "json.dumps(local, indent=3, sort_keys=True)")
mutant(m_blob "blob = session.dir / \"blobs\" / sha256(data)" "blob = session.dir / \"blobs\" / (\"x\" + sha256(data))")

set(_log "")
set(_bad 0)
function(run_case tree kase)
    set(_o "${WORK}/${tree}")
    set(_bin "")
    if(NOT kase STREQUAL "new-experiment")
        set(_bin --bin "${BIN}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env "MG_R7_ORACLE_RUNNER=${_o}" QT_QPA_PLATFORM=offscreen
                            "${PYTHON}" -I "${ROOT}/tests/r6/r7/op_check.py" --case ${kase} --evidence "${BIN}/mg_evidence.exe"
                            ${_bin} --work "${WORK}/work-${tree}-${kase}-old"
                    RESULT_VARIABLE _ro OUTPUT_VARIABLE _oo ERROR_VARIABLE _eo TIMEOUT 1800)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env "MG_R7_ORACLE_RUNNER=${_o}" QT_QPA_PLATFORM=offscreen
                            "${BIN}/mg_core_tests.exe" r7_op_harness --case ${kase} --evidence "${BIN}/mg_evidence.exe"
                            ${_bin} --work "${WORK}/work-${tree}-${kase}-new" --repo "${ROOT}" --python "${PYTHON}"
                    RESULT_VARIABLE _rn OUTPUT_VARIABLE _on ERROR_VARIABLE _en TIMEOUT 1800)
    string(REPLACE "-" "_" _k "${kase}")
    set(_op fail)
    if(_ro EQUAL 0 AND _oo MATCHES "r7_op_${_k}: OK")
        set(_op pass)
    endif()
    set(_np fail)
    if(_rn EQUAL 0 AND _on MATCHES "r7_op_${_k}: OK")
        set(_np pass)
    endif()
    string(REGEX MATCHALL "FAIL OP-[0-9]+" _ids "${_on}")
    list(REMOVE_DUPLICATES _ids)
    string(REPLACE "FAIL " "" _ids "${_ids}")
    set(_agree no)
    if(_op STREQUAL _np)
        set(_agree yes)
    else()
        math(EXPR _b "${_bad} + 1")
        set(_bad ${_b} PARENT_SCOPE)
    endif()
    set(_log "${_log}case ${tree} r7_op_${_k} old=${_op} new=${_np} agree=${_agree} new_fail_ids=${_ids}\n" PARENT_SCOPE)
endfunction()

foreach(_tree ${_trees})
    foreach(_case plan transcript replay new-experiment)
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
