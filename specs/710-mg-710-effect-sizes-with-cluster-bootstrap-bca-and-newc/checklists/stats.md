# Statistics Requirements Quality Checklist: Effect sizes with cluster bootstrap, BCa and Newcombe intervals

**Purpose**: Unit tests for the requirements of MG-710 (effect sizes, intervals, clustering) before implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is every effect type of the scope named with the fields its row must carry? [Completeness, Spec §FR-001..FR-006, §FR-010]
- [x] CHK002 - Is the interval method of the two-sample Hodges-Lehmann shift specified? [Gap, Spec §FR-001]
- [x] CHK003 - Are the allowed cluster kinds (brief, song, workspace, album) stated? [Completeness, Spec §US2]
- [x] CHK004 - Is the evidence file of the test named? [Gap, Spec §SC-004]

## Requirement Clarity

- [x] CHK005 - Is the zero-difference rule stated consistently for the shift, the rank-biserial and the test? [Clarity, Spec §Clarifications]
- [x] CHK006 - Are interval level and sidedness stated for every interval? [Clarity, Spec §FR-009]
- [x] CHK007 - Is "hand-computed" defined as an independent computation in the test rather than typed-in numbers? [Clarity, Spec §SC-001]
- [x] CHK008 - Is the published precision of each published reference value stated with its source? [Clarity, Spec §SC-001, research.md]

## Requirement Consistency

- [x] CHK009 - Do the BCa and Newcombe "not a validated method" rules agree between scope, US3 and FR-008? [Consistency, Spec §US3, §FR-008]
- [x] CHK010 - Is the refactor to one resampling routine consistent with the parity requirement? [Consistency, Spec §FR-007, §SC-004]

## Acceptance Criteria Quality

- [x] CHK011 - Is "wider clustered interval" measurable (strictly wider, same seed, stated n units and n clusters)? [Measurability, Spec §SC-002, §US2]
- [x] CHK012 - Does every acceptance scenario have Given, When and Then? [Acceptance Criteria, Spec §US1-US3]

## Edge Case Coverage

- [x] CHK013 - Are no-unit, all-zero, McNemar zero-cell and constant-side cases defined? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are ICC(1) negative estimates and unbalanced groups defined? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the paired Newcombe phi defined when its denominator is 0? [Edge Case, Spec §Clarifications]

## Non-Functional and Dependencies

- [x] CHK016 - Are offline operation and zero spend stated? [Non-Functional, Spec §Clarifications]
- [x] CHK017 - Are the default resamples and seed stated? [Non-Functional, Spec §FR-009]
- [x] CHK018 - Is the dependency on analyses adopting the rows (R6-090, eNN) recorded as an assumption? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
