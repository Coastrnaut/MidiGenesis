# Round 8 group G1 governance tools (round8/mg-1000-1004-governance). One batch file per group, globbed by
# tests/repo_check/CMakeLists.txt, so the group edits no shared registration list.
# MG-1000 (refactor group F01-AC03, refactor group F01-AC04): MG-769 passes only on its original T015-T023 and committed freeze records, with a
# distinct successor (freeze-pass); the typed owner authority matrix tests/governance/repo_structure/authority.json is evaluated
# before and after X06 (authority-matrix).
mg_add_repo_check(NAME governance.r8_freeze_pass CHECK freeze-pass
    PASS_REGULAR_EXPRESSION "freeze pass: OK")
mg_add_repo_check(NAME governance.r8_freeze_pass_selftest CHECK freeze-pass ARGS --self-test
    PASS_REGULAR_EXPRESSION "freeze-pass self-test: OK")
mg_add_repo_check(NAME governance.r8_authority_matrix CHECK authority-matrix
    PASS_REGULAR_EXPRESSION "authority matrix: OK")
mg_add_repo_check(NAME governance.r8_authority_matrix_selftest CHECK authority-matrix ARGS --self-test
    PASS_REGULAR_EXPRESSION "authority-matrix self-test: OK")
# MG-1002 (R8F04-AC01/AC03/AC05): read-only integration review cmake/integration_review.cmake on disposable
# repositories built under the build tree (allowed paths, ref drift, authorized cherry-picks).
foreach(_ir allowed_paths ref_drift cherry_picks)
    add_test(NAME governance.r8_integration_${_ir}
        COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" "-DSCRATCH=${CMAKE_BINARY_DIR}/r8_integration/${_ir}"
                -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/integration_${_ir}.cmake")
    set_tests_properties(governance.r8_integration_${_ir} PROPERTIES
        PASS_REGULAR_EXPRESSION "integration_${_ir}.cmake: all [0-9]+ cases ok" TIMEOUT 600 LABELS "governance")
endforeach()
# MG-1003 (refactor group F02 step 1): static census of sources that name specs/ against tests/governance/repo_structure/spec_readers.json
# (complete: false until MG-1006's dynamic read trace).
mg_add_repo_check(NAME governance.r8_spec_readers CHECK spec-readers
    PASS_REGULAR_EXPRESSION "spec readers: OK")
mg_add_repo_check(NAME governance.r8_spec_readers_selftest CHECK spec-readers ARGS --self-test
    PASS_REGULAR_EXPRESSION "spec-readers self-test: OK")
# MG-1004 (refactor group F03): self-tests of the disposition table check and the runner-log honesty validator (the live
# governance.r8_dispositions and the planted-runner governance.r8_run_honesty are in tests/governance/CMakeLists.txt).
mg_add_repo_check(NAME governance.r8_dispositions_selftest CHECK dispositions ARGS --self-test
    PASS_REGULAR_EXPRESSION "dispositions self-test: OK")
mg_add_repo_check(NAME governance.r8_run_honesty_selftest CHECK run-honesty ARGS --self-test
    PASS_REGULAR_EXPRESSION "run-honesty self-test: OK")
