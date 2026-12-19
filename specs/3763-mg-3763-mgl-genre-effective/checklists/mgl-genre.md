# Requirements Quality Checklist: GENRE in MGL changes generation

**Purpose**: Unit tests for the requirements of MG-3763
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is "open track" defined for both engine filling and instrument filling, including IN blocks? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 Is the role of a track without ROLE defined? [Completeness, Spec §Edge Cases]
- [x] CHK003 Are the exact note texts and their order specified? [Completeness, Spec §FR-003, contracts/genre-default-note.md]
- [x] CHK004 Is the documentation update (coverage entry, reference, examples) required? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Is "nothing the plan states is overridden" made concrete per field (ENGINE, THEME, INSTRUMENT, PROGRAM)? [Clarity, Spec §FR-003, US1 scenario 2-3]
- [x] CHK006 Is it stated which parts of a preset are not applied (groove, tempo, key, form, register, parameters)? [Clarity, Spec §Assumptions, §Clarifications]

## Requirement Consistency

- [x] CHK007 Is the retained "changes no note" note consistent with FR-003 (only when nothing was filled)? [Consistency, Spec §FR-004]
- [x] CHK008 Is the change to MG-1396's "changes no byte" contract stated so its test update is expected? [Consistency, Spec §Assumptions, plan.md Testing]

## Acceptance Criteria Quality

- [x] CHK009 Do SC-001..SC-004 give exact programs, note counts and a hash comparison? [Measurability, Spec §SC]
- [x] CHK010 Does each ledger AC (AC-1..AC-3) map to a scenario and a success criterion? [Traceability]

## Scenario and Edge Case Coverage

- [x] CHK011 Are roles the preset lacks, drum tracks and duplicate roles covered? [Edge Case, Spec §Edge Cases, US1 scenario 4]
- [x] CHK012 Is the unknown-genre path covered with its existing diagnostic? [Coverage, Spec §FR-005]
- [x] CHK013 Are the MG-3743 presets covered as GENRE values? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK014 Is the opt-out (stating the field) documented as a reversible decision? [Assumption, Spec §Assumptions]
- [x] CHK015 Is the predecessor MG-3743 named? [Dependency, Spec §Input]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
