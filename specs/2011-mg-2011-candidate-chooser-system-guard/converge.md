# Outside converge: MG-2011

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome converged (0 gaps)

The guard refuseRejectedCandidate (src/workspace/storage_budget.cpp:377-383, `ws.promote.rejected`, "version <id> was
rejected; reinstate it before promoting it") sits in the two core promotion steps that every caller uses:
- stage: ws::stagePromotion (src/workspace/candidate_promotion.cpp:69);
- accept: commitPromotion re-reads the disposition (candidate_promotion.cpp:91) and WorkspaceService::prepare checks every
  promote merge parent in the same save (src/workspace/service.cpp:684).
Entry points reaching them: studio window Edit > Promote candidate (src/gui/mainwindow.cpp:1111 -> :3347 ->
StudioDocument::stagePromotion src/gui/document.cpp:1289-1294 -> acceptPromotion :1310-1315); CLI `studio branch merge`
promote and `studio proposals accept` (src/cli/studio/studio_branch.cpp:323 -> src/workspace/merge_action.cpp:164, :296;
src/cli/studio/studio_proposals.cpp:194); selective acceptance (src/orchestration/selective_acceptance.cpp:153); the
proposals check (src/workspace/stale_parts.cpp:72). Keep-as-alternative (WorkspaceService::promoteCandidate) is left
unguarded on purpose (MG-509 contract, tasks T004), not a promotion into a branch.
Gate tests (join-r1-product.log, tier_gate, Passed): backlog.cap_0436.ac01_refuse_promotion_disabled_rejected_o
(tests/core_standalone/rejected_promotion_check.cpp); unchanged: core.candidate_rejection_standalone,
core.candidate_branch_promotion_standalone, core.workspace_candidate_promotion_standalone.

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 stage and accept refuse a rejected candidate | all chains above | backlog.cap_0436.ac01_...; tier_gate; Passed | "version <id> was rejected; reinstate it before promoting it" | code checked (rejected_promotion_check.cpp:75) and the word "reinstate" in the message (:76) |
| FR-002 accept reads the disposition in the same save | service.cpp:684 in prepare | backlog.cap_0436.ac01_... (rejection saved after staging is still refused); Passed; the guard plants turned it red (tasks T008) | n/a | no |
| FR-003 a refusal stores nothing | same | backlog.cap_0436.ac01_... (main token, records unchanged); Passed | n/a | no |
| FR-004 independent of the caller | the guard is in core, below every caller | backlog.cap_0436.ac01_... (core route); Passed | n/a | no |
| FR-005 reinstated / never-rejected promote as today | same | backlog.cap_0436.ac01_...; core.workspace_candidate_promotion_standalone; Passed | n/a | no |
| SC-001 2 of 2 steps refuse, 0 records, main token identical | same | backlog.cap_0436.ac01_...; Passed | n/a | no |
| SC-002 reinstated promotes first try | same | backlog.cap_0436.ac01_...; Passed | n/a | no |
| SC-003 existing promotion tests unchanged | n/a | core.candidate_rejection_standalone, core.candidate_branch_promotion_standalone, core.workspace_candidate_promotion_standalone; Passed | n/a | no |

Note: T009 (disable Promote/Keep in the window's candidate browser) is a proposed split for the window slot, outside this
spec's FRs; the window already gets the refusal message from the core guard.
