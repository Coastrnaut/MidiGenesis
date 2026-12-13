# Review Checklist: Opened songs know their low tuning

**Purpose**: Quality of the requirements: what stays the same, refusals, what the person is told, and whether it can be decided
**Created**: 2026-12-13 with `/speckit-checklist`
**Feature**: [spec.md](../spec.md)

**Note**: An item is ticked when the requirement is well written, not when the work is done.

## Requirement Completeness

- [ ] CHK001 Is every way to open a song named for which the rule holds, and every way for which it does not? [Completeness, Spec §FR-001, §FR-006]
- [ ] CHK002 Is it stated what happens to projects that were saved before the feature? [Completeness, Spec §Clarifications]
- [ ] CHK003 Is the way back (remove the tuning) required as well as setting it? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 Is "too low" given as a note for the bass and for the guitar? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is the number of stray notes exact, also when several parts disagree? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK006 Do FR-005 (no note changes) and the statement about locks agree? [Consistency, Spec §FR-005, §Edge Cases]

## Scenario Coverage

- [ ] CHK007 Is there a scenario for a song in which only the guitars are low? [Coverage, Spec §US1]
- [ ] CHK008 Is the case covered that the person chose Standard and opens the exported file again? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 Can each success criterion be decided by counting reports, remarks or notes? [Measurability, Spec §SC-001..SC-003]

## Questions added in the run of its own (2026-12-13)

- [ ] CHK010 Is it said whether the rule also looks at a project file that the app saved itself? [Coverage, Spec §Clarifications]
- [ ] CHK011 Is it said what happens when bass and guitars need different tunings? [Clarity, Spec §Clarifications]
- [ ] CHK012 Are the sounds that count as a synth bass named well enough to tell them from a bass guitar? [Clarity, Spec §FR-004]

## Notes

Reviewed on 2026-12-13, each item against spec, plan and contracts. CHK001, CHK004 and CHK007 were open at first: FR-001 now names the ways, E1 and E2 are named, and a song with low guitars only is an edge case. All others were met as written.
