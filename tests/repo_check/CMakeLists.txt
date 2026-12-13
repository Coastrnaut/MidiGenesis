# Per-area test list: repository checks of mg_repo_check (MG-836, R6-260). Included by tests/CMakeLists.txt with
# include(), so CMAKE_CURRENT_SOURCE_DIR is tests/. Each porting batch adds its own list in repo_check/batches/
# (picked up below in sorted order) and its parity record in repo_check/parity/; no shared file is edited.
# A new repository check is a mg_repo_check subcommand, never a new scripts/*.py (scripts/experiments/** excepted).

# Helper self-tests plus the planted cases of every registered subcommand.
mg_add_repo_check(NAME governance.r6_repo_check_helpers CHECK self-test
    PASS_REGULAR_EXPRESSION "repo_check self-test: OK")
# About 98 s alone; under parallel gate load it once hit the 300 s default (chore 2026-12-05): a wider bound, not serial.
set_tests_properties(governance.r6_repo_check_helpers PROPERTIES TIMEOUT 900)
# Every registration has a parity record with equal verdicts; no recorded test name is lost.
mg_add_repo_check(NAME governance.r6_repo_check_batch_parity CHECK batch-parity
    ARGS --registrations "${CMAKE_BINARY_DIR}/repo_check/registrations.txt"
    PASS_REGULAR_EXPRESSION "batch parity: OK")

file(GLOB MG_REPO_CHECK_BATCHES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/batches/*.cmake")
list(SORT MG_REPO_CHECK_BATCHES)
foreach(batch IN LISTS MG_REPO_CHECK_BATCHES)
    include("${batch}")
endforeach()
# MG-1169: glossary and jargon check of the maintained docs (docs.jargon_check, _negative, _selftest).
include("${PROJECT_SOURCE_DIR}/tests/docs/jargon/jargon.cmake")
# MG-1909: the benchmark document says what its two "accepted" values mean (docs.bench_field_name).
include("${PROJECT_SOURCE_DIR}/tests/docs/bench_field_name/bench_field_name.cmake")
