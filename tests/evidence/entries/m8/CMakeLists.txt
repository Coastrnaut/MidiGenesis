# Round 7 M8 entry migrations (MG-949: E34, E35, E36, E41, E46, E65). Included from tests/evidence/entries/CMakeLists.txt
# (same directory scope as tests/r6/experiments.cmake, so the research.r6_eNN tests exist here).
#
# B2 (D6): each migrated entry's old test loads the pre-migration analysis from one oracle export of scripts/experiments
# at main before the M8 rewrites (`mg_evidence equiv export`, a CTest fixture); the old analyses import stats.py beside
# them, so the whole folder is exported once.
set(MG_R7_ORACLE_M8_REV 6e8d4b0bd81a80f8a7fb41328415fbc746e38094)  # main before the M8 rewrites (MG-949)
set(MG_R7_ORACLE_M8 "${CMAKE_BINARY_DIR}/evidence/r7-oracle/m8")
add_test(NAME evidence.r7_oracle_m8
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_M8_REV} "-DOUT=${MG_R7_ORACLE_M8}"
                 -DPATH=scripts/experiments "-DREPO=${PROJECT_SOURCE_DIR}" -DNAME=r7_oracle_m8
                 -P "${CMAKE_CURRENT_LIST_DIR}/../oracle_export.cmake")
set_tests_properties(evidence.r7_oracle_m8 PROPERTIES LABELS evidence TIMEOUT 120 FIXTURES_SETUP r7_oracle_m8
                     PASS_REGULAR_EXPRESSION "r7_oracle_m8: OK")
# The entries migrated so far (one per commit, in the order E34, E35, E36, E41, E65, E46).
set(MG_R7_M8_ENTRIES 34)
foreach(_nn ${MG_R7_M8_ENTRIES})
    # The old eNN test (its simulated-studio cases and bounded dry run) runs on the oracle export (load path only).
    if(TEST research.r6_e${_nn})
        set_property(TEST research.r6_e${_nn} APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_m8)
        set_property(TEST research.r6_e${_nn} APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_M8}")
    endif()
    if(NOT (Python3_EXECUTABLE AND TARGET midigenesis_studio_core AND TARGET midigenesis))
        continue()
    endif()
    # research.r7_equiv_eNN (tests/r6/eNN/test_eNN_entry.py over tests/r6/runner/entry_m8.py): every planted case of
    # the old test on two simulated studios, the MG-909 refusals, a missing required key, overrides, the result check,
    # the describe census, the source check and the bounded real-binary run (equiv compare and call log). It starts
    # midigenesis_ws (Qt) and mg_evidence from the build folder, so the Qt-free core build skips it. Offline only,
    # never registered, never the holdout.
    if(TARGET midigenesis_ws AND TARGET mg_evidence)
        set(_env "MG_R7_ORACLE=${MG_R7_ORACLE_M8};QT_QPA_PLATFORM=offscreen")
        set(_py "${PROJECT_SOURCE_DIR}/tests/r6/e${_nn}/test_e${_nn}_entry.py")
        add_test(NAME research.r7_equiv_e${_nn}
                 COMMAND ${Python3_EXECUTABLE} -I "${_py}" --midigenesis "$<TARGET_FILE:midigenesis>"
                         --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
        set_tests_properties(research.r7_equiv_e${_nn} PROPERTIES LABELS research TIMEOUT 1800 PROCESSORS 2
                             FIXTURES_REQUIRED r7_oracle_m8 ENVIRONMENT "${_env}"
                             PASS_REGULAR_EXPRESSION "r7_equiv_e${_nn}: OK" FAIL_REGULAR_EXPRESSION "FAIL:")
        # The failing-verdict guard: one planted difference in the new result must fail the comparison.
        add_test(NAME research.r7_equiv_e${_nn}_failing_verdict
                 COMMAND ${Python3_EXECUTABLE} -I "${_py}" --plant-difference --skip-real
                         --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
        set_tests_properties(research.r7_equiv_e${_nn}_failing_verdict PROPERTIES LABELS research TIMEOUT 900
                             FIXTURES_REQUIRED r7_oracle_m8 ENVIRONMENT "${_env}" WILL_FAIL TRUE)
    endif()
endforeach()
