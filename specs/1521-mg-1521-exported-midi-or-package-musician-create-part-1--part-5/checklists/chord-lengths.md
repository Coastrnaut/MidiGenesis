# Chord Lengths Requirements Checklist: MG-1521

**Purpose**: Requirements quality for chord-note lengths through MIDI export and import
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` = reviewer found the requirement-quality criterion met. Reviewed by the feature agent 2026-12-18; unmet items were fixed in the spec first.

## Requirement Completeness

- [x] CHK001 - Are the exact test lengths and keys of the chord specified? [Completeness, Spec §US1-1, data-model.md]
- [x] CHK002 - Are all export paths in scope named? [Completeness, Spec §FR-003, §Clarifications]
- [x] CHK003 - Is the re-import requirement stated separately from the export requirement? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 - Is "independent reader" defined so that it cannot reuse the score import? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is what counts as a note end in the written file defined (note-off or velocity-0 note-on)? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK006 - Do the failure description of the AC and FR-004 describe the same failure (longest or shortest length)? [Consistency, Spec §Input, §FR-004]
- [x] CHK007 - Is the out-of-scope chart export consistent with "every MIDI export path" in FR-001? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK008 - Are the success criteria countable (3 of 3 notes per file, after re-import)? [Measurability, Spec §SC-001, §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK009 - Is note order inside the song covered? [Coverage, Spec §US1-3]
- [x] CHK010 - Is the same-key case explicitly delegated to the existing rewrite rule? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Is a note ending where the next chord starts covered? [Edge Case, Spec §Edge Cases]

## Dependencies & Assumptions

- [x] CHK012 - Is the assumption that all paths share one score-to-MIDI conversion stated and checked by the test? [Assumption, Spec §Assumptions, §FR-003]
- [x] CHK013 - Is the "no product change unless the test fails" decision recorded? [Assumption, Spec §Clarifications]

## Notes

- Fixed during review: velocity-0 note-on as a note end added to Edge Cases (CHK005).
