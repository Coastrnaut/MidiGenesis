# Batch plan item 291 (MG-867): the Studio 2.0-5 migration audits and the R1/R2 frozen-history checks are retired (owner decision
# 2026-12-04, "Yes, retire them"); their last verdicts are kept in docs/lab/engineering/rounds/round6/retired-checks.md
# with the stored outputs under .autonomy/evidence/MG-867/retired/. The the Paper v2 plan migration audit is ported to C++ under
# its unchanged CTest name. Parity record tests/repo_check/parity/r6-291.json (full lines in
# .autonomy/evidence/MG-867/parity.md).

# The record of the retired checks is complete, the stored outputs match their sha256, the retired scripts are gone and
# no tracked file outside docs/lab/, specs/ and .autonomy/ names a retired script or test name.
mg_add_repo_check(NAME governance.r6_retired_checks_recorded CHECK retired-checks
    PASS_REGULAR_EXPRESSION "retired checks: 17 records, 7 scripts, 0 defects")

# MG-644: the Paper v2 plan migration audit (the album plan archive, six plans, the Paper v2 plan plan against the proposal, id map and freeze
# reference, append and amendment manifests, ledger state, path rules, ledger validator) plus the planted cases of its
# former Python harness. The git reads (`git show`, `git merge-base --is-ancestor`) run through the job driver of batch
# plan item 277, because mg_repo_check starts no process.
function(_mg_r6_291_jobs_test)
    cmake_parse_arguments(JT "" "NAME;CHECK;TIMEOUT;PASS_REGULAR_EXPRESSION" "ARGS" ${ARGN})
    set(arg_defs "")
    set(i 0)
    foreach(arg IN LISTS JT_ARGS)
        list(APPEND arg_defs "-DMG_RC_ARG${i}=${arg}")
        math(EXPR i "${i} + 1")
    endforeach()
    set(_cmd ${CMAKE_COMMAND}
            "-DMG_RC_EXE=$<TARGET_FILE:mg_repo_check>"
            "-DMG_RC_CHECK=${JT_CHECK}"
            "-DMG_RC_ROOT=${PROJECT_SOURCE_DIR}"
            "-DMG_RC_WORK=${CMAKE_BINARY_DIR}/repo_check/${JT_NAME}"
            "-DMG_RC_ARGC=${i}"
            ${arg_defs}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/r6-277-jobs.cmake")
    # MG-1199: a temp_leak subject runs through the stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
    if(COMMAND mg_test_stamp_command)
        mg_test_stamp_command(${JT_NAME} _cmd ${_cmd})
    endif()
    add_test(NAME ${JT_NAME} COMMAND ${_cmd})
    set_tests_properties(${JT_NAME} PROPERTIES TIMEOUT ${JT_TIMEOUT} PASS_REGULAR_EXPRESSION "${JT_PASS_REGULAR_EXPRESSION}")
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "${JT_NAME}\t${JT_CHECK}")
endfunction()

set(_mg_r6_291_git git)
if(GIT_EXECUTABLE)
    set(_mg_r6_291_git "${GIT_EXECUTABLE}")
endif()
_mg_r6_291_jobs_test(NAME governance.round6_migration CHECK round6-migration TIMEOUT 600
    ARGS --git "${_mg_r6_291_git}" --self-test
    PASS_REGULAR_EXPRESSION "round6 migration selftest: all [0-9]+ cases passed")
