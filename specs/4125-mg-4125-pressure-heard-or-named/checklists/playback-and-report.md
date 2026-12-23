# Playback and Report Checklist: MG-4125

**Purpose**: Requirement quality for pressure playback, the refusal of a library without the calls, the analyze test and the planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer who did not write the spec found the item met; it does not mean work is done. Left open for that reviewer.

## Requirement Completeness

- [ ] CHK001 - Are both pressure kinds (channel and key) covered by a requirement each, with what is sent (time, channel, key, value)? [Completeness, Spec §FR-001, FR-002]
- [ ] CHK002 - Is the behaviour for a library that lacks one of the calls stated, including what the person is told and that nothing plays with it? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is it stated which ways of playing are in scope and that the oscillator sound is out of scope? [Completeness, Spec §Background 3, Assumptions]

## Requirement Clarity

- [ ] CHK004 - Is "the channel of its track" defined for tracks that get channels of their own when they share one? [Clarity, Spec §Clarifications, Edge Cases]
- [ ] CHK005 - Is the stand-in library's answer to pressure stated as a number, so "heard" can be measured? [Clarity, Spec §Clarifications, SC-001]
- [ ] CHK006 - Are the bar windows and the level measure of SC-001 defined (which samples, which statistic)? [Clarity, Spec §SC-001, Clarifications]

## Requirement Consistency

- [ ] CHK007 - Do the ledger's AC-1 ("names the number of unheard events, or they reach the synthesiser") and FR-001..FR-003 agree on which branch is taken and why? [Consistency, Spec §Clarifications]
- [ ] CHK008 - Do the analyze counts in US2 scenario 1 match the guide's example (3 channel pressure, 1 zone, 2 voices, 2 notes, 2 bends, 1 timbre, 3 pressure)? [Consistency, Spec §US2]

## Acceptance Criteria Quality

- [ ] CHK009 - Does each functional requirement have a planted fault that its test must reject, named in FR-006? [Measurability, Spec §FR-006]
- [ ] CHK010 - Is "same sound as before" for songs without pressure (FR-004) checkable, for example by an unchanged rendering? [Measurability, Spec §FR-004, SC-003]

## Edge Case Coverage

- [ ] CHK011 - Are muted tracks, tracks without notes, key pressure on a silent key and repeated renders addressed? [Coverage, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK012 - Is the assumption that every accepted library (version 2 or later) has both calls recorded with how it will be checked on a real library? [Assumption, Spec §Assumptions, research.md]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
