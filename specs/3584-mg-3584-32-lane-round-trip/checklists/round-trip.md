# Round Trip Checklist: The 32-lane round trip

**Purpose**: Unit tests for the requirements of MG-3584 (one song through every lane step)
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met. Reviewed by the feature agent against spec.md, plan.md and contracts/round-trip.md before analyze.

## Requirement Completeness

- [x] CHK001 Is the test song fully described (lane count, roles, repeated names, empty lanes, the bend)? [Completeness, Spec §Clarifications]
- [x] CHK002 Are all eight steps listed in order? [Completeness, Spec §Clarifications, §FR-001]
- [x] CHK003 Are the per-port lane counts stated where the acceptance scenario checks the split? [Completeness, Spec §US1] (fixed in review: the counts were only in the plan)

## Requirement Clarity

- [x] CHK004 Are the "expected values" of FR-002 defined (IDs, names, empty lanes 6 and 20, locks on 2 and 32)? [Clarity, Spec §Clarifications]
- [x] CHK005 Is it stated which properties cannot be compared after the MIDI steps and what replaces them? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 Is the 3-port count consistent with MG-3582's placement rules for 31 different melodic instruments? [Consistency, Research]
- [x] CHK007 Is locking lane 2 by name consistent with MG-3580 (its name is unique)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK008 Are SC-001..SC-003 countable? [Measurability]
- [x] CHK009 Does the story have Given/When/Then and an independent test? [Acceptance Criteria]

## Edge Cases and Assumptions

- [x] CHK010 Are the refused 2-port plan and the unchanged 256-track limit covered? [Edge Case, Spec §Edge Cases, §FR-004]
- [x] CHK011 Is "written, not run" stated, and where a defect found while writing is fixed? [Assumption, Spec §Assumptions]
