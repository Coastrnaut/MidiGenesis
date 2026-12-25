# Studio 2.0 agent contribution visualization - findings, handoffs, conflicts, result summaries and stage history
# (MG-472..MG-476). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset
# including core-only; the Qt panel tests live in tests/gui.

# MG-472: agent findings view - critic findings records (validated, idempotent, refusals), findings from critic,
# rationale and critique round records with recorded severity only, order, navigation targets (ticks, sections, present
# and missing notes), registry caveats, stated-finding label, damaged records as notes, read-only, 64x64 timing smoke.
mg_test_program(mg_core_tests agent_findings_check core_standalone/agent_findings_check.cpp)
target_link_libraries(agent_findings_check PRIVATE mg_core)
mg_apply_flags(agent_findings_check)
add_test(NAME core.agent_findings COMMAND mg_core_tests agent_findings_check)
set_tests_properties(core.agent_findings PROPERTIES PASS_REGULAR_EXPRESSION "agent_findings_check: OK" TIMEOUT 300)

# MG-473: agent handoff view - inputs (base version, sequence, head status), hand-off history, outputs with decisions and
# result versions, task.result outcomes, stored edges and traces against the plan oracle, stale labels and "behind the
# branch", summaries only under the MG-455 heading, damaged records as notes, reopen equal, 64-task timing smoke.
mg_test_program(mg_core_tests agent_handoff_check core_standalone/agent_handoff_check.cpp)
target_link_libraries(agent_handoff_check PRIVATE mg_core)
mg_apply_flags(agent_handoff_check)
add_test(NAME core.agent_handoff COMMAND mg_core_tests agent_handoff_check)
set_tests_properties(core.agent_handoff PROPERTIES PASS_REGULAR_EXPRESSION "agent_handoff_check: OK" TIMEOUT 300)

# MG-474: task conflict view - scope overlap oracle over the stored graph, one proposal conflict with its exact overlap,
# exactly compare/rebase/reject (no merge), compare stores nothing, rebase unchanged/rebased/conflict through MG-365,
# person-only reject through the mode decision, read-only refusals, damaged records as notes, timing smoke.
mg_test_program(mg_core_tests task_conflicts_check core_standalone/task_conflicts_check.cpp)
target_link_libraries(task_conflicts_check PRIVATE mg_core)
mg_apply_flags(task_conflicts_check)
add_test(NAME core.task_conflicts COMMAND mg_core_tests task_conflicts_check)
set_tests_properties(core.task_conflicts PROPERTIES PASS_REGULAR_EXPRESSION "task_conflicts_check: OK" TIMEOUT 300)

# MG-475: agent result summaries - accepted, rejected, withdrawn (superseded, conflict, stale, task cancelled) and
# waiting outputs with reasons copied from records, quarantined results, counts, grouping, artifacts load and verify,
# record counts unchanged, summaries only under the MG-455 heading, reopen identical, timing smoke.
mg_test_program(mg_core_tests result_summaries_check core_standalone/result_summaries_check.cpp)
target_link_libraries(result_summaries_check PRIVATE mg_core)
mg_apply_flags(result_summaries_check)
add_test(NAME core.result_summaries COMMAND mg_core_tests result_summaries_check)
set_tests_properties(core.result_summaries PROPERTIES PASS_REGULAR_EXPRESSION "result_summaries_check: OK" TIMEOUT 300)

# MG-2527: the result summary keeps the person's bar comment markers and the earlier decisions on a take
# (specs/2527-mg-2527-extends-mg-475-agent-result-summaries); each _planted test runs the same assertions against the
# MG-475 behaviour and passes only when they fail.
mg_test_program(mg_core_tests result_summary_context_check core_standalone/result_summary_context_check.cpp)
target_link_libraries(result_summary_context_check PRIVATE mg_core)
mg_apply_flags(result_summary_context_check)
add_test(NAME backlog.r8_254.ac01 COMMAND mg_core_tests result_summary_context_check bars)
set_tests_properties(backlog.r8_254.ac01 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "result_summary_context_check: OK bars \\(note verbatim, 6 bars listed, cleared and missing show nothing\\)")
add_test(NAME backlog.r8_254.ac01_planted COMMAND mg_core_tests result_summary_context_check bars-planted)
set_tests_properties(backlog.r8_254.ac01_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "result_summary_context_check: OK planted \\(bars-planted caught\\)")
add_test(NAME backlog.r8_254.ac02 COMMAND mg_core_tests result_summary_context_check decisions)
set_tests_properties(backlog.r8_254.ac02 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "result_summary_context_check: OK decisions \\(1 earlier decision, successor names its rejected original, outcomes unchanged\\)")
add_test(NAME backlog.r8_254.ac02_planted COMMAND mg_core_tests result_summary_context_check decisions-planted)
set_tests_properties(backlog.r8_254.ac02_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "result_summary_context_check: OK planted \\(decisions-planted caught\\)")

# MG-2372: deliberate bass rubs and syncopated kicks in the MG-208 bass specialist
# (specs/2372-mg-2372-extends-mg-208-bass-specialist); each _planted test runs the same oracle against MG-208 behaviour
# (the new options dropped) and passes only when it fails.
mg_test_program(mg_core_tests bass_rub_syncopation_check core_standalone/bass_rub_syncopation_check.cpp)
target_link_libraries(bass_rub_syncopation_check PRIVATE mg_core)
mg_apply_flags(bass_rub_syncopation_check)
add_test(NAME backlog.r8_099.ac01 COMMAND mg_core_tests bass_rub_syncopation_check rub)
set_tests_properties(backlog.r8_099.ac01 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "bass_rub_syncopation_check: OK rub \\(reported as deliberate, kept by every proposal and after approval, 3 refusals\\)")
add_test(NAME backlog.r8_099.ac01_planted COMMAND mg_core_tests bass_rub_syncopation_check rub-planted)
set_tests_properties(backlog.r8_099.ac01_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "bass_rub_syncopation_check: OK planted \\(rub-planted caught\\)")
add_test(NAME backlog.r8_099.ac02 COMMAND mg_core_tests bass_rub_syncopation_check syncopation)
set_tests_properties(backlog.r8_099.ac02 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "bass_rub_syncopation_check: OK syncopation \\(3 off-beat kicks, 1 met, every score recomputed\\)")
add_test(NAME backlog.r8_099.ac02_planted COMMAND mg_core_tests bass_rub_syncopation_check syncopation-planted)
set_tests_properties(backlog.r8_099.ac02_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "bass_rub_syncopation_check: OK planted \\(syncopation-planted caught\\)")

# MG-2377: the MG-215 genre (style) ranking follows an approved style change (test addition,
# specs/2377-mg-2377-extends-mg-215-genre-specialist); the _planted test shows the pre-change ranking and passes only
# when the oracle fails.
mg_test_program(mg_core_tests genre_ranking_change_check core_standalone/genre_ranking_change_check.cpp)
target_link_libraries(genre_ranking_change_check PRIVATE mg_core)
mg_apply_flags(genre_ranking_change_check)
add_test(NAME backlog.r8_104.ac01 COMMAND mg_core_tests genre_ranking_change_check ranking)
set_tests_properties(backlog.r8_104.ac01 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "genre_ranking_change_check: OK ranking \\(promised score met, order and top five hold, order changes explained, profile request leaves ranking\\)")
add_test(NAME backlog.r8_104.ac01_planted COMMAND mg_core_tests genre_ranking_change_check ranking-planted)
set_tests_properties(backlog.r8_104.ac01_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "genre_ranking_change_check: OK planted \\(ranking-planted caught\\)")

# MG-476: stage history - entries equal the stored session events and branch checkpoints in order, stage rows from
# recorded stage changes only (completed, skipped, current, not reached), no completion from task states, malformed
# records as notes, reopen byte-identical, read-only, 1000-entry timing smoke.
mg_test_program(mg_core_tests stage_history_check core_standalone/stage_history_check.cpp)
target_link_libraries(stage_history_check PRIVATE mg_core)
mg_apply_flags(stage_history_check)
add_test(NAME core.stage_history COMMAND mg_core_tests stage_history_check)
set_tests_properties(core.stage_history PROPERTIES PASS_REGULAR_EXPRESSION "stage_history_check: OK" TIMEOUT 300)

# MG-2526: findings navigation linked to an immutable revision (specs/2526-mg-2526-extends-mg-472-agent-findings-view).
mg_test_program(mg_core_tests findings_revision_link_check core_standalone/findings_revision_link_check.cpp)
target_link_libraries(findings_revision_link_check PRIVATE mg_core)
mg_apply_flags(findings_revision_link_check)
add_test(NAME backlog.mg_2526.ac01_revision_link COMMAND mg_core_tests findings_revision_link_check link)
set_tests_properties(backlog.mg_2526.ac01_revision_link PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "findings_revision_link_check: OK link \\(2 findings re-resolved equal at the view revision, head shows the note missing, stale set then cleared\\)")
add_test(NAME backlog.mg_2526.ac01_planted COMMAND mg_core_tests findings_revision_link_check planted)
set_tests_properties(backlog.mg_2526.ac01_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "findings_revision_link_check: OK planted \\(head resolver caught\\)")

# MG-2990: a finding's recorded anchor and its fix status at the branch head (library part; the screen is a studio split).
mg_test_program(mg_core_tests findings_fix_status_check core_standalone/findings_fix_status_check.cpp)
target_link_libraries(findings_fix_status_check PRIVATE mg_core)
mg_apply_flags(findings_fix_status_check)
add_test(NAME backlog.mg_2990.ac01_anchor_fix_removed COMMAND mg_core_tests findings_fix_status_check fixed)
set_tests_properties(backlog.mg_2990.ac01_anchor_fix_removed PROPERTIES PASS_REGULAR_EXPRESSION "findings_fix_status_check: OK fixed" TIMEOUT 300)
add_test(NAME backlog.mg_2990.ac01_planted COMMAND mg_core_tests findings_fix_status_check planted)
set_tests_properties(backlog.mg_2990.ac01_planted PROPERTIES PASS_REGULAR_EXPRESSION "findings_fix_status_check: OK planted" TIMEOUT 300)
