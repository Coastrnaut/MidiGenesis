# Build Requirements Quality Checklist: Brief-constraint re-check gate

**Purpose**: Merge-gate review of the requirement quality of MG-674 (R6-017), build domain set
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
Audience: the autonomous feature agent and the lead at merge. Depth: merge gate. Out of scope per preamble P2.

## Requirement Completeness

- [x] CHK001 - Does every protected field (tempo, metre, key, length, sections) have a Given/When/Then break scenario? [Completeness, Spec §US1]
- [x] CHK002 - Are negative cases specified (unsatisfied-before field not refused, kept revision accepted, unknown approval field refused)? [Completeness, Spec §US1, §US2]
- [x] CHK003 - Is the recorded content of a decision (field, values, decision, source) fully listed, and where it is recorded (adoption record and manifest list)? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK004 - Are the satisfaction rules per field quantified (tolerances, key evidence) rather than left to "adherence"? [Clarity, Spec §FR-001]
- [x] CHK005 - Is "revision" and "before committing" defined so the gate's place is unambiguous? [Clarity, Spec §Assumptions]
- [x] CHK006 - Are the status values (kept, broken, unsatisfied_before, not_stated, fixed) all defined in the spec? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK007 - Do the Clarifications (override only via acceptPlanValue/flag; no prompt; mock only) agree with FR-005..FR-009 and the plan? [Consistency]
- [x] CHK008 - Is the conflict field name consistent (`meter` for the approval field vs `metre` for the re-check field) and explained? [Consistency, Spec §FR-006, §FR-001]
- [x] CHK009 - Does SC-001 (five single-field breaks incl. metre) agree with the ledger scope that names tempo, key, length and sections? [Consistency, Spec §SC-001]

## Error and Exit-Code Semantics

- [x] CHK010 - Are the error codes (`orch.recheck.broken`, `orch.llmplan.accept_field`) named, and is it stated that no CLI exit code is added in this feature? [Error semantics, Spec §FR-002, §FR-006]

## Traceability

- [x] CHK011 - Does each user story map to one named test (`core.r6_recheck_gate`, `core.r6_plan_brief_conflict`, `core.r6_plan_brief_scripted_approval`) and the evidence location? [Traceability]
- [x] CHK012 - Is the deferral of the CLI flag to the studio song commands (MG-696) stated with its reason? [Traceability, Spec §Assumptions]

## Constraints

- [x] CHK013 - Are Qt-free core, offline/mock-only, no interactive step and privacy of records (no prompt text, credentials or absolute paths) stated? [Constraints, Spec §FR-008, §FR-009]

## Edge Case Coverage

- [x] CHK014 - Are multi-field breaks, empty briefs, fixed fields, duplicate approval names and malformed plan values addressed? [Edge Case, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
