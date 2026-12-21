# Recurrence Requirements Checklist: Theme and hook recurrence read from the notes

**Purpose**: Test the quality of the requirements for matching, the hook mark, refusals, unchanged metrics and untagged imports
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Requirement Clarity

- [ ] CHK001 Is "plays the theme" defined for intervals, shift and rhythm with a tolerance? [Clarity, Spec §FR-003]
- [ ] CHK002 Is it stated how a rest inside a recorded theme is treated? [Clarity, Spec §FR-003]
- [ ] CHK003 Is "figure" defined with a smallest length and what is not a figure? [Clarity, Spec §FR-009, Edge Cases]
- [ ] CHK004 Are "return match" and "distinctiveness" defined with range and direction? [Clarity, Spec §FR-008]

## Requirement Completeness

- [ ] CHK005 Is the order in which the declared hook is chosen complete, with the case that none is declared? [Completeness, Spec §FR-007]
- [ ] CHK006 Are the ways to set, see and remove the mark specified for the window and the command line? [Completeness, Spec §FR-005]
- [ ] CHK007 Are all reasons for refusing a mark listed? [Completeness, Spec §FR-006]
- [ ] CHK008 Is every acceptance point AC-1 to AC-5 tied to a scenario, a requirement and a success criterion? [Traceability]

## Requirement Consistency

- [ ] CHK009 Do the tag rules of FR-002 and FR-004 agree (named, but never counted alone)? [Consistency]
- [ ] CHK010 Do "hook metrics use the mark" and "no existing metric changes" fit together without conflict? [Conflict, Spec §FR-010, Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK011 Is the outcome defined for a repeated figure, no repeated figure and too few notes? [Coverage, Spec §FR-009]
- [ ] CHK012 Is a mark whose bars or part have since changed addressed? [Edge Case]
- [ ] CHK013 Are songs without sections, chords in a part and drum parts addressed? [Edge Case]
- [ ] CHK014 Is the theme that is moved along the scale distinguished from the constant shift? [Coverage, Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK015 Can every success criterion be measured with a planted song and its failing counterpart? [Measurability, Spec §SC-001..SC-006]

## Non-Functional Requirements

- [ ] CHK016 Are determinism, offline use and the absence of quality judgement required? [Completeness, Spec §FR-011]
- [ ] CHK017 Is keyboard access to the window's marking specified? [Coverage, Gap]

## Notes

- Items are numbered for reference.
