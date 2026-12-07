# Requirements Review Checklist: E17 migration (MG-932)

**Purpose**: Unit tests for the requirements of the E17 equivalence migration (frozen computation, the six pins,
recorded inputs with `--seed S`, D/P/I inputs, failure paths, SEEDS override, old test, condition 9)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Are all fields of the per-realisation record listed? [Completeness, Spec §FR-003]
- [x] CHK002 - Are all blocks of the old result (refusals, primary, definability, defined-only, bounds, secondaries, sensitivity, strata, MG-766 check, attribution, by-construction, exploratory) required? [Completeness, Spec §FR-004]
- [x] CHK003 - Are the R6-127 methods of the E17 row (Wilcoxon exact, HL, percentile bootstrap, TOST, Holm) placed in requirements? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the registered constant list complete (including ALPHA, MARGIN, DEFINABILITY_SHIFT, VARIANT_SET_SHA256)? [Completeness, Spec §FR-006]
- [x] CHK005 - Are stored songs (realised SMFs) and their identity requirement stated? [Completeness, Spec §FR-002, Clarifications]

## Pinned Behaviours

- [x] CHK006 - Is each of the six pins (seed per call, realisation checks, notes mismatch, C14 null, sep/1, exploratory variants) stated with a testable outcome? [Clarity, Spec §User Story 3, FR-007]
- [x] CHK007 - Is the C14 rule worded so that false can never replace null? [Clarity, Spec §User Story 3 scenario 4]
- [x] CHK008 - Does the spec require planted violations for the refusal pins? [Acceptance Criteria, Spec §FR-007]

## Requirement Clarity and Consistency

- [x] CHK009 - Is the conflict between "rows from lab seam-table" and the `--seed S` pin resolved explicitly? [Conflict, Spec §Clarifications]
- [x] CHK010 - Is the SEEDS override scope (both sides, only `overrides` may differ) defined? [Clarity, Spec §Clarifications]
- [x] CHK011 - Are the input classes consistent across stories, FR-009 and assumptions (no R6-004 run inputs)? [Consistency, Spec §FR-009, Assumptions]
- [x] CHK012 - Is the dry-run bound quantified? [Clarity, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK013 - Are success criteria countable (0 different, 3/3, 5/5, 6/6, 2/2)? [Measurability, Spec §SC-002..SC-004]
- [x] CHK014 - Are the CTest names stated and is the 58-assertion old test kept unchanged? [Acceptance Criteria, Spec §FR-008, FR-013]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are exception flows (no binaries, seeds differ, route missing, crash/timeout, voids, density mismatch, variant folder missing or mismatched) specified with the old texts? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Are the planted extra and reordered call cases and the five refusals covered? [Coverage, Spec §FR-002, FR-005, SC-003]

## No-Peek and Dependencies

- [x] CHK017 - Are class I limits (seam rows and note hashes only, no statistic) stated? [Clarity, Spec §FR-009]
- [x] CHK018 - Are forbidden inputs and the estimate reporting ban stated? [Coverage, Spec §FR-009]
- [x] CHK019 - Is condition 9 specified with the C21 lesson (real `cadence_voice_separation`)? [Completeness, Spec §FR-011]
- [x] CHK020 - Are predecessors and the implement-after-main rule documented? [Dependency, Spec §Assumptions]
- [x] CHK021 - Is the frozen-text rule (including the variant folder) stated? [Completeness, Spec §FR-012]

## Notes

- Evaluated 2026-12-07 against spec.md, plan.md, research.md and contracts/: 21/21 met, no spec change needed.
