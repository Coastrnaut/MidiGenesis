# Outside converge: MG-4263

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome gaps (1)

The author's converge tables stay in tasks.md (Phases 10, 11 and 13). No task box in tasks.md is ticked, although every
registered MG-4263 test passed in gate 2; the outside reading below is against the code and the gate result only.

Entry points:
- C `midigenesis_ws studio branch merge --from D [--track N | --bars A-B] [--preview|--apply]`: src/cli/studio/studio_branch.cpp:585-588
  -> :277 `cmdBranchMerge` -> :269 `runMergeAction` -> src/workspace/merge_action.cpp:159 (scope refusal :201-207, nothing_taken
  :266-271, report `rest`/`decided_earlier`/`earlier_partial`/`unclear` :21-92) -> src/workspace/selective_merge.cpp:1937
  `stageMerge` (locks :738-754, :908; settled items :973) -> commit (partial record: src/workspace/merge_record.cpp).
  Also `ws merge` src/cli_ws/ws_cli.cpp:2624; proposals src/cli/studio/studio_proposals.cpp:217.
- W studio merge window: src/gui/merge_dialog.cpp:116 -> src/gui/document.cpp:1176-1181 `stageMerge` / :1190-1202 `commitMerge`;
  window text of what stays in the draft merge_dialog.cpp:155-205.
- M MCP: src/mcp/tools/song_workspace_tools.cpp:384 and src/mcp/studio/studio_toolsafety_propose.cpp:470 -> `runMergeAction`.
- P promotion with a scope: merge_action.cpp:296 and document.cpp:1315 -> `commitPromotion` (src/workspace/candidate_promotion.cpp).
- K cleanup: `studio storage cleanup` src/cli/studio/studio_storage.cpp:163 (left-over text :43); window
  src/gui/storage_dialog.cpp:178-183, :265 -> src/workspace/storage_budget.cpp:217 `leftOverOf` (:142), reasons
  rest_not_merged / rest_unknown (include/midigenesis/workspace/storage_budget.h:102-103), refusal `ws.cleanup.left_over` :434.

All tests named below are tier_gate and Passed in gate 2: backlog.mg4263.ac01, ac02, ac04, ac05, ac06, ac07 (C, through
midigenesis_ws), backlog.mg4263.ac01_window, ac05_window, ac07_window (test_studio_merge), ac06_window (test_studio_storage),
core.mg4263.merge_rest (26 checks), core.mg4263.merge_property (TIMEOUT 60), core.workspace_storage_budget_standalone,
core.workspace_plan_bridge_standalone, test_studio_merge.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | C, W, M -> stageMerge whole-song comparison; partial record merge_record.cpp | backlog.mg4263.ac01, ac02; core.workspace_storage_budget_standalone (checkPartialMergeKeepsDraft); Passed | n/a | no |
| FR-002 | C, W -> stageMerge taken-parts base, merge_record.cpp | core.mg4263.merge_rest (checkTakenStaysTaken, checkRestBack, checkMixedChain, checkSetBackThroughTheDraft, checkTrackWithTwoNumbers); ac01; Passed | n/a | no |
| FR-003 | C -> stageMerge; nothing to merge | core.mg4263.merge_rest (checkFinishedIsFinished, checkDecidedOnlyLeft); backlog.mg4263.ac07; Passed | refusal code `ws.merge.nothing`; code checked (ac01 merge_rest.cmake:284-285, ac07), not the sentence | no |
| FR-004 | C -> merge_action.cpp:21-71 (`left_out` outside_scope, `rest`); W merge_dialog.cpp:155-205 | backlog.mg4263.ac01, ac02 (reads `rest`), ac01_window; Passed | window status text; checked in ac01_window | no |
| FR-005 | C -> merge_action.cpp:201-207 before staging | backlog.mg4263.ac04; Passed | "track N is in neither song; nothing was written", "bars A-B ..."; code `ws.merge.scope` and exit 2 checked (merge_rest.cmake:353-354) | no |
| FR-014 | C -> merge_action.cpp:266-271 | backlog.mg4263.ac04 (`--bars 3-3`); Passed | "the merge takes nothing from '...'; left out: ..."; yes | no |
| FR-006 | C, W, P -> merge_conflicts.cpp, merge_record.cpp; decided_earlier merge_action.cpp:81 | core.mg4263.merge_rest (checkDecidedStays, checkEveryAnswerStays, checkRemovedKept, checkPromotionRemembers); ac06; Passed | `decided_earlier`; yes | no |
| FR-007 | C -> stageMerge older-partial, merge_action.cpp:83-92 | core.mg4263.merge_rest (checkRestBack, checkChangedSinceIsAsked, checkUnclearIsAsked); backlog.mg4263.ac05; Passed | `earlier_partial`, `unclear`; yes | no |
| FR-008 | W -> merge_dialog.cpp:162 | backlog.mg4263.ac05_window (leftBehindCanBeLeftAgain); core.mg4263.merge_rest (checkLeftAgainIsDecided); Passed | window rows; yes | no |
| FR-009 | C history/branch list; K cleanup; one-parent record | backlog.mg4263.ac06, ac06_window; Passed | n/a | no |
| FR-010 | C, W -> selective_merge.cpp:738-754, :908 (`locked`) | core.mg4263.merge_rest (checkLockedRest, checkLockedInWholeMerge); Passed | reason `locked`; yes | no |
| FR-011 | no new store format (plain metadata, one parent) | core.mg4263.merge_rest (checkPlainRecord); Passed. No run of an older program | n/a | no |
| FR-012 | export / plan_bridge (memory left out, plan stays attached) | core.workspace_plan_bridge_standalone; core.mg4263.merge_rest (checkDecidedStays); ac06 (exported .mgproj); Passed | n/a | no |
| FR-013 | K -> storage_budget.cpp:142, :217-219, reasons :89, `ws.cleanup.left_over` :434; window storage_dialog.cpp:178-265 | core.workspace_storage_budget_standalone (checkPartialMergeKeepsDraft, checkUndoneMergeKeepsDraft, checkOlderDraftKept, checkRestCleared, checkRemovalNeedsItsOwnYes, checkUnreadableKept); backlog.mg4263.ac06_window; Passed | rest_not_merged / rest_unknown, the loss text; yes | no |
| FR-015 | C -> stageMerge (D18, D19); the parts left to MG-4371 are named in the spec | core.mg4263.merge_rest (checkMainIntoDraftKeepsRest, checkLaterBranchNotAsked, checkUndoneMergeBringsAll, checkSecondMergeUndone); backlog.mg4263.ac07, ac07_window; Passed | n/a | no |
| FR-016 | C -> merge_record.cpp (worked out from versions and scope) | core.mg4263.merge_rest (checkMergeWithoutRecord); Passed | `unclear`; yes | no |
| SC-001 | C (`--track`, `--bars`), W | ac01, ac01_window; Passed | n/a | no |
| SC-002 | C | checkMixedChain, checkOldChain; Passed | n/a | no |
| SC-003 | C | ac01, ac02; Passed | n/a | no |
| SC-004 | C | checkDecidedStays, checkEveryAnswerStays; Passed | n/a | no |
| SC-005 | C | checkRestBack, ac05; Passed | n/a | no |
| SC-006 | as FR-009 | ac06, ac06_window; Passed | n/a | no |
| SC-007 | planted faults: C:/GIT/MidiGenesis-tmp/spec-handover/mg4263-plants.patch and mg4263-plants.sh exist, but no plants.tsv or plant log of a run was found (T044, T047, T060, T067 open) | none recorded | n/a | yes: planted runs not shown |
| SC-008 | as FR-013 | core.workspace_storage_budget_standalone; Passed | n/a | no |
| SC-009 | core -> merge_rest_property_check.cpp | core.mg4263.merge_property (TIMEOUT 60); Passed | n/a | no |
| SC-010 | as FR-011 (proxy: format unchanged) | checkPlainRecord; Passed | n/a | no |

## Gaps

1. SC-007: the 29 planted faults have a patch and a run script but no recorded run (open tasks T060 and T067 already
   cover this work, so no new Convergence phase was appended).

Notes, not counted: no task box is ticked in tasks.md (T001..T067 all `[ ]`); T048 (time of the cleanup list) is open;
SC-010 is shown by the unchanged store format, not by a run of the older program.
