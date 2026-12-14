# Batch plan item 283 (MG-858): release tools, gate evidence and the quality gate; parity record
# tests/repo_check/parity/r6-283.json. The four tests keep their names and pass expressions; they run the CMake drivers
# cmake/GateEvidence.cmake and cmake/QualityGate.cmake, which start git (and, for the negative quality suite, ctest -N
# and the quality probe) and hand the output to `mg_repo_check gate-evidence|quality-gate`. Each registration joins
# MG_REPO_CHECK_REGISTRATIONS like mg_add_repo_check, so governance.r6_repo_check_batch_parity sees it.

function(_mg_r6_283_add name check driver)
    cmake_parse_arguments(R "" "PASS;TIMEOUT" "DEFS" ${ARGN})
    add_test(NAME ${name}
        COMMAND ${CMAKE_COMMAND}
            "-DMG_RC_EXE=$<TARGET_FILE:mg_repo_check>"
            "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DGIT=${GIT_EXECUTABLE}"
            "-DWORK=${CMAKE_BINARY_DIR}/repo_check/${name}"
            ${R_DEFS}
            -P "${PROJECT_SOURCE_DIR}/cmake/${driver}")
    if(R_PASS)
        set_tests_properties(${name} PROPERTIES PASS_REGULAR_EXPRESSION "${R_PASS}")
    endif()
    if(R_TIMEOUT)
        set_tests_properties(${name} PROPERTIES TIMEOUT ${R_TIMEOUT})
    endif()
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "${name}\t${check}")
endfunction()

# MG-570: recorded gate evidence (exact commit, clean tree, log hashes, Release + Qt-free core steps, complete test
# logs) for the latest recorded gate, offline; the self-test plants every refusal class including missing tests and
# hosted-CI failures. The full verify (same-commit ctest -N list and hosted CI) is a lead step, not run here
# (was scripts/gate_evidence_check.py manifests / --self-test; no TIMEOUT property, as before).
_mg_r6_283_add(governance.gate_evidence gate-evidence GateEvidence.cmake
    DEFS "-DMODE=manifests" PASS "gate_evidence_check manifests: OK")
_mg_r6_283_add(governance.gate_evidence_negative gate-evidence GateEvidence.cmake
    DEFS "-DMODE=selftest" PASS "self-test: OK")
# MG-291: the committed quality report's internal consistency and a fresh recomputation of every criterion (was
# scripts/quality_gate.py check); the release check (MODE=check with BUILD_DIR and PROBE) also requires every
# registered test in the recorded run.
_mg_r6_283_add(governance.quality_gate quality-gate QualityGate.cmake
    DEFS "-DMODE=check" PASS "quality gate report: OK" TIMEOUT 600)
# MG-291 negative suite: tampered reports, the stale-test case against this build tree, planted scan folders and the
# repository scan (was tests/scripts/test_quality_gate.py with MG_BUILD_DIR, MG_CONFIG and MG_PROBE).
_mg_r6_283_add(governance.quality_gate_negative quality-gate QualityGate.cmake
    DEFS "-DMODE=negative" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
         "-DPROBE=$<TARGET_FILE:mg_core_tests>" "-DPROBE_PROGRAM=quality_probe"
    PASS "quality-gate negative: OK" TIMEOUT 1200)
