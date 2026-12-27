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
  a later merge knows its items (`takenInPart`, selective_merge.cpp:999-1024). Decision: reuse both. Since the second
  independent reader (below) one entry of its own, merge.decided, holds what a limited merge settled.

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
| partial acceptance | src/orchestration/selective_acceptance.cpp:153 (stagePromotion), :217 acceptPartial | already one parent; writes no record of its own |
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

## Exit code of a missing track or bars (lead, 2026-12-23)

`ws.merge.scope` is mapped to exit 2 (usage) since MG-654 (src/cli/studio/studio_core.cpp:237; src/cli_ws/ws_cli.cpp
`exitCodeFor`, specs/654-mg-654-cli-and-mcp-promote-and-merge/plan.md:78 and tasks.md T003); MG-4263 adds no mapping.
What changes is the code a missing track or bars get: before, `--track 99` took nothing and ended exit 7
`ws.merge.nothing_taken` (dry run: exit 0 with nothing_taken true); now exit 2 `ws.merge.scope`. Places that state or
expect a code for this case:

| Place | Today | After MG-4263 |
|---|---|---|
| docs/cli/README.md:3548 (command table) | "a merge that takes nothing: exit 7 ws.merge.nothing_taken" | still true; no missing-track case named; unchanged |
| docs/cli/README.md:4554 (merge guide) | no missing-track case | sentence added (exit 2, the old exit 7 named) |
| tests/resources/generated/reference/cli/command-catalog.md:9426, cli-reference.md | the help text of src/cli/studio/studio_branch.cpp | unchanged unless the help text changes (T027 regenerates) |
| tests/cli/studio/branch/studio_branch_core_check.cpp:658-661 | `--bars 3-3` (an existing bar): exit 7 nothing_taken or ws.merge.nothing | unchanged: bar 3 exists |
| tests/cli/studio/branch/studio_branch_core_check.cpp:666-674 | usage errors exit 2 studio.usage.merge_options | unchanged |
| tests/cli/studio/branch/merge_drops.cmake ac04 | `--track 2` (an existing track): exit 7 | unchanged |
| tests/core_standalone/workspace_selective_merge_check.cpp:143 | ws.merge.scope from mergeEnvelopes (bad region) | unchanged |

No test or document expects exit 7 for a track or bars that neither song has.

## Tests that read merge parents after a merge (lead, 2026-12-23)

| Test | Scope | Expects | After MG-4263 |
|---|---|---|---|
| tests/core_standalone/workspace_selective_merge_check.cpp:250 | whole song | one merge parent, operation merge | unchanged (no rest) |
| tests/gui/test_studio_merge.cpp:95 | whole song | one merge parent, operation merge | unchanged |
| tests/core_standalone/selective_acceptance_check.cpp:185 | partial acceptance | one parent | unchanged |
| tests/core_standalone/workspace_storage_budget_check.cpp:269 | promotion, whole | merge_parent reason | unchanged |
| tests/cli/studio/branch/studio_branch_stock_check.cpp:275-296 | whole merge | parents count in the facts | unchanged |
| tests/core_standalone/mg4120_title_merge_check.cpp:246 | whole song | commit ok | unchanged |
| tests/gui/test_studio_merge.cpp:126-131, :188-210 | bars 1-8, active track, bars 1-2 | status text, applied, left_out; no parent check | commit now has one parent when a rest stays; no assertion changes; the status may list more `outside_scope` items (notes), the checks use contains |
| tests/cli/studio/branch/studio_branch_core_check.cpp:653-664 | --track, --bars 2-2 | applied, pitches | one parent when a rest stays; no assertion reads parents |

No existing test expects two parents after a limited merge; none is changed. Checked again by the build run (RESUME).

The build run (2026-12-23) found two existing cases that expected the consequence of today's rule rather than the parent
count: after a merge limited to the bass track, the draft's organ was "missing here and changed there", one whole-track
question. Under the new rule the organ is the draft's rest and arrives without a question. Changed only there:

| Test | Old value | New value |
|---|---|---|
| tests/core_standalone/workspace_selective_merge_check.cpp, the "again" case with `leftOut` | 1 conflict, whole track, answered take_incoming | clean; the organ equals the draft's; the strings stay |
| tests/core_standalone/workspace_selective_merge_check.cpp, checkLeftOutTrackThenThirdVersion | 1 conflict, answered take_incoming | clean; the organ equals the draft's; the flute stays |

## The second independent reader (2026-12-23, on 82553bdb34)

Each finding was checked by reading; all five are real.

| Finding | Where on 82553bdb34 | Cause |
|---|---|---|
| 1 two limited merges of one draft version, the second undone: its track never comes again, and the cleanup offers the draft | src/workspace/selective_merge.cpp:1370-1388 | what was taken is read from every one-parent merge of the history, undone or not |
| 2 a later change on main is overwritten after main, draft, whole merge | selective_merge.cpp:1376 | the whole scope takes the draft's newest version as its base |
| 3 "take incoming", "take base" and typed answers are asked again | src/workspace/merge_conflicts.cpp:290-295 | only "keep current" is stored |
| 4 main's track number is read as the draft's | selective_merge.cpp:643, :1267, :1385 | the scope is stored and compared with main's numbers |
| 7 a finished merge is asked again | selective_merge.cpp:1142-1260 | finished is judged from the notes alone |

Decision: one record per limited merge in the song itself: both versions, and each settled item by the draft's number
(plan D22). Rationale: undo, restore, branching and archives already carry the song's own entries, so the record is there
exactly when the notes are. Alternatives:

- a record in the version list instead of the song: undo and restore would need rules of their own (finding 1 again);
- the draft as second parent plus a list of what is missing: older programs would lose the rest again;
- a stored copy of each item's common value: larger, and it would put notes into the record.

The rule was first tried on paper with a small model of songs (Python, outside the repository): random histories of two
branches against a list of what each side knows. 180,000 histories without a difference. 300,000 more in
which project files lose records: one fault, repaired in the rule, and one quiet case, named in plan.md, Known limits. With
three branches that merge each other crosswise, 76 of 40,000 differed; that limit is named there too. The model proves
the rule, not the program: that is what `core.mg4263.merge_property` is for.
