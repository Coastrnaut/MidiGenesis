# Rename Requirements Quality Checklist: Rename round fixture folders

**Purpose**: Check that the MG-1187 requirements are complete, clear and testable before tasks and implementation
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

`[x]` means the reviewer found the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Is the pin rule stated so that each fixture folder can be classed without judgement (which files are searched, what counts as naming a path)? [Completeness, Spec Clarifications, FR-001]
- [ ] CHK002 - Is every round-named entry under `tests/fixtures/` either in scope or named as out of scope? [Coverage, Spec FR-001]
- [ ] CHK003 - Are the reader kinds to repoint listed, and are the reader kinds never edited listed too? [Completeness, Spec FR-003]
- [ ] CHK004 - Is the place and content of the pointer for pinned folders specified? [Completeness, Spec FR-004]
- [ ] CHK005 - Are the evidence files named, with what each holds and when it is captured? [Completeness, Spec FR-012]
- [ ] CHK006 - Is the allow-list row for pinned folders defined (which file, which reason)? [Completeness, Spec FR-004]

## Requirement Clarity

- [ ] CHK007 - Is "purpose name" defined with a rule and a fixed table rather than left to the implementer? [Clarity, Spec Clarifications, Plan research R1]
- [ ] CHK008 - Is "0 live matches in its area" scoped so the area and the excluded allow-listed folders are unambiguous? [Clarity, Spec FR-009]
- [ ] CHK009 - Is "hash unchanged" defined by a named hash (blob hash) and a comparison method across renamed paths? [Clarity, Spec FR-006]
- [ ] CHK010 - Is "live reader" distinguished from a dated or recorded mention? [Clarity, Spec FR-003]

## Requirement Consistency

- [ ] CHK011 - Do the file counts in Input, Edge Cases, plan and research agree? [Consistency]
- [ ] CHK012 - Does the r6 pointer rule in Clarifications agree with FR-004 and User Story 2? [Consistency]
- [ ] CHK013 - Do the commit-shape rule (FR-012) and the history-preserving move rule (FR-002) agree? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK014 - Can each success criterion be measured from the named evidence files or a named command? [Measurability, Spec SC-001..SC-005]
- [ ] CHK015 - Is the test-list comparison defined (which preset, sorted names, count)? [Measurability, Spec FR-005]

## Edge Case Coverage

- [ ] CHK016 - Are readers that build fixture paths from parts covered by a stated detection method? [Edge Case, Spec Edge Cases]
- [ ] CHK017 - Is the case of a name collision or a different MG-1035 name for the same content addressed? [Edge Case, Spec Edge Cases, Plan R1]

## Dependencies, Assumptions and Constraints

- [ ] CHK018 - Are the predecessors (MG-1184, MG-1185, MG-1035) and what each supplies stated? [Dependency, Spec Assumptions]
- [ ] CHK019 - Is the holdout exclusion stated as a requirement for every walk and search? [Constraint, Spec Assumptions, Edge Cases]

## Notes

- `/speckit-implement` reads this state but does not change markers.
