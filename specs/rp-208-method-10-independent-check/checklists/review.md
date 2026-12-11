# Review Checklist: Method 10 independent check against Newcombe Table III (RP-208)

**Purpose**: Unit tests for the requirements text (independence, rounding rule, outcome-blindness, RC1 method-8 label)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Are all 18 Table III rows and both methods required in the reference table? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK002 Is the source of the printed values and its limit (PDF not cached, b11 transcription, pages) stated? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 Is the z value for the research values specified? [Gap, Spec §FR-003] (fixed: z = 1.959964)
- [x] CHK004 Are the MG-1129 inputs (committed goldens and test log by commit and path) named? [Completeness, Spec §Clarifications, §FR-005]

## Requirement Clarity

- [x] CHK005 Is "within stated rounding" quantified? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK006 Is "research code independent of MG-1129" defined (which code, what it may not read, commit order)? [Clarity, Spec §FR-003, §FR-005]
- [x] CHK007 Are the classes of the RC1 text receipt defined? [Clarity, Spec §FR-007] (fixed: four classes listed)

## Requirement Consistency

- [x] CHK008 Is the slip-row rule consistent across Clarifications, US1 AS1, US2 AS1 and SC-001? [Consistency]
- [x] CHK009 Is the precision rule for MG-1129 goldens with fewer decimals consistent between Clarifications and US2 AS1? [Consistency]
- [x] CHK010 Does keeping method 8 as the RC1 label agree with steer §8 and the manuscript wording cited? [Consistency, Spec §Context, US3]

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..SC-004 countable from the record? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK012 Are margin-zero, negative-phi, zero-cell, floored and zero-width rows addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Are MG-1129 differences, missing rows, other z values and the not-yet-passed case addressed? [Exception Flow, Spec §US2, §Edge Cases]

## Outcome-blindness and Safety

- [x] CHK014 Are forbidden reads and actions (run output, rulings file, holdout, builds, binaries, download) named? [Coverage, Spec §FR-009]
- [x] CHK015 Is ownership of every product or test change routed to a handoff note, with no research edit to frozen or RC1 text? [Completeness, Spec §FR-008]

## Notes

- 15/15 ticked after two spec fixes (CHK003, CHK007).
