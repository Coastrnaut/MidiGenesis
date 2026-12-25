# Guard Controls Requirements Quality Checklist: MG-2704

**Purpose**: Validate the quality of the requirements for the album duplicate guard controls report
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is
built. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Is the unchanged default output requirement stated with a byte-level comparison criterion? [Completeness, Spec §FR-001, SC-002]
- [x] CHK002 - Are all four controls sections (palette, baseline, probes, mask) named with their fields? [Completeness, Spec §FR-002]
- [x] CHK003 - Is each probe transform defined precisely enough to reproduce (semitones, factor, scale degrees, key rule)? [Completeness, Spec §FR-005, Clarifications]
- [x] CHK004 - Is the miss-rate formula and its denominator stated, including how unchanged and not-applicable probes count? [Completeness, Spec §FR-005, FR-006]
- [x] CHK005 - Is the baseline population (clear pairs only) and its statistics (count, median, max) defined? [Completeness, Spec §FR-004]
- [x] CHK006 - Is the palette overlap formula and the pitched/drum distinction defined? [Completeness, Spec §FR-003]
- [x] CHK007 - Is the mask-specificity equality (removed versus inside declared uses) and the unrelated-copy control fully described? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK008 - Is "median" defined for an even number of values? [Clarity, research R5]
- [x] CHK009 - Is the unrelated passage chosen by a deterministic rule (which song, track, span)? [Clarity, Clarifications Q3]
- [x] CHK010 - Is it clear that probes run without declared motifs while the unrelated-copy control uses them? [Clarity, Clarifications Q2]

## Requirement Consistency

- [x] CHK011 - Is the requirement that `outcome` stays the MG-746 verdict consistent between spec and contract? [Consistency, contract]
- [x] CHK012 - Are the read-only and advisory rules consistent with the Studio 2.0 human-control rule (no reorder, no song change)? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK013 - Are success criteria measurable (100% of transpose and time-scale probes caught, byte identity, 60 s)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK014 - Is every planted fault named with the expected rejection? [Acceptance Criteria, Spec §SC-003, User Stories 1 and 4]
- [x] CHK015 - Are the test names that prove the feature stated? [Traceability, Spec §Assumptions, plan]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are fewer-than-two-songs, missing song versions, drums-only songs, non-major keys and no-motif albums covered? [Coverage, Spec §Edge Cases]
- [x] CHK017 - Is the all-pairs-flagged baseline case defined with null (unknown, never 0) values? [Edge Case, User Story 2]
- [x] CHK018 - Is the empty-palette case defined? [Edge Case, User Story 3]

## Non-Functional Requirements

- [x] CHK019 - Are determinism, offline operation, no provider call and the Qt-free core stated? [Non-Functional, Spec §FR-009, FR-010]
- [x] CHK020 - Is the "no metric registry row" constraint (decision 325) stated? [Non-Functional, Spec §FR-009]

## Dependencies and Assumptions

- [x] CHK021 - Is the reliance on the unchanged MG-746 guard, mask and MG-703 motif map stated? [Dependency, Spec §FR-009, FR-010] (reader acac, 2026-12-23: wrong; repaired in FR-009, open for the next reader) (gate 4c review 2026-12-25: second look: met, FR-009 and Clarifications name the MG-746 guard and mask, the shared detector and the unchanged MG-703 motif map; FR-010 keeps MG-746 unchanged)
- [x] CHK022 - Are the out-of-scope residual asks (reference screening, banded motif plans, recalibration) listed as a proposed split? [Assumption, Spec §Assumptions]
- [x] CHK023 - Is the initial-key-only limitation of the mode-change probe stated? [Assumption, Spec §Assumptions]

## Notes

- Reviewed by the feature agent right after generation; items are ticked only when met.
