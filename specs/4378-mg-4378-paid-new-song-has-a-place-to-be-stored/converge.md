# Converge: MG-4378

**Out of date (2026-12-31).** This table was written on the old branch; its line numbers don't hold on today's main. A new one is made by another
reader after the merge. What changed when the branch was taken over: spec.md, "Session 2026-12-31".

From reading, 2026-12-23. The code, the tests and each planted fault passed the compiler's syntax check only. Nothing is built or run, so every
task and checklist box is open and no row below counts as passed.

| Item | Code | Test |
|---|---|---|
| FR-001, SC-001 | src/workspace/workbench_bridge.cpp:81, 109 | tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp:64; tests/gui/test_ai_answer_in_ai_song.cpp:280, 335, 374, 440 |
| FR-002 | src/workspace/service.cpp:699, 160 | tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp:85, 123, 151 |
| FR-003, SC-005 | src/workspace/chart_project.cpp:268 | tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp:123; core.chart_project |
| FR-004, SC-003 | src/workspace/service.cpp:1013 | tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp:77; tests/gui/test_ai_answer_in_ai_song.cpp:328 |
| FR-005 | src/gui/composer_session.cpp:1126, 1254; src/orchestration/contextual_actions.cpp:730; src/orchestration/variants/variant_jobs.cpp:690; src/gui/context_action_dialog.cpp:471; src/gui/variant_generation_panel.cpp:704 | tests/gui/test_ai_answer_in_ai_song.cpp:280, 335, 374, 440; tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp:163, 233 |
| FR-006, SC-002 | src/orchestration/candidates/candidate_store.cpp:273; src/orchestration/contextual_actions.cpp:835; src/orchestration/variants/variant_jobs.cpp:641, 695 | tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp:203, 233 |
| FR-007, SC-004 | src/cli/studio/studio_song.cpp:560, 426 | tests/cli/studio/song/song_cli_check.cpp:248 |
| FR-008 | src/cli/studio/studio_song.cpp:432 | tests/cli/studio/song/song_cli_check.cpp:240 |
| FR-009 | src/cli/studio/studio_song.cpp:982 | tests/cli/studio/song/song_cli_check.cpp:284 |
| FR-010 | src/orchestration/contextual_actions.cpp:846 (one call; nothing in this change sends) | tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp:208, 253 |
| FR-011 | docs/guides/ai-composer.md:202; docs/cli/README.md:3682 | reading |
| FR-012 | src/gui/mgl_editor.cpp:586; src/workspace/plan_bridge.cpp:149; src/workspace/chart_project.cpp:309 | tests/gui/test_ai_answer_in_ai_song.cpp:476; tests/core_standalone/mg4378_proposal_in_ai_song_check.cpp:289 |
| Decision: the session's step carries the run ID, provided one run never spans two stored sessions | src/gui/composer_session.cpp: `newRunId` at each start, the same ID and stored session at Resume | by reading; no test of its own |

## Open

- The build, the tests and each planted fault once.
- FR-012 changes a rule of MG-3573: specs/3573-mg-3573-chart-project/amendments/001.md, to be named in the ledger.
