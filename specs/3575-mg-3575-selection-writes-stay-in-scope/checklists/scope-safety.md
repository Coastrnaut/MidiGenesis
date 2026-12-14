# Scope Safety Checklist: Extension and Regenerate selection write only their selection

**Purpose**: Unit tests for the requirements of MG-3575 (write scope, locks, stale refusal, undo, discard)
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met. Evaluated by the feature agent under the CLAUDE.md rule "review checklists before implement"; items not met were fixed in the spec first.

## Requirement Completeness

- [x] CHK001 - Is the exact range a proposal may change defined in ticks, not bars? [Completeness, Spec §FR-002]
- [x] CHK002 - Is it specified what happens to existing notes inside the selection for the extension? [Completeness, Spec §FR-004, Clarifications]
- [x] CHK003 - Is the content of the proposal shown to the person specified (track, ranges, counts)? [Completeness, Spec §FR-003]
- [x] CHK004 - Are accept and discard both defined, including a second proposal replacing a pending one? [Completeness, Spec §FR-006, §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "outside the selection" defined by note onset, with new notes clipped to the selection end? [Clarity, Spec §FR-002]
- [x] CHK006 - Is the collision rule named with its threshold? [Clarity, Clarifications]
- [x] CHK007 - Is the stale refusal given a named diagnostic and message? [Clarity, Spec §FR-006, contracts]

## Requirement Consistency

- [x] CHK008 - Do the Ctrl+R and extension paths use the same scope and lock rules? [Consistency, Spec §FR-005]
- [x] CHK009 - Is "direct human editing unchanged" consistent with the extension no longer erasing notes? [Consistency, Spec §FR-008, Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 - Are the success criteria countable (100% of tests, every accept)? [Measurability, Spec §SC-001..004]
- [x] CHK011 - Is undo after accept defined as an exact restore? [Measurability, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are empty selection, no track, locked track and empty extension output covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Are notes that start before the selection and sound into it addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is a bar-aligned selection's equivalence with whole-bar regeneration stated? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the song changing between proposal and accept covered? [Exception Flow, Spec §US3]

## Dependencies and Assumptions

- [x] CHK016 - Is the dependency on the AI-provenance marking of another lane stated without a second marking? [Assumption, Spec §Assumptions]
- [x] CHK017 - Is "written, not run" stated for the tests? [Assumption, Spec §Assumptions]
- [x] CHK018 - Are no provider calls and the Qt-free helper rule stated? [Constraint, Spec §FR-009, plan]

## Notes

- CHK003 was not met by the first wording of FR-003 (ranges only); FR-003 now names track, ranges and the three counts.
- `/speckit-implement` reads this state; it does not change the markers.
