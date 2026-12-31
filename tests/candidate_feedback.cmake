# Studio 2.0 candidate comparison - metrics, annotations, preferences, revision requests and ranking (MG-502..MG-506).
# Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset including core-only; the
# Qt panel tests live in tests/gui (globbed).

# MG-502: compare metrics - values equal an independent registry computation on the stored versions, unknown stays
# unknown, target ranges and fits (no style, chosen style), differences only for known pairs, localized findings equal
# the registry's localization, provenance and reproducible fingerprint (twice, reopen, read-only), no aggregate score,
# refusals, nothing written, eight-column timing.
mg_test_program(mg_core_tests compare_metrics_check core_standalone/compare_metrics_check.cpp)
target_link_libraries(compare_metrics_check PRIVATE mg_core)
mg_apply_flags(compare_metrics_check)
add_test(NAME core.compare_metrics COMMAND mg_core_tests compare_metrics_check)
set_tests_properties(core.compare_metrics PROPERTIES PASS_REGULAR_EXPRESSION "compare_metrics_check: OK" TIMEOUT 300)

# MG-503: candidate annotations - validation table, person only, versions, idempotent repeat, clear, history, tag and
# favourite filters, nothing musical changes, never in the role context, reopen, read-only, damaged records.
mg_test_program(mg_core_tests candidate_annotations_check core_standalone/candidate_annotations_check.cpp)
target_link_libraries(candidate_annotations_check PRIVATE mg_core)
mg_apply_flags(candidate_annotations_check)
add_test(NAME core.candidate_annotations COMMAND mg_core_tests candidate_annotations_check)
set_tests_properties(core.candidate_annotations PROPERTIES PASS_REGULAR_EXPRESSION "candidate_annotations_check: OK" TIMEOUT 300)

# MG-504: preference feedback - refusal table storing nothing, choices, tallies and Bradley-Terry summary equal an
# independent fit, local only (no attempts, never in the role context), reset retires choices while every candidate,
# version and annotation stays, later choices count again, reopen, read-only.
mg_test_program(mg_core_tests preference_feedback_check core_standalone/preference_feedback_check.cpp)
target_link_libraries(preference_feedback_check PRIVATE mg_core)
mg_apply_flags(preference_feedback_check)
add_test(NAME core.preference_feedback COMMAND mg_core_tests preference_feedback_check)
set_tests_properties(core.preference_feedback PROPERTIES PASS_REGULAR_EXPRESSION "preference_feedback_check: OK" TIMEOUT 300)

# MG-505: revision request - refusal tables, saved before applied, offline child of the same task and base with the
# parent byte-identical and a lineage link, refused outcomes store no child, minimized payload with explicit inclusion,
# consent / paused session / changed payload refusals, dispatch record before the reply, uncertain after reopen and no
# resend without acknowledgement, scripted provider replies (no provider contacted), reopen, read-only.
mg_test_program(mg_core_tests revision_request_check core_standalone/revision_request_check.cpp)
target_link_libraries(revision_request_check PRIVATE mg_core)
mg_apply_flags(revision_request_check)
add_test(NAME core.revision_request COMMAND mg_core_tests revision_request_check)
set_tests_properties(core.revision_request PROPERTIES PASS_REGULAR_EXPRESSION "revision_request_check: OK" TIMEOUT 300)

# MG-506: variant ranking - values and order equal an independent calculation, unknown never counted as zero and
# "unknown last", no known criterion last with the reason, choices as 1/(1+e^-s) of an independent fit, diversity
# penalty = variety x similarity with the earlier position named, reproducible (twice, reopen, read-only), inputs hash,
# refusals, nothing written, 64-candidate timing.
mg_test_program(mg_core_tests variant_ranking_check core_standalone/variant_ranking_check.cpp)
target_link_libraries(variant_ranking_check PRIVATE mg_core)
mg_apply_flags(variant_ranking_check)
add_test(NAME core.variant_ranking COMMAND mg_core_tests variant_ranking_check)
set_tests_properties(core.variant_ranking PROPERTIES PASS_REGULAR_EXPRESSION "variant_ranking_check: OK" TIMEOUT 300)

if(MIDIGENESIS_BUILD_QT)
    # MG-503 (and MG-504): candidate feedback records on a real SQLite song file survive close and reopen (also read-only).
    mg_add_qtest(mg_qt_tests test_candidate_feedback_sqlite workspace_qt/test_candidate_feedback_sqlite.cpp)
    target_link_libraries(test_candidate_feedback_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
endif()

# MG-1457 part A: a failed compose stage keeps the drafts written before it and names the failure (salvage on).
mg_test_program(mg_core_tests salvage_plan_check core_standalone/salvage_plan_check.cpp)
target_link_libraries(salvage_plan_check PRIVATE mg_core)
mg_apply_flags(salvage_plan_check)
add_test(NAME core.candidate.salvage_plan_on_arrangement_failure COMMAND mg_core_tests salvage_plan_check)
set_tests_properties(core.candidate.salvage_plan_on_arrangement_failure PROPERTIES PASS_REGULAR_EXPRESSION "salvage_plan_check: OK" TIMEOUT 600)
