# MG-4447 converge: Write in a song made from an AI chart

**Out of date for the present code.** This is the builder's record of 23 December on the old branch (6ef7b77f50). On 31 December the
work was brought onto main of that day (c57c5d7996) together with MG-4740; what changed then stands in spec.md, "Session 2026-12-31".
The runs, the planted faults and this comparison have to be done again on the merged code, by somebody else than the builder. Until
then the task boxes are open.

Result: converged. The code meets FR-001..FR-009 and SC-001..SC-005, and no new tasks were added to tasks.md.
Checklist boxes stay open for a reader (lead's instruction). The MG id is bound by the lead.
Logs stay outside the repository, in `C:/GIT/MidiGenesis-tmp/mg-4447/` and `C:/GIT/MidiGenesis-tmp/plants-4447/`.

## What was built

- The person's run marks its draft line when the line is made. `WorkspaceService::createRunBranch` writes the run id
  into the line's `branch.created` event. Only an interactive person may make such a line: the CLI, an agent or a file
  import gets `ws.service.not_permitted`, and an empty run id or one longer than 64 bytes gets `ws.service.own_run`.
- `ChangeRequest::ownRun` names the run on an `agent_patch` (any other kind gets `ws.service.own_run`). The AI-notes rule
  (`checkAiChartNotes`, MG-3573) lets the change through only when all of these hold:
  - the line is a draft marked with that same run;
  - its head is still the point it was copied from (the run's first song);
  - the caller is an agent.
  Every other change to AI notes is refused as before.
- The repair request keeps a candidate (an event), not a version, so it needs no exception. A first answer plus a
  repair passes on both routes.
- `sentence_song.cpp`:
  - `startRun` makes the marked line;
  - Write's store names its run;
  - `canStoreSong` stages an empty stand-in song on the run's line, writing nothing. It runs once before the request is
    shown and again right before the send. A song open read-only is refused there too. On a refusal nothing is sent:
    0 program starts, 0 provider calls.

## What ran (branch tip after `git merge main`)

- Red, before the code: `core.chart_project` did not compile (no own-run fields). In `test_verb_reply_kept`, 9 of 14
  cases failed. Write sent and paid, then was refused with `ws.service.ai_notes_protected` on both routes. The locked row
  showed the request instead of refusing.
- Green: `core.chart_project` OK. `writeInAnAiSong`, `writeAndRepairInAnAiSong`, `writeThatCannotBeStoredSendsNothing`
  (locked, read-only after the preview, read-only × Claude API and Claude Code), `emptySongWritesAsToday` and
  `draftOfWriteHoldsTheChartText` passed: 14 of 14.
- Neighbours (workspace, proof E, sentence, verb reply, API route): 106 of 107 passed. The one left over,
  `ne6.cell_workspace`, was Not Run because of its tier_gate label, not a failure.
- After the merge of main (only the ledger and the backlog changed), after one clean rebuild:
  - `core.chart_project`, `core.proof_e_flow`, `test_verb_reply_kept`, `test_proof_e_gui`,
    `test_verb_api_route_follows_limits` and `test_mg4048_verb_reply_refused`: 5 of 6 passed.
  - `test_verb_reply_kept` failed on the Claude Code route in about 1 run in 3: the second send of a test was refused at
    Send with `cli.usage.unknown`. That is the guard's rule that a usage reading must be newer than the last start; with
    the instant fake both fell into one second.
  - The fix is in the test helper only: the route clock runs one second behind the wall clock. The guard is unchanged.
    After the fix: 24 of 24 runs in a row of both cases on the Claude Code route, then `core.chart_project`, `test_proof_e_gui`, `test_verb_api_route_follows_limits` and `test_verb_reply_kept` 4 of 4 passed.

## Tasks

- T001 red run log written (`red-gui.log`; core red = compile failure on the missing fields).
- T002 core cases (a)-(h) in `tests/mgl/chart_project_check.cpp`.
- T003 `writeInAnAiSong`, both routes: song on the draft line, main byte for byte unchanged, Discard, then Apply.
- T004 `writeAndRepairInAnAiSong`, both routes: first answer + repair.
- T005 `writeThatCannotBeStoredSendsNothing`: locked, read-only after the preview, read-only. 0 requests.
- T006 `draftOfWriteHoldsTheChartText` back on the AI chart song.
- T007 red tests committed.
- T008-T010 own-run field, marked line, rule exception.
- T011 `core.chart_project` green.
- T012 sentence_song: marked line, own-run store.
- T013 Write and repair green.
- T014 `canStoreSong` before the preview and before the send.
- T015 refusal cases green.
- T016 neighbours.
- T017 plants (below).
- T018 main merged, list rerun.
- T019 this file.

## Planted faults (`C:/GIT/MidiGenesis-tmp/plants-4447/`, each applied alone, built, run, reverted)

| plant | fault | caught by |
|---|---|---|
| p1-main-free | the rule switched off on the main line (main treated as the run's own, any kind) | `core.chart_project` (the MG-3573 main-line refusal, line 163) |
| p2-foreign-draft | the run's mark not compared (a draft that isn't the run's own) | `core.chart_project` case (c), line 249 |
| p3-after-send | no check before the preview or the send (refusal only after the send) | `writeThatCannotBeStoredSendsNothing`: locked and read-only-after-preview rows on both routes |
| p4-second-song (extra) | the run may overwrite AI notes on its line again (head no longer the copy point) | `core.chart_project` case (b), line 269 |

The first p3 attempt did not build: the unused function became a warning treated as an error. The patch now keeps the
function referenced without calling it, and the rerun caught the fault.

## Notes and open edge cases

- A lock added to the main line after the run started doesn't reach the run's line, which was already made. Write
  stores there, and Apply meets the lock as before (spec US2 scenario 3 was worded that way). A lock that exists before
  the run starts is refused before the send (row "locked").
- G2: if a run's draft line is archived between the preview and the send, the store is refused by the existing archived
  check. The second `canStoreSong` sees that before the send. No separate test was written.
- The repair stores no version, so "the same run replaces its own song" (the lead's question) never arises. If a later
  change makes the repair commit a version, the head-equals-copy-point rule will refuse it, and test T004 will show it.
