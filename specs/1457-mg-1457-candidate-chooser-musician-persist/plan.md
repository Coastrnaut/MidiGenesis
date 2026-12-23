# Implementation Plan: MG-1457 Keep valid work when a later step fails (CAP-0136, AC-3)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

In `include/midigenesis/orchestration/full_song_workflow.h` / `src/orchestration/full_song_workflow.cpp`:

- `FullSongOptions` gains `bool salvageOnStageFailure = false;` (off: old route, FR-003).
- New `struct StageFailure { std::string stage, code, message; std::vector<KeptDraft> kept; };` with `struct KeptDraft { std::string stage, branch, revision; };` and `std::optional<StageFailure> stageFailure` in `FullSongReport`.
- In the stage loop (foundation, rhythm, orchestration; the loop after the plan stage, around `runParallelBatch` and `service.snapshot(*br.value().mergedBranch)`), every `return x.error();` that ends a stage goes through one local helper: when `salvageOnStageFailure` is off it returns the error exactly as today; when on it fills `report.stageFailure` (stage name, the error's code and message, `kept` = the plan stage draft (`planStage.draftBranch` and its revision from `skeleton.value()`) plus every `report.stages` entry already pushed) and jumps to the end of the run (no later stages, no review stage), returning the report. The plan stage's own errors (`skeletonEnv`, `skeleton`, first `snapshot`) stay errors (FR-004).
- `FullSongReport::toJson()` writes `stage_failure` (`stage`, `code`, `message`, `kept`: [{stage, branch, revision}]) only when set; otherwise the JSON bytes are unchanged.
- `finalBranch/finalRevision/finalHash` on a salvaged report name the last kept draft; the review stage does not run, `critiqueStop` stays "".

Nothing is rewritten or deleted: the kept drafts are the branches the run already saved (`ws::saveCandidate` in the plan stage and in `runParallelBatch`). The playable check uses `writeSmf(compositionToSmf(...))` (`include/midigenesis/midi/smf.h`) on the kept plan snapshot.

**Planted failure (real path, no test seam)**: the driver uses a `ws::MemoryWorkspaceStore` (`include/midigenesis/workspace/store.h`, `setReadOnly`) and an `onStage` callback; when `progress.name == "orchestration"` and `progress.state == "running"` it calls `store.setReadOnly(true)`. The orchestration batch's merged-draft save then fails with `ws.service.read_only` (`src/workspace/service.cpp`), a stage-ending error. The driver sets it back to writable before reading the kept drafts.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core orchestration, workspace · **Storage**: existing draft branches · **Testing**: CTest driver, offline variant only · **Target Platform**: Windows record, Linux/macOS dev · **Project Type**: core library · **Performance Goals**: none new · **Constraints**: default off, JSON unchanged without a failure, no provider · **Scale/Scope**: the 160-bar study

## Constitution Check

I PASS · II offline deterministic PASS · III no provider, no resend PASS · IV old route unchanged PASS · V one test, planted fault PASS · VI no metrics PASS · VII nothing leaves the machine PASS. Post-design: PASS.

## Project Structure

```text
specs/1457-mg-1457-candidate-chooser-musician-persist/ plan.md research.md data-model.md quickstart.md contracts/stage-failure.md tasks.md
include/midigenesis/orchestration/full_song_workflow.h
src/orchestration/full_song_workflow.cpp
tests/core_standalone/salvage_plan_check.cpp
tests/candidate_feedback.cmake        # core.candidate.salvage_plan_on_arrangement_failure
```

## Complexity Tracking

None. Splits B, C, D (spec) are separate ids to allocate.
