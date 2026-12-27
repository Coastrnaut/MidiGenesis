# Outside converge: MG-2725

date 2026-12-24
commit fc642405e1
batch batch-00
outcome gaps (3)

DC = src/orchestration/durable_critique.cpp; PB = src/workspace/provider_budget.cpp; CLI = src/cli/studio/studio_provider.cpp;
CA = tests/core_standalone/cancel_aftermath_check.cpp (backlog.r8_452.ac01..ac03, tests/privacy_provider.cmake);
BV = tests/cli/studio/budget_verify/budget_verify_check.cpp (cli.r8_452_budget_verify, tests/cli/studio/provider/provider.cmake:75-76).
Critique path: MCP `song.compose_draft` (src/mcp/tools/song_workspace_tools.cpp:472) -> composeDraft (:268) ->
runFullSongWorkflow (:312) -> src/orchestration/full_song_workflow.cpp:956 DurableCritiqueLoop::run (DC:440) -> record (DC:584-586).
Verify path: `studio budget verify` (CLI:1381 row) -> cmdBudgetVerify (CLI:1024) -> verifyUncertain (CLI:1033 -> PB:612).
Mute path: studio mixer mute (src/gui/track_mixer.cpp:118) -> applyScore (:107) -> StudioDocument::apply -> DocumentBridge edit.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 revision count | critique path -> DC:584 | backlog.r8_452.ac01; tier_gate; Passed | `revision_count` (DC:299); checked | no |
| FR-002 note diff (<=64, cut flag) | critique path -> DC:585 roundNoteDiff | backlog.r8_452.ac01; tier_gate; Passed; the cut path (>64 changes) is never exercised (checker formula CA:96 only) | none | yes (cut path untested) |
| FR-003 rendered change / render failure | critique path -> DC:586 roundRenderedChange (DC:211-220) | backlog.r8_452.ac01; tier_gate; Passed (T018 failure branch) | `orch.critique.render` (DC:220); checked | no |
| FR-004 optional fields, old route | DC:299, :375-400 optional read/write | backlog.r8_452.ac01; Passed; core.durable_critique_standalone; tier_gate; Passed | none | no |
| FR-005 cancel during a round | the only cancel check is before a round (src/orchestration/critique_iteration.cpp:430-431); DC:514-586 writes the record after the round with no second check; the product caller full_song_workflow.cpp:956 passes no cancel flag at all | backlog.r8_452.ac01; Passed (cancel before round 1 CA:160-165, between rounds CA:169-178 only) | "cancelled before round N" (critique_iteration.cpp:431) | yes (mid-round cancel writes the stopped round; product loop not cancellable) |
| FR-006 verify reads only, sends nothing | verify path | backlog.r8_452.ac02; Passed; cli.r8_452_budget_verify; tier_gate; Passed (BV:99 `sent` 0) | row help "(sends nothing)" (CLI:1381); `sent` checked | no |
| FR-007 completed only with linked receipt | verify path -> PB verifyUncertain | backlog.r8_452.ac02; tier_gate; Passed | none | no |
| FR-008 not sent only at intent | verify path -> PB verifyUncertain | backlog.r8_452.ac02; tier_gate; Passed | none | no |
| FR-009 the rest held for the person | verify path; held list in the CLI result | backlog.r8_452.ac02; Passed; cli.r8_452_budget_verify; Passed (BV:100-102) | held reason "no stored proof"; checked (BV:102) | no |
| FR-010 one txn, one event, idempotent | PB verifyUncertain | backlog.r8_452.ac02; tier_gate; Passed (second run 0 events) | `budget.attempt_reconciled` | no |
| FR-011 explicit verify command + studio window trigger | CLI command reached (verify path); studio window trigger: no caller of verifyUncertain in src/gui | cli.r8_452_budget_verify; tier_gate; Passed (CLI only) | none for the window | yes (studio-window trigger, the GUI split, not built) |
| FR-012 mute commits < 100 ms during a send | mute path; CA drives DocumentBridge::edit with exporter::setTrackMute | backlog.r8_452.ac03; tier_gate; Passed | status "Mute track (one undo step)." (track_mixer.cpp:111); not checked here | no |
| FR-013 mute never cancels/resends; result a candidate | as FR-012 | backlog.r8_452.ac03; tier_gate; Passed (CA:416 sends 1, cancels 0) | none | no |
| FR-014 MG-832/MG-374 tests unchanged; scripted only | n/a (regression/test hygiene) | core.durable_critique_standalone, core.r6_cancel_is_per_request, core.r6_role_late_answer_kept; tier_gate; Passed | none | no |
| FR-015 planted cases fail | n/a (test only), planted cases in CA ac01..ac03 | backlog.r8_452.ac01..ac03; tier_gate; Passed | none | no |
| SC-001 3-round loop fields | CA ac01 | backlog.r8_452.ac01; Passed | none | no |
| SC-002 MG-374-era loop resumes | CA ac01 stripped record | backlog.r8_452.ac01; Passed | none | no |
| SC-003 verify reconciles/holds, 0 sends | CA ac02 | backlog.r8_452.ac02; Passed | none | no |
| SC-004 second verify 0 events | CA ac02 | backlog.r8_452.ac02; Passed | none | no |
| SC-005 50 of 50 mutes < 100 ms | CA ac03 | backlog.r8_452.ac03; Passed | none | no |
| SC-006 MG-832/MG-374 tests pass | as FR-014 | Passed | none | no |

## Gaps

- FR-005 (lost work / wrong record): a Cancel during a round still writes that round's record; the product critique
  loop (MCP song.compose_draft -> full-song workflow) passes no cancel flag. T019.
- FR-011: the studio-window verify trigger (GUI split) is not built. T020.
- FR-002: the >64-change cut path has no test case. T021.
- Record note: T016 is still open and the plan Results say "pending run"; the tests pass in the gate.
