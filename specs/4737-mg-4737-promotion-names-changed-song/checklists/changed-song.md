# Changed Song Checklist: A promotion names what changed in the song since the draft (MG-4737)

**Purpose**: Unit tests for the requirements on findings, routes, wording, newer notes and silence
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: every box belongs to a reviewer who did not write the specification. `[x]` means the requirement is written well
enough; it does not mean that the code is done.

## Requirement Completeness

- [x] CHK001 Are all routes that promote a draft listed by name? [Completeness, Spec §FR-004]
- [x] CHK002 Is it specified for each finding what is named: part, bars, chords, names, number of notes, version? [Completeness, Spec §FR-001 to §FR-003, §FR-009]
- [x] CHK003 Is it specified for each route whether the text comes before the decision, after it, or both? [Completeness, Spec §FR-004, §FR-009]
- [x] CHK004 Is the border with MG-2618 drawn so that no acceptance criterion belongs to both or to neither? [Completeness, Spec §Background]

## Requirement Clarity

- [x] CHK005 Is "since the draft" defined? [Clarity, Spec §Assumptions]
- [ ] CHK006 Is "newer notes" defined well enough to tell a draft made from an older score from one that rewrites a part? [Clarity, Spec §FR-009, §Clarifications]
- [x] CHK007 Is it clear which changes of the plan count, and that attached or detached does not? [Clarity, Spec §FR-003]
- [x] CHK008 Is the limit of the search for older versions a number? [Clarity, Spec §FR-009]

## Requirement Consistency

- [ ] CHK009 Do "advice only" and "before the person promotes" fit together for commands that promote without a preview? [Consistency, Spec §FR-005, §FR-009]
- [ ] CHK010 Does the silence of an unchanged song agree with the report on newer notes? [Consistency, Spec §FR-007, §FR-009]
- [x] CHK011 Are "the same words" and "the shortening in the window" compatible? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK012 Can each success criterion be counted over the listed routes? [Measurability, Spec §SC-001 to §SC-005]
- [x] CHK013 Is a fault defined for each route that its test must catch? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 Are the silent cases covered: other bars, drums, the same change on both sides, a detached plan? [Coverage, Spec §User Story 4, §Edge Cases]
- [x] CHK015 Are a refused promotion, an unreadable plan and an unreadable older version covered? [Coverage, Spec §Edge Cases]
- [x] CHK016 Is the deliberate removal that looks like an old score covered honestly? [Coverage, Spec §Edge Cases]
- [x] CHK017 Is the acceptance of a part of a draft covered? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK018 Are the reused findings and sentences named with the feature they come from? [Dependency, Spec §FR-001, §FR-002, §FR-006]
- [x] CHK019 Is it stated that merges and the guides stay unchanged? [Assumption, Spec §FR-008, §Assumptions]
