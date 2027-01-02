# Studio 2.0 AI composer workspace controls (MG-457..MG-461). Included from tests/CMakeLists.txt. Qt-free checks link only
# mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui (globbed).

# MG-457: variant jobs (request before work, seeds, candidates, refusals, cumulative limits, interrupted jobs, reload).
mg_test_program(mg_core_tests variant_jobs_check core_standalone/variant_jobs_check.cpp)
target_link_libraries(variant_jobs_check PRIVATE mg_core)
mg_apply_flags(variant_jobs_check)
add_test(NAME core.variant_jobs COMMAND mg_core_tests variant_jobs_check)
set_tests_properties(core.variant_jobs PROPERTIES PASS_REGULAR_EXPRESSION "variant_jobs_check: OK" TIMEOUT 300)

# MG-1072 (refactor group F20-AC02): distinctness key, duplicate marks, distinct groups, variant difference, recipe diversity and the
# event report (written to the work folder below; no audio, no rating).
mg_test_program(mg_core_tests variant_distinct_check core_standalone/variant_distinct_check.cpp)
target_link_libraries(variant_distinct_check PRIVATE mg_core)
mg_apply_flags(variant_distinct_check)
add_test(NAME core.variant_distinct COMMAND mg_core_tests variant_distinct_check "${CMAKE_BINARY_DIR}/evidence/variant_distinct")
set_tests_properties(core.variant_distinct PROPERTIES PASS_REGULAR_EXPRESSION "variant_distinct_check: OK" TIMEOUT 300)
# MG-1458 (CAP-0137 AC-1): a near-identical pair of variants names what bound it (lock, plan field, range), 14 planted cases
# and one real job of stored variants; nothing stored.
mg_test_program(mg_core_tests variant_binding_check core_standalone/variant_binding_check.cpp)
target_link_libraries(variant_binding_check PRIVATE mg_core)
mg_apply_flags(variant_binding_check)
add_test(NAME core.variant.binding_constraint_named COMMAND mg_core_tests variant_binding_check)
set_tests_properties(core.variant.binding_constraint_named PROPERTIES PASS_REGULAR_EXPRESSION "variant_binding_check: OK" TIMEOUT 300)

# MG-458: run policy (permission statements, main refusal, milestones before the run, future-only changes, staging).
mg_test_program(mg_core_tests run_policy_check core_standalone/run_policy_check.cpp)
target_link_libraries(run_policy_check PRIVATE mg_core)
mg_apply_flags(run_policy_check)
add_test(NAME core.run_policy COMMAND mg_core_tests run_policy_check)
set_tests_properties(core.run_policy PROPERTIES PASS_REGULAR_EXPRESSION "run_policy_check: OK" TIMEOUT 300)

# MG-459: session controls (truthful state, start/pause/resume/cancel, save & close, reopen without dispatch, gate).
mg_test_program(mg_core_tests session_controls_check core_standalone/session_controls_check.cpp)
target_link_libraries(session_controls_check PRIVATE mg_core)
mg_apply_flags(session_controls_check)
add_test(NAME core.session_controls COMMAND mg_core_tests session_controls_check)
set_tests_properties(core.session_controls PROPERTIES PASS_REGULAR_EXPRESSION "session_controls_check: OK" TIMEOUT 300)

# MG-4749: the run send gate (go, wait, stop; the stored session status; late sends and tool turns ask first).
mg_test_program(mg_core_tests run_send_gate_check core_standalone/run_send_gate_check.cpp)
target_link_libraries(run_send_gate_check PRIVATE mg_core)
mg_apply_flags(run_send_gate_check)
add_test(NAME core.run_send_gate COMMAND mg_core_tests run_send_gate_check)
set_tests_properties(core.run_send_gate PROPERTIES PASS_REGULAR_EXPRESSION "run_send_gate_check: OK" TIMEOUT 300)
# MG-4387: typed text stays in the newest checkpoint when a run writes a record of its own.
mg_test_program(mg_core_tests mg4387_typed_text_check core_standalone/mg4387_typed_text_check.cpp)
target_link_libraries(mg4387_typed_text_check PRIVATE mg_core)
mg_apply_flags(mg4387_typed_text_check)
foreach(_tt "ac01_one_step;one_step" "ac01_damaged_text;damaged_text" "ac01_autonomous_result;autonomous_result"
            "ac01_resume;resume" "ac04_empty_newest;empty_newest"
            "ac01_page;page;${PROJECT_SOURCE_DIR}/docs/guides/ai-composer.md")
    list(POP_FRONT _tt _tt_name)
    list(GET _tt 0 _tt_mode)
    add_test(NAME backlog.mg_4387.${_tt_name} COMMAND mg_core_tests mg4387_typed_text_check ${_tt})
    set_tests_properties(backlog.mg_4387.${_tt_name} PROPERTIES
        PASS_REGULAR_EXPRESSION "mg4387_typed_text_check: OK ${_tt_mode}" TIMEOUT 300)
endforeach()

# MG-5220: the records of an AI session and of Save and close keep the drafts; a start mark hides nothing; an applied text is no draft.
mg_test_program(mg_core_tests mg5220_stage_drafts_check core_standalone/mg5220_stage_drafts_check.cpp)
target_link_libraries(mg5220_stage_drafts_check PRIVATE mg_core)
mg_apply_flags(mg5220_stage_drafts_check)
foreach(_sd "ac01_stage_keeps_resume_record;stage_resume_record" "ac03_newer_version;newer_version" "ac05_damaged_text;damaged_text"
            "ac05_applied;applied" "start_mark_hides_nothing;start_mark")
    list(GET _sd 0 _sd_name)
    list(GET _sd 1 _sd_mode)
    add_test(NAME backlog.mg_5220.${_sd_name} COMMAND mg_core_tests mg5220_stage_drafts_check ${_sd_mode})
    set_tests_properties(backlog.mg_5220.${_sd_name} PROPERTIES
        PASS_REGULAR_EXPRESSION "mg5220_stage_drafts_check: OK ${_sd_mode}" TIMEOUT 300)
endforeach()

# MG-460: next action (derived from the task DAG with the readiness oracle; waiting reasons; honest counts; read-only).
mg_test_program(mg_core_tests next_action_check core_standalone/next_action_check.cpp)
target_link_libraries(next_action_check PRIVATE mg_core)
mg_apply_flags(next_action_check)
add_test(NAME core.next_action COMMAND mg_core_tests next_action_check)
set_tests_properties(core.next_action PROPERTIES PASS_REGULAR_EXPRESSION "next_action_check: OK" TIMEOUT 300)

# MG-461: provider handoff (classification, structured context preview, consent and budget rechecked, nothing sent).
mg_test_program(mg_core_tests provider_handoff_check core_standalone/provider_handoff_check.cpp)
target_link_libraries(provider_handoff_check PRIVATE mg_core)
mg_apply_flags(provider_handoff_check)
add_test(NAME core.provider_handoff COMMAND mg_core_tests provider_handoff_check)
set_tests_properties(core.provider_handoff PROPERTIES PASS_REGULAR_EXPRESSION "provider_handoff_check: OK" TIMEOUT 300)

# MG-462..MG-466 (this branch): offline fallback, cost and token view, MGL compile guard, composer accessibility.
# MG-462: offline fallback choice (offer matrix, read-only listing, person-only choice, blocked unknown outcomes,
# candidates unchanged, nothing sent).
mg_test_program(mg_core_tests offline_fallback_check core_standalone/offline_fallback_check.cpp)
target_link_libraries(offline_fallback_check PRIVATE mg_core)
mg_apply_flags(offline_fallback_check)
add_test(NAME core.offline_fallback COMMAND mg_core_tests offline_fallback_check)
set_tests_properties(core.offline_fallback PROPERTIES PASS_REGULAR_EXPRESSION "offline_fallback_check: OK" TIMEOUT 300)

# MG-463: cost and token view (attempt rows and caps vs an independent oracle, unknown never zero, provider switch adds
# up, renewal periods, read-only).
mg_test_program(mg_core_tests cost_token_view_check core_standalone/cost_token_view_check.cpp)
target_link_libraries(cost_token_view_check PRIVATE mg_core)
mg_apply_flags(cost_token_view_check)
add_test(NAME core.cost_token_view COMMAND mg_core_tests cost_token_view_check)
set_tests_properties(core.cost_token_view PROPERTIES PASS_REGULAR_EXPRESSION "cost_token_view_check: OK" TIMEOUT 300)

# MG-464: MGL compile guard (decision table: a compile never replaces hand-edited music without a second Apply).
mg_test_program(mg_core_tests mgl_compile_guard_check core_standalone/mgl_compile_guard_check.cpp)
target_link_libraries(mgl_compile_guard_check PRIVATE mg_core)
mg_apply_flags(mgl_compile_guard_check)
add_test(NAME core.mgl_compile_guard COMMAND mg_core_tests mgl_compile_guard_check)
set_tests_properties(core.mgl_compile_guard PROPERTIES PASS_REGULAR_EXPRESSION "mgl_compile_guard_check: OK" TIMEOUT 300)

# MG-465: composer accessibility catalogue (tabs and prompt/approval/progress/error controls).
mg_test_program(mg_core_tests composer_access_check core_standalone/composer_access_check.cpp)
target_link_libraries(composer_access_check PRIVATE mg_core)
mg_apply_flags(composer_access_check)
add_test(NAME core.composer_access COMMAND mg_core_tests composer_access_check)
set_tests_properties(core.composer_access PROPERTIES PASS_REGULAR_EXPRESSION "composer_access_check: OK" TIMEOUT 300)
# MG-465: the GUI test builds and activates a studio window and moves keyboard focus.
if(TARGET test_composer_accessibility)
    set_tests_properties(test_composer_accessibility PROPERTIES TIMEOUT 300)
endif()

# MG-466: composer journey gate (studio window over a real song workspace; full draft, review, provider switch, region
# revision, close/reopen, export; mocks only, nothing sent).
if(TARGET test_composer_journey)
    set_tests_properties(test_composer_journey PROPERTIES TIMEOUT 600)
endif()
