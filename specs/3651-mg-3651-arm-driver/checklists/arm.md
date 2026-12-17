# Arm Requirements Quality Checklist: Arm driver for experiment arms (MG-3651)

**Purpose**: Unit tests for the requirements of the arm driver (resume, pooling, receipt, waits, records)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is implemented.

## Requirement Completeness

- [x] CHK001 - Are all fields of the arm declaration, with their allowed values, specified? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the content of an item record at start and at end specified, including which hashes it holds? [Completeness, Spec §FR-005]
- [x] CHK003 - Are the stop reasons the arm can report enumerated? [Completeness, Spec §FR-010, §FR-013]
- [x] CHK004 - Is the merge of two arm receipts specified beyond the refusal (what a same-label merge produces)? [Gap, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "accounted for" defined for declared lanes and for items? [Clarity, Spec §FR-006]
- [x] CHK006 - Is "before display" tied to a concrete ordering (record written, then line printed)? [Clarity, Spec §FR-005]
- [x] CHK007 - Is it clear which receipt a re-run item contributes? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK008 - Are the resume rule (FR-008) and the rerun rule (FR-009) free of overlap, so an item never runs twice without --rerun? [Consistency]
- [x] CHK009 - Is the "arm" term used with one meaning, and is the factory arm label mapped to MG-3656? [Consistency, Spec §Meaning]
- [x] CHK010 - Do the exit codes agree with the stop reasons and item states? [Consistency, Spec §FR-013]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are requirements defined for an item whose experiment raises an error and for one that stops early? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is the behaviour when QUIET appears between items, and when pressure does not clear, specified? [Coverage, Spec §FR-010]
- [x] CHK013 - Is the item cap's counting rule (this invocation vs all runs) specified? [Clarity, Spec §Clarifications]

## Non-Functional, Dependencies and Assumptions

- [x] CHK014 - Is the no-provider-call / no-resend property stated as a requirement, not only an assumption? [Completeness, Spec §FR-011]
- [x] CHK015 - Are the dependencies on MG-3647 receipts and the experiment runner's own resume documented? [Dependency, Spec §Assumptions]
- [x] CHK016 - Do success criteria name measurable counts for resume, pooling refusals and QUIET? [Measurability, Spec §SC-002..005]
