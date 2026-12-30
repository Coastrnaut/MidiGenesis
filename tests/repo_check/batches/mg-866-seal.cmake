# MG-866 (part "seal"): the Paper v2 plan sealed holdout check (MG-649, plan item 245) and the frozen main fixture set check (MG-659,
# R6-004) are ported from tests/r6/holdout_sealed/*.py and tests/r6/fixture_manifest/*.py to mg_repo_check (subcommands
# holdout-sealed, fixture-manifest; the seeded redraw is draw-targets). Parity record
# tests/repo_check/parity/mg-866-seal.json.

# MG-649: sealed holdout hash file (72 files + set hash), brief-target schema, no holdout file in the
# repository, authoring record without instrument paths, plan item 245 before batch 5, and the shared holdout directory
# ({main checkout}/out/r6-holdout, default root kept) when present; negative self-tests first. The git reads (git-top
# probe, `git ls-files -s`, `git ls-files -m -o`, and the planted git repositories of the self-test) run through the job
# driver of batch plan item 277, because mg_repo_check starts no process.
function(_mg_866_seal_jobs_test)
    cmake_parse_arguments(JT "" "NAME;CHECK;TIMEOUT;PASS_REGULAR_EXPRESSION" "ARGS" ${ARGN})
    set(arg_defs "")
    set(i 0)
    foreach(arg IN LISTS JT_ARGS)
        list(APPEND arg_defs "-DMG_RC_ARG${i}=${arg}")
        math(EXPR i "${i} + 1")
    endforeach()
    add_test(NAME ${JT_NAME}
        COMMAND ${CMAKE_COMMAND}
            "-DMG_RC_EXE=$<TARGET_FILE:mg_repo_check>"
            "-DMG_RC_CHECK=${JT_CHECK}"
            "-DMG_RC_ROOT=${PROJECT_SOURCE_DIR}"
            "-DMG_RC_WORK=${CMAKE_BINARY_DIR}/repo_check/${JT_NAME}"
            "-DMG_RC_ARGC=${i}"
            ${arg_defs}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/r6-277-jobs.cmake")
    set_tests_properties(${JT_NAME} PROPERTIES LABELS governance TIMEOUT ${JT_TIMEOUT}
        PASS_REGULAR_EXPRESSION "${JT_PASS_REGULAR_EXPRESSION}")
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "${JT_NAME}\t${JT_CHECK}")
endfunction()

set(_mg_866_seal_git git)
if(GIT_EXECUTABLE)
    set(_mg_866_seal_git "${GIT_EXECUTABLE}")
endif()
_mg_866_seal_jobs_test(NAME governance.r6_holdout_sealed CHECK holdout-sealed TIMEOUT 300
    ARGS --git "${_mg_866_seal_git}" --all
    PASS_REGULAR_EXPRESSION "holdout sealed: OK")

# MG-659: the frozen main fixture set (24 briefs with target sidecars, 24 MGL songs, seeds) still has the bytes of its
# manifest. Away from 2026-12-15 (owner decision 96), back since 2026-12-29 (MG-4495 asked for it); in the gate. Only the
# real set is checked there: its planted defects run with every subcommand's self-test (governance.r6_repo_check_helpers and
# its shards, CI). The list of sealed hashes is read, the sealed files never.
mg_add_repo_check(NAME governance.r6_fixture_manifest CHECK fixture-manifest
    PASS_REGULAR_EXPRESSION "fixture manifest: OK")
set_tests_properties(governance.r6_fixture_manifest PROPERTIES LABELS governance TIMEOUT 300)
