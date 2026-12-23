# Requirements Quality Checklist: safety stop groups in comparisons of arms

**Purpose**: Unit tests for the requirements of MG-4164 (cells export, cells check, backend check)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reader found the requirement written well enough; it does not mean the work is done. Boxes are left
open for the reader (lead ruling).

## Requirement Completeness

- [ ] CHK001 - Is "an answer" defined once and used the same way for the export, the edge cases and the check? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK002 - Is it stated how the route of an old line without a bench part is known, so that the stream rule can apply to it? [Gap, Spec §FR-002]
- [ ] CHK003 - Does the summary without the groups give every figure the summary with them gives (lines, old, states)? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is what a person's acceptance of a retried answer must hold to count named, or referenced to MG-4119? [Completeness, Spec §FR-001]
- [ ] CHK005 - Is the meaning of `--json` together with `--run` defined? [Gap, Spec §FR-013]

## Requirement Clarity

- [ ] CHK006 - Is the stream rule of FR-002 complete, including the case of another model answering? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "cannot be read" defined for a stream that is present but empty? [Ambiguity, Spec §FR-002]
- [ ] CHK008 - Is "file order" of the `--json` lists defined for a file that joins several runs? [Clarity, Spec §FR-013, Clarifications]
- [ ] CHK009 - Is the place of the new defect among the existing backend check rules stated? [Clarity, Spec §FR-008]

## Requirement Consistency

- [ ] CHK010 - Do the group values of a cells line and of an evidence cell record use the same words? [Consistency, Spec §FR-001, §FR-007]
- [ ] CHK011 - Are the field names of the report (`safety_stop_groups`, counts) consistent with the data model and the contract? [Consistency, Spec §FR-009]
- [ ] CHK012 - Is the pooled rule of FR-008 consistent with the existing API/CLI pooled rule for a unit that breaks both? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK013 - Can "the same bytes as today" be measured on named fixtures for each of the three outputs? [Measurability, Spec §SC-002, §SC-004]
- [ ] CHK014 - Is the planted fault of AC-1 (silently pooled) turned into a measurable outcome? [Measurability, Spec §SC-001]
- [ ] CHK015 - Does SC-006 state what the listed cell numbers must equal, not only their count? [Measurability, Spec §SC-006]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are cells with no attempt, failed attempts before an answer and refusals kept out of the stream rule? [Coverage, Edge Cases]
- [ ] CHK017 - Is a file whose lines are all in the groups covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 - Are wrong values of every new field (line, cell record, plan unit) given a refusal code? [Coverage, Spec §FR-004, §FR-007, §FR-010]

## Non-Functional, Privacy and Scope

- [ ] CHK019 - Is it stated that no output prints stream, reply or system text, starts a program or contacts a provider? [Privacy, Spec §FR-012]
- [ ] CHK020 - Is the limit on stream reading stated with a number and an outcome when it is passed? [Clarity, Spec §FR-002]
- [ ] CHK021 - Is the boundary to research's own scripts and to frozen analyses stated? [Scope, Spec §What counts, §FR-011]
- [ ] CHK022 - Is the assumption that one cells file is one arm written down with its source? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this file but does not change its boxes.
