# Implementation Plan: MG-2454 Extends MG-343 Periodic checkpoint

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2454-mg-2454-extends-mg-343-periodic-checkpoint/spec.md`

## Summary

Three Qt-free additions on top of the passed MG-343/MG-346/MG-370 code: (1) the startup recovery scan reports the head
version's stored time next to the latest checkpoint's time, with an age class (newer, older, same) and whole-second
difference; (2) the scan lists the draft keys of the latest checkpoint, each with that checkpoint's id and time (the
items a recover restores); (3) the person's resume writes a stage checkpoint that carries the latest draft bundle
forward, so the recovery point moves to the resume without losing drafts. No stored field, schema or migration
changes. The studio display is a split for the studio window slot.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang Linux and macOS CI)

**Primary Dependencies**: mg_core only (workspace and orchestration libraries); no Qt, no network

**Storage**: the existing workspace store (checkpoint and revision records, draft blobs); read and written through
`WorkspaceService` only

**Testing**: one standalone mg_core check program (`tests/core_standalone/checkpoint_residual_check.cpp`) under
CTest, using the in-memory store helpers the MG-346 recovery check already uses; simulated clock

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop application library (mg_core) plus studio

**Performance Goals**: the scan adds no extra store read (head and latest checkpoint are already read)

**Constraints**: Qt-free core; offline; stored projects replay unchanged; no provider calls or spend in tests

**Scale/Scope**: about 1.5-2 h implementation; under the 3 h split threshold

## Constitution Check

- I Native toolchains: C++/CMake only; no new scripting. PASS
- II Local-first, deterministic core: mg_core change only; times come from stored records and the injected clock. PASS
- III Modular engines: no new engine; extends existing recovery and pause/resume seams. PASS
- IV MIDI correctness: no score change; checkpoints never create versions (MG-343 kept). PASS
- V Proportionate verification: one check program with three named tests and planted modes; existing MG-343/346/370
  checks run unchanged. PASS
- VI Honest quality: no metric, no CHART read (decision 325 not touched). PASS
- VII Provenance and privacy: report sentences carry no paths; draft text is not copied into the report, only keys. PASS
- Studio 2.0 rules: one durable workspace service; the post-resume checkpoint goes through
  `WorkspaceService::checkpoint` (read-only workspaces refused there and earlier in resume). PASS

Post-design re-check: PASS (no violations; Complexity Tracking empty).

## Project Structure

### Documentation (this feature)

```text
specs/2454-mg-2454-extends-mg-343-periodic-checkpoint/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/recovery-times.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/startup_recovery.h    # RecoveryScan: headTime, draftAge, restoredItems (new fields)
src/workspace/startup_recovery.cpp                  # fill them in scanRecovery()
include/midigenesis/orchestration/pause_resume.h    # ResumeReport: checkpoint (new field)
src/orchestration/pause_resume.cpp                  # PauseControl::resume writes the carried-forward stage checkpoint
tests/core_standalone/checkpoint_residual_check.cpp # new: ac01, ac02, ac03 modes plus planted modes
tests/workspace_saving.cmake                        # registers backlog.r8_181.ac01/ac02/ac03
```

**Structure Decision**: extend the two existing modules in place; no new library or file in src/.

## Test plan

- CTest regex: `^backlog\.r8_181\.ac0[1-3]$`, plus the regression set
  `^core\.(workspace_checkpoint|workspace_recovery)_standalone$` and the pause/resume check of tests/orchestration.
- Planted faults (each run by the same program with a `planted-*` argument; the planted run must report FAIL, the
  test asserts it through a WILL_FAIL twin or the program's own inverted exit, see quickstart):
  - `planted-no-draft-time`: scan result with the draft time cleared (MG-343 as passed) must fail ac01.
  - `planted-no-item-time`: restored items without a time must fail ac02.
  - `planted-no-resume-checkpoint`: resume that skips the checkpoint must fail ac03.

## Splits

- MG-2454 GUI part (studio window slot): show the two times, the age sentence and the per-item times in the studio's
  recovery view (src/gui). Not in this feature.

## Complexity Tracking

None.
