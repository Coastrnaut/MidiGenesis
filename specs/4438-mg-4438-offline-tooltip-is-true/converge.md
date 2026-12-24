# Outside converge: MG-4438
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged
This replaces the author's earlier converge.md; that one stays in Git history.

Read only, no build or run. Entry points: the studio window's Models panel (ModelManager, src/gui/panels.cpp:562-574: the list `networkMode` and its
tooltips) and the AI settings page "What is sent and to whom" (src/gui/ai_settings_page.cpp:445 → mg::ai::describeWhatIsSent,
src/ai/consent/privacy_summary.cpp:36-48; retention texts src/ai/consent/privacy.cpp:469, :519-521). All tests named below are tier_gate and Passed in gate 2.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | panels.cpp:567-574 (setItemData ToolTipRole for Offline and Local only) | yes | test_unchosen_network_mode (case tooltipsNameTheBatchThatGoesOn, tests/gui/test_unchosen_network_mode.cpp:303-319; opens MainWindow) | Passed | "The studio sends nothing, and work that is already running in it is stopped. ... A song batch that was started from the command line goes on sending to Anthropic; to stop it, run factory stop with its run folder." | same case, exact QCOMPARE of both texts | - |
| FR-002 | as FR-001 (no entry text says it) | yes | test_unchosen_network_mode | Passed | - | loop over every entry, no "nothing leaves" (:317-319) | - |
| FR-003 | only texts changed in panels.cpp:566-574, privacy_summary.cpp:41-46, privacy.cpp:469, :520-521; mode logic setNetworkMode untouched (:577-579) | yes | test_unchosen_network_mode (other cases: pick, store, notes), backlog.mg_4318.* (25 cases) | Passed | - | - | - |
| FR-004 | same sentence `goesOn` in both tooltips (panels.cpp:567-568), as docs/guides/ai-composer.md and privacy-security.md (MG-4331) | yes | test_unchosen_network_mode | Passed | as FR-001 | as FR-001 | - |
| FR-005 | tests use an in-memory credential store and the offscreen window | n/a (process: test design) | - | - | - | - | - |
| FR-006 | describeWhatIsSent without a provider (privacy_summary.cpp:41-46); Offline retention texts (privacy.cpp:469, :520-521) | yes | backlog.mg_4318.receiver_follows_the_provider (tests/gui/test_mg4318_settings_keep_newer.cpp:936-947), backlog.r8_082.ac01 (tests/privacy_provider_r7.cmake:9, mg2355_retention_role_check) | Passed | "Nothing is sent to an AI provider: none is chosen."; "This page does not cover Claude Code or a song batch that was started from the command line; both send to Anthropic." | receiver_follows_the_provider (:940-944, also "nothing leaves this computer" absent) | - |
| SC-001 | as FR-001 | yes | test_unchosen_network_mode | Passed | - | - | - |
| SC-002 | as FR-002 | yes | test_unchosen_network_mode | Passed | - | - | - |
| SC-003 | as FR-003 | yes | as FR-003 | Passed | - | - | - |
| SC-004 | as FR-006 | yes | backlog.mg_4318.receiver_follows_the_provider | Passed | - | - | - |
| SC-005 | as FR-005 | n/a (process: test design) | - | - | - | - | - |

## Gaps
None. Notes: every task box (T001..T009) is open although the texts and tests exist and passed; the test provider (Mock) keeps
"Test provider: nothing leaves this computer." (privacy.cpp:516-517), which the spec's Assumptions keep on purpose.
