# Metamorphic Suite Requirements Checklist: Whole-song key suite (MG-2683)

**Purpose**: Unit tests for the requirements of the whole-song metamorphic suite
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are the fields of a song pair (preset, seed, both keys, shift) and their validity rules specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the minimum pair set (count, guitar pairs, both shift directions) stated? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is every relation named with the tracks it applies to? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are the exemption bounds defined precisely enough to be checked note by note? [Completeness, Plan research R4]
- [ ] CHK005 - Are all six planted faults listed? [Completeness, Spec §US3]

## Requirement Clarity

- [ ] CHK006 - Is "moved by the key distance" defined (start, duration, velocity, order equal; pitch plus shift)? [Clarity, Spec §US1]
- [ ] CHK007 - Is the guitar range given as numbers and the tracks it covers named by role? [Clarity, Spec §US2]
- [ ] CHK008 - Is the expected row count rule stated so it can be computed from the tracks? [Clarity, Spec §US3, Research R5]

## Requirement Consistency

- [ ] CHK009 - Do the exemption bound names agree between the research, data model and contract? [Consistency]
- [ ] CHK010 - Are the audit refusals (unexplained, stale, unknown, bound violation) the same in the spec and the contract? [Consistency, Spec §FR-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are a track only in one key, an out-of-range moved pitch and an invalid pair file covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is the octave-fold case required to be declared, never silently accepted? [Coverage, Spec §Edge Cases]

## Honesty and Non-Functional

- [ ] CHK013 - Does the spec forbid hiding a failing row (exemption with a checked bound only)? [Honesty, Spec §FR-004]
- [ ] CHK014 - Is the "no generated song or golden changes" constraint stated and measurable? [Spec §FR-002, §SC-004]
- [ ] CHK015 - Are Qt-free, offline and a runtime limit stated? [Non-Functional, Spec §FR-007]
- [ ] CHK016 - Are fixtures required to be synthetic (no songs, no artist names)? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
