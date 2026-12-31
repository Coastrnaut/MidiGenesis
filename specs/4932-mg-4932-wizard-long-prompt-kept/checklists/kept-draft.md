# Kept Draft Checklist: MG-4932

**Purpose**: Test whether the requirements for keeping, restoring and refusing the wizard's draft are complete and clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written. It says nothing about the code. The boxes are the reviewer's.

## Requirement Completeness

- [ ] CHK001 Is every text of the form that has a limit named, not only the description? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it said what the person is told, and where the code goes? [Completeness, Spec §FR-002]
- [ ] CHK003 Is it said which other readers must stay as strict as today? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 Is "whole" measurable, with sizes at which it is checked? [Clarity, Spec §SC-001]
- [ ] CHK005 Is it clear when an unreadable draft may be replaced? [Clarity, Spec §FR-004, Clarifications]
- [ ] CHK006 Is the difference between bytes and characters explained where it causes the fault? [Clarity, Spec "The fault"]

## Requirement Consistency

- [ ] CHK007 Do the kept limits (FR-003) and the restored over-long text (FR-001) agree on what happens at Next? [Consistency]
- [ ] CHK008 Does the spec say what changes for MG-1077, which tested the refusal? [Consistency, Spec "Assumptions"]

## Scenario and Edge Case Coverage

- [ ] CHK009 Are the exact limit, several over-long texts and a draft of an earlier version covered? [Edge Case, Spec "Edge Cases"]
- [ ] CHK010 Is it defined what is shown when the provider of the draft is gone as well? [Edge Case, Clarifications]
- [ ] CHK011 Is a stop of the studio while the wizard is open covered? [Recovery, Spec "Edge Cases"]

## Non-Functional Requirements

- [ ] CHK012 Is it stated that nothing is sent and nothing else is written? [Privacy, Spec §FR-007]

## Notes

- The boxes are open for an outside reader. The author found no open point.
