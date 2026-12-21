# Comparison Checklist: Full-song repair reports changes to notes that were correct

**Purpose**: Test the quality of the requirements for the comparison and its record
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is it defined which answers are compared when a window has more than two? [Completeness, Spec FR-001, Edge Cases]
- [x] CHK002 Are all three kinds of entry covered, each with its own rule? [Completeness, Spec FR-002, FR-003, Clarifications]
- [x] CHK003 Is it stated where the record appears and where it does not? [Completeness, Spec FR-008]
- [x] CHK004 Is it stated when two track names mean the same track? [Gap, Assumptions]

## Requirement Clarity

- [x] CHK005 Is "correct note" replaced by a rule that can be checked? [Clarity, Spec FR-002, Assumptions]
- [x] CHK006 Are "unchanged", "changed" and "removed" exclusive, with a fixed order of matching? [Clarity, Spec FR-003, Clarifications]
- [x] CHK007 Is "base snapshot identity is kept" expressed as something the record holds? [Clarity, Spec FR-005]

## Requirement Consistency

- [x] CHK008 Do the requirements agree that the comparison records and never refuses? [Consistency, Spec FR-007, Assumptions]
- [x] CHK009 Is the comparison the same for every arm in the scenarios, the requirements and the success criteria? [Consistency, Spec US1, FR-001, SC-003]

## Scenario and Edge Case Coverage

- [x] CHK010 Are an unreadable answer, reordered notes, equal notes and an answer without a patch covered? [Edge Case, Spec Edge Cases]
- [x] CHK011 Is it stated what the reader learns when the check cut its issues? [Edge Case, Spec FR-006]
- [x] CHK012 Is the limit of the matching rule (a corrected wrong note stands in for a removed one) written down? [Assumption, Clarifications]

## Acceptance, Privacy and Scope

- [x] CHK013 Is the planted fault named that makes the test fail? [Acceptance, Spec SC-004]
- [x] CHK014 Is it stated what may not enter the record? [Privacy, Spec FR-004]
- [x] CHK015 Are the neighbouring features named as out of scope? [Scope, Assumptions]

## Notes

- Reviewed 2026-12-21 against spec.md, plan.md and contracts/repair-record.md. CHK004 failed at first; the rule for track names was
  added to the assumptions and the item then passed.
