# the platform plan M7 entry migrations (MG-947 E13, E60, E14; MG-948 E15, E26). Included from tests/evidence/entries/CMakeLists.txt
# (same directory scope as tests/r6/experiments.cmake, so the research.r6_eNN tests exist here).
#
# B2 (D6): each migrated entry's old tests load the pre-migration analysis from one oracle export of scripts/experiments
# at main before the M7 rewrites (the old E13 imports corpus.py and the old E26 evidence.py beside them), not from the
# repository.
set(MG_R7_ORACLE_M7_REV 99dda71f1ebf17ad19cbc2432b65c1cd21e594d8)  # main before the M7 rewrites (MG-947/948)
set(MG_R7_ORACLE_M7 "${CMAKE_BINARY_DIR}/evidence/r7-oracle/wave7")
add_test(NAME evidence.r7_oracle_wave7
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_M7_REV} "-DOUT=${MG_R7_ORACLE_M7}"
                 -DPATH=scripts/experiments "-DREPO=${PROJECT_SOURCE_DIR}" -DNAME=r7_oracle_wave7
                 -P "${CMAKE_CURRENT_LIST_DIR}/../oracle_export.cmake")
set_tests_properties(evidence.r7_oracle_wave7 PROPERTIES LABELS evidence TIMEOUT 120 FIXTURES_SETUP r7_oracle_wave7
                     PASS_REGULAR_EXPRESSION "r7_oracle_wave7: OK")
if(NOT Python3_EXECUTABLE)
    return()
endif()
# The old tests (load path only) run on the export.
foreach(_t r6_e60 r6_e14 r6_e13 r6_e13_loader_parity r6_e15 r6_e15_entry_1 r6_e15_entry_2 r6_e15_entry_3 r6_e15_entry_4 r6_e26)
    if(TEST research.${_t})
        set_property(TEST research.${_t} APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_wave7)
        set_property(TEST research.${_t} APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_M7}")
    endif()
endforeach()
# research.r7_equiv_eNN: the step list plus `mg_evidence entry analyze --entry ENN` against the oracle on the old test's
# simulated studio (S/P), the MG-909 refusals, describe, overrides, the source check, the runner's not_run record and a
# real-binary dry run on a planted root. It starts midigenesis_ws (Qt) and mg_evidence from the build folder, so the
# Qt-free core build skips it. _failing_verdict: one planted difference in the new result must fail the comparison.
if(TARGET midigenesis_ws AND TARGET mg_evidence AND TARGET midigenesis_studio_core AND TARGET midigenesis)
    set(_env "MG_R7_ORACLE=${MG_R7_ORACLE_M7};QT_QPA_PLATFORM=offscreen")
    foreach(_e e60 e14 e13 e15 e26)
        set(_cmd ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/${_e}/test_${_e}_entry.py"
                 --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
        add_test(NAME research.r7_equiv_${_e} COMMAND ${_cmd})
        set_tests_properties(research.r7_equiv_${_e} PROPERTIES LABELS research TIMEOUT 1800 PROCESSORS 2
                             FIXTURES_REQUIRED r7_oracle_wave7 ENVIRONMENT "${_env}"
                             PASS_REGULAR_EXPRESSION "r7_equiv_${_e}: OK" FAIL_REGULAR_EXPRESSION "FAIL:")
        add_test(NAME research.r7_equiv_${_e}_failing_verdict COMMAND ${_cmd} --plant-difference)
        set_tests_properties(research.r7_equiv_${_e}_failing_verdict PROPERTIES LABELS research TIMEOUT 1800
                             FIXTURES_REQUIRED r7_oracle_wave7 ENVIRONMENT "${_env}" WILL_FAIL TRUE)
    endforeach()
endif()
