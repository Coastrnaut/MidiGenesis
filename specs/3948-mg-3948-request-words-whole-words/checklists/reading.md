# Reading Checklist: MG-3948 request words

**Purpose**: Quality of the requirements for word matching, new against stored requests, the mark and the note
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all word groups that change (instrument, mood, creativity, complexity) listed, and the ones that do not? [Completeness, Spec §FR-001, §FR-008]
- [ ] CHK002 Is the list of joined forms complete and closed? [Completeness, Spec §FR-002]
- [ ] CHK003 Is every place where a new request is read named? [Completeness, Spec §FR-004]
- [ ] CHK004 Is it said who writes the mark and when? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "whole word" defined for hyphens, apostrophes, digits and letters outside plain English? [Clarity, Spec §Edge Cases]
- [ ] CHK006 Is "stored before the change" decidable from the data alone? [Clarity, Spec §FR-005]
- [ ] CHK007 Is the content of the note specified? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK008 Do the rule for unmarked files and the rule for new typed texts agree for the compose command? [Consistency, Spec §FR-004, §FR-007]
- [ ] CHK009 Do the read-back, the unused words and the planner follow one rule? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK010 Can each success criterion be measured with a count? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK011 Does each acceptance scenario name a fault that must be caught? [Measurability, Spec §US1 to §US4]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are requirements defined for a mark that the program does not know? [Coverage, Spec §FR-007]
- [ ] CHK013 Is opening a stored brief without changing it covered? [Coverage, Spec §FR-006]
- [ ] CHK014 Are empty requests and repeated words covered? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK015 Are the readers that stay on the earlier reading named with a reason? [Assumption, Spec §Assumptions]
- [ ] CHK016 Is it stated that nothing is sent and no provider is contacted? [Security, Spec §FR-008]

## Notes

- `/speckit-implement` reads the state of this list; it does not change it.
