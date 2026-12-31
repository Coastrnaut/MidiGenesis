# Batch Stop Checklist: A batch stops when a reply shows a wrong login or an unknown fault

**Purpose**: judge whether the requirements say clearly which failures stop a batch, what is kept and what the person reads
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: for an outside judge. `[x]` means that the requirement is good enough, not that the code is done. The writer ticks nothing.

## Requirement Completeness

- [ ] CHK001 Is every kind of failure assigned to exactly one of: goes on, pauses or waits, stops? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK002 Is it defined what the person must be told after each stop, and are the texts written down? [Completeness, Spec §FR-006]
- [ ] CHK003 Is it stated which files hold the answer and that they are never taken as a song? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 Is "concerns one song only" given as a closed list, so that a new code needs no judgement? [Clarity, Spec §FR-004]
- [ ] CHK005 Is it clear that a possible charge to an API key is stated as possible, not as known? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK006 Do the rules for a second code in the same output agree with the list of failures that go on? [Consistency, Spec §Clarifications, §FR-004]
- [ ] CHK007 Is the changed behaviour for an answer from another model named as a change to a passed feature? [Consistency, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK008 Are several songs at a time, an interleave, a run that had paused, a full disk and an empty answer covered? [Coverage, Spec §Edge Cases]
- [ ] CHK009 Is it defined how the batch goes on, and that the stopped song is never sent again by itself? [Coverage, Spec §US1-5, §FR-007]
