# the platform plan M6 entry migrations (MG-945 E05/E08, MG-946 E09/E11/E10; shared design specs/930-mg-930-migrate-e02-to-cli/
# research.md). Included from tests/evidence/entries/CMakeLists.txt (same directory scope as tests/r6/experiments.cmake).
#
# B2 (D6): each migrated entry's old test loads the pre-migration analysis from an oracle export of its folder at the
# merge-base before the rewrites (main e1684be90), not from the repository.
set(MG_R7_ORACLE_M6_REV e1684be90c1d04225a64f5c670b0a67fa40c4426)  # main before the M6 rewrites (MG-945, MG-946)
set(MG_R7_M6_ENTRIES e05 e08 e09 e11 e10)
foreach(_e IN LISTS MG_R7_M6_ENTRIES)
    set(MG_R7_ORACLE_${_e} "${CMAKE_BINARY_DIR}/evidence/r7-oracle/${_e}")
    add_test(NAME evidence.r7_oracle_${_e}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_M6_REV}
                     "-DOUT=${MG_R7_ORACLE_${_e}}" -DPATH=scripts/experiments/${_e} "-DREPO=${PROJECT_SOURCE_DIR}"
                     -DNAME=r7_oracle_${_e} -P "${CMAKE_CURRENT_LIST_DIR}/../oracle_export.cmake")
    set_tests_properties(evidence.r7_oracle_${_e} PROPERTIES LABELS evidence TIMEOUT 120 FIXTURES_SETUP r7_oracle_${_e}
                         PASS_REGULAR_EXPRESSION "r7_oracle_${_e}: OK")
endforeach()

if(Python3_EXECUTABLE AND TARGET midigenesis_studio_core AND TARGET midigenesis)
    foreach(_e IN LISTS MG_R7_M6_ENTRIES)
        # the old test runs on the oracle export (load path only)
        if(TEST research.r6_${_e})
            set_tests_properties(research.r6_${_e} PROPERTIES FIXTURES_REQUIRED r7_oracle_${_e}
                                 ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_${_e}}")
        endif()
        # The step list and `mg_evidence entry analyze` against the oracle on development, synthetic and planted inputs
        # (equiv_m6.py: both sides through the runner's Context on planted studios, the slot's real binaries and, for
        # E08, a replay of a recorded real run; describe census, condition 9 on real captures, refusals, overrides,
        # missing required keys, source check). Offline only, never registered, never the holdout. It starts
        # midigenesis_ws (Qt) and mg_evidence, so the Qt-free core build skips it. OK is printed only when every check
        # passes; the _failing_verdict twin plants one differing result field and must fail.
        if(TARGET midigenesis_ws AND TARGET mg_evidence)
            string(TOUPPER "${_e}" _id)
            foreach(_v IN ITEMS "" "_failing_verdict")
                set(_args)
                if(_v)
                    set(_args --planted-failure)
                endif()
                add_test(NAME research.r7_equiv_${_e}${_v}
                         COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/r7/equiv_m6.py" --entry ${_id} ${_args}
                                 --midigenesis "$<TARGET_FILE:midigenesis>"
                                 --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
                set_tests_properties(research.r7_equiv_${_e}${_v} PROPERTIES LABELS research TIMEOUT 1800 PROCESSORS 2
                                     FIXTURES_REQUIRED r7_oracle_${_e}
                                     ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_${_e}};QT_QPA_PLATFORM=offscreen")
                # Long E08 equivalence run: more time (gate CF timing). Not RUN_SERIAL: it works in its own
                # TemporaryDirectory and asserts no wall time; PROCESSORS 2 reserves its CPU.
                if(_e STREQUAL "e08")
                    set_tests_properties(research.r7_equiv_${_e}${_v} PROPERTIES TIMEOUT 3600)
                endif()
                if(_v)
                    set_tests_properties(research.r7_equiv_${_e}${_v} PROPERTIES WILL_FAIL TRUE)
                else()
                    set_tests_properties(research.r7_equiv_${_e} PROPERTIES PASS_REGULAR_EXPRESSION "r7_equiv_${_e}: OK"
                                         FAIL_REGULAR_EXPRESSION "FAIL:;checks failed;Traceback")
                endif()
            endforeach()
        endif()
    endforeach()
endif()
