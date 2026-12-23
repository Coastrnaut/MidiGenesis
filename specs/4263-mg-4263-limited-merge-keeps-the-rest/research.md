# Research: MG-4263 (2026-12-23, read at 2545c2dbc6)

## The fault

- `commitMerge` (src/workspace/selective_merge.cpp:1071-1093) always calls `person.merge(..., {staged.incomingRevision}, ...)`:
  the draft becomes a merge parent whatever the scope.
- `stageMerge` (:1046) refuses when the draft is an ancestor of the target (`ws.merge.nothing`), and uses the nearest
  common ancestor (:1047) as base: after a limited merge that is the draft itself, so the rest is equal in base and draft.
- The scope is applied in `mergeEnvelopes`; notes outside a track or bar scope are skipped without a name (research
  false-success.md point 1: `:634, :665` at the read revision); MG-4159 names chords, sections, constraints and settings
  outside the scope, not notes.

## Precedent

- MG-508 partial acceptance: `DocumentBridge::acceptPartial` (src/workspace/document_bridge.cpp:229-246) commits one parent,
  kind Approval, scope `partial <candidate> <selection>`.
- MG-3559: `rememberCandidate` (src/orchestration/selective_acceptance.cpp:64-77) records the candidate in merge.numbers so
  a later merge knows its items (`takenInPart`, selective_merge.cpp:999-1024). Decision: reuse both; no new format.

## Callers (each gets the rule through commitMerge / stageMerge)

| Caller | Where | Change |
|---|---|---|
| runMergeAction | src/workspace/merge_action.cpp:152 stage, :236 commit | rule via commitMerge; reply fields |
| CLI studio branch merge | src/cli/studio/studio_branch.cpp:268 | through runMergeAction |
| ws CLI merge | src/cli_ws/ws_cli.cpp:2285 | through runMergeAction |
| proposals | src/cli/studio/studio_proposals.cpp:217 | through runMergeAction |
| MCP song workspace tools | src/mcp/tools/song_workspace_tools.cpp:312 | through runMergeAction |
| MCP tool-safety proposals | src/mcp/studio/studio_toolsafety_propose.cpp:470 | through runMergeAction |
| merge window | src/gui/merge_dialog.cpp:113 stage, :171 commit; src/gui/document.cpp:815, :836 | rule via ws::commitMerge; window names the rest |
| promotion | src/workspace/candidate_promotion.cpp:62 stage, :71 commitPromotion; src/gui/document.cpp:942; merge_action.cpp:234 | limited promotion gets the rule |
| partial acceptance | src/orchestration/selective_acceptance.cpp:153 (stagePromotion), :217 acceptPartial | already one parent; gains merge.decided |
| collaborative mode | src/orchestration/collaborative_mode.cpp:224 | whole song; unchanged |

## Point 6: places that conclude "merged" from the graph

| Place | file:line | Finding | Plan |
|---|---|---|---|
| next merge refused as nothing | src/workspace/selective_merge.cpp:1046 | ancestry only | fixed by D2 (no parent) and D4 (older) |
| draft cleanup | src/workspace/storage_budget.cpp:144-145 (`merge_parent`, `base_of_other_work`) | today a full-parent limited merge protects the draft by `merge_parent`; with D2 no parent exists, so nothing would protect a draft with a rest | new reason `rest_not_merged` (D8, FR-013) |
| cleanup execution | src/workspace/service.cpp:1602-1631 (`cleanupCandidates`, recomputes `previewCleanup`, src/workspace/storage_budget.cpp:334) | removes exactly the previewed plan | same plan, so the reason holds there too |
| archive | no command sets `archived` (read only: src/workspace/branch_switch.cpp:42, candidate_promotion.cpp:16, src/gui/document.cpp:970, src/gui/history_search_dialog.cpp:100, src/gui/timeline_compare_panel.cpp:161) | none concludes "merged" | nothing to change; noted |
| branch lists | src/cli/studio/studio_branch.cpp:92, src/workspace/commands.cpp:262 | list `archived`, no merged flag | nothing to change |
| ahead/behind | none found in src (search for ahead, behind, aheadBehind) | no such figure | nothing to change |
| history view / manifest | src/workspace/history_manifest.cpp:44-46 (parents) | a partial merge shows one parent and its scope `partial-merge ...` | the scope names the draft version; history_search_dialog shows the reason |
| phrase lineage | src/workspace/phrase_lineage.cpp:175 | counts leading versions by ancestry for a lineage check | a note taken in part is found through merge.numbers (src/workspace/note_origin.cpp); check in implement |
| promotion list | src/workspace/candidate_promotion.cpp:10-27 | lists candidate heads, not merged-ness | nothing to change |

## merge.numbers checks (lead point 5)

- Export: the project-file export writes the whole song text, metadata included (src/core/score.cpp:89), so merge.numbers
  is in exported .mgproj files today. MIDI and MusicXML write only the declared song marks (src/midi/song_marks.cpp:16-99).
  Named; unchanged. merge.decided is removed before export (D6).
- Plan detach: `envelopeWithScore` (src/workspace/document_bridge.cpp:54-66) detaches an attached plan when `sameMusic`
  (src/workspace/plan_bridge.cpp:79) is false, and `sameMusic` compares the whole song text, metadata included: a merge
  that only adds merge.numbers detaches the plan today. Named finding for the lead; merge.decided is kept out (D5).
- Musical change: MG-4159's settings list leaves merge.numbers out (selective_merge.cpp:860), so it is never a setting;
  merge.decided is added to that list.
