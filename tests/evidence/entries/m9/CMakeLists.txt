# the platform plan M9 entry migration (MG-931 E06; shared design specs/930-mg-930-migrate-e02-to-cli/research.md). Included from
# tests/evidence/entries/CMakeLists.txt (same directory scope as tests/r6/experiments.cmake).
#
# B2 (D6): the old E06 test loads the pre-migration analysis from an oracle export of scripts/experiments/e06 at main
# before the rewrite (b59717922), not from the repository.
set(MG_R7_ORACLE_M9_REV b59717922eafeddffc0bb2407eb0f0a47bf8763d)  # main before the E06 rewrite (MG-931)
set(MG_R7_ORACLE_e06 "${CMAKE_BINARY_DIR}/evidence/r7-oracle/e06")
add_test(NAME evidence.r7_oracle_e06
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_M9_REV}
                 "-DOUT=${MG_R7_ORACLE_e06}" -DPATH=scripts/experiments/e06 "-DREPO=${PROJECT_SOURCE_DIR}"
                 -DNAME=r7_oracle_e06 -P "${CMAKE_CURRENT_LIST_DIR}/../oracle_export.cmake")
set_tests_properties(evidence.r7_oracle_e06 PROPERTIES LABELS evidence TIMEOUT 120 FIXTURES_SETUP r7_oracle_e06
                     PASS_REGULAR_EXPRESSION "r7_oracle_e06: OK")

if(Python3_EXECUTABLE AND TARGET midigenesis_studio_core AND TARGET midigenesis)
    # the old test runs on the oracle export (load path only)
    if(TEST research.r6_e06)
        set_tests_properties(research.r6_e06 PROPERTIES FIXTURES_REQUIRED r7_oracle_e06
                             ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e06}")
    endif()
    # The step list and `mg_evidence entry analyze --entry E06` against the oracle on planted (P) and real (S) inputs
    # (tests/r6/r7/equiv_e06.py: both sides through the runner's Context; describe census, condition 9 on real captures
    # in tests/evidence/entries/m9/real, pinned lock-cases, geometry, principals and refusal classes, refusals,
    # overrides, missing required keys, source check, the runner end to end). Offline only, never registered, never the
    # holdout. It starts midigenesis_ws (Qt), its MCP host and mg_evidence, so the Qt-free core build skips it. OK is
    # printed only when every check passes; the _failing_verdict twin plants one differing result field and must fail.
    if(TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp AND TARGET mg_evidence)
        foreach(_v IN ITEMS "" "_failing_verdict")
            set(_args)
            if(_v)
                set(_args --planted-failure)
            endif()
            add_test(NAME research.r7_equiv_e06${_v}
                     COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/r7/equiv_e06.py" ${_args}
                             --midigenesis "$<TARGET_FILE:midigenesis>"
                             --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
            set_tests_properties(research.r7_equiv_e06${_v} PROPERTIES LABELS research TIMEOUT 1800 PROCESSORS 2
                                 FIXTURES_REQUIRED r7_oracle_e06
                                 ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e06};QT_QPA_PLATFORM=offscreen")
            if(_v)
                set_tests_properties(research.r7_equiv_e06${_v} PROPERTIES WILL_FAIL TRUE)
            else()
                set_tests_properties(research.r7_equiv_e06 PROPERTIES PASS_REGULAR_EXPRESSION "r7_equiv_e06: OK"
                                     FAIL_REGULAR_EXPRESSION "FAIL:;checks failed;Traceback")
            endif()
        endforeach()
    endif()
endif()
