# Round 3 candidate comparison and audition (MG-497..MG-511). Included from tests/CMakeLists.txt. Qt-free checks link
# only mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui (glob).

# MG-497: candidate browser - every stored candidate once with record fields, status from durable decisions, independent
# filter oracle for every facet value and combinations, reopen identical, zero writes, damaged event error, 500 timing.
add_executable(candidate_browser_check core_standalone/candidate_browser_check.cpp)
target_link_libraries(candidate_browser_check PRIVATE mg_core)
mg_apply_flags(candidate_browser_check)
add_test(NAME core.candidate_browser COMMAND candidate_browser_check)
set_tests_properties(core.candidate_browser PROPERTIES PASS_REGULAR_EXPRESSION "candidate_browser_check: OK" TIMEOUT 300)

# MG-498: before/after note diff - independent exact-note fixture with literal expectations (kinds, IDs, changed fields,
# bar and beat across a meter change, cues, labels), identity and swap, out-of-range refusal; stored candidates (counts
# equal the record, candidate pair vs an independent ID-keyed oracle, different-base refusal, no writes).
add_executable(note_diff_check core_standalone/note_diff_check.cpp)
target_link_libraries(note_diff_check PRIVATE mg_core)
mg_apply_flags(note_diff_check)
add_test(NAME core.note_diff COMMAND note_diff_check)
set_tests_properties(core.note_diff PROPERTIES PASS_REGULAR_EXPRESSION "note_diff_check: OK" TIMEOUT 300)

# MG-499: side-by-side roll - viewport synchronization (scroll, zoom, row height; size kept), selection mapping by
# stable ID with the IDs that have no counterpart, read-only sink refusing every note and controller edit.
add_executable(compare_sync_check core_standalone/compare_sync_check.cpp)
target_link_libraries(compare_sync_check PRIVATE mg_core)
mg_apply_flags(compare_sync_check)
add_test(NAME core.compare_sync COMMAND compare_sync_check)
set_tests_properties(core.compare_sync PROPERTIES PASS_REGULAR_EXPRESSION "compare_sync_check: OK" TIMEOUT 300)
