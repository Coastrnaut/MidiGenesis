# Research: MG-4053

## R1 Fault confirmed (2026-12-22, slot 7, at 7cc054b3eb)

- src/workspace/envelope.cpp:250-256 `applyManualEdit` sets `planState = Detached` and the reason but copies the edited
  score with its `metadata["mgl.plan"]`.
- src/workspace/commands.cpp:84-89 `changeFrom` does the same for a proposed score.
- src/workspace/document_bridge.cpp:63-69 `envelopeWithScore` removes the mirror on detach (MG-328) and is the studio
  edit's path.
- src/gui/composer_workbench.cpp:278 `refreshPlan` reads `wb::planState(doc->comp())`, the mirror; with a mirror it
  shows the plan as live (:297) and Generate offers proposals from it.

## R2 One rule: call envelopeWithScore

Decision: `applyManualEdit` keeps its lock checks (`lockViolations`, `checkHeardAsBefore`) and returns
`envelopeWithScore(base, std::move(edited), std::move(reason))`; `changeFrom` uses it for a given score.
Rationale: the recheck note asks for exactly this; one function means the studio, the command line and MCP cannot
drift again. envelope.cpp and document_bridge.cpp are in the same Qt-free library.
Alternatives: erase the mirror in both places by hand (rejected: two copies of a rule that already drifted once).

## R3 Differences this makes (AC-3)

1. A kept candidate that changes nothing (same music) now leaves the plan attached, as a studio edit does (clarified).
   Before, it detached. Re-imports are not affected: the same music is refused before (midi_reimport.cpp:81-83,
   reimport_candidate.cpp:170-172).
2. The reason is bounded to the detach-reason limit and "manual edit" is used when empty, as envelopeWithScore does.
   The reasons given today ("candidate <id> applied", "import midi <file>", "reimport midi <file> against #N") are short.
3. An envelope already detached keeps its first reason (envelopeWithScore does not overwrite it), as before
   (workspace_envelope_check.cpp:212-213).
4. New detached versions hold no plan text in the score, so an exported package of such a version names no plan in its
   manifest (src/export/package.cpp:878); this matches a studio-edited version today.
5. Stored versions are never rewritten. An older song whose detached version still holds the mirror keeps it until its
   next version; replay and reproduce read stored versions and give the same notes.

## R4 Undo

`DocumentBridge::undo` restores the earlier revision (`service_->restore(... ChangeKind::Undo ...)`), so its envelope,
attached state and mirror come back as a new version; the kept candidates panel's Undo uses the same restore. No code.

## R5 Person's way

The studio's kept candidates tab is `CandidateFlowPanel` on the song's workspace (studio_shell.cpp:1319-1329), and the
plan is loaded through `ComposerWorkbench::loadPlanText` (one undo step). The test builds both on a `StudioDocument`
attached to a real workspace folder, as test_workbench_workspace and test_candidate_flow_gui do, offscreen, no provider.

## R6 Callers' tests read during implement (T012, 2026-12-22)

- tests/cli/studio/reports/song_plan_reports_check.cpp:81: completeness reads the envelope's plan (studio_song_reports.cpp:39),
  not the plan text in the score, so it keeps passing with the text removed. No change.
- tests/core_standalone/workspace_envelope_check.cpp:202-226: changed music, detached with the reason, the plan kept, a second
  edit keeps the first reason, locks refused, re-attach gives the attached hash: all still hold. No change.
- tests/core/test_candidate_flow.cpp:212 and tests/mgl/chart_patch_check.cpp:104 use the result only. No change.
- tests/cli/studio/branch/studio_branch_stock_check.cpp:303-310 pins the {envelope, score} hashes of the heads after merge,
  promote and restore of the stock song, which is attached and edited through applyManualEdit (:153, :330). Those heads no
  longer carry the plan text, so the pins change: a deliberate version change, re-pinned after the first run (T013) with a
  comment naming MG-4053 (`core.r6_studio_branch_stock_*`).
- Exports: a detached version no longer carries the plan text, so the window's export records no plan for it
  (mainwindow.cpp:2025) and the package manifest names none (package.cpp:878), as for a studio-edited version (R3 item 4).
