# Reading Checklist: MG-3948 request words

**Purpose**: Quality of the requirements for word matching, new against stored requests, the mark and the note
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean that the work is done.

## Requirement Completeness

- [x] CHK001 Are all word groups that change (instrument, mood, creativity, complexity) listed, and the ones that do not? [Completeness, Spec §FR-001, §FR-008] - FR-001 lists the four groups, FR-008 the fields that stay
- [x] CHK002 Is the list of joined forms complete and closed? [Completeness, Spec §FR-002] - FR-002 lists 11 forms; the clarification says no other joined word is read
- [x] CHK003 Is every place where a new request is read named? [Completeness, Spec §FR-004] - FR-004: command line, wizard, simple window, offline plan, marked brief
- [x] CHK004 Is it said who writes the mark and when? [Completeness, Spec §FR-006] - FR-006: the studio, for a new or changed text whose readings differ

## Requirement Clarity

- [x] CHK005 Is "whole word" defined for hyphens, apostrophes, digits and letters outside plain English? [Clarity, Spec §Edge Cases] - Edge Cases 1 and 2; the digit rule was missing and was added in this review
- [x] CHK006 Is "stored before the change" decidable from the data alone? [Clarity, Spec §FR-005] - FR-005: a brief without the mark counts as stored
- [x] CHK007 Is the content of the note specified? [Clarity, Spec §FR-007] - FR-007 names both parts; the exact line is in contracts/reading.md

## Requirement Consistency

- [x] CHK008 Do the rule for unmarked files and the rule for new typed texts agree for the compose command? [Consistency, Spec §FR-004, §FR-007] - FR-004 says "compose with a text", FR-007 "a brief file"; no overlap
- [x] CHK009 Do the read-back, the unused words and the planner follow one rule? [Consistency, Spec §FR-003] - FR-003 makes the planner the one rule

## Acceptance Criteria Quality

- [x] CHK010 Can each success criterion be measured with a count? [Measurability, Spec §SC-001 to §SC-004] - 10 keys, table rows, 30 of 30, 0 hashes
- [x] CHK011 Does each acceptance scenario name a fault that must be caught? [Measurability, Spec §US1 to §US4] - US1 scenario 2, US2 scenario 3, US3 scenario 1, US4 scenario 1 name the fault of their story

## Scenario and Edge Case Coverage

- [x] CHK012 Are requirements defined for a mark that the program does not know? [Coverage, Spec §FR-007] - FR-007 last sentence: refused with a typed error
- [x] CHK013 Is opening a stored brief without changing it covered? [Coverage, Spec §FR-006] - FR-006 last sentence and US4 scenario 2
- [x] CHK014 Are empty requests and repeated words covered? [Edge Case, Spec §Edge Cases] - Edge Cases 5 and 6

## Dependencies and Assumptions

- [x] CHK015 Are the readers that stay on the earlier reading named with a reason? [Assumption, Spec §Assumptions] - Assumptions: adherence check, experiment arms and benchmark; the last two were added in this review
- [x] CHK016 Is it stated that nothing is sent and no provider is contacted? [Security, Spec §FR-008] - FR-008 first clause

## Notes

- `/speckit-implement` reads the state of this list; it does not change it.
