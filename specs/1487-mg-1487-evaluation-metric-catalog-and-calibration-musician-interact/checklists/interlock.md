# Phrase Interlock Requirements Checklist: MG-1487

**Purpose**: Unit tests for the requirements of the phrase-anchored interlock reading
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the selection (first bar, bar count, numbering from 1) fully specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all reported values (busiest part, its slots, phrase slots, union, share, per-part fills, whole-song busiest) listed? [Completeness, Spec §FR-003..FR-007]
- [ ] CHK003 - Is the text form specified line by line? [Completeness, Spec §FR-008, contracts/phrase-interlock.md]

## Requirement Clarity

- [ ] CHK004 - Is "busiest part" defined with a tie rule? [Clarity, Spec §FR-003]
- [ ] CHK005 - Is the fill share given as an exact formula? [Clarity, Spec §FR-004]
- [ ] CHK006 - Are "phrase slots" and "song's last bar" defined? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is membership of a note in the phrase (by onset) defined? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK008 - Is the whole-range equivalence stated consistently in the scenario, the clarification and SC-002? [Consistency, Spec §US1, §SC-002]
- [ ] CHK009 - Do the grid and part definitions match the registered whole-song reading? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [ ] CHK010 - Does a success criterion make the named failure (busiest taken over the whole song) impossible to pass? [Measurability, Spec §SC-001]
- [ ] CHK011 - Is "no existing value changes" verifiable? [Measurability, Spec §SC-004, §FR-009]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are the unknown cases and their reasons specified? [Coverage, Spec §US2]
- [ ] CHK013 - Are invalid selections (below 1, empty, past the end, empty song) and clipping specified with an error name? [Coverage, Spec §FR-006]
- [ ] CHK014 - Are repeated slots of one part, zero-length notes and swing addressed? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK015 - Is the identity of the "interlock reading" with the registered descriptor stated? [Assumption, Spec §Assumptions]
- [ ] CHK016 - Is it stated that the locked CHART input and frozen files are untouched? [Dependency, Spec §FR-009, plan.md]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
