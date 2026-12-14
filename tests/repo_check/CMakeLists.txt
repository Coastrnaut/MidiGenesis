# Per-area test list: repository checks of mg_repo_check (MG-836, plan item 260). Included by tests/CMakeLists.txt with
# include(), so CMAKE_CURRENT_SOURCE_DIR is tests/. Each porting batch adds its own list in repo_check/batches/
# (picked up below in sorted order) and its parity record in repo_check/parity/; no shared file is edited.
# A new repository check is a mg_repo_check subcommand, never a new scripts/*.py (scripts/experiments/** excepted).

# Helper self-tests plus the planted cases of every registered subcommand, in three shards (MAC-TT-1: the single run
# took 62 s alone and 156 s under -j 24 on Windows). `--shard K/3` deals the units (helpers and each subcommand's
# self-test, sorted by name) in turn, so the three shards together run every case exactly once; the first keeps the
# old name, which ledger records and the temp_leak list name.
mg_add_repo_check(NAME governance.r6_repo_check_helpers CHECK self-test ARGS --shard 1/3
    PASS_REGULAR_EXPRESSION "repo_check self-test: OK \\([0-9]+ cases, shard 1 of 3\\)")
mg_add_repo_check(NAME governance.repo_check_helpers_shard2 CHECK self-test ARGS --shard 2/3
    PASS_REGULAR_EXPRESSION "repo_check self-test: OK \\([0-9]+ cases, shard 2 of 3\\)")
mg_add_repo_check(NAME governance.repo_check_helpers_shard3 CHECK self-test ARGS --shard 3/3
    PASS_REGULAR_EXPRESSION "repo_check self-test: OK \\([0-9]+ cases, shard 3 of 3\\)")
# Each shard about 5-11 s alone on the Mac; the unsharded run once hit the 300 s default under gate load (chore
# 2026-12-05), so the wider bound stays.
set_tests_properties(governance.r6_repo_check_helpers governance.repo_check_helpers_shard2
    governance.repo_check_helpers_shard3 PROPERTIES TIMEOUT 900)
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
