# Playback and Report Checklist: MG-4125

**Purpose**: Requirement quality for pressure playback, the refusal of a library without the calls, the analyze test and the planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer who did not write the spec found the item met; it does not mean work is done. Left open for that reviewer.

## Requirement Completeness

- [x] CHK001 - Are both pressure kinds (channel and key) covered by a requirement each, with what is sent (time, channel, key, value)? [Completeness, Spec §FR-001, FR-002] (right, rechecks/round3-boxes-m.md: FR-001 time, channel, value 0 to 127; FR-002 key and value)
- [x] CHK002 - Is the behaviour for a library that lacks one of the calls stated, including what the person is told and that nothing plays with it? [Completeness, Spec §FR-003] (right, rechecks/round3-boxes-m.md: FR-003, US1 AC4, refused with the names, nothing played, oscillator with the reason)
- [x] CHK003 - Is it stated which ways of playing are in scope and that the oscillator sound is out of scope? [Completeness, Spec §Background 3, Assumptions] (right, rechecks/round3-boxes-m.md: Background 1 Studio, audio preview, `studio listen packet`; Background 3 and Assumptions oscillator out)

## Requirement Clarity

- [x] CHK004 - Is "the channel of its track" defined for tracks that get channels of their own when they share one? [Clarity, Spec §Clarifications, Edge Cases] (right, rechecks/round3-boxes-m.md: Clarifications Q2, Edge Cases, own channel when shared, two different pressures)
- [x] CHK005 - Is the stand-in library's answer to pressure stated as a number, so "heard" can be measured? [Clarity, Spec §Clarifications, SC-001] (right, rechecks/round3-boxes-m.md: Clarifications (1 + value) / 128, about 42 dB at 0; SC-001 at least 6 dB)
- [x] CHK006 - Are the bar windows and the level measure of SC-001 defined (which samples, which statistic)? [Clarity, Spec §SC-001, Clarifications] (right, rechecks/round3-boxes-m.md: Clarifications, RMS of the left channel over each bar after its first 10 ms; SC-001)

## Requirement Consistency

- [x] CHK007 - Do the ledger's AC-1 ("names the number of unheard events, or they reach the synthesiser") and FR-001..FR-003 agree on which branch is taken and why? [Consistency, Spec §Clarifications] (right, rechecks/round3-boxes-m.md: Clarifications Q1, played because the library has both calls; FR-003 for a library without)
- [x] CHK008 - Do the analyze counts in US2 scenario 1 match the guide's example (3 channel pressure, 1 zone, 2 voices, 2 notes, 2 bends, 1 timbre, 3 pressure)? [Consistency, Spec §US2] (right, rechecks/round3-boxes-m.md: docs/mgl/README.md:373-382 counted by hand, the same numbers)

## Acceptance Criteria Quality

- [x] CHK009 - Does each functional requirement have a planted fault that its test must reject, named in FR-006? [Measurability, Spec §FR-006] (right, rechecks/round3-boxes-m.md: FR-006 names one for FR-001/002, 003, 004, 005 and the plain song)
- [x] CHK010 - Is "same sound as before" for songs without pressure (FR-004) checkable, for example by an unchanged rendering? [Measurability, Spec §FR-004, SC-003] (right, rechecks/round3-boxes-m.md: FR-004 no pressure call, the other calls the same in the same order)

## Edge Case Coverage

- [x] CHK011 - Are muted tracks, tracks without notes, key pressure on a silent key and repeated renders addressed? [Coverage, Spec §Edge Cases] (right, rechecks/round3-boxes-m.md: Edge Cases, all four, "still sent" for a silent key)

## Dependencies & Assumptions

- [x] CHK012 - Is the assumption that every accepted library (version 2 or later) has both calls recorded with how it will be checked on a real library? [Assumption, Spec §Assumptions, research.md] (right, rechecks/round3-boxes-m.md: Assumptions, since 2.0, older refused, checked by the opt-in run, label real-fluidsynth)

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
