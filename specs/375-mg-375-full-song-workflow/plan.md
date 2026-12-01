# Implementation Plan: MG-375 Full song workflow

**Branch**: worktree branch (spec dir `375-mg-375-full-song-workflow`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core module `include/midigenesis/orchestration/full_song_workflow.h` + `src/orchestration/full_song_workflow.cpp`
(mg_core), composing existing parts only:

- `referenceStudyRequest()`: the MG-060 five-minute reference request (progressive_trance, 128 BPM, D minor, seed
  2026, roles drums, bass, piano, lead, strings, pad, arpeggio; sections 16/32/32/16/48/16). `offlineReference()` =
  `composeSong(request)` (native engine).
- `studySkeleton(reference)`: same tempo/key/meter/sections/chords/tracks, no notes.
- Plan: an MG-358 `TaskGraph` with one task per (track, 8-bar window inside one section), key `<track>@<from>-<to>`,
  kinds Harmony (piano), Motif (lead), Bass, Rhythm (drums), Orchestration (strings, pad, arpeggio); edges: rhythm
  section and orchestration windows depend on the piano window of the same bars (so stages respect the DAG).
- Stages: `plan` (skeleton saved as a draft via MG-329 `saveCandidate`), `foundation` (piano, lead), `rhythm` (bass,
  drums), `orchestration` (strings, pad, arpeggio), `review` (MG-374 `DurableCritiqueLoop`, bounded). Each note stage
  runs two MG-373 `runParallelBatch` calls (even windows, then odd windows on the even merged draft) so adjacent
  windows of one track never collide; each batch's base is the previous merged draft (a draft branch).
- Window content: notes of the track whose onset lies in the window, duration clipped at the section end (section
  boundaries preserved; clipped count reported); scope = window start .. last bar touched (inside the section).
- Variants (`WorkflowVariant`): `Offline` (job = the native engine's window, no provider), `PlanOnly` (one request
  per window through `SharedBudgetProvider`; the answer text is an mg.role.result/1 document) and `ToolUse` (MG-174
  `runToolLoop` with the three MG-374 evaluation tools bound to the batch base). Provider instances come from the
  caller's factory (tests: scripted mocks). Each answer is pre-checked with MG-362 ingestion; a rejected answer is
  re-asked with the issue codes (repair turn) at most `maxRepairs` times.
- `FullSongReport`: variant, mock flag, stage reports (jobs, merged, conflicts, quarantined, failed, budget, cancelled,
  draft hash), final draft (branch, revision, hash), tracks, bars, seconds, sections, `notesOutsideWindow`,
  `clippedNotes`, calls, toolCalls, repairTurns, tokens, `costEstimateMicros` (tokens x illustrative price), metrics
  (MG-281 symbolic vector of the final draft), critique stop, `realRun = "pending owner approval (MG-375 real gate)"`;
  `toJson()`. `compareReports(a, b)`: metric deltas + resource differences, `mock` label carried.

Interfaces: [contracts/full-song.md](contracts/full-song.md).

## Technical Context

C++20 /W4 /WX; mg_core only. Storage: drafts (branches), candidates, events. Single writer per batch (MG-373). Tests:
`core.full_song_standalone` (`tests/core_standalone/full_song_check.cpp` + `full_song_mocks.h`): offline run
(structure, sections, windows, main untouched, approval makes main equal), PlanOnly and ToolUse mock runs (repairs,
calls, tool calls, cost, metrics identical to offline because the mocks answer from the same material), comparison,
budget exhaustion, real-run label. No real adapter is constructed.

## Constitution Check

II Qt-free; III no real network, shared budget; V test-first; VI mocks labelled, no quality claims, real run pending;
Studio 2.0 drafts only until approval. Pass.

## Project Structure

```text
include/midigenesis/orchestration/full_song_workflow.h, src/orchestration/full_song_workflow.cpp
tests/core_standalone/full_song_mocks.h, tests/core_standalone/full_song_check.cpp
docs/round3/research/mg-375-full-song-workflow.md   source S745
.autonomy/evidence/MG-375/ (including the variant comparison JSON)
```
