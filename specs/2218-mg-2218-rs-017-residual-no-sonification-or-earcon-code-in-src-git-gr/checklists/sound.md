# Sound Cue Checklist: Sound cues in the piano roll

**Purpose**: requirement quality for accessibility and side effects (reviewed by the feature agent before analyze)
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

## Requirement Completeness

- [x] CHK001 Is it stated how a musician can reach a rest and a locked place, which the note cursor does not visit? [Completeness, Spec §FR-001]
- [x] CHK002 Are all kinds of lock listed? [Completeness, Spec §FR-003]
- [x] CHK003 Is there a text equivalent for every cue? [Coverage, Spec §FR-005]

## Requirement Clarity and Consistency

- [x] CHK004 Is the order of precedence given when a place is both a note and locked? [Clarity, Spec §FR-002]
- [x] CHK005 Is "short" given as a length, and "tell apart" as a property? [Clarity, Spec §FR-004]
- [x] CHK006 Do the default and the remembered choice agree between story, requirement and assumption? [Consistency, Spec §US2, FR-006]

## Coverage and Measurability

- [x] CHK007 Are playing music, missing device, missing track and the song's ends addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK008 Are the things a cue must not change listed? [Measurability, Spec §FR-007, SC-004]
- [x] CHK009 Is "one cue for all" defined as a failure? [Measurability, Spec §SC-003]
