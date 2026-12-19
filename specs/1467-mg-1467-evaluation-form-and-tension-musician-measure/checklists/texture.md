# Requirements Quality Checklist: section texture trace

**Purpose**: Unit tests for the requirements of MG-1467 (sounding rule, entries/exits, text form, trajectories, edges)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.
Reviewed by the slot agent against spec.md, plan.md and contracts/section-texture.md before analyze.

## Requirement Completeness

- [x] CHK001 - Is the rule for when a role "sounds" in a section stated precisely? [Completeness, Spec §FR-001, Assumptions]
- [x] CHK002 - Are entries and exits defined relative to the previous section, including the first section? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the trajectory content (flags, entries, drops) specified per part? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the read-only, deterministic nature of the measurement stated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is the text line format defined exactly, including the empty-list wording? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the role listing order fixed? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "drop" distinguished from a part that plays to the end? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Do the acceptance scenarios (swap at equal count) and FR-002/FR-003 agree? [Consistency, Spec §User Story 1]
- [x] CHK009 - Does the carried MG-1505 item use the same entry/exit rules as the section texture? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK010 - Are the success criteria exact (one entry and one exit at the swap; 100% of parts match)? [Measurability, Spec §SC-001, SC-002]

## Edge Case Coverage

- [x] CHK011 - Are notes ringing across a section boundary addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Are several parts of one role, empty parts and songs without sections addressed? [Edge Case, Spec §Edge Cases, Clarifications]
- [x] CHK013 - Is a zero-length note's sounding defined? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is a part that returns after a silent section covered? [Edge Case, Spec §User Story 2]

## Notes

- CHK013 was a gap on first review (the overlap rule gave a zero-length note no span); fixed by adding "a zero-length
  note sounds in the section where it starts" to the spec's edge cases.
