# Requirements Quality Checklist: Where a phrase came from (MG-3048)

**Purpose**: Unit tests for the requirements on the lineage of a phrase and its export
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done. Every item was
reviewed against spec, plan and contract on 2026-12-21, before the analysis.

## Requirement Completeness

- [x] CHK001 - Is it stated which versions are steps and which are not? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK002 - Is the content of a step listed in full? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the declared references and the case "none declared" covered? [Completeness, Spec §FR-003]
- [x] CHK004 - Is it stated how the record travels with an export and in which formats? [Completeness, Spec §FR-004, §FR-008, Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "selected phrase" defined? [Clarity, Spec §Clarifications, Assumptions]
- [x] CHK006 - Is "closure verified" defined by conditions that can be checked? [Clarity, Spec §FR-005]
- [x] CHK007 - Is it unambiguous how notes are counted for a version with two parents? [Clarity, Spec §FR-002, Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK008 - Are undo, restore, merge, a renumbered track, an empty phrase and an unreadable version covered? [Coverage, Spec §US2, §FR-007, Edge Cases]
- [x] CHK009 - Is the result of a wrong request and of a failed check stated, including that nothing is written? [Exception Flow, Spec §Edge Cases, §FR-006]

## Privacy and Honesty

- [x] CHK010 - Is it stated what the record must never hold? [Privacy, Spec §FR-009]
- [x] CHK011 - Is it ruled out that an empty reference list reads as "no outside material"? [Honesty, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK012 - Is every criterion countable and tied to a named test, and are unchanged exports part of it? [Measurability, Spec §SC-001..SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
