# Note Origins Checklist: Full-song record separates generator output from explicit tool selections

**Purpose**: Test the quality of the requirements for the three origin groups and their record
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Does every accepted note have a group, including notes in no tool call? [Completeness, Spec FR-001, FR-004]
- [x] CHK002 Are windows of the native engine and of arms without tools covered? [Completeness, Spec US1]
- [x] CHK003 Is it stated which notes of an answer are meant (added, changed)? [Gap, Assumptions]

## Requirement Clarity

- [x] CHK004 Is "explicit tool selection" given one meaning that can be checked? [Clarity, Spec FR-003, Assumptions]
- [x] CHK005 Is "generator run" given one meaning that can be checked? [Clarity, Clarifications]
- [x] CHK006 Is it exact when two notes are the same? [Clarity, Spec FR-005]

## Requirement Consistency

- [x] CHK007 Do the edge cases follow from the first-appearance rule without an exception? [Consistency, Spec Edge Cases, FR-002, FR-003]
- [x] CHK008 Is the treatment of a checked draft the same in the clarification, the edge case and FR-003? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK009 Are several attempts, a failed call and a restored answer covered? [Edge Case, Clarifications, Spec Edge Cases]
- [x] CHK010 Is a window without an accepted answer covered? [Edge Case, Spec Edge Cases]

## Acceptance, Privacy and Scope

- [x] CHK011 Is the planted fault named that makes the test fail? [Acceptance, Spec SC-003]
- [x] CHK012 Is it stated what may not enter the record? [Privacy, Spec FR-006]
- [x] CHK013 Is it stated that the study's tool sets hold no generator today? [Assumption, Assumptions]
- [x] CHK014 Are the limits of exact equality written down? [Assumption, Assumptions]

## Notes

- Reviewed 2026-12-21 against spec.md, plan.md and contracts/note-origins.md. CHK003 failed at first; FR-001 and the assumptions now say
  that added notes are meant, and the item then passed.
