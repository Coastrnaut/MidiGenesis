# Implementation Plan: Edit impact review (MG-3314)

**Branch**: `feat/g-runs-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free review `orch::editImpact(before, after, target)` in mg_core (module orchestration): per-track note and
controller counts by field, the changes outside a declared target, lock changes and new unison/octave doublings, plus an
independent oracle `checkEditImpact`. A core test proves the planted cases and refuses three planted faults. A Qt test
slot in the composer workbench test proves that a keyboard Reject keeps the shared selection. AC-1 is the existing
`core.ab_audition` (MG-500).

## Technical Context

**Language**: C++20, mg_core (no Qt) for the review; Qt 6 Widgets test for the reject.
**Dependencies**: core/score.h, core/region_locks.h (regionLocksOf, regionLockCovers, kRegionNotes), timeline/selection.h.
**Testing**: `core.edit_impact` (new, tests/candidate_comparison.cmake), `test_composer_workbench` (new slot
`rejectKeepsTheSharedSelection`), `core.ab_audition` (existing, run only).
**Constraints**: read-only, deterministic, offline. No new CLI command, MCP tool or schema.

## Constitution Check

- Qt-free core: the review lives in mg_core; the GUI test only reads. PASS.
- Offline, no provider: PASS. Locks: the review reports lock changes; it changes nothing. PASS.
- Accessibility: the keyboard route of Reject is the existing button (Tab focus, Space); no new action, no new shortcut.

## Project Structure

```text
include/midigenesis/orchestration/edit_impact.h   new
src/orchestration/edit_impact.cpp                 new (module sources are globbed)
tests/core_standalone/edit_impact_check.cpp       new
tests/candidate_comparison.cmake                  register core.edit_impact
tests/gui/test_composer_workbench.cpp             new slot
```

## Complexity Tracking

None.
