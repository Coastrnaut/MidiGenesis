# Energy Candidate Requirements Quality Checklist

**Purpose**: Check measure, lock safety, scale cap, approval and refusal requirements before tasks
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text good enough; it does not mean the code is done.

## Measure

- [ ] CHK001 - Is "measured section energy" defined exactly (bar measure, section aggregate, scale)? [Clarity, Spec §Context, Clarifications]
- [ ] CHK002 - Is "higher" defined as strictly higher on the same scale? [Measurability, Spec §FR-004, SC-001]

## Lock safety

- [ ] CHK003 - Are all lock kinds that must stay untouched listed (track, note, section, region)? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK004 - Is it stated which notes count as "in the section" (by start bar)? [Clarity, Spec §FR-001]

## Scale cap

- [ ] CHK005 - Is the cap on any bar stated against a fixed reference (the busiest bar before the change)? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is the effect on other sections stated (unchanged)? [Coverage, Spec §SC-001]

## Approval and undo

- [ ] CHK007 - Are accept, discard and stale-accept outcomes specified with undo effects and texts? [Completeness, Spec §FR-006, FR-007, US1]
- [ ] CHK008 - Is it stated that the song changes only on Accept? [Consistency, Spec §US1, FR-007]

## Refusals

- [ ] CHK009 - Does every refusal have a fixed text? [Completeness, Spec §US2, FR-008]
- [ ] CHK010 - Is behaviour when the candidate falls short of the target specified? [Edge Case, Spec §Clarifications, FR-005]
- [ ] CHK011 - Are keyboard and screen-reader requirements given for the box? [Accessibility, Spec §FR-005]
