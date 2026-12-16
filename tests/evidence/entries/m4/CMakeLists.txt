# the platform plan M4 entry migrations (MG-940 E51, E48, E49; MG-941 E42, E47). Included from tests/evidence/entries/CMakeLists.txt
# (same directory scope as tests/r6/experiments.cmake, so the research.r6_eNN tests exist here).
#
# B2 (D6): each migrated entry's old test loads the pre-migration analysis from an oracle export of scripts/experiments
# at the merge-base before the rewrite (`mg_evidence equiv export`, a CTest fixture), not from the repository.
set(MG_R7_ORACLE_M4_REV ec7de4f1dcdef26eecbf330fe19ccde4c4d9be7a)  # main before the M4 rewrites (MG-940/941)
foreach(_nn 51 48 49 42 47)
    set(_out "${CMAKE_BINARY_DIR}/evidence/r7-oracle/e${_nn}")
    add_test(NAME evidence.r7_oracle_e${_nn}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_M4_REV} "-DOUT=${_out}"
                     -DPATH=scripts/experiments/e${_nn} "-DREPO=${PROJECT_SOURCE_DIR}" -DNAME=r7_oracle_e${_nn}
                     -P "${CMAKE_CURRENT_LIST_DIR}/../oracle_export.cmake")
    set_tests_properties(evidence.r7_oracle_e${_nn} PROPERTIES LABELS evidence TIMEOUT 120
                         FIXTURES_SETUP r7_oracle_e${_nn} PASS_REGULAR_EXPRESSION "r7_oracle_e${_nn}: OK")
    if(NOT (Python3_EXECUTABLE AND TARGET midigenesis_studio_core AND TARGET midigenesis))
        continue()
    endif()
    # The old eNN test (its simulated-studio cases and bounded dry run) runs on the oracle export (load path only).
    if(TEST research.r6_e${_nn})
        set_tests_properties(research.r6_e${_nn} PROPERTIES FIXTURES_REQUIRED r7_oracle_e${_nn}
                             ENVIRONMENT "MG_R7_ORACLE=${_out}")
    endif()
    # The step list plus `mg_evidence entry analyze --entry Enn` against the oracle: every planted case of the old test
    # on two simulated studios (result, exclusions, evidence files, stats log, cluster counts, notes), the MG-909
    # refusals, overrides, describe census, the source check and the bounded real-binary dry run (equiv compare and
    # call log). It starts midigenesis_ws (Qt) and mg_evidence from the build folder, so the Qt-free core build skips
    # it. Offline only, never registered, never the holdout.
    if(TARGET midigenesis_ws AND TARGET mg_evidence)
        set(_env "MG_R7_ORACLE=${_out};QT_QPA_PLATFORM=offscreen")
        add_test(NAME research.r7_equiv_e${_nn}
                 COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_LIST_DIR}/equiv_m4.py" --entry E${_nn}
                         --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
        set_tests_properties(research.r7_equiv_e${_nn} PROPERTIES LABELS research TIMEOUT 2400 PROCESSORS 2
                             FIXTURES_REQUIRED r7_oracle_e${_nn} ENVIRONMENT "${_env}"
                             PASS_REGULAR_EXPRESSION "r7_equiv_e${_nn}: OK" FAIL_REGULAR_EXPRESSION "FAIL:")
        # The failing-verdict guard: one planted difference in the new result must fail the comparison.
        add_test(NAME research.r7_equiv_e${_nn}_failing_verdict
                 COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_LIST_DIR}/equiv_m4.py" --entry E${_nn}
                         --plant-difference --skip-real --midigenesis "$<TARGET_FILE:midigenesis>"
                         --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
        set_tests_properties(research.r7_equiv_e${_nn}_failing_verdict PROPERTIES LABELS research TIMEOUT 1800
                             FIXTURES_REQUIRED r7_oracle_e${_nn} ENVIRONMENT "${_env}" WILL_FAIL TRUE)
        if(_nn STREQUAL "47")  # chore C48-2 rule: E47's sign and binomial tests need the stats.py oracle's pinned CPython
            set_tests_properties(research.r7_equiv_e47 research.r7_equiv_e47_failing_verdict PROPERTIES
                                 SKIP_REGULAR_EXPRESSION "r7_equiv_e47(_failing_verdict)?: Not Run")
        endif()
    endif()
endforeach()
