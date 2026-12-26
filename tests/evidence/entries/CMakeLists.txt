# the platform plan M1 entry migrations (MG-930..934; shared design specs/930-mg-930-migrate-e02-to-cli/research.md). Included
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
    # songs and seeds, I controls of the plan item 004 references byte for byte, planted failure paths, refusals, describe,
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
    # research.r7_helpers takes the wave-2 export below (MG-935..937), which holds the same old E02 files (rev 1395999 contains d95a6d4e2's scripts/experiments/e02 unchanged).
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

# the platform plan M2 (MG-935..937, wave 2: E43, E63, E57, E52, E31). One oracle export of scripts/experiments at main before
# the wave-2 rewrites (E63's old script loads E57's from the same tree). Each old test runs on the export (load path
# only); each research.r7_equiv_eNN runs the old analysis and the new step list plus `mg_evidence entry analyze` on the
# same simulated studio (P: the old test's Sim cases, recorded through the runner's MG-909 recording) and, where the
# build has the studio CLI, on a planted root with the real binaries (S/D, dev and synthetic inputs). Never registered
# inputs, never the holdout.
set(MG_R7_ORACLE_W2_REV 1395999ceec5cc5b124f955e6901a96210a1b142)  # main before the wave-2 rewrites (MG-935..937)
set(MG_R7_ORACLE_W2 "${CMAKE_BINARY_DIR}/evidence/r7-oracle/wave2")
add_test(NAME evidence.r7_oracle_wave2
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_W2_REV}
                 "-DOUT=${MG_R7_ORACLE_W2}" -DPATH=scripts/experiments "-DREPO=${PROJECT_SOURCE_DIR}" -DNAME=r7_oracle_wave2
                 -P "${CMAKE_CURRENT_LIST_DIR}/oracle_export.cmake")
set_tests_properties(evidence.r7_oracle_wave2 PROPERTIES LABELS evidence TIMEOUT 120 FIXTURES_SETUP r7_oracle_wave2
                     PASS_REGULAR_EXPRESSION "r7_oracle_wave2: OK")
if(Python3_EXECUTABLE)
    # The old tests (and MG-909's research.r7_helpers, which reads the old e43 `clean`/`write`) load the export.
    foreach(_mg_w2 r6_e43 r6_e63 r6_e57 r6_e52 r6_e31 r7_helpers)
        if(TEST research.${_mg_w2})
            set_property(TEST research.${_mg_w2} APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_wave2)
            set_property(TEST research.${_mg_w2} APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_W2}")
        endif()
    endforeach()
    # research.r7_equiv_eNN: needs mg_evidence and the studio CLI targets (the Qt-free core build has neither).
    if(TARGET midigenesis_ws AND TARGET mg_evidence AND TARGET midigenesis_studio_core AND TARGET midigenesis)
        foreach(_mg_w2 e43 e63 e57 e52 e31)
            add_test(NAME research.r7_equiv_${_mg_w2}
                     COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/${_mg_w2}/test_${_mg_w2}_entry.py"
                             --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")
            set_tests_properties(research.r7_equiv_${_mg_w2} PROPERTIES LABELS research TIMEOUT 1800 PROCESSORS 2
                                 FIXTURES_REQUIRED r7_oracle_wave2
                                 ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_W2};QT_QPA_PLATFORM=offscreen"
                                 PASS_REGULAR_EXPRESSION "r7_equiv_${_mg_w2}: OK")
            if(_mg_w2 MATCHES "^e(43|52|31)$")  # chore C48-2 rule: the stats.py oracle needs the pinned CPython
                set_tests_properties(research.r7_equiv_${_mg_w2} PROPERTIES
                                     SKIP_REGULAR_EXPRESSION "r7_equiv_${_mg_w2}: Not Run")
            endif()
        endforeach()
    endif()
endif()

include("${CMAKE_CURRENT_LIST_DIR}/m4/CMakeLists.txt")  # Round 7 M4 (MG-940/941)
include("${CMAKE_CURRENT_LIST_DIR}/m3/CMakeLists.txt")  # Round 7 M3 (MG-938, MG-939)
include("${CMAKE_CURRENT_LIST_DIR}/m6/CMakeLists.txt")  # Round 7 M6 (MG-945, MG-946)

# the platform plan M5 (MG-942): E39 and E32. One oracle export per entry folder at main before the rewrites (19d282eb1, after
# chores C29 and C35); the old tests load the oracle (load path only), the r7_equiv tests compare old and new.
set(MG_R7_ORACLE_M5_REV 19d282eb1d8c339f3a994fb4cb1cc9d2f7f16ffa)  # main before the M5 rewrites (MG-942..944)
foreach(_e e39 e32 e50 e58 e56)
    set(MG_R7_ORACLE_${_e} "${CMAKE_BINARY_DIR}/evidence/r7-oracle/${_e}")
    add_test(NAME evidence.r7_oracle_${_e}
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_M5_REV}
                     "-DOUT=${MG_R7_ORACLE_${_e}}" -DPATH=scripts/experiments/${_e} "-DREPO=${PROJECT_SOURCE_DIR}"
                     -DNAME=r7_oracle_${_e} -P "${CMAKE_CURRENT_LIST_DIR}/oracle_export.cmake")
    set_tests_properties(evidence.r7_oracle_${_e} PROPERTIES LABELS evidence TIMEOUT 120 FIXTURES_SETUP r7_oracle_${_e}
                         PASS_REGULAR_EXPRESSION "r7_oracle_${_e}: OK")
endforeach()
# MG-943 E04: exported at main 99dda71f1 (after chore C36's refused-plantings listing, E04's last change c6a0699ac).
set(MG_R7_ORACLE_E04_REV 99dda71f1ebf17ad19cbc2432b65c1cd21e594d8)
set(MG_R7_ORACLE_e04 "${CMAKE_BINARY_DIR}/evidence/r7-oracle/e04")
add_test(NAME evidence.r7_oracle_e04
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" -DREV=${MG_R7_ORACLE_E04_REV}
                 "-DOUT=${MG_R7_ORACLE_e04}" -DPATH=scripts/experiments/e04 "-DREPO=${PROJECT_SOURCE_DIR}"
                 -DNAME=r7_oracle_e04 -P "${CMAKE_CURRENT_LIST_DIR}/oracle_export.cmake")
set_tests_properties(evidence.r7_oracle_e04 PROPERTIES LABELS evidence TIMEOUT 120 FIXTURES_SETUP r7_oracle_e04
                     PASS_REGULAR_EXPRESSION "r7_oracle_e04: OK")
if(Python3_EXECUTABLE)
    if(TEST research.r6_e04)  # MG-943
        set_property(TEST research.r6_e04 APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_e04)
        set_property(TEST research.r6_e04 APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e04}")
    endif()
    if(TEST research.r6_e39)
        set_property(TEST research.r6_e39 APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_e39 r7_oracle_e32)
        set_property(TEST research.r6_e39 APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e39}"
                     "MG_R7_ORACLE_E32=${MG_R7_ORACLE_e32}")
    endif()
    if(TEST research.r6_e32)
        set_property(TEST research.r6_e32 APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_e32 r7_oracle_e04)
        set_property(TEST research.r6_e32 APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e32}"
                     "MG_R7_ORACLE_E04=${MG_R7_ORACLE_e04}")
    endif()
    # MG-942: tests/r6/runner/entry_plant.py raw_table_checks() loads E39's declaration() from the E39 oracle
    foreach(_t research.r6_e02 research.r6_e10 research.r6_e17 research.r6_e29 research.r6_e31 research.r6_e43
               research.r6_e47 research.r6_e50)
        if(TEST ${_t})
            set_property(TEST ${_t} APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_e39)
            set_property(TEST ${_t} APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE_E39=${MG_R7_ORACLE_e39}")
        endif()
    endforeach()
    if(TEST research.r6_e58)  # MG-944
        set_property(TEST research.r6_e58 APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_e58)
        set_property(TEST research.r6_e58 APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e58}")
    endif()
    if(TEST research.r6_e56)  # MG-944
        set_property(TEST research.r6_e56 APPEND PROPERTY FIXTURES_REQUIRED r7_oracle_e56)
        set_property(TEST research.r6_e56 APPEND PROPERTY ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e56}")
    endif()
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
                             PASS_REGULAR_EXPRESSION "r7_equiv_e39: OK" FAIL_REGULAR_EXPRESSION "FAIL:"
                             SKIP_REGULAR_EXPRESSION "r7_equiv_e39: Not Run")
        add_test(NAME research.r7_equiv_e32
                 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/e32/test_e32_entry.py"
                         --studio-core "$<TARGET_FILE:mg_evidence>")
        set_tests_properties(research.r7_equiv_e32 PROPERTIES LABELS research TIMEOUT 1200
                             FIXTURES_REQUIRED r7_oracle_e32 ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e32}"
                             PASS_REGULAR_EXPRESSION "r7_equiv_e32: OK" FAIL_REGULAR_EXPRESSION "FAIL:"
                             SKIP_REGULAR_EXPRESSION "r7_equiv_e32: Not Run")
        # MG-943: E50 on every simulated studio case of the old test recorded as MG-909 files (P)
        mg_test_stamp_command(research.r7_equiv_e50 _mg_stamped_cmd
                              ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/e50/test_e50_entry.py"
                              --studio-core "$<TARGET_FILE:mg_evidence>")
        add_test(NAME research.r7_equiv_e50 COMMAND ${_mg_stamped_cmd})
        set_tests_properties(research.r7_equiv_e50 PROPERTIES LABELS research TIMEOUT 1800
                             FIXTURES_REQUIRED r7_oracle_e50 ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e50}"
                             PASS_REGULAR_EXPRESSION "r7_equiv_e50: OK" FAIL_REGULAR_EXPRESSION "FAIL:"
                             SKIP_REGULAR_EXPRESSION "r7_equiv_e50: Not Run")
        # MG-944: E58 on the old test's synthetic corpora (planted roots), the simulated studio recorded as MG-909 files
        mg_test_stamp_command(research.r7_equiv_e58 _mg_stamped_cmd
                              ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/e58/test_e58_entry.py"
                              --studio-core "$<TARGET_FILE:mg_evidence>")
        add_test(NAME research.r7_equiv_e58 COMMAND ${_mg_stamped_cmd})
        set_tests_properties(research.r7_equiv_e58 PROPERTIES LABELS research TIMEOUT 600
                             FIXTURES_REQUIRED r7_oracle_e58 ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e58}"
                             PASS_REGULAR_EXPRESSION "r7_equiv_e58: OK" FAIL_REGULAR_EXPRESSION "FAIL:")
        # MG-944: E56 on the old test's synthetic 30-prompt corpora (planted roots), the simulated studio recorded
        mg_test_stamp_command(research.r7_equiv_e56 _mg_stamped_cmd
                              ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/e56/test_e56_entry.py"
                              --studio-core "$<TARGET_FILE:mg_evidence>")
        add_test(NAME research.r7_equiv_e56 COMMAND ${_mg_stamped_cmd})
        set_tests_properties(research.r7_equiv_e56 PROPERTIES LABELS research TIMEOUT 900
                             FIXTURES_REQUIRED r7_oracle_e56 ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e56}"
                             PASS_REGULAR_EXPRESSION "r7_equiv_e56: OK" FAIL_REGULAR_EXPRESSION "FAIL:")
        # MG-943: E04 on the old test's simulated studio cases recorded as MG-909 files (P)
        mg_test_stamp_command(research.r7_equiv_e04 _mg_stamped_cmd
                              ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/tests/r6/e04/test_e04_entry.py"
                              --studio-core "$<TARGET_FILE:mg_evidence>")
        add_test(NAME research.r7_equiv_e04 COMMAND ${_mg_stamped_cmd})
        set_tests_properties(research.r7_equiv_e04 PROPERTIES LABELS research TIMEOUT 1800
                             FIXTURES_REQUIRED r7_oracle_e04 ENVIRONMENT "MG_R7_ORACLE=${MG_R7_ORACLE_e04}"
                             PASS_REGULAR_EXPRESSION "r7_equiv_e04: OK" FAIL_REGULAR_EXPRESSION "FAIL:")
    endif()
endif()
include("${CMAKE_CURRENT_LIST_DIR}/m7/CMakeLists.txt")  # Round 7 M7 (MG-947/948)

# MG-943 T004, MG-944 T003 (and the R8 throw hook of MG-943/944 T015): unit tests of the shared entry utilities
# (pyRound boundary values against CPython, readRunInput / inputs_read, the `__raise` test-mode hook). Qt-free.
if(TARGET mg_evidence_lib)
    add_executable(mg_evidence_entries_tests "${CMAKE_CURRENT_LIST_DIR}/test_entries.cpp")
    target_link_libraries(mg_evidence_entries_tests PRIVATE mg_evidence_lib)
    mg_apply_flags(mg_evidence_entries_tests)
    add_test(NAME evidence.r7_entries_unit COMMAND mg_evidence_entries_tests)
    # Judged by its exit code (1 on any failed check) plus FAIL lines; no pass pattern (test honesty).
    set_tests_properties(evidence.r7_entries_unit PROPERTIES LABELS evidence TIMEOUT 120 FAIL_REGULAR_EXPRESSION "FAIL:")
    # the refactor plan (RC1 E32 not_run analysis_error): planted, synthetic checks of the E32 non-finite guards (empty positive or
    # reuse group, n = 1, k = inf) and of the canonical writer naming a non-finite number's path. Qt-free.
    add_executable(mg_evidence_e32_nonfinite_tests "${CMAKE_CURRENT_LIST_DIR}/test_e32_nonfinite.cpp")
    target_link_libraries(mg_evidence_e32_nonfinite_tests PRIVATE mg_evidence_lib)
    mg_apply_flags(mg_evidence_e32_nonfinite_tests)
    add_test(NAME evidence.r8_e32_nonfinite COMMAND mg_evidence_e32_nonfinite_tests)
    set_tests_properties(evidence.r8_e32_nonfinite PROPERTIES LABELS evidence TIMEOUT 120 FAIL_REGULAR_EXPRESSION "FAIL:")
    # MG-5009: E32 counts a pair as found by the screen only on "hit", and a pair in which nothing was compared has no score.
    add_executable(mg_evidence_e32_not_compared_tests "${CMAKE_CURRENT_LIST_DIR}/test_e32_not_compared.cpp")
    target_link_libraries(mg_evidence_e32_not_compared_tests PRIVATE mg_evidence_lib)
    mg_apply_flags(mg_evidence_e32_not_compared_tests)
    add_test(NAME evidence.mg5009.e32_only_hit COMMAND mg_evidence_e32_not_compared_tests)
    set_tests_properties(evidence.mg5009.e32_only_hit PROPERTIES LABELS evidence TIMEOUT 120 PASS_REGULAR_EXPRESSION "e32_not_compared: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL:")
    # MG-1136 (research rulings section 46, b63 P3): planted checks of the E31 summary helper; an arm with no values
    # writes null and a no_source entry, never 0; non-empty means keep their bytes. Qt-free.
    add_executable(mg_evidence_e31_empty_arm_tests "${CMAKE_CURRENT_LIST_DIR}/test_e31_empty_arm.cpp")
    target_link_libraries(mg_evidence_e31_empty_arm_tests PRIVATE mg_evidence_lib)
    mg_apply_flags(mg_evidence_e31_empty_arm_tests)
    add_test(NAME evidence.e31_empty_arm COMMAND mg_evidence_e31_empty_arm_tests)
    set_tests_properties(evidence.e31_empty_arm PROPERTIES LABELS evidence TIMEOUT 120 FAIL_REGULAR_EXPRESSION "FAIL:")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/m8/CMakeLists.txt")  # Round 7 M8 (MG-949)
include("${CMAKE_CURRENT_LIST_DIR}/m9/CMakeLists.txt")  # Round 7 M9 (MG-931 E06)

# MG-976..982 (the platform plan HD sweep): a converted entry test whose bounded dry run is not converted yet keeps the old
# Python test (still the oracle, kept on disk) registered as research.r6_eNN_dry_run where the studio CLI exists
# (fragments tests/r6/eNN/eNN.cmake list it in MG_R7_LEGACY_DRY_RUNS). It takes the oracle fixtures and environment
# set above on research.r6_eNN, so it loads the same oracle export.
get_property(_mg_legacy_dry GLOBAL PROPERTY MG_R7_LEGACY_DRY_RUNS)
foreach(_t IN LISTS _mg_legacy_dry)
    if(TEST research.r6_${_t}_dry_run AND TEST research.r6_${_t})
        foreach(_p FIXTURES_REQUIRED ENVIRONMENT)
            get_test_property(research.r6_${_t} ${_p} _v)
            if(_v)
                set_property(TEST research.r6_${_t}_dry_run APPEND PROPERTY ${_p} ${_v})
            endif()
        endforeach()
    endif()
endforeach()

include("${CMAKE_CURRENT_LIST_DIR}/crosswalk/CMakeLists.txt")  # Round 8 MG-1015 (F31-A): 42-entry crosswalk
include("${CMAKE_CURRENT_LIST_DIR}/minv/CMakeLists.txt")  # Round 8 MG-1016 (F31-B): invariant-only tests and the retained-invariant map
