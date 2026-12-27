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
file(GLOB MG_REPO_CHECK_BATCHES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/batches/*.cmake")
list(SORT MG_REPO_CHECK_BATCHES)
foreach(batch IN LISTS MG_REPO_CHECK_BATCHES)
    include("${batch}")
endforeach()
# MG-1169: glossary and jargon check of the maintained docs (docs.jargon_check, _negative, _selftest).
include("${PROJECT_SOURCE_DIR}/tests/docs/jargon/jargon.cmake")
# MG-1909: the benchmark document says what its two "accepted" values mean (docs.bench_field_name).
include("${PROJECT_SOURCE_DIR}/tests/docs/bench_field_name/bench_field_name.cmake")
# MG-4554, MG-4558: the AI guide's sentences on withheld tools and on requests and model changes shown before a send.
include("${PROJECT_SOURCE_DIR}/tests/docs/ai_guide_promises/ai_guide_promises.cmake")
# MG-3530: the SoundFont limits in the professional guide equal the code's (docs.soundfont_limits).
include("${PROJECT_SOURCE_DIR}/tests/docs/soundfont_limits/soundfont_limits.cmake")
# MG-4465, MG-4573, MG-4535: the promise texts of single features on their public pages (docs.mg_4465_quickstart_text, ...).
include("${PROJECT_SOURCE_DIR}/tests/docs/promise_texts/promise_texts.cmake")
# MG-3532: each failure, cancel and recovery path names its test and guide section (docs.failure_paths).
include("${PROJECT_SOURCE_DIR}/tests/docs/failure_paths/failure_paths.cmake")
# MG-3531: the 19 end-user flows of the area-7 audit name their tests or why they are open (docs.user_flows).
include("${PROJECT_SOURCE_DIR}/tests/docs/user_flows/user_flows.cmake")
