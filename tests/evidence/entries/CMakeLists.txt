# Round 7 M1 entry migrations (MG-930..934; shared design specs/930-mg-930-migrate-e02-to-cli/research.md). Included
# from tests/evidence/CMakeLists.txt after tests/r6/experiments.cmake (same directory scope).
#
# B2 (D6): each migrated entry's old test loads the pre-migration analysis from an oracle export of scripts/experiments
# at the merge-base before the rewrite (`mg_evidence equiv export`, a CTest fixture), not from the repository.
set(MG_R7_ORACLE_E59_REV 4b6e6d62ce3cc2cd68a9eb5df26db9a2841d5fb4)  # main before the E59 rewrite (MG-934)
set(MG_R7_ORACLE_E59 "${CMAKE_BINARY_DIR}/evidence/r7-oracle/e59")
add_test(NAME evidence.r7_oracle_e59
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_E59_REV}
                 "-DOUT=${MG_R7_ORACLE_E59}" -DPATH=scripts/experiments/e59 "-DREPO=${PROJECT_SOURCE_DIR}" -DNAME=r7_oracle_e59
                 -P "${CMAKE_CURRENT_LIST_DIR}/oracle_export.cmake")
set_tests_properties(evidence.r7_oracle_e59 PROPERTIES LABELS evidence TIMEOUT 120 FIXTURES_SETUP r7_oracle_e59
                     PASS_REGULAR_EXPRESSION "r7_oracle_e59: OK")

if(Python3_EXECUTABLE AND TARGET midigenesis_studio_core AND TARGET midigenesis)
    # MG-934: the old E59 test (35 assertions) runs on the oracle export (load path only).
    if(TEST research.r6_e59)
        set_tests_properties(research.r6_e59 PROPERTIES FIXTURES_REQUIRED r7_oracle_e59
                             ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_E59}")
    endif()
    # MG-934: E59 step list and `mg_evidence entry analyze --entry E59` against the oracle: S equivalence on development
    # songs and seeds, I controls of the R6-004 references byte for byte, planted failure paths, refusals, describe,
    # overrides and the source check. Offline only, never registered, never the holdout.
    # It starts midigenesis_ws (Qt) and mg_evidence from the build folder, so the Qt-free core build skips it.
    if(TARGET midigenesis_ws AND TARGET mg_evidence)
        add_test(NAME research.r7_equiv_e59
                 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/e59/test_e59_entry.py"
                         --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
        set_tests_properties(research.r7_equiv_e59 PROPERTIES LABELS research TIMEOUT 1800 PROCESSORS 2
                             FIXTURES_REQUIRED r7_oracle_e59
                             ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_E59};QT_QPA_PLATFORM=offscreen"
                             PASS_REGULAR_EXPRESSION "r7_equiv_e59: OK")
    endif()
endif()

# MG-930 (E02), MG-932 (E17) and MG-933 (E29): oracle exports at main before their rewrites, the old tests on the oracle (load path
# only) and the equivalence harnesses (step list plus `mg_evidence entry analyze` against the oracle). The harnesses start
# midigenesis_ws and mg_evidence from the build folder, so the Qt-free core build skips them.
set(MG_R7_ORACLE_M1_REV d95a6d4e2ac5d345d15d1d5f59b1ad2ebd55faf7)  # main before the E02, E17 and E29 rewrites (after chore C29)
foreach(_e e02 e17 e29)
    set(MG_R7_ORACLE_${_e} "${CMAKE_BINARY_DIR}/evidence/r7-oracle/${_e}")
    add_test(NAME evidence.r7_oracle_${_e}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_M1_REV}
                     "-DOUT=${MG_R7_ORACLE_${_e}}" -DPATH=scripts/experiments/${_e} "-DREPO=${PROJECT_SOURCE_DIR}"
                     -DNAME=r7_oracle_${_e} -P "${CMAKE_CURRENT_LIST_DIR}/oracle_export.cmake")
    set_tests_properties(evidence.r7_oracle_${_e} PROPERTIES LABELS evidence TIMEOUT 120 FIXTURES_SETUP r7_oracle_${_e}
                         PASS_REGULAR_EXPRESSION "r7_oracle_${_e}: OK")
    set(_old research.r6_${_e} research.r6_${_e}_dry_run)
    if(_e STREQUAL "e02")
        list(APPEND _old research.r7_helpers)  # it compares the R7 helpers with the old E02 functions
    endif()
    foreach(_t ${_old})
        if(TEST ${_t})
            set_property(TEST ${_t} APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_${_e})
            set_property(TEST ${_t} APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_${_e}}")
        endif()
    endforeach()
    if(Python3_EXECUTABLE AND TARGET midigenesis_studio_core AND TARGET midigenesis AND TARGET midigenesis_ws
       AND TARGET mg_evidence)
        add_test(NAME research.r7_equiv_${_e}
                 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/${_e}/test_${_e}_entry.py"
                         --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
        set_tests_properties(research.r7_equiv_${_e} PROPERTIES LABELS research TIMEOUT 1800 PROCESSORS 2
                             FIXTURES_REQUIRED r7_oracle_${_e}
                             ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_${_e}};QT_QPA_PLATFORM=offscreen"
                             PASS_REGULAR_EXPRESSION "r7_equiv_${_e}: OK")
    endif()
endforeach()
include("${CMAKE_CURRENT_LIST_DIR}/m6/CMakeLists.txt")  # Round 7 M6 (MG-945, MG-946)
