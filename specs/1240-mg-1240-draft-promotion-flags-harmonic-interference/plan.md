# Implementation Plan: Draft promotion flags harmonic interference (MG-1240)

**Branch**: `feat/mg-1237-1276-parallel-roles` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Add a pure check `harmonicInterference(base, current, incoming)` to the workspace merge-conflict module (beside the
MG-745 semantic check) and call it from `stagePromotion` (MG-388), which reads the merge base (MG-384 staging already
names it) and stores the findings on `StagedPromotion`. Advisory only: commit is unchanged. A staging option skips the
check (planted failure).

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (workspace, core score/time map); no Qt, no network
**Storage**: reads stored versions only (merge base, target, draft); writes nothing
**Testing**: CTest `core.promotion_harmonic_interference` (new); existing promotion/merge checks unchanged
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: desktop app with Qt-free core
**Performance Goals**: linear in notes + chords x bars
**Constraints**: staging stays read-only; no change to commitPromotion
**Scale/Scope**: two source files, two headers, one test program

## Constitution Check

- I: C++/CMake. PASS. II: Qt-free, offline, deterministic order (track id, bar). PASS. III: no provider. PASS.
- IV: no MIDI write. PASS. V: AC tests with planted failure (check skipped). PASS.
- VI: advisory finding, no quality claim. PASS. VII: no data leaves the workspace. PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/workspace/merge_conflicts.h     # HarmonicInterference, harmonicInterference(), json
src/workspace/merge_conflicts.cpp                    # the check
include/midigenesis/workspace/candidate_promotion.h  # StagedPromotion.interference, PromotionStageOptions
src/workspace/candidate_promotion.cpp                # read base, run the check
tests/workspace/promotion_interference/promotion_interference_check.cpp
tests/workspace/CMakeLists.txt                       # core.promotion_harmonic_interference
```

**Structure Decision**: the check sits beside MG-745 semanticFindings; promotion only calls it.

## Complexity Tracking

None.
