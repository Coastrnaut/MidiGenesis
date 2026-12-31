# Checklist: music, stored songs and the shared rule (MG-5403)

**Purpose**: test the wording of the requirements, not the program
**Created**: 2026-12-31
**Feature**: [spec.md](../spec.md)

**Ownership**: a reviewer ticks a box when the requirement is well written. The author leaves all boxes open.

## Completeness and clarity

- [ ] CHK001 Is "early first note" defined by numbers, with both ends of the range (1 and 20 ticks) and the end after the line? [Clarity, Spec Words, FR-001]
- [ ] CHK002 Is it said who writes the note, with which length, and where it may still be shortened? [Completeness, FR-001, FR-003]
- [ ] CHK003 Is it said what `clipped_notes` counts and what not? [Clarity, FR-003]
- [ ] CHK004 Is it said that the rule holds only where a section starts, and why? [Clarity, Clarifications, Edge Cases]
- [ ] CHK005 Is the one place of the number 20 required, with every reader named? [Completeness, FR-008]
- [ ] CHK006 Is the shared rule required for MG-5404 and MG-4346, with the reach as an input? [Completeness, FR-007]

## Edge cases

- [ ] CHK007 Are the grace note, the 21-tick note and the end of the song described? [Edge Cases, US2]
- [ ] CHK008 Is the case of two notes on one start and pitch described, with the reason? [Edge Cases]
- [ ] CHK009 Is it said in which bar an early first note counts when two parts are compared? [Edge Cases, FR-006]
- [ ] CHK010 Are a missing part and a part by a provider described, each with a scenario? [Coverage, US3, FR-004]

## Stored songs and the seam

- [ ] CHK011 Is it required that stored songs, exports and stored rounds keep their bytes? [Completeness, FR-009, US4]
- [ ] CHK012 Is it said what a compose does after an interrupted one, and that nothing of it is used? [Completeness, FR-010, US4]
- [ ] CHK013 Is the paid test run described: no resend, and which answers are refused? [Clarity, FR-010]
- [ ] CHK014 Can "the golden values that change" be checked against a list that exists before the join? [Measurability, SC-004]

## Dependencies and risks

- [ ] CHK015 Is it said that the sound of new drafts changes and that the owner decides before the join? [Assumption]
- [ ] CHK016 Is the effect on review rounds without MG-5404 said openly? [Assumption]
- [ ] CHK017 Is the limit of a rule by distance said (an anticipation meant to be early)? [Assumption]
