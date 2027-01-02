# Implementation Plan: Promoting a draft makes one version of the song

**Branch**: `feat/specs-done-0101` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. The work was done under MG-368, MG-834 and MG-4704 and is on main (89f1c1d619). This plan names the code and
the test. One proof is still to be run: two planted faults.

## Technical Context

**Language/Version**: C++20, in the Qt-free core

**Where it is**:

| Part | Place |
|---|---|
| The promotion, for an unmoved and a moved main | `promoteDraft` in `src/orchestration/collaborative_mode.cpp` |
| Unmoved main equals the draft | `checkFastForwardPromotion` in `tests/core_standalone/collaborative_mode_check.cpp` |
| One version, stored with its record | `checkPromotionRecordedWithTheVersion` in the same file |
| Moved main, locked notes, parts left out | `checkPartialPromotion`, `checkSameAsMergeFromBranch` in the same file |

**Testing**: `core.collaborative_mode` (registered in `tests/orchestration/CMakeLists.txt`).

**Constraints**: offline; the check makes its song in memory.

## Constitution Check

No product, test or build file changes, so no principle is touched. Specs have one home: this folder links to the specs of
MG-368, MG-834 and MG-4704 and copies nothing from them. Passes before and after design.

## Project Structure

Only this folder: spec, plan, research, quickstart, tasks and checklists. No data model (no new data) and no contract of its
own.

## Complexity Tracking

None.
