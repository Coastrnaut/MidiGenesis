# UX Requirements Quality Checklist: finding audition (MG-3779)

**Purpose**: Unit tests for the requirements on auditioning a finding at its location, refusals and accessibility
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is it specified which material each side holds and how each side is labelled? [Completeness, Spec §FR-003]
- [x] CHK002 - Is "at its location" defined by a start bar and a loop range derived from the finding's tick span? [Completeness, Spec §FR-004]
- [x] CHK003 - Are the lead-in and lead-out lengths stated? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the content of the sentence describing a loaded audition specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is the last bar unambiguous when a span ends on a bar line? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is it clear which repair rule builds side B (locks and scope checked)? [Clarity, Spec §FR-002]

## Scenario and Edge Case Coverage

- [x] CHK007 - Is every repair refusal (no preview, no target, no change, locked, outside scope) covered, with what stays loaded? [Coverage, Spec §FR-006, US1 scenario 3]
- [x] CHK008 - Are the empty list and the song-wide finding cases specified? [Edge Case, Spec §Edge Cases]
- [x] CHK009 - Is the behaviour after the song changes (stale pair) stated? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [x] CHK010 - Are keyboard access and non-colour side naming required for every control? [Accessibility, Spec §FR-008]
- [x] CHK011 - Is it stated that nothing is committed or sent, and that no listening is claimed? [Safety, Spec §FR-007, Assumptions]

## Acceptance Criteria Quality

- [x] CHK012 - Are the success criteria countable (actions, differences, unchanged state) and is the acceptance test named? [Measurability, Spec §SC-001..SC-004]

## The place in the studio (2026-12-21)

- [x] CHK013 - Is it stated where the panel is found, by menu and keyboard, and why there? [Completeness, Spec §FR-009, Clarifications 2026-12-21]
- [x] CHK014 - Is it stated what the panel shows without a workspace, without an import report and after the song changed? [Coverage, Spec §US1 scenarios 4-5, Edge Cases]
- [x] CHK015 - Is a key conflict with the compare panel ruled out by a requirement? [Consistency, Spec §FR-010]
- [x] CHK016 - Is the place covered by a countable criterion with a named test? [Measurability, Spec §SC-005]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
