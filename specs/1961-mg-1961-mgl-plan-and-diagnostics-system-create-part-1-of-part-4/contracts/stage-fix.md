# Contract: SongSessionPlanner::stageRefusedFix

`Result<StagedPlanFix> stageRefusedFix(std::string_view attemptId)`

1. Read-only workspace → `ws.service.read_only`. Unknown attempt → `orch.llmplan.unknown`. Status not refused →
   `orch.llmplan.not_refused`. No kept text → `orch.llmplan.no_fix`.
2. `checkPlan(text)` diagnostics, `attachFixes`; first error with a non-empty `fixes` → its first fix; none →
   `orch.llmplan.no_fix`.
3. `applyFix(text, fix)`; failure → `orch.llmplan.no_fix`; result over 64 KiB → `orch.llmplan.repair_text`.
4. One transaction: Draft blob of the staged text, event `plan.llm.fix_staged`. Errors leave nothing stored.
5. Never sends, never commits a revision, never changes the attempt's status.
