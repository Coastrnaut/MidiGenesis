---
description: "Task list for MG-1457 Keep valid work when a later step fails (AC-3)"
---

# Tasks: MG-1457 Keep valid work when a later step fails (CAP-0136, AC-3)

**Tests**: required by the ledger acceptance (AC-3 here; AC-1, AC-2, AC-4 are splits B, C, D in spec.md).

**Feature CTest regex**: `^core\.candidate\.salvage_plan_on_arrangement_failure$|^core\.full_song_standalone$`

**Planted faults** (inside the test driver only):
- F0 (the real failure being survived): `MemoryWorkspaceStore::setReadOnly(true)` from `onStage` when the orchestration stage starts.
- F1 (ledger fault, plan discarded): the driver checks the report's `kept` list against the branches it reads from `service.branches()`; on a copy of the report with the plan entry removed, the check must fail (proves the check is live).
- F2: the same planted run with `salvageOnStageFailure = false` must return that read-only error (old route); a run that returns a report here fails the test.

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/salvage_plan_check.cpp printing `salvage_plan_check: OK`, modelled on the full-song driver registered as `core.full_song_standalone` (tests/workspace/CMakeLists.txt)
- [ ] T002 Register `core.candidate.salvage_plan_on_arrangement_failure` in tests/candidate_feedback.cmake (mg_test_program mg_core_tests, link mg_core, PASS_REGULAR_EXPRESSION "salvage_plan_check: OK", TIMEOUT 600)

## Phase 2: Foundational

- [ ] T003 In include/midigenesis/orchestration/full_song_workflow.h add `KeptDraft {stage, branch, revision}`, `StageFailure {stage, code, message, kept}`, `FullSongOptions::salvageOnStageFailure` ("bool, default false") and `FullSongReport::stageFailure` (optional)

## Phase 3: User Story 1 - plan kept after a stage failure (P1)

**Goal**: a later-stage failure returns a report naming the kept drafts. **Independent test**: the test above.

- [ ] T004 [US1] In src/orchestration/full_song_workflow.cpp route every stage-ending `return ....error();` in the stage loop after the plan stage (around `runParallelBatch` and the merged-draft `service.snapshot`) through one local helper: off → return the error unchanged; on → set `report.stageFailure` (stage name, code, message, kept = plan draft then each pushed `report.stages` entry with its `draftBranch` and revision) and leave the stage loop, skipping the review stage
- [ ] T005 [US1] On a salvaged report set `finalBranch`/`finalRevision`/`finalHash` to the last kept draft; plan-stage errors stay errors in both modes
- [ ] T006 [US1] `FullSongReport::toJson()` writes `stage_failure` only when set (bytes unchanged otherwise)
- [ ] T007 [US1] Driver: offline variant, `MemoryWorkspaceStore`, F0 at orchestration start; assert report ok, `stageFailure.stage == "orchestration"`, a read-only refusal code (`ws.service.read_only` or `ws.store.read_only`, whichever write the stage reaches first), kept = plan, foundation, rhythm drafts in order and each branch's head revision equal to the named revision; after `setReadOnly(false)` export the kept plan with `writeSmf(compositionToSmf(...))`, read it back with `readSmf` and compare the note count with the kept snapshot; main head unchanged; F1, F2; a second run with F0 at rhythm start keeps plan and foundation only

- [ ] T010 [US1] A stage that fails after its first group: the draft of that group is kept last, marked unfinished, and is the final draft; the failed group reads as failed, the rest as not asked for; the song is incomplete (FR-001, FR-006, SC-004); case in the same driver

## Phase 4: Polish

- [ ] T008 Run the feature regex through the test token; `core.full_song_standalone` passes unchanged
- [ ] T009 Splits B (AC-1, studio window), C (AC-2, studio window, after MG-2013 AC-1) and D (AC-4, core + studio window) are proposed in spec.md for the lead to allocate; not in this feature

## Dependencies

T001-T003, then T004-T007.

## Implementation Strategy

Single story; offline engine only; no provider.
