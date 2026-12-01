# Round 3 candidate comparison - metrics, annotations, preferences, revision requests and ranking (MG-502..MG-506).
# Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset including core-only; the
# Qt panel tests live in tests/gui (globbed).

# MG-502: compare metrics - values equal an independent registry computation on the stored versions, unknown stays
# unknown, target ranges and fits (no style, chosen style), differences only for known pairs, localized findings equal
# the registry's localization, provenance and reproducible fingerprint (twice, reopen, read-only), no aggregate score,
# refusals, nothing written, eight-column timing.
add_executable(compare_metrics_check core_standalone/compare_metrics_check.cpp)
target_link_libraries(compare_metrics_check PRIVATE mg_core)
mg_apply_flags(compare_metrics_check)
add_test(NAME core.compare_metrics COMMAND compare_metrics_check)
set_tests_properties(core.compare_metrics PROPERTIES PASS_REGULAR_EXPRESSION "compare_metrics_check: OK" TIMEOUT 300)

# MG-503: candidate annotations - validation table, person only, versions, idempotent repeat, clear, history, tag and
# favourite filters, nothing musical changes, never in the role context, reopen, read-only, damaged records.
add_executable(candidate_annotations_check core_standalone/candidate_annotations_check.cpp)
target_link_libraries(candidate_annotations_check PRIVATE mg_core)
mg_apply_flags(candidate_annotations_check)
add_test(NAME core.candidate_annotations COMMAND candidate_annotations_check)
set_tests_properties(core.candidate_annotations PROPERTIES PASS_REGULAR_EXPRESSION "candidate_annotations_check: OK" TIMEOUT 300)

if(MIDIGENESIS_BUILD_QT)
    # MG-503 (and MG-504): candidate feedback records on a real SQLite song file survive close and reopen (also read-only).
    mg_add_qtest(test_candidate_feedback_sqlite workspace_qt/test_candidate_feedback_sqlite.cpp)
    target_link_libraries(test_candidate_feedback_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
endif()
