# Implementation Plan: Promotion preview with timing and conflicting edits (MG-3025)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Additive fields on the MG-2481 `PromotionPreview` (include/midigenesis/workspace/promotion_view.h): `timing` (one
`NoteTiming` per entry of `notes`, same order) and `conflicts` (`ConflictingEdit` list) plus `targetCompared`, and a new
`detailText()`; `text()` is untouched. `previewPromotion` in src/workspace/promotion_view.cpp already loads the base and the
candidate envelopes and, when a target is given, the target head; it additionally computes, per note change, the position of
`before` with `base.score.timeMap.positionAt(start)` and of `after` with `candidate.score.timeMap.positionAt(start)`, and, with
a target, calls `stagePromotion` (candidate_promotion.h) and lists its conflicts; the fields of a note come from `changedNoteFields`, the
comparison of version_diff.cpp made public. The Promote window showing them (FR-005) is not in this group's files and still to be built.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `previewPromotion`, `PromotionPreview`, `NoteChange` (promotion_view.h, version_diff.h); `diffEnvelopes`; `TimeMap::positionAt`, `formatPosition` (core/time.h, MG-513)

**Storage**: none; read-only

**Testing**: CTest; extend tests/core_standalone/promotion_view_check.cpp with modes `timing`, `conflicts` and `planted`; registered in tests/candidate_decisions.cmake beside `backlog.r8_208.ac01`

**Target Platform**: Windows x64 record; Linux and macOS build

**Project Type**: mg_core library

**Performance Goals**: one staging per preview with a target, without the harmony check

**Constraints**: Qt-free; existing fields, states, errors and `text()` byte-identical (the r8_208 test passes unchanged); never promotes; stores nothing

**Scale/Scope**: one header, one source, one test file, one cmake file

## Constitution Check

- I/II: mg_core only, no Qt, no network; ordered lists. PASS.
- V/VI: planted false previews rejected by an oracle that recomputes from stored versions. PASS.
- Studio 2.0: promotion stays the person's explicit act (`WorkspaceService::promoteCandidate`); no stored field; no competing score. PASS.

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/workspace/promotion_view.h   # NoteTiming, ConflictingEdit, new PromotionPreview fields, detailText()
src/workspace/promotion_view.cpp                 # compute timing and conflicts
tests/core_standalone/promotion_view_check.cpp   # modes timing, conflicts, planted
tests/candidate_decisions.cmake                  # backlog.mg_3025.* registration
```

## Splits

- None: FR-005 makes the window part of this feature. mainwindow.cpp, promoteCandidate: `detailText()` before "How to promote" (without a target) and in the question before accepting, and in place of the bare number of conflicts.

## Complexity Tracking

None.
