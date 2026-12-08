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

# Round 7 M5 (MG-942): E39 and E32. One oracle export per entry folder at main before the rewrites (19d282eb1, after
# chores C29 and C35); the old tests load the oracle (load path only), the r7_equiv tests compare old and new.
set(MG_R7_ORACLE_M5_REV 19d282eb1d8c339f3a994fb4cb1cc9d2f7f16ffa)  # main before the M5 rewrites (MG-942..944)
foreach(_e e39 e32 e50)
    set(MG_R7_ORACLE_${_e} "${CMAKE_BINARY_DIR}/evidence/r7-oracle/${_e}")
    add_test(NAME evidence.r7_oracle_${_e}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_M5_REV}
                     "-DOUT=${MG_R7_ORACLE_${_e}}" -DPATH=scripts/experiments/${_e} "-DREPO=${PROJECT_SOURCE_DIR}"
                     -DNAME=r7_oracle_${_e} -P "${CMAKE_CURRENT_LIST_DIR}/oracle_export.cmake")
    set_tests_properties(evidence.r7_oracle_${_e} PROPERTIES LABELS evidence TIMEOUT 120 FIXTURES_SETUP r7_oracle_${_e}
                         PASS_REGULAR_EXPRESSION "r7_oracle_${_e}: OK")
endforeach()
if(Python3_EXECUTABLE)
    if(TEST research.r6_e39)
        set_tests_properties(research.r6_e39 PROPERTIES FIXTURES_REQUIRED "r7_oracle_e39;r7_oracle_e32"
                             ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e39};MG_R7_ORACLE_E32=${MG_R7_ORACLE_e32}")
    endif()
    if(TEST research.r6_e32)
        set_tests_properties(research.r6_e32 PROPERTIES FIXTURES_REQUIRED r7_oracle_e32
                             ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e32}")
    endif()
    # MG-942: tests/r6/runner/entry_plant.py raw_table_checks() loads E39's declaration() from the E39 oracle
    foreach(_t research.r6_e02 research.r6_e10 research.r6_e17 research.r6_e29 research.r6_e31 research.r6_e43
               research.r6_e47 research.r6_e50)
        if(TEST ${_t})
            set_property(TEST ${_t} APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_e39)
            set_property(TEST ${_t} APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE_E39=${MG_R7_ORACLE_e39}")
        endif()
    endforeach()
    if(TEST research.r6_e50)  # MG-943
        set_property(TEST research.r6_e50 APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_e50)
        set_property(TEST research.r6_e50 APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e50}")
    endif()
    # MG-942: old analysis vs step list + `mg_evidence entry analyze` (E39 on the old test's planted roots, S; E32 on
    # every simulated studio case of the old test recorded as MG-909 files, P). mg_evidence only, no studio binary.
    if(TARGET mg_evidence AND TARGET midigenesis_studio_core)
        add_test(NAME research.r7_equiv_e39
                 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/e39/test_e39_entry.py"
                         --studio-core "$<TARGET_FILE:mg_evidence>")
        set_tests_properties(research.r7_equiv_e39 PROPERTIES LABELS research TIMEOUT 1800
                             FIXTURES_REQUIRED "r7_oracle_e39;r7_oracle_e32"
                             ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e39};MG_R7_ORACLE_E32=${MG_R7_ORACLE_e32}"
                             PASS_REGULAR_EXPRESSION "r7_equiv_e39: OK" FAIL_REGULAR_EXPRESSION "FAIL:")
        add_test(NAME research.r7_equiv_e32
                 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/e32/test_e32_entry.py"
                         --studio-core "$<TARGET_FILE:mg_evidence>")
        set_tests_properties(research.r7_equiv_e32 PROPERTIES LABELS research TIMEOUT 600
                             FIXTURES_REQUIRED r7_oracle_e32 ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e32}"
                             PASS_REGULAR_EXPRESSION "r7_equiv_e32: OK" FAIL_REGULAR_EXPRESSION "FAIL:")
        # MG-943: E50 on every simulated studio case of the old test recorded as MG-909 files (P)
        add_test(NAME research.r7_equiv_e50
                 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/e50/test_e50_entry.py"
                         --studio-core "$<TARGET_FILE:mg_evidence>")
        set_tests_properties(research.r7_equiv_e50 PROPERTIES LABELS research TIMEOUT 1800
                             FIXTURES_REQUIRED r7_oracle_e50 ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e50}"
                             PASS_REGULAR_EXPRESSION "r7_equiv_e50: OK" FAIL_REGULAR_EXPRESSION "FAIL:")
    endif()
endif()
