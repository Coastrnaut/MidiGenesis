# Note Origins Checklist: Full-song record separates generator output from explicit tool selections

**Purpose**: Test the quality of the requirements for the three origin groups and their record
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Does every accepted note have a group, including notes in no tool call? [Completeness, Spec FR-001, FR-004]
- [ ] CHK002 Are windows of the native engine and of arms without tools covered? [Completeness, Spec US1]
- [ ] CHK003 Is it stated which notes of an answer are meant (added, changed)? [Gap, Assumptions]

## Requirement Clarity

- [ ] CHK004 Is "explicit tool selection" given one meaning that can be checked? [Clarity, Spec FR-003, Assumptions]
- [ ] CHK005 Is "generator run" given one meaning that can be checked? [Clarity, Clarifications]
- [ ] CHK006 Is it exact when two notes are the same? [Clarity, Spec FR-005]

## Requirement Consistency

- [ ] CHK007 Do the edge cases follow from the first-appearance rule without an exception? [Consistency, Spec Edge Cases, FR-002, FR-003]
- [ ] CHK008 Is the treatment of a checked draft the same in the clarification, the edge case and FR-003? [Consistency]

## Scenario and Edge Case Coverage

- [ ] CHK009 Are several attempts, a failed call and a restored answer covered? [Edge Case, Clarifications, Spec Edge Cases]
- [ ] CHK010 Is a window without an accepted answer covered? [Edge Case, Spec Edge Cases]

## Acceptance, Privacy and Scope

- [ ] CHK011 Is the planted fault named that makes the test fail? [Acceptance, Spec SC-003]
- [ ] CHK012 Is it stated what may not enter the record? [Privacy, Spec FR-006]
- [ ] CHK013 Is it stated that the study's tool sets hold no generator today? [Assumption, Assumptions]
- [ ] CHK014 Are the limits of exact equality written down? [Assumption, Assumptions]
