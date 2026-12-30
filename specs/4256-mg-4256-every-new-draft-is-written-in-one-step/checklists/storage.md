# Storage Checklist: MG-4256

**Purpose**: quality of the requirements on all-or-nothing storage and on the place of a paid run
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

An outside reader owns the boxes. `[x]` means that the requirement is written well enough, not that it is built.

## Completeness

- [ ] CHK001 Are all the things that must be stored together named (draft, event, versions)? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is every kind of failure named that must leave nothing (refused name, stale song, failed store)? [Completeness, Spec §SC-001, §Edge Cases]
- [ ] CHK003 Is it said which other two-step places stay, and who owns them? [Completeness, Spec §Assumptions]

## Clarity

- [ ] CHK004 Is "nothing is left" given as counts of drafts and events? [Clarity, Spec §SC-001]
- [ ] CHK005 Is the moment "before its first request" clear for both kinds of paid run? [Clarity, Spec §FR-004]

## Consistency

- [ ] CHK006 Does FR-004 agree with FR-001, so that no reader moves the place of a paid run into the write of its answer? [Consistency]
- [ ] CHK007 Do the list of places and the assumptions name the same known two-step places? [Consistency, contracts/places.md]

## Measurability and coverage

- [ ] CHK008 Does each success criterion name its planted fault? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK009 Is it said what must stay as it is for a fix or import that succeeds? [Coverage, Spec §FR-007]
- [ ] CHK010 Is the half-made song of a failed import addressed? [Edge Case, Spec §Edge Cases]
