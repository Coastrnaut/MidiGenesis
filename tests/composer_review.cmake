# Studio 2.0 AI composer workspace - plan editing and review (MG-452..MG-456). Included from tests/CMakeLists.txt. Qt-free
# checks link only mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui.

# MG-452: plan editing - validation matrix, preview oracle (bar ranges, estimate, default plan graph, disabled kinds with
# inherited prerequisites), durable save/stale/reject/alternative/start, person-only and read-only refusals, reopen,
# damaged revisions, no versions/sessions/attempts from editing, 64-section preview timing.
mg_test_program(mg_core_tests plan_editing_check core_standalone/plan_editing_check.cpp)
target_link_libraries(plan_editing_check PRIVATE mg_core)
mg_apply_flags(plan_editing_check)
add_test(NAME core.plan_editing COMMAND mg_core_tests plan_editing_check)
set_tests_properties(core.plan_editing PROPERTIES PASS_REGULAR_EXPRESSION "plan_editing_check: OK" TIMEOUT 300)
# MG-3985: a plan saved from an AI plan stores that plan's id (Qt-free).
mg_test_program(mg_core_tests plan_ai_source_check core_standalone/plan_ai_source_check.cpp)
target_link_libraries(plan_ai_source_check PRIVATE mg_core)
mg_apply_flags(plan_ai_source_check)
add_test(NAME orch.plan_ai_source COMMAND mg_core_tests plan_ai_source_check)
set_tests_properties(orch.plan_ai_source PROPERTIES PASS_REGULAR_EXPRESSION "plan_ai_source_check: OK" TIMEOUT 300)
# MG-3988: the value of tempo, metre and key where brief and AI plan differ (Qt-free, scripted planner).
mg_test_program(mg_core_tests plan_third_value_check core_standalone/plan_third_value_check.cpp)
target_link_libraries(plan_third_value_check PRIVATE mg_core)
mg_apply_flags(plan_third_value_check)
add_test(NAME orch.plan_third_value COMMAND mg_core_tests plan_third_value_check)
set_tests_properties(orch.plan_third_value PROPERTIES PASS_REGULAR_EXPRESSION "plan_third_value_check: OK" TIMEOUT 300)
# MG-3987: every stored field of a plan acts on the song or is listed as without effect (Qt-free).
mg_test_program(mg_core_tests plan_field_table_check core_standalone/plan_field_table_check.cpp)
target_link_libraries(plan_field_table_check PRIVATE mg_core)
mg_apply_flags(plan_field_table_check)
add_test(NAME ai.plan_edit_field_table COMMAND mg_core_tests plan_field_table_check)
set_tests_properties(ai.plan_edit_field_table PROPERTIES PASS_REGULAR_EXPRESSION "plan_field_table_check: OK" TIMEOUT 300)

# MG-453: region instructions - scope oracle (ticks across a metre change, in-scope/sounding/omitted notes, locks,
# chords), payload holds exactly the scoped notes, field diagnostics, result patch matrix (boundary ticks, chosen notes,
# other tracks, locks, region locks), person-only durable records, reopen, read-only, damaged records, 100k timing.
mg_test_program(mg_core_tests region_instructions_check core_standalone/region_instructions_check.cpp)
target_link_libraries(region_instructions_check PRIVATE mg_core)
mg_apply_flags(region_instructions_check)
add_test(NAME core.region_instructions COMMAND mg_core_tests region_instructions_check)
set_tests_properties(core.region_instructions PROPERTIES PASS_REGULAR_EXPRESSION "region_instructions_check: OK" TIMEOUT 300)

# MG-454: approval inbox - plans, undecided candidates and milestones across sessions sorted by stage and scope (oracle),
# person-only durable decisions through the mode decisions, gone and stale refusals, exact compare that stores nothing,
# reopen identical, no provider attempts.
mg_test_program(mg_core_tests approval_inbox_check core_standalone/approval_inbox_check.cpp)
target_link_libraries(approval_inbox_check PRIVATE mg_core)
mg_apply_flags(approval_inbox_check)
add_test(NAME core.approval_inbox COMMAND mg_core_tests approval_inbox_check)
set_tests_properties(core.approval_inbox PROPERTIES PASS_REGULAR_EXPRESSION "approval_inbox_check: OK" TIMEOUT 300)
# MG-2010 (CAP-0435): waiting work is carried onto the head after an undo or a restore back to its base content; the
# inbox stays a pure read, a second run stores nothing, only the person approves.
mg_test_program(mg_core_tests repreview_equivalent_check core_standalone/repreview_equivalent_check.cpp)
target_link_libraries(repreview_equivalent_check PRIVATE mg_core)
mg_apply_flags(repreview_equivalent_check)
add_test(NAME backlog.cap_0435.ac01_re_preview_safe_work_after_equivalen COMMAND mg_core_tests repreview_equivalent_check)
set_tests_properties(backlog.cap_0435.ac01_re_preview_safe_work_after_equivalen PROPERTIES PASS_REGULAR_EXPRESSION "repreview_equivalent_check: OK" TIMEOUT 300)

# MG-455: proposal detail - provenance, per-note changes with bar and beat, exact changed region, measures (unknown kept
# unknown), linked audit rows, stale base; rationale records validated, idempotent, honestly labelled (never reasoning).
mg_test_program(mg_core_tests proposal_detail_check core_standalone/proposal_detail_check.cpp)
target_link_libraries(proposal_detail_check PRIVATE mg_core)
mg_apply_flags(proposal_detail_check)
add_test(NAME core.proposal_detail COMMAND mg_core_tests proposal_detail_check)
set_tests_properties(core.proposal_detail PROPERTIES PASS_REGULAR_EXPRESSION "proposal_detail_check: OK" TIMEOUT 300)

# MG-456: inline correction - person-only requests, child candidates of the same task and base (parent byte-identical,
# lineage link, chain), refusals outside the instruction / task scope / locks / equal results storing nothing, native
# corrections skipping locked notes, approval of the child, reopen, read-only.
mg_test_program(mg_core_tests inline_correction_check core_standalone/inline_correction_check.cpp)
target_link_libraries(inline_correction_check PRIVATE mg_core)
mg_apply_flags(inline_correction_check)
add_test(NAME core.inline_correction COMMAND mg_core_tests inline_correction_check)
set_tests_properties(core.inline_correction PROPERTIES PASS_REGULAR_EXPRESSION "inline_correction_check: OK" TIMEOUT 300)
# MG-5278: a correction and its link are stored in one commit, and a repeat after a failed write finishes the same correction.
mg_test_program(mg_core_tests mg5278_correction_link_check core_standalone/mg5278_correction_link_check.cpp)
target_link_libraries(mg5278_correction_link_check PRIVATE mg_core)
mg_apply_flags(mg5278_correction_link_check)
add_test(NAME core.mg5278_correction_link COMMAND mg_core_tests mg5278_correction_link_check)
set_tests_properties(core.mg5278_correction_link PROPERTIES PASS_REGULAR_EXPRESSION "mg5278_correction_link_check: OK" TIMEOUT 300)
