# the platform plan M3 entry migrations (MG-938 E03/E64, MG-939 E01/E07/E44; shared design specs/930-mg-930-migrate-e02-to-cli/
# research.md). Included from tests/evidence/entries/CMakeLists.txt (same directory scope as tests/r6/experiments.cmake).
#
# B2 (D6): each migrated entry's old test loads the pre-migration analysis from an oracle export of its folder at the
# merge-base before the rewrite (main dfef02cdb), not from the repository.
set(MG_R7_ORACLE_M3_REV dfef02cdba6669f8ec4c95bb63091f7e72e209f5)  # main before the M3 rewrites (MG-938, MG-939)
set(MG_R7_M3_ENTRIES e03 e64 e01 e07 e44)
foreach(_e IN LISTS MG_R7_M3_ENTRIES)
    set(MG_R7_ORACLE_${_e} "${CMAKE_BINARY_DIR}/evidence/r7-oracle/${_e}")
    add_test(NAME evidence.r7_oracle_${_e}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_M3_REV}
                     "-DOUT=${MG_R7_ORACLE_${_e}}" -DPATH=scripts/experiments/${_e} "-DREPO=${PROJECT_SOURCE_DIR}"
                     -DNAME=r7_oracle_${_e} -P "${CMAKE_CURRENT_LIST_DIR}/../oracle_export.cmake")
    set_tests_properties(evidence.r7_oracle_${_e} PROPERTIES LABELS evidence TIMEOUT 120 FIXTURES_SETUP r7_oracle_${_e}
                         PASS_REGULAR_EXPRESSION "r7_oracle_${_e}: OK")
endforeach()

if(Python3_EXECUTABLE AND TARGET midigenesis_studio_core AND TARGET midigenesis)
    foreach(_e IN LISTS MG_R7_M3_ENTRIES)
        # the old test runs on the oracle export (load path only)
        if(TEST research.r6_${_e})
            set_tests_properties(research.r6_${_e} PROPERTIES FIXTURES_REQUIRED r7_oracle_${_e}
                                 ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_${_e}}")
        endif()
        # The step list and `mg_evidence entry analyze` against the oracle on development, synthetic and planted inputs
        # (tests/r6/<entry>/test_<entry>_entry.py with tests/r6/runner/entry_m3.py: describe census, condition-9 key presence on real captures, refusals, overrides, planted failure
        # paths, old/new runs compared with `mg_evidence equiv compare`, call log, source check). Offline only, never
        # registered, never the holdout. It starts midigenesis_ws (Qt) and mg_evidence, so the Qt-free core build skips it.
        if(TARGET midigenesis_ws AND TARGET mg_evidence)
            add_test(NAME research.r7_equiv_${_e}
                     COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/${_e}/test_${_e}_entry.py"
                             --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
            set_tests_properties(research.r7_equiv_${_e} PROPERTIES LABELS research TIMEOUT 1800 PROCESSORS 2
                                 FIXTURES_REQUIRED r7_oracle_${_e}
                                 ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_${_e}};QT_QPA_PLATFORM=offscreen"
                                 PASS_REGULAR_EXPRESSION "r7_equiv_${_e}: OK")
        endif()
    endforeach()
endif()
